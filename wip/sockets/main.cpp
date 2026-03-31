#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstring>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <poll.h>
#include <vector>

void	displayPage(pollfd fds)
{
	char buffer[1024] = {0};
	read(fds.fd, buffer, sizeof(buffer) - 1);
	std::string request(buffer);
	std::string path = "/";
	size_t	get_pos = request.find("GET /");
	if (get_pos != std::string::npos)
	{
		size_t start = get_pos + 5;
		size_t end = request.find(" ", start);
		if (end != std::string::npos)
		{
			path = request.substr(start, end - start);
			if (path.empty())
				path = "/";
		}
	}
	std::string response;
	if (path == "/")
	{
		std::ifstream file("index.html");
		if (file.is_open())
		{
			std::stringstream buffer;
			buffer << file.rdbuf();
			std::string file_content = buffer.str();
			file.close();

			std::ostringstream response_stream;
			response_stream << "HTTP/1.1 200 OK\r\n";
			response_stream << "Content-Type: text/html\r\n";
			response_stream << "Content-Length: " << file_content.length() << "\r\n";
			response_stream << "\r\n";
			response_stream << file_content;
			response = response_stream.str();
		}
		else
			response = "HTTP/1.1 200 OK\r\nContent-Type: text/plain\r\nConnection Succesful\r\nConnection: close\r\n\r\n";
	}
	else
		response = "HTTP/1.1 404 Not Found\r\n\r\n";
	write(fds.fd, response.c_str(), response.length());
}

int	addClient(std::vector<pollfd> *fds)
{
	pollfd	new_client;
	struct sockaddr_in client_addr;
	socklen_t client_addr_len = sizeof(client_addr);
	new_client.fd = accept((*fds)[0].fd, (struct sockaddr *)&client_addr, &client_addr_len);
	if (new_client.fd < 0)
	{
		std::cerr << "Accept failed\n";
		return 1;
	}
	if (fcntl(new_client.fd, F_SETFL, fcntl(new_client.fd, F_GETFL, 0) | O_NONBLOCK) == -1)
	{
		std::cerr << "fcntl failed\n";
		return 1;
	}
	new_client.events = POLLIN;
	(*fds).push_back(new_client);
	return 0;
}

int	serverLoop(void)
{
	std::vector<pollfd>	fds;
	pollfd	server_sock;
	server_sock.fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_sock.fd == -1)
	{
		std::cerr << "socket creation failed" << std::endl;
		return 1;
	}
	if (fcntl(server_sock.fd, F_SETFL, fcntl(server_sock.fd, F_GETFL, 0) | O_NONBLOCK) == -1)
	{
		std::cerr << "fcntl failed\n";
		return 1;
	}
	int opt = 1;
	if (setsockopt(server_sock.fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(int)) < 0)
		std::cerr << "setsocketop(SO_REUSEPORT) failed\n";
	if (setsockopt(server_sock.fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(int)) < 0)
		std::cerr << "setsocketop(SO_REUSEADDR) failed\n";
	struct sockaddr_in	server_addr;
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = INADDR_ANY;
	server_addr.sin_port = htons(2020);
	if (bind(server_sock.fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
	{
		std::cerr << "bind failed\n";
		return 1;
	}
	server_sock.events = POLLIN;
	fds.push_back(server_sock);
	listen(server_sock.fd, 10);
	while (true)
	{
		std::cout << "_____debug info_____\n\n";
		std::cout << "number of fds: " << fds.size() << std::endl;
		for (int i = 0; i < fds.size(); i++)
		{
			std::cout << "fd" << i << ":" << fds[i].fd << " event: " << fds[i].events << std::endl;
		}
		int	rv = poll(&fds[0], (nfds_t)fds.size(), -1); // POLLHUP means socket is no longer connected, so get rid of it
		if (rv == 0)
			continue;
		else if (fds[0].revents & POLLIN)
		{
			std::cout << "Client connection recieved\n";
			if (addClient(&fds) == 1)
			{
				std::cerr << "Error adding client\n";
				break ;
			}
			displayPage(fds.back());
			std::cout << "number of fds: " << fds.size() << std::endl;
			close((fds).back().fd);
			fds.pop_back();
		}
		else if (rv < 0)
			exit (1);
		std::cout << "end of loop\n";
	}
	close(fds[0].fd);
	return 0;
}

int	main()
{
	serverLoop();
	// int	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	// if (server_fd == -1)
	// {
	// 	std::cerr << "socket creation failed" << std::endl;
	// 	return 1;
	// }
	// if (fcntl(server_fd, F_SETFL, fcntl(server_fd, F_GETFL, 0) | O_NONBLOCK) == -1)
	// {
	// 	std::cerr << "fcntl failed\n";
	// 	return 1;
	// }
	// int opt = 1;
	// if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(int)) < 0)
	// 	std::cerr << "setsocketop(SO_REUSEPORT) failed\n";
	// if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(int)) < 0)
	// 	std::cerr << "setsocketop(SO_REUSEADDR) failed\n";
	// struct sockaddr_in	server_addr;
	// server_addr.sin_family = AF_INET;
	// server_addr.sin_addr.s_addr = INADDR_ANY;
	// server_addr.sin_port = htons(2020);
	// if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == 1)
	// {
	// 	std::cerr << "bind failed\n";
	// 	return 1;
	// }
	//listen(server_fd, 5);
	// while (true)
	// {
	// 	struct sockaddr_in client_addr;
	// 	socklen_t client_addr_len = sizeof(client_addr);
	// 	int client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_addr_len);
	// 	if (client_fd < 0)
	// 	{
	// 		std::cerr << "Accept failed\n";
	// 		continue;
	// 	}

	// 	/*add part to check if the request is full, and not partial. requests end with \r\n\r\n*/

	// 	char buffer[1024] = {0};
	// 	read(client_fd, buffer, sizeof(buffer) - 1);
	// 	std::string request(buffer);
	// 	std::string path = "/";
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
	// 			response = "HTTP/1.1 200 OK\r\nContent-Type: text/pain\r\n\r\nConnection Succesful\r\nNo index found\r\n";
	// 	}
	// 	else
	// 		response = "HTTP/1.1 404 Not Found\r\n\r\n";
	// 	write(client_fd, response.c_str(), response.length());
	// 	close(client_fd);
	// }
	// close(server_fd);
	return 0;
}