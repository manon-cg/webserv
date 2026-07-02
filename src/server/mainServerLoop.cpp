#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include <map>
#include "Client.hpp"
#include "Config.hpp"
#include "Server.hpp"
#include "HTTPResponse.hpp"
#include <expected>
#include <sys/types.h>
#include <sys/wait.h>
#include "logger.hpp"
#include "epoll_utils.hpp"

// std::expected<Server, EReturnValues> addnewserver(int epoll_fd, ServerConfig& configData)
// {
// 	int	server_fd;
//
// 	/* ===== SOCKET CREATION =====
// 	* Create a TCP socket for IPv4 connections.
// 	* Returns a file descriptor that represents this socket endpoint.
// 	*/
// 	server_fd = socket(AF_INET, SOCK_STREAM, 0);
// 	if (server_fd == -1)
// 	{
// 		std::cerr << "socket creation failed" << std::endl;
// 		return std::unexpected (EReturnValues::FAILURE_FATAL);
// 	}
// 	/* ===== NON-BLOCKING MODE =====
// 	* Make socket non-blocking so read/write/accept return immediately.
// 	* This is essential for poll(), as we don't want operations to hang.
// 	*/
// 	if (fcntl(server_fd, F_SETFL, fcntl(server_fd, F_GETFL, 0) | O_NONBLOCK) == -1)
// 	{
// 		std::cerr << "fcntl failed\n";
// 		return std::unexpected (EReturnValues::FAILURE_FATAL);
// 	}
//
// 	/* ===== SOCKET OPTIONS =====
// 	* SO_REUSEPORT: Allow multiple sockets on same port
// 	* SO_REUSEADDR: Allow immediate reuse of address after restart
// 	* (prevents "Address already in use" errors) TO BE CHECKED! SO_REUSEADDR is a lot more powerfull than reuseport
// 	*/
// 	int opt = 1;
// 	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(int)) < 0)
// 		std::cerr << "setsocketop(SO_REUSEPORT) failed\n";
// 	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(int)) < 0)
// 		std::cerr << "setsocketop(SO_REUSEADDR) failed\n";
//
// 	/* ===== ADDRESS CONFIGURATION =====
// 	* Configure where the server listens:
// 	* - IPv4 (AF_INET)
// 	* - Any network interface (INADDR_ANY = 0.0.0.0)
// 	* - Port grabbed from config (htons converts to network byte order)
// 	*/
// 	struct sockaddr_in	server_addr;
// 	server_addr.sin_family = AF_INET;
// 	server_addr.sin_addr.s_addr = INADDR_ANY;
// 	server_addr.sin_port = htons(configData.getListen());
//
// 	epoll_event	ev = {};
// 	ev.events = EPOLLIN;
// 	ev.data.fd = server_fd;
// 	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &ev) == -1)
// 	{
// 		std::cerr << "epoll_ctl failed\n";
// 		return std::unexpected (EReturnValues::FAILURE_FATAL);
// 	}
//
// 	/* ===== BIND =====
// 	* Assign the configured address to the socket.
// 	* After this, the socket "owns" this IP:port combination.
// 	*/
// 	if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
// 	{
// 		std::cerr << "bind failed\n";
// 		return std::unexpected (EReturnValues::FAILURE_FATAL);
// 	}
// 	Server newServer(server_fd, configData.getListen(), configData);
// 	listen(server_fd, 10);
// 	return newServer;
// }

Client*	findActiveClient(int targetfd, std::map<int, Server>& serverList)
{
	for (auto& [serverFD, server] : serverList)
	{
		Client* activeClient = server.getClientByFD(targetfd);
		if (activeClient != nullptr)
			return activeClient;
	}
	return nullptr;
}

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

void	handleEpollErrors(Client& activeClient, int epoll_fd, EHTTPStatusCode code, EClientStatus status)
{
	fasttrackErrorPageGeneration(activeClient, code);
	activeClient.setClientStatus(status);
	toggleEventOut(epoll_fd, activeClient.getFD());
}

