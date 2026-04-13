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

// Replace std::vector<pollfd> with epoll file descriptor
// Use epoll_create() to initialize
// Replace poll() with epoll_wait()
// Use epoll_ctl() to add/remove file descriptors
// Update the event handling loop


int	placeholder_start_server(Config config)
{
	std::map<int, Client>	clientData;
	int						server_sock[config.getServerCount()]; // add vector size slots
	int						epoll_fd;
	epoll_event				ev, events[128];

	epoll_fd = epoll_create1(0); // no flags just yet
	for (int i = 0; i < config.getServerCount(); i++)
	{
		/* ===== SOCKET CREATION =====
		* Create a TCP socket for IPv4 connections.
		* Returns a file descriptor that represents this socket endpoint.
		*/
		server_sock[i] = socket(AF_INET, SOCK_STREAM, 0);
		if (server_sock[i] == -1)
		{
			std::cerr << "socket creation failed" << std::endl;
			return 1;
		}

		/* ===== NON-BLOCKING MODE =====
		* Make socket non-blocking so read/write/accept return immediately.
		* This is essential for poll(), as we don't want operations to hang.
		*/
		if (fcntl(server_sock[i], F_SETFL, fcntl(server_sock[i], F_GETFL, 0) | O_NONBLOCK) == -1)
		{
			std::cerr << "fcntl failed\n";
			return 1;
		}

		/* ===== SOCKET OPTIONS =====
		* SO_REUSEPORT: Allow multiple sockets on same port
		* SO_REUSEADDR: Allow immediate reuse of address after restart
		* (prevents "Address already in use" errors)
		*/
		int opt = 1;
		if (setsockopt(server_sock[i], SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(int)) < 0)
			std::cerr << "setsocketop(SO_REUSEPORT) failed\n";
		if (setsockopt(server_sock[i], SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(int)) < 0)
			std::cerr << "setsocketop(SO_REUSEADDR) failed\n";

		/* ===== ADDRESS CONFIGURATION =====
		* Configure where the server listens:
		* - IPv4 (AF_INET)
		* - Any network interface (INADDR_ANY = 0.0.0.0)
		* - Port 2020 (htons converts to network byte order)
		*/
		struct sockaddr_in	server_addr;
		server_addr.sin_family = AF_INET;
		server_addr.sin_addr.s_addr = INADDR_ANY;
		server_addr.sin_port = htons(config.); // swap with config.getListen

		/* ===== BIND =====
		* Assign the configured address to the socket.
		* After this, the socket "owns" this IP:port combination.
		*/
		if (bind(server_sock[i], (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
		{
			std::cerr << "bind failed\n";
			return 1;
		}
		// server_sock.events = POLLIN;
		// fds.push_back(server_sock);
		listen(server_sock[i], 10);
	}
}