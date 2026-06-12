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
#include "utils_owen.hpp"
#include "Config.hpp"
#include "Server.hpp"
#include "HTTPResponse.hpp"
#include <expected>
#include <sys/types.h>
#include <sys/wait.h>
#include "logger.hpp"

// Replace std::vector<pollfd> with epoll file descriptor
// Use epoll_create() to initialize
// Replace poll() with epoll_wait()
// Use epoll_ctl() to add/remove file descriptors
// Update the event handling loop

std::expected<Server, EReturnValues> addnewserver(int epoll_fd, ServerConfig& configData)
{
	int	server_fd;

	/* ===== SOCKET CREATION =====
	* Create a TCP socket for IPv4 connections.
	* Returns a file descriptor that represents this socket endpoint.
	*/
	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd == -1)
	{
		std::cerr << "socket creation failed" << std::endl;
		return std::unexpected (EReturnValues::FAILURE_FATAL);
	}
	/* ===== NON-BLOCKING MODE =====
	* Make socket non-blocking so read/write/accept return immediately.
	* This is essential for poll(), as we don't want operations to hang.
	*/
	if (fcntl(server_fd, F_SETFL, fcntl(server_fd, F_GETFL, 0) | O_NONBLOCK) == -1)
	{
		std::cerr << "fcntl failed\n";
		return std::unexpected (EReturnValues::FAILURE_FATAL);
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
	struct sockaddr_in	server_addr;
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = INADDR_ANY;
	server_addr.sin_port = htons(configData.getListen());

	epoll_event ev;
	ev.events = EPOLLIN;
	ev.data.fd = server_fd;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &ev) == -1)
	{
		std::cerr << "epoll_ctl failed\n";
		return std::unexpected (EReturnValues::FAILURE_FATAL);
	}

	/* ===== BIND =====
	* Assign the configured address to the socket.
	* After this, the socket "owns" this IP:port combination.
	*/
	if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
	{
		std::cerr << "bind failed\n";
		return std::unexpected (EReturnValues::FAILURE_FATAL);
	}
	Server newServer(server_fd, configData.getListen(), configData);
	listen(server_fd, 10);
	return newServer;
}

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
						std::cout << "client has been idle for too long. Disconnecting to save resources\n";
					break;
				}
				case EClientStatus::PROCESSING:
				{
					timeoutSeconds = 15;
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
					{
						std::cout << "CGI runtime exceeded timout. Disconnecting to save resources\n";
						// TODO: store that there was a server_error_ (this is a bool in Client)
						check->second.resetCGI();
					}
					break;
				}
				default:
				{
					timeoutSeconds = 1000;
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
						std::cout << "client has been idle for too long. Disconnecting to save resources\n";
					break;
				}
			}
			if (clientTimedOut)
			{
				epoll_ctl(epoll_fd, EPOLL_CTL_DEL, check->first, NULL);
				close(check->first);
				check = server.removeClient(check->first);
			}
			else
				check++;
		}
	}
}

void	processHTTPRequest(Client& activeClient, int serverConfigIndex)
{
	//HTTPParser request(activeClient, server);
	//auto currentStatus = activeClient.parseRequest(server);
	activeClient.parseRequest(serverConfigIndex);
	// if (!currentStatus.hasvalue())
	// 	continue;
	//HTTPExecute executor(activeClient.getcParser());
	//executor.executeRequest(activeClient.getCurrentDirectory(), activeClient.getcParser().getMethod(), activeClient);
	activeClient.setUpResponse();
	activeClient.executeRequest();
	// getcResponse().executeRequest(activeClient.getCurrentDirectory(), activeClient.getcParser().getMethod(), activeClient);
	//activeClient.setExecute(executor);
	if (activeClient.getClientStatus() == EClientStatus::PROCESSING)
		return ;
	activeClient.prepareResponse();
	//HTTPResponse response(activeClient.getcParser(), activeClient.getClientAddress());
	//response.buildResponse(); // check success!
	//activeClient.addResponse(response.getResponse());
	activeClient.setResponseStatus(ERequestStatus::COMPLETE);
}

void	handleClientEventIn(Client& activeClient, Server& server, int active_fd, int epoll_fd)
{
	char buffer[2048];
	ssize_t	bytesread = recv(active_fd, buffer, sizeof(buffer) - 1, 0);
	if (bytesread == 0)
	{
		epoll_ctl(epoll_fd, EPOLL_CTL_DEL, active_fd, NULL);
		server.removeClient(active_fd);
		close(active_fd);
	}
	else if (bytesread > 0)
	{
		buffer[bytesread] = '\0';
		activeClient.addInputToRequest(buffer);
		if (activeClient.isRequestComplete() == true)
		{
			activeClient.setRequestStatus(ERequestStatus::COMPLETE);
			processHTTPRequest(activeClient, server.getServerIndex());

			// //switching socket to listen for EPOLLOUT, so we can write when the buffer is clear
			if (activeClient.getClientStatus() == EClientStatus::PROCESSING)
			{
				logger::debug("CGI request found");
				epoll_event	ev;
				ev.events = EPOLLIN;
				ev.data.fd = activeClient.getCgiFD();
				epoll_ctl(epoll_fd, EPOLL_CTL_ADD, activeClient.getCgiFD(), &ev);
			}
			else
			{
				logger::debug("Regular request found");
				epoll_event	ev;
				ev.events = EPOLLOUT;
				ev.data.fd = active_fd;
				epoll_ctl(epoll_fd, EPOLL_CTL_MOD, active_fd, &ev);
			}
		}
	}
}