void	checkClientTimeouts(std::map<int, Server>& serverList, int epoll_fd)
{
	for (auto& [serverFD, server] : serverList)
	{
		auto check = server.getClients().begin();
		while (check != server.getClients().end())
		{
			bool	clientTimedOut = false;
			int		timeoutSeconds = 0;

			switch (check->second.getClientStatus())
			{
				case EClientStatus::IDLE:
				{
					timeoutSeconds = 3000;
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
					{
						std::cout << "client has been idle for too long. Disconnecting to save resources\n";
						handleEpollErrors(check->second, epoll_fd, EHTTPStatusCode::REQUEST_TIMEOUT, EClientStatus::FATAL);
					}
					break;
				}
				case EClientStatus::PROCESSING:
				{
					timeoutSeconds = 15;
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
					{
						std::cout << "CGI runtime exceeded timout.\n";
						handleEpollErrors(check->second, epoll_fd, EHTTPStatusCode::INTERNAL_SERVER_ERROR, EClientStatus::FATAL);
						removeFDFromLoop(epoll_fd, check->second.getCgiFD());
						check->second.resetCGI();
					}
					break;
				}
				default:
				{
					timeoutSeconds = 60;
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
					{
						std::cout << "client has been idle for too long. Disconnecting to save resources\n";
						handleEpollErrors(check->second, epoll_fd, EHTTPStatusCode::REQUEST_TIMEOUT, EClientStatus::FATAL);
					}
					break;
				}
			}
				check++;
		}
	}
}

void	handleChunkedRequest(Client& activeClient, const char* buffer, ssize_t bytesread)
{
	size_t	scan_position;

	if (activeClient.getChunkedOffset() == 0)
	{
		size_t	header_end = activeClient.getChunkedRequest().find("\r\n\r\n");
		scan_position = header_end + 4;
	}
	else
		scan_position = activeClient.getChunkedOffset();
	if (bytesread != 0)
		activeClient.appendToChunkedRequest(buffer, bytesread);
	if (activeClient.getChunkedRequest().find("\r\n0\r\n\r\n", scan_position) != std::string::npos)
	{
		logger::debug("Found CRLF 0 double CRLF in chunked request.");
		activeClient.setRequestStatus(ERequestStatus::RECEIVED);
		activeClient.setUnparsedRequest(activeClient.getChunkedRequest()); // change this with new variable name
		return ;
	}
	size_t current_pos = activeClient.getChunkedRequest().size();
	activeClient.setChunkedOffset(current_pos >= 7 ? current_pos - 7 : 0);
}

void	checkIfRequestIsChunked(Client& activeClient, std::string buffer)
{
	size_t header_end = buffer.find("\r\n\r\n");

	if (header_end == std::string::npos)
		return;
	const std::size_t transfer_encoding_start = ft::ciFind(buffer, "Transfer-Encoding:");
	if (transfer_encoding_start == std::string_view::npos)
	{
		logger::debug("Set if chunked: no");
		activeClient.setRequestStatus(ERequestStatus::RECEIVE_DEFAULT);
		activeClient.isRequestComplete();
		return ;
	}
	const std::size_t transfer_encoding_len = 18;
	const std::size_t crlf_pos = buffer.find("\r\n", transfer_encoding_start + transfer_encoding_len);
	if (crlf_pos == std::string::npos)
	{
		logger::debug("Set if chunked: no");
		activeClient.setRequestStatus(ERequestStatus::RECEIVE_DEFAULT);
		activeClient.isRequestComplete();
		return ;
	}
	std::string_view transfer_encoding_sv(buffer.data() + transfer_encoding_start + transfer_encoding_len,
										  crlf_pos - (transfer_encoding_start + transfer_encoding_len));
	transfer_encoding_sv = ft::trim(transfer_encoding_sv, " \t");
	if (ft::ciFind(transfer_encoding_sv, "chunked") == std::string::npos)
	{
		logger::debug("Set if chunked: no");
		activeClient.setRequestStatus(ERequestStatus::RECEIVE_DEFAULT);
		activeClient.isRequestComplete();
		return;
	}
	logger::debug("Set if chunked: yes");
	activeClient.setRequestStatus(ERequestStatus::RECEIVE_CHUNKED);
	activeClient.addChunk(activeClient.getUnparsedRequest());
	return;
}

