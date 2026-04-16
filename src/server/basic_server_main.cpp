// #include <iostream>
// #include <fstream>
// #include <sstream>
// #include <string>
// #include <sys/socket.h>
// #include <netinet/in.h>
// #include <unistd.h>
// #include <fcntl.h>
// #include <poll.h>
// #include <sys/epoll.h>
// #include <vector>
// #include <map>
// #include "Client.hpp"

// void	dataLog(pollfd fds, Client clientData)
// {
// 	std::cout << fds.fd << " belonging to pollfd fds\n";
// 	std::cout << clientData.getFD() << " is tied to that fd\n";
// }

// void	dataSave(pollfd fds, Client clientData)
// {
// 	/* 	This will be an attempt at splitting displayPage
// 	*	into two seperate functions.
// 	*	One for recieving data using recv, the other for
// 	*	setting up the return.
// 	*/
// }

// void	displayPage(Client &client)
// {
// 	char buffer[1024] = {0};
// 	read(client.getFD(), buffer, sizeof(buffer) - 1);//swap this for client.getRequest();
// 	std::string request(buffer);
// 	std::string path = "/";
// 	std::cout << request << std::endl;
// 	size_t	get_pos = request.find("GET /");
// 	if (get_pos != std::string::npos)
// 	{
// 		size_t start = get_pos + 5;
// 		size_t end = request.find(" ", start);
// 		if (end != std::string::npos)
// 		{
// 			path = request.substr(start, end - start);
// 			if (path.empty())
// 				path = "/";
// 		}
// 	}
// 	std::string response;
// 	if (path == "/")
// 	{
// 		std::ifstream file("index.html");
// 		if (file.is_open())
// 		{
// 			std::stringstream buffer;
// 			buffer << file.rdbuf();
// 			std::string file_content = buffer.str();
// 			file.close();

// 			std::ostringstream response_stream;
// 			response_stream << "HTTP/1.1 200 OK\r\n";
// 			response_stream << "Content-Type: text/html\r\n";
// 			response_stream << "Content-Length: " << file_content.length() << "\r\n";
// 			response_stream << "\r\n";
// 			response_stream << file_content;
// 			response = response_stream.str();
// 		}
// 		else
// 			response = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nConnection Succesful\r\nConnection: close\r\n\r\n";
// 	}
// 	else
// 		response = "HTTP/1.1 404 Not Found\r\n\r\n";
// 	write(client.getFD(), response.c_str(), response.length());
// }

// int	addClient(std::vector<pollfd> *fds, std::map<int, Client> *clientData)
// {
// 	pollfd	new_client;
// 	struct sockaddr_in client_addr;
// 	socklen_t client_addr_len = sizeof(client_addr);

// 	/* ===== ACCEPT NEW CONNECTION =====
// 	* Creates a new socket for this client connection.
// 	* Returns new fd on success, -1 on failure.
// 	*/
// 	new_client.fd = accept((*fds)[0].fd, (struct sockaddr *)&client_addr, &client_addr_len);
// 	if (new_client.fd < 0)
// 	{
// 		std::cerr << "Accept failed\n";
// 		return 1;
// 	}
// 	if (fcntl(new_client.fd, F_SETFL, fcntl(new_client.fd, F_GETFL, 0) | O_NONBLOCK) == -1)
// 	{
// 		std::cerr << "fcntl failed\n";
// 		return 1;
// 	}
// 	new_client.events = POLLIN;
// 	(*fds).push_back(new_client);
// 	(*clientData).emplace(new_client.fd, new_client.fd);
// 	return 0;
// }

// int	serverLoop(void)
// {
// 	std::vector<pollfd>		fds;
// 	std::map<int, Client>	clientData;
// 	pollfd					server_sock;

