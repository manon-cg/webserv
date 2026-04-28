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
#include <expected>

// Replace std::vector<pollfd> with epoll file descriptor
// Use epoll_create() to initialize
// Replace poll() with epoll_wait()
// Use epoll_ctl() to add/remove file descriptors
// Update the event handling loop

int	addClient(int epoll_fd, std::map<int, Client> *clientData, int active_fd)
{
	struct sockaddr_in client_addr;
	socklen_t client_addr_len = sizeof(client_addr);

	/* ===== ACCEPT NEW CONNECTION =====
	* Creates a new socket for this client connection.
	* Returns new fd on success, 1 on failure.
	*/
	int new_client= accept(active_fd, (struct sockaddr *)&client_addr, &client_addr_len);
	if (new_client < 0)
	{
		std::cerr << "Accept failed\n";
		return 1;
	}
	if (fcntl(new_client, F_SETFL, fcntl(new_client, F_GETFL, 0) | O_NONBLOCK) == -1)
	{
		std::cerr << "fcntl failed\n";
		return 1;
	}
	epoll_event ev;
	ev.events = EPOLLIN;
	ev.data.fd = new_client;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, new_client, &ev) == -1)
	{
		std::cerr << "epoll_ctl failed\n";
		return 1;
	}
	(*clientData).emplace(new_client, new_client);
	return 0;
}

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
// // 	* Assign the configured address to the socket.
// // 	* After this, the socket "owns" this IP:port combination.
// // 	*/
	if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
	{
		std::cerr << "bind failed\n";
		return std::unexpected (EReturnValues::FAILURE_FATAL);
	}
	Server newServer(server_fd, configData);
	listen(server_fd, 10);
	return newServer;
}

const Client*	findActiveClient(int targetfd, std::map<int, Server>& serverList)
{
	for (auto& [serverFD, server] : serverList)
	{
		const Client* activeClient = server.getClient(targetfd);
		if (activeClient != nullptr)
			return activeClient;
	}
	return nullptr;
}

int	start_server(Config configData)
{
	std::map<int, Server>	serverList;
	std::map<int, Client>	clientData; // to be replaced, is held internally by serverList members
	int						epoll_fd;
	epoll_event				events[128];

	std::cout << "Starting server loop\n";
	epoll_fd = epoll_create1(0); // no flags just yet
	//server_sock.reserve(config.getServerCount());
	//serverList.reserve(config.getServerCount());
	for (int i = 0; i < configData.getServerCount(); i++)
	{
		auto	serverConfig = configData.getServerOnIndex(i);
		if (!serverConfig)
		{
			std::cerr << "Error creating server\n";
			return std::unexpected (EReturnValues::FAILURE_FATAL);
		}
		auto newserver = addnewserver(epoll_fd, *serverConfig);
		if (!newserver.has_value())
			return 1;
		serverList.emplace(newserverfd.value().getServerFD(), newserver.value());
	}
	while (true)
	{
		std::cout << "______debug info______\n";
		std::cout << "monitored fds: " << clientData.size() + configData.getServerCount() << std::endl;

		int nfds = epoll_wait(epoll_fd, events, 128, -1);
		if (nfds == -1)
		{
			std::cerr << "epoll_wait failed\n";
			break ;
		}
		for (int i = 0; i < configData.getServerCount(); i++)
		{
			int	active_fd = events[i].data.fd;
			bool is_server = false;
			for (int j = 0; j < configData.getServerCount(); j++)
			{
				if (active_fd == server_sock[j])
				{
					is_server = true;
					break ;
				}
			}
			if (is_server == true && (events[i].events & EPOLLIN))
			{
				std::cout << "Client connected\n";
				if (addClient(epoll_fd, &clientData, active_fd) == 1)
				{
					std::cerr << "error adding client.\n";
					break ;
				}
			}
			else
			{
				//split this into client_fd_parsing or something?
				//auto	active_client = clientData.find(active_fd);
				auto	active_client = findActiveClient(active_fd, &serverList) 
				if (active_client == clientData.end())
				{
					// I..don't get how this would happen but better safe than sorry
					std::cerr << "Requested client not found\n";
					continue;
				}
				if (events[i].events & EPOLLIN)
				{
					std::cout << "EPOLLIN recieved\n";
					char buffer[2048];
					ssize_t	bytesread = recv(active_fd, buffer, sizeof(buffer) - 1, 0);
					if (bytesread == 0)
					{
						// client disconnected
						epoll_ctl(epoll_fd, EPOLL_CTL_DEL, active_fd, NULL);
						clientData.erase(active_fd);
						close(active_fd);
					}
					else if (bytesread > 0)
					{
						buffer[bytesread] = '\0';
						active_client->second.addInputToRequest(buffer); // add step to check for completion
						if (active_client->second.isRequestComplete() == true)
						{
						// assuming it is complete here
							active_client->second.addResponse("HTTP/1.1 200 OK\r\nContent-Length: 6\r\n\r\nHello\n");
							write(active_fd, active_client->second.getResponse().c_str(), active_client->second.getResponseLength());
							epoll_ctl(epoll_fd, EPOLL_CTL_DEL, active_fd, NULL);
							clientData.erase(active_fd);
							close(active_fd);
							std::cout << "Client disconnected (server ended connection)\n";
						}
						else
						{
							std::cout << "Incomplete request\n";
						}
					}
					//else if (errno != EAGAIN)
				}
				else if (events[i].events & EPOLLOUT)
				{
					// do pollout stuff if this is even relevant?
					std::cout << "EPOLLOUT recieved\n";
				}
			}
		}
	}
	close(epoll_fd);
	for (int i = 0; i < config.getServerCount(); i++)
	{
		close(server_sock[i]);
	}
	return 0;
}