void	handleClientEventIn(Client& activeClient, Server& server, int active_fd, int epoll_fd)
{
	char buffer[4096];
	logger::debug("now in handleclienteventin");
	ssize_t	bytesread = recv(active_fd, buffer, sizeof(buffer) - 1, 0);
	if (bytesread == 0)
	{
		//can we check errno for this?
		std::cerr << "Client has disconnected" << std::endl;
		removeFDFromLoop(epoll_fd, active_fd);
		server.removeClient(active_fd);
	}
	else if (bytesread > 0)
	{
		buffer[bytesread] = '\0';
		if (activeClient.getRequestStatus() == ERequestStatus::PENDING)
		{
			logger::debug("in handleclienteventin, request status default");
			activeClient.addInputToRequest(buffer, bytesread);
			checkIfRequestIsChunked(activeClient, activeClient.getUnparsedRequest());
		}
		else if (activeClient.getRequestStatus() == ERequestStatus::RECEIVE_CHUNKED)
			handleChunkedRequest(activeClient, buffer, bytesread);
		else if (activeClient.getRequestStatus() == ERequestStatus::RECEIVE_DEFAULT)
		{
			logger::debug("In handlclienteventin, request status incomplete");
			activeClient.addInputToRequest(buffer, bytesread);
			activeClient.isRequestComplete();
		}
		if (activeClient.getRequestStatus() == ERequestStatus::FATAL)
			handleEpollErrors(activeClient, epoll_fd, EHTTPStatusCode::BAD_REQUEST, EClientStatus::FATAL);
		else if (activeClient.getRequestStatus() == ERequestStatus::RECEIVED)
		{
			activeClient.parseRequest(server.getServerIndex());
			activeClient.setUpResponse();
			activeClient.executeRequest();
			if (activeClient.getClientStatus() == EClientStatus::PROCESSING)
			{
				logger::debug("CGI request found");
				epoll_event	ev = {};
				ev.events = EPOLLIN;
				ev.data.fd = activeClient.getCgiFD();
				epoll_ctl(epoll_fd, EPOLL_CTL_ADD, activeClient.getCgiFD(), &ev);
				return ;
			}
			else
			{
				logger::debug("Regular request found");
				activeClient.prepareResponse();
				activeClient.setClientStatus(EClientStatus::SENDING);
				toggleEventOut(epoll_fd, activeClient.getFD());
			}
		}
	}
}

void	handleCGIEvent(Client& activeClient, int epoll_fd)
{
	char	buffer[4096];
	ssize_t	bytes_read = read(activeClient.getCgiFD(), buffer, sizeof(buffer) -1);

	if (bytes_read < 0)
	{
		// epoll_ctl(epoll_fd, EPOLL_CTL_DEL, activeClient.getCgiFD(), NULL);
		// activeClient.shutdownCGI();
		handleEpollErrors(activeClient, epoll_fd, EHTTPStatusCode::BAD_GATEWAY, EClientStatus::FATAL);
		activeClient.shutdownCGI();
		removeFDFromLoop(epoll_fd, activeClient.getCgiFD());
		return ;
	}
	else if (bytes_read == 0)
	{
		epoll_ctl(epoll_fd, EPOLL_CTL_DEL, activeClient.getCgiFD(), NULL);
		int	status;
		waitpid(activeClient.getPid(), &status, 0);

		if (status)
		{
			activeClient.shutdownCGI();
			handleEpollErrors(activeClient, epoll_fd, EHTTPStatusCode::INTERNAL_SERVER_ERROR, EClientStatus::FATAL);
		}
		activeClient.prepareResponse();
		activeClient.setClientStatus(EClientStatus::SENDING);
		activeClient.shutdownCGI();
		toggleEventOut(epoll_fd, activeClient.getFD());
	}
	else
	{
		buffer[bytes_read] = '\0';
		activeClient.appendCGIResponse(buffer);
	}
}

void	sendResponse(Client& activeClient, int active_fd, int epoll_fd)
{
	ssize_t written = 0;
	if (activeClient.getClientStatus() == EClientStatus::FATAL)
		written = write(active_fd, activeClient.getErrorResponse().c_str(), activeClient.getErrorResponse().size());
	else
		written = write(active_fd, activeClient.getResponse().c_str(), activeClient.getResponseLength());
	if (written < 0)
	{
		std::cerr << "failed to write to given FD." << std::endl;
		return ;
	}
	if (written == 0)
	{
		std::cerr << "No data written to fd\n";
		return ;
	}
	activeClient.resetRequest();
	activeClient.resetResponse();

	logger::trace("Response sent, resetting fd");
	activeClient.setStatusIdle();
	toggleEventIn(epoll_fd, active_fd);
}

