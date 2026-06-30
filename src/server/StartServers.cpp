#include "Client.hpp"
#include "Config.hpp"
#include "HTTPResponse.hpp"
#include "Server.hpp"
#include "logger.hpp"
#include "utils_owen.hpp"
#include <expected>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <map>
#include <netinet/in.h>
#include <sstream>
#include <string>
#include <sys/epoll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// Replace std::vector<pollfd> with epoll file descriptor
// Use epoll_create() to initialize
// Replace poll() with epoll_wait()
// Use epoll_ctl() to add/remove file descriptors
// Update the event handling loop

std::expected<Server, EReturnValues> addnewserver(int epoll_fd, ServerConfig& configData)
{
	int server_fd;

	/* ===== SOCKET CREATION =====
	 * Create a TCP socket for IPv4 connections.
	 * Returns a file descriptor that represents this socket endpoint.
	 */
	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd == -1)
	{
		std::cerr << "socket creation failed" << std::endl;
		return std::unexpected(EReturnValues::FAILURE_FATAL);
	}
	/* ===== NON-BLOCKING MODE =====
	 * Make socket non-blocking so read/write/accept return immediately.
	 * This is essential for poll(), as we don't want operations to hang.
	 */
	if (fcntl(server_fd, F_SETFL, fcntl(server_fd, F_GETFL, 0) | O_NONBLOCK) == -1)
	{
		std::cerr << "fcntl failed\n";
		return std::unexpected(EReturnValues::FAILURE_FATAL);
	}

	/* ===== SOCKET OPTIONS =====
	 * SO_REUSEPORT: Allow multiple sockets on same port
	 * SO_REUSEADDR: Allow immediate reuse of address after restart
	 * (prevents "Address already in use" errors)
	 */
	int opt = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(int)) < 0)
		std::cerr << "setsocketop(SO_REUSEPORT) failed\n";
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(int)) < 0)
		std::cerr << "setsocketop(SO_REUSEADDR) failed\n";

	/* ===== ADDRESS CONFIGURATION =====
	 * Configure where the server listens:
	 * - IPv4 (AF_INET)
	 * - Any network interface (INADDR_ANY = 0.0.0.0)
	 * - Port grabbed from config (htons converts to network byte order)
	 */
	struct sockaddr_in server_addr;
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = INADDR_ANY;
	server_addr.sin_port = htons(configData.getListen());

	epoll_event ev = {};
	ev.events = EPOLLIN;
	ev.data.fd = server_fd;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &ev) == -1)
	{
		std::cerr << "epoll_ctl failed\n";
		return std::unexpected(EReturnValues::FAILURE_FATAL);
	}

	/* ===== BIND =====
	 * Assign the configured address to the socket.
	 * After this, the socket "owns" this IP:port combination.
	 */
	if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) == -1)
	{
		std::cerr << "bind failed\n";
		return std::unexpected(EReturnValues::FAILURE_FATAL);
	}
	Server newServer(server_fd, configData.getListen(), configData);
	listen(server_fd, 10);
	return newServer;
}

Client* findActiveClient(int targetfd, std::map<int, Server>& serverList)
{
	for (auto& [serverFD, server] : serverList)
	{
		Client* activeClient = server.getClientByFD(targetfd);
		if (activeClient != nullptr) return activeClient;
	}
	return nullptr;
}

// TODO: move to client.cpp if serious
/** Store the content of the page listed in the config file as corresponding
 * to the status code in body_. Return true if done successfully, false if
 * there was no page listed or if the file doesn't exist/open.
 */
