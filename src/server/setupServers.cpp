#include "Server.hpp"
#include <sys/socket.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/epoll.h>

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
	* (prevents "Address already in use" errors) TO BE CHECKED! SO_REUSEADDR is a lot more powerfull than reuseport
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

	epoll_event	ev = {};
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