// std::map<int, Server>	setup_servers(int epoll_fd)
// {
// 	std::map<int, Server>	serverList;

// 	logger::trace("Starting server loop");
// 	for (int i = 0; i < Config::getServerCount(); i++)
// 	{
// 		auto	serverConfig = Config::getServerOnIndex(i);
// 		if (!serverConfig)
// 		{
// 			std::cerr << "error locating server config\n";
// 			return {};
// 		}
// 		auto newserver = addnewserver(epoll_fd, *serverConfig);
// 		if (!newserver.has_value())
// 			return {};
// 		newserver.value().setServerIndex(i);
// 		serverList.emplace(newserver.value().getServerFD(), newserver.value());
// 	}
// 	return serverList;
// }

void	epollLoop(int epoll_fd, epoll_event *events, std::map<int, Server>& serverList)
{
	while (true)
	{
		int nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, 5000);
		if (nfds == -1)
		{
			std::cerr << "epoll_wait has failed" << std::endl;
			break ;
		}
		if (nfds == 0)
			checkClientTimeouts(serverList, epoll_fd);
		// std::string read_from_stdin;
		// std::cin >> read_from_stdin;
		// if (read_from_stdin == "exit")
		// {
		// 	logger::debug("Exit read!");
		// 	return ;
		// }
		// else
		// 	 std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		for (int i = 0; i < nfds; i++)
		{
			int	active_fd = events[i].data.fd;
			auto server_it = serverList.find(active_fd);
			if (server_it != serverList.end() && (events[i].events & EPOLLIN))
			{
				if (server_it->second.acceptClient(epoll_fd, active_fd) == 1)
				{
					std::cerr << "error adding client.\n";
					continue;
				}
			}
			else if (events[i].events & (EPOLLIN | EPOLLOUT))
			{
				auto active_client = findActiveClient(active_fd, serverList);
				if (active_client == nullptr)
				{
					std::cerr << "Requested client not found\n";
					continue;
				}
				auto matching_server = serverList.find(active_client->getServerFD());
				if (matching_server == serverList.end())
				{
					std::cerr << "Server not found for client\n";
					removeFDFromLoop(epoll_fd, active_client->getServerFD());
					continue;
				}
				active_client->setServerIndex(matching_server->second.getServerIndex());
				logger::trace("Server index set to: ", matching_server->second.getServerIndex());
				if (active_client->hasCGIRunning() && active_client->getCgiFD() == active_fd)
					handleCGIEvent(*active_client, epoll_fd);
				else if (events[i].events & EPOLLIN)
				{
					active_client->updateLastActivity();
					if (active_client->getClientStatus() == EClientStatus::PROCESSING)
					{
						logger::debug("Client status after EPOLLIN is Processing");
						continue ;
					}
					handleClientEventIn(*active_client, matching_server->second ,active_fd, epoll_fd);
				}
				else if (events[i].events & EPOLLOUT)
				{
					auto status = active_client->getClientStatus();
					if (status == EClientStatus::SENDING || status == EClientStatus::FATAL || status == EClientStatus::NON_FATAL)
					{
						sendResponse(*active_client, active_fd, epoll_fd);
						if (status == EClientStatus::FATAL)
						{
							removeFDFromLoop(epoll_fd, active_client->getFD());
							logger::info("disconnecting client");
							matching_server->second.removeClient(active_client->getFD());
						}
						active_client->updateLastActivity();
					}
				}
			}
		}
	}
}

int	runHostingLoop(int& epoll_fd, epoll_event *events)
{
	std::map<int, Server>	serverList;
	serverList = setup_servers(epoll_fd);
	if (serverList.empty())
		return -1;
	epollLoop(epoll_fd, events, serverList);
	for (auto& [serverFD, server] : serverList)
	{
		close(serverFD);
	}
	serverList.clear();
	return 0;
}