bool Client::grabConfigDefinedPage(EHTTPStatusCode code, std::string& body, std::string& content_type)
{
	std::map<int, std::string> error_pages_;
	logger::debug("currently checking to see if there's pre-defined pages");

	if (cRequest_.has_value() && cRequest_.value().getValidLocation())
	{
		logger::debug("Parser exists & has a location\n");
		error_pages_ = cRequest_.value().getLocation().getErrorPages();
	}
	else
	{
		logger::debug("Parser doesnt exist\n");
		error_pages_ = Config::serverVec_[server_idx_].getErrorPages();
	}
	auto it = error_pages_.find((int)code);
	if (it != error_pages_.end())
	{
		std::filesystem::path page_path = it->second;
		if (page_path.c_str()[0] == '/') page_path = std::filesystem::relative(page_path, "/");

		std::string extension = page_path.extension();
		content_type = ft::getContentTypeFromExtension(extension).value_or("invalid");
		if (content_type == "invalid")
		{
			logger::info("Found an error page set in config, but its extension is invalid: ", page_path);
			return false;
		}
		if (!std::filesystem::exists(page_path))
		{
			logger::info("Found an error page set in config, but unable to find that page: ", page_path);
			return false;
		}
		std::ifstream page_file;
		page_file.open(page_path);
		if (page_file.fail())
		{
			logger::info("Found an error page set in config, but unable to open that page: ", page_path);
			return false;
		}
		std::string line;
		while (std::getline(page_file, line)) body += line += "\n";
		return true;
	}
	return false;
}

/** Build an error page without having to go through Response creation. */
void fasttrackErrorPageGeneration(Client& activeClient, EHTTPStatusCode code)
{
	std::string body;
	std::string content_type;

	std::string response = "HTTP/1.1 " + toString(code) + "\r\n";
	if (activeClient.grabConfigDefinedPage(code, body, content_type))
	{
		logger::debug("Grabbed a pre-defined error page\n");
		logger::debug("Body:", body);
		response += "Content-Type: " + content_type + "\r\n";
	}
	else
	{
		body = ft::buildGenericErrorPage(code, "");
		response += "Content-Type: text/html\r\n";
	}
	response += "Content-Length: " + std::to_string(body.size()) + "\r\n";
	response += "\r\n";
	if (!activeClient.getcParserHasValue() || activeClient.getcParser().getMethod() != EMethod::HEAD) response += body;
	activeClient.setErrorResponse(response);
}

void handleEpollErrors(Client& activeClient, int epoll_fd, EHTTPStatusCode code)
{
	fasttrackErrorPageGeneration(activeClient, code);

	activeClient.setResponseStatus(ERequestStatus::COMPLETE);
	activeClient.setRStatus(EPlaceholder::ERROR);
	epoll_event ev = {};
	ev.events = EPOLLOUT;
	ev.data.fd = activeClient.getFD();
	epoll_ctl(epoll_fd, EPOLL_CTL_MOD, activeClient.getFD(), &ev);
}

void checkClientTimeouts(std::map<int, Server>& serverList, int epoll_fd)
{
	for (auto& [serverFD, server] : serverList)
	{
		auto check = server.getClients().begin();
		while (check != server.getClients().end())
		{
			bool clientTimedOut = false;
			int timeoutSeconds = 0;

			switch (check->second.getClientStatus())
			{
				case EClientStatus::IDLE:
				{
					// logger::debug("Checking IDLE timeout");
					timeoutSeconds = 3000;
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
					{
						logger::info("client has been idle for too long. Disconnecting to save resources");
						epoll_ctl(epoll_fd, EPOLL_CTL_DEL, check->first, NULL);
						close(check->first);
						check = server.removeClient(check->first);
					}
					break;
				}
				case EClientStatus::PROCESSING:
				{
					// logger::debug("Checking CGI timeout");
					timeoutSeconds = 15;
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
					{
						std::cerr << "CGI runtime exceeded timout.\n";
						handleEpollErrors(
							check->second,
							epoll_fd,
							EHTTPStatusCode::INTERNAL_SERVER_ERROR); // needs to be replaced with a different code
						check->second.resetCGI();
					}
					break;
				}
				default:
				{
					// logger::debug("Checking Default timeout");
					timeoutSeconds = 60; // NGINX default timeout
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
					{
						logger::debug("client has been idle for too long while waiting for request to come in");
						handleEpollErrors(check->second, epoll_fd, EHTTPStatusCode::REQUEST_TIMEOUT);
					}
					break;
				}
			}
			check++;
		}
	}
}