// 	/* ===== SOCKET CREATION =====
// 	* Create a TCP socket for IPv4 connections.
// 	* Returns a file descriptor that represents this socket endpoint.
// 	*/
// 	server_sock.fd = socket(AF_INET, SOCK_STREAM, 0);
// 	if (server_sock.fd == -1)
// 	{
// 		std::cerr << "socket creation failed" << std::endl;
// 		return 1;
// 	}

// 	/* ===== NON-BLOCKING MODE =====
// 	* Make socket non-blocking so read/write/accept return immediately.
// 	* This is essential for poll(), as we don't want operations to hang.
// 	*/
// 	if (fcntl(server_sock.fd, F_SETFL, fcntl(server_sock.fd, F_GETFL, 0) | O_NONBLOCK) == -1)
// 	{
// 		std::cerr << "fcntl failed\n";
// 		return 1;
// 	}

// 	/* ===== SOCKET OPTIONS =====
// 	* SO_REUSEPORT: Allow multiple sockets on same port
// 	* SO_REUSEADDR: Allow immediate reuse of address after restart
// 	* (prevents "Address already in use" errors)
// 	*/
// 	int opt = 1;
// 	if (setsockopt(server_sock.fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(int)) < 0)
// 		std::cerr << "setsocketop(SO_REUSEPORT) failed\n";
// 	if (setsockopt(server_sock.fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(int)) < 0)
// 		std::cerr << "setsocketop(SO_REUSEADDR) failed\n";

// 	/* ===== ADDRESS CONFIGURATION =====
// 	* Configure where the server listens:
// 	* - IPv4 (AF_INET)
// 	* - Any network interface (INADDR_ANY = 0.0.0.0)
// 	* - Port 2020 (htons converts to network byte order)
// 	*/
// 	struct sockaddr_in	server_addr;
// 	server_addr.sin_family = AF_INET;
// 	server_addr.sin_addr.s_addr = INADDR_ANY;
// 	server_addr.sin_port = htons(2020);

// 	/* ===== BIND =====
// 	* Assign the configured address to the socket.
// 	* After this, the socket "owns" this IP:port combination.
// 	*/
// 	if (bind(server_sock.fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
// 	{
// 		std::cerr << "bind failed\n";
// 		return 1;
// 	}
// 	server_sock.events = POLLIN;
// 	fds.push_back(server_sock);
// 	listen(server_sock.fd, 10);
// 	while (true)
// 	{
// 		std::cout << "_____debug info_____\n\n";
// 		std::cout << "number of fds: " << fds.size() << std::endl;
// 		for (int i = 0; i < fds.size(); i++)
// 		{
// 			std::cout << "fd" << i << ":" << fds[i].fd << " event: " << fds[i].events << std::endl;
// 		}
// 		int	rv = poll(&fds[0], (nfds_t)fds.size(), -1); // POLLHUP means socket is no longer connected, so get rid of it
// 		if (rv == 0)
// 			continue;
// 		else if (fds[0].revents & POLLIN)
// 		{
// 			std::cout << "Client connection recieved\n";
// 			if (addClient(&fds, &clientData) == 1)
// 			{
// 				std::cerr << "Error adding client\n";
// 				break ;
// 			}
// 		}
// 		else if (rv < 0)
// 			exit (1);
// 		else
// 		{
// 			for (int i = 1; i < fds.size(); i++)
// 			{
// 				if (fds[i].revents & POLLIN)
// 				{
// 					auto target = clientData.find(fds[i].fd);
// 					if (target != clientData.end())
// 					{
// 						//append request data to request_
// 						Client& client = target->second;
// 						dataLog(fds[i], client);
// 						dataSave(fds[i], client);
// 						displayPage(client);
// 						close(fds[i].fd);
// 						clientData.erase(fds[i].fd);
// 						fds.erase(fds.begin() + i);
// 						i--;
// 					}
					
// 				}
// 			}
// 		}
// 	}
// 	close(fds[0].fd);
// 	return 0;
// }

// int	main()
// {
// 	/* Parsing the config and such goes here.
// 	*/
// 	serverLoop();
// 	return 0;
// }