void	handleCGIEvent(Client& activeClient, int epoll_fd)
{
	char	buffer[4096];
	ssize_t	bytes_read = read(activeClient.getCgiFD(), buffer, sizeof(buffer) -1);

	std::cout << "CGI event\n";
	if (bytes_read < 0)
	{
		// if something goes wrong
		std::cout <<"DEBUG: Something went wrong?RESET\n";
		epoll_ctl(epoll_fd, EPOLL_CTL_DEL, activeClient.getCgiFD(), NULL);
		activeClient.shutdownCGI();
		return ;
	}
	else if (bytes_read == 0)
	{
		std::cout << "DEBUG: no bytes read from fd\n";
		epoll_ctl(epoll_fd, EPOLL_CTL_DEL, activeClient.getCgiFD(), NULL);
		int	status;
		waitpid(activeClient.getPid(), &status, 0);

		if (status)
		{
			activeClient.setServerError(true);
		}
		else
		{
			std::cout << "response that has been created is :" << activeClient.getCGIResponse() << std::endl;
		}
		
		activeClient.prepareResponse();
		activeClient.setResponseStatus(ERequestStatus::COMPLETE);
		activeClient.shutdownCGI();

		epoll_event	ev;
		ev.events = EPOLLOUT;
		ev.data.fd = activeClient.getFD();
		epoll_ctl(epoll_fd, EPOLL_CTL_MOD, activeClient.getFD(), &ev);
	}
	else
	{
		std::cout << "Adding more data\n";
		buffer[bytes_read] = '\0';
		activeClient.appendCGIResponse(buffer);
	}
}

void	sendResponse(Client& activeClient, int active_fd, int epoll_fd)
{
	// std::cout << "Going to send resopnse! resopnse is: '" << activeClient.getResponse() << "'\n";
	ssize_t written = write(active_fd, activeClient.getResponse().c_str(), activeClient.getResponseLength());
	if (written == 0)
	{
		std::cerr << "No data written to fd\n";
	}
	else if (written > 0)
	{
		activeClient.resetRequest();
		activeClient.resetResponse();

		logger::trace("Response sent, resetting fd");
		epoll_event	ev;
		ev.events = EPOLLIN;
		ev.data.fd = active_fd;
		epoll_ctl(epoll_fd, EPOLL_CTL_MOD, active_fd, &ev);
	}
}

std::map<int, Server>	start_servers(int epoll_fd)
{
	std::map<int, Server>	serverList;

	logger::trace("Starting server loop");
	for (int i = 0; i < Config::getServerCount(); i++)
	{
		auto	serverConfig = Config::getServerOnIndex(i);
		if (!serverConfig)
		{
			std::cerr << "error locating server config\n";
			//return static_cast<int>(EReturnValues::FAILURE_FATAL);
			return {};
		}
		auto newserver = addnewserver(epoll_fd, *serverConfig);
		if (!newserver.has_value())
			return {};
		newserver.value().setServerIndex(i);
		serverList.emplace(newserver.value().getServerFD(), newserver.value());
	}
	return serverList;
}

int	mainServerLoop()
{
	std::map<int, Server>	serverList;
	int						epoll_fd;
	epoll_event				events[128];

	epoll_fd = epoll_create1(0); // no flags just yet. Do we even need flags?
	serverList = start_servers(epoll_fd);
	if (serverList.empty())
		return -1;
	while (true)
	{
		int nfds = epoll_wait(epoll_fd, events, 128, 5000); // set this to 5000 for 5 second checks. Maybe 10000 for 10 secs? 30000 for half a minute?
		if (nfds == -1)
		{
			std::cerr << "epoll_wait failed\n";
			break ;
		}
		if (nfds == 0)
			checkClientTimeouts(serverList, epoll_fd);
		for (int i = 0; i < nfds; i++)
		{
			int	active_fd = events[i].data.fd;
			auto server_it = serverList.find(active_fd);
			if (server_it != serverList.end() && (events[i].events & EPOLLIN))
			{
				if (server_it->second.acceptClient(epoll_fd, active_fd) == 1)
				{
					std::cerr << "error adding client.\n";
					break ;
				}
			}
			else if (events[i].events & (EPOLLIN | EPOLLOUT))
			{
				auto active_client = findActiveClient(active_fd, serverList);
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
				active_client->updateLastActivity();
				if (active_client->hasCGIRunning() && active_client->getCgiFD() == active_fd)
					handleCGIEvent(*active_client, epoll_fd);
				else if (events[i].events & EPOLLIN)
				{
					if (active_client->getClientStatus() == EClientStatus::PROCESSING)
						continue ;
					handleClientEventIn(*active_client, matching_server->second ,active_fd, epoll_fd);
					//else if (errno != EAGAIN)
				}
				else if (events[i].events & EPOLLOUT)
				{
					if (active_client->getResponseStatus() == ERequestStatus::INCOMPLETE)
					{
						continue;
					}
					if (active_client->getResponseStatus() == ERequestStatus::COMPLETE)
						sendResponse(*active_client, active_fd, epoll_fd);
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