void handleChunkedRequest(Client& activeClient, const char* buffer,
						  ssize_t bytesread) // todo: buffer should not be string
{
	size_t scan_position;

	if (activeClient.getChunkedOffset() == 0)
	{
		size_t header_end = activeClient.getChunkedRequest().find("\r\n\r\n");
		scan_position = header_end + 4;
	}
	else
	{
		scan_position = activeClient.getChunkedOffset();
	}
	if (bytesread != 0)
	{
		activeClient.appendToChunkedRequest(buffer, bytesread);
	}
	logger::trace("Checking if chunked body is complete");
	if (activeClient.getChunkedRequest().find("\r\n0\r\n\r\n", scan_position) != std::string::npos)
	{
		logger::debug("Found CRLF 0 double CRLF in chunked request.");
		activeClient.setRStatus(EPlaceholder::BODY_RECEIVED);
		activeClient.setRequestStatus(ERequestStatus::COMPLETE);
		activeClient.setRequest(activeClient.getChunkedRequest());
		return;
	}
	size_t current_pos = activeClient.getChunkedRequest().size();
	activeClient.setChunkedOffset(current_pos >= 7 ? current_pos - 7 : 0);
}

void checkIfRequestIsChunked(Client& activeClient, std::string buffer)
{
	size_t header_end = buffer.find("\r\n\r\n");

	if (header_end == std::string::npos) return;
	activeClient.setRStatus(EPlaceholder::HEADER_RECEIVED);
	const std::size_t transfer_encoding_start = ft::ciFind(buffer, "Transfer-Encoding:");
	if (transfer_encoding_start == std::string_view::npos)
	{
		logger::debug("Set if chunked: no");
		activeClient.setRequestStatus(ERequestStatus::INCOMPLETE);
		activeClient.isRequestComplete();
	}
	const std::size_t transfer_encoding_len = 18;
	const std::size_t crlf_pos = buffer.find("\r\n", transfer_encoding_start + transfer_encoding_len);
	if (crlf_pos == std::string::npos)
	{
		logger::debug("Set if chunked: no");
		activeClient.setRequestStatus(ERequestStatus::INCOMPLETE);
		activeClient.isRequestComplete();
	}
	std::string_view transfer_encoding_sv(buffer.data() + transfer_encoding_start + transfer_encoding_len,
										  crlf_pos - (transfer_encoding_start + transfer_encoding_len));
	transfer_encoding_sv = ft::trim(transfer_encoding_sv, " \t");
	if (ft::ciFind(transfer_encoding_sv, "chunked") == std::string::npos)
	{
		logger::debug("Set if chunked: no");
		activeClient.setRequestStatus(ERequestStatus::INCOMPLETE);
		activeClient.isRequestComplete();
		return;
	}
	logger::debug("Set if chunked: yes");
	activeClient.setRequestStatus(ERequestStatus::CHUNKED);
	activeClient.addChunk(activeClient.getRequest());
	return;
}

void handleClientEventIn(Client& activeClient, Server& server, int active_fd, int epoll_fd)
{
	char buffer[4096]; // could also up to 64kB for speed
	logger::debug("now in handleclienteventin");
	ssize_t bytesread = recv(active_fd, buffer, sizeof(buffer), 0);
	if (bytesread == 0)
	{
		std::cerr << "Client has disconnected" << std::endl;
		epoll_ctl(epoll_fd, EPOLL_CTL_DEL, active_fd, NULL);
		close(active_fd);
		server.removeClient(active_fd);
		return;
	}
	else if (bytesread < 0)
	{
		if (errno == EAGAIN || errno == EWOULDBLOCK) return; // no data right now, epoll will wake us again
		perror("recv");
		epoll_ctl(epoll_fd, EPOLL_CTL_DEL, active_fd, NULL);
		close(active_fd);
		server.removeClient(active_fd);
		return;
	}

	// bytesread > 0 — pass raw bytes with explicit length, never as C-string

	// TODO: add a check to see if buffersize exceeds max size? -> // Config::max_max_body_size
	// 	buffer[bytesread] = '\0'; // OLD

	if (activeClient.getRequestStatus() == ERequestStatus::DEFAULT)
	{
		logger::debug("in handleclienteventin, request status default");
		activeClient.addInputToRequest(buffer, bytesread); // edited to include length
		checkIfRequestIsChunked(activeClient, activeClient.getRequest());
	}
	else if (activeClient.getRequestStatus() == ERequestStatus::CHUNKED)
	{
		handleChunkedRequest(activeClient, buffer, bytesread);
	}
	else if (activeClient.getRequestStatus() == ERequestStatus::INCOMPLETE)
	{
		logger::debug("In handleclienteventin, request status incomplete");
		activeClient.addInputToRequest(buffer, bytesread); // edited to include length
		activeClient.isRequestComplete();
	}
	// if (activeClient.isRequestComplete() == true)
	//  if BAD_REQUEST - do stuff
	if (activeClient.getRequestStatus() == ERequestStatus::COMPLETE)
	{
		logger::info("Parse Request Start");
		activeClient.parseRequest(server.getServerIndex());
		logger::info("Parse Request End");
		logger::info("Set up response Start");
		activeClient.setUpResponse();
		logger::info("Set up response End");
		logger::info("Execute Request Start");
		activeClient.executeRequest();
		logger::info("Execute Request End");

		if (activeClient.getClientStatus() == EClientStatus::PROCESSING)
		{
			logger::debug("CGI request found");
			epoll_event ev = {};
			ev.events = EPOLLIN;
			ev.data.fd = activeClient.getCgiFD();
			epoll_ctl(epoll_fd, EPOLL_CTL_ADD, activeClient.getCgiFD(), &ev);
			return; // TODO: check if correct -> debugger wanted to remove this return
		}
		else
		{
			logger::debug("Regular request found");
			activeClient.prepareResponse();
			activeClient.setResponseStatus(ERequestStatus::COMPLETE);
			epoll_event ev = {};
			ev.events = EPOLLOUT;
			ev.data.fd = active_fd;
			epoll_ctl(epoll_fd, EPOLL_CTL_MOD, active_fd, &ev);
		}
	}
}

void handleCGIEvent(Client& activeClient, int epoll_fd)
{
	char buffer[4096];
	ssize_t bytes_read = read(activeClient.getCgiFD(), buffer, sizeof(buffer) - 1);

	// std::cout << "CGI event\n";
	if (bytes_read < 0)
	{
		// if something goes wrong
		std::cerr << "DEBUG: Something went wrong?\n";
		epoll_ctl(epoll_fd, EPOLL_CTL_DEL, activeClient.getCgiFD(), NULL);
		activeClient.shutdownCGI();
		return;
	}
	else if (bytes_read == 0)
	{
		std::cerr << "DEBUG: no bytes read from fd\n";
		epoll_ctl(epoll_fd, EPOLL_CTL_DEL, activeClient.getCgiFD(), NULL);
		int status;
		waitpid(activeClient.getPid(), &status, 0);

		if (status)
		{
			activeClient.setServerError(true);
		}
		else
		{
			std::cerr << "response that has been created is :" << activeClient.getCGIResponse() << std::endl;
		}

		activeClient.prepareResponse();
		activeClient.setStatusSending();
		activeClient.setResponseStatus(ERequestStatus::COMPLETE);
		activeClient.shutdownCGI();

		epoll_event ev = {};
		ev.events = EPOLLOUT;
		ev.data.fd = activeClient.getFD();
		epoll_ctl(epoll_fd, EPOLL_CTL_MOD, activeClient.getFD(), &ev);
	}
	else
	{
		std::cerr << "Adding more data\n";
		buffer[bytes_read] = '\0';
		activeClient.appendCGIResponse(buffer);
	}
}

void sendResponse(Client& activeClient, int active_fd, int epoll_fd)
{
	// std::cout << "Going to send resopnse! resopnse is: '" << activeClient.getResponse() << "'\n";
	ssize_t written = 0;
	if (activeClient.getRStatus() == EPlaceholder::ERROR)
		written = write(active_fd, activeClient.getErrorResponse().c_str(), activeClient.getErrorResponse().size());
	else
		written = write(active_fd, activeClient.getResponse().c_str(), activeClient.getResponseLength());
	if (written == 0)
	{
		std::cerr << "No data written to fd\n"; // this could be things, but should be a disconnect me thinks?
	}
	else if (written > 0)
	{
		activeClient.resetRequest();
		activeClient.resetResponse();

		logger::trace("Response sent, resetting fd");
		activeClient.setStatusIdle();
		// if (activeClient.getRStatus() == EPlaceholder::ERROR)
		activeClient.setRStatus(EPlaceholder::PENDING);
		epoll_event ev = {};
		ev.events = EPOLLIN;
		ev.data.fd = active_fd;
		epoll_ctl(epoll_fd, EPOLL_CTL_MOD, active_fd, &ev);
	}
}

std::map<int, Server> start_servers(int epoll_fd)
{
	std::map<int, Server> serverList;

	logger::trace("Starting server loop");
	for (int i = 0; i < Config::getServerCount(); i++)
	{
		auto serverConfig = Config::getServerOnIndex(i);
		if (!serverConfig)
		{
			std::cerr << "error locating server config\n";
			// return static_cast<int>(EReturnValues::FAILURE_FATAL);
			return {};
		}
		auto newserver = addnewserver(epoll_fd, *serverConfig);
		if (!newserver.has_value()) return {};
		newserver.value().setServerIndex(i);
		serverList.emplace(newserver.value().getServerFD(), newserver.value());
	}
	return serverList;
}

int mainServerLoop()
{
	std::map<int, Server> serverList;
	int epoll_fd;
	epoll_event events[128];

	epoll_fd = epoll_create1(0);
	serverList = start_servers(epoll_fd);
	if (serverList.empty()) return -1;
	while (true)
	{
		int nfds = epoll_wait(epoll_fd, events, 128, 5000); // set this to 5000 for 5 seconds, 10000 for 10 seconds
		if (nfds == -1)
		{
			std::cerr << "epoll_wait failed\n";
			break;
		}
		if (nfds == 0) checkClientTimeouts(serverList, epoll_fd);
		for (int i = 0; i < nfds; i++)
		{
			int active_fd = events[i].data.fd;
			auto server_it = serverList.find(active_fd);
			if (server_it != serverList.end() && (events[i].events & EPOLLIN))
			{
				if (server_it->second.acceptClient(epoll_fd, active_fd) == 1)
				{
					logger::error("Error adding client");
					break;
				}
			}
			else if (events[i].events & (EPOLLIN | EPOLLOUT))
			{
				Client* active_client = findActiveClient(active_fd, serverList);
				if (active_client == nullptr)
				{
					// I..don't get how this would happen but better safe than sorry
					std::cerr << "Requested client not found\n";
					continue;
				}
				auto matching_server = serverList.find(active_client->getServerFD());
				if (matching_server == serverList.end())
				{
					// this is just here for show, tbh.
					std::cerr << "Server not found for client\n";
					continue;
				}
				if (active_client->getClientStatus() == EClientStatus::IDLE) active_client->setStatusReceiving();
				active_client->setServerIndex(matching_server->second.getServerIndex());
				if (events[i].events & (EPOLLHUP | EPOLLERR))
				{
					std::cerr << "The client did something silly\n";
					if (events[i].events & EPOLLHUP)
						std::cerr << "It happens to be EPOLLHUP\n";
					else if (events[i].events & EPOLLERR)
						std::cerr << "It happens to be EPOLLERR\n";
					// epoll_ctl(epoll_fd, EPOLL_CTL_DEL, active_fd, NULL);
					// close(active_fd);
					// server_it->second.removeClient(active_fd);
				}
				// active_client->updateLastActivity();
				if (active_client->hasCGIRunning() && active_client->getCgiFD() == active_fd)
					handleCGIEvent(*active_client, epoll_fd);
				else if (events[i].events & EPOLLIN)
				{
					logger::trace("EPOLLIN");
					if (active_client->getClientStatus() == EClientStatus::PROCESSING)
					{
						logger::debug("Client status after EPOLLIN is Processing");
						continue;
					}
					handleClientEventIn(*active_client, matching_server->second, active_fd, epoll_fd);
				}
				else if (events[i].events & EPOLLOUT)
				{
					logger::trace("EPOLLOUT");
					if (active_client->getResponseStatus() == ERequestStatus::INCOMPLETE)
					{
						continue;
					}
					if (active_client->getResponseStatus() == ERequestStatus::COMPLETE)
					{
						sendResponse(*active_client, active_fd, epoll_fd);
						active_client->updateLastActivity();
					}
				}
			}
			checkClientTimeouts(serverList, epoll_fd);
		}
	}
	close(epoll_fd);
	for (auto& [serverFD, server] : serverList)
	{
		close(serverFD);
	}
	serverList.clear();
	return 0;
}
