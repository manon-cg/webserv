//#include "serverUtils.hpp"
#include <expected>
#include <map>
#include "Config.hpp"
// #include "epoll_utils.hpp"
#include "networking.hpp"
#include "Server.hpp"

std::expected<Server, EReturnValues> addnewserver(int epoll_fd, ServerConfig& configData)
{
	int	server_fd;

	server_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (server_fd == -1)
	{
		std::cerr << "socket creation failed" << std::endl;
		return std::unexpected (EReturnValues::FAILURE_FATAL);
	}
	if (fcntl(server_fd, F_SETFL, fcntl(server_fd, F_GETFL, 0) | O_NONBLOCK) == -1)
	{
		std::cerr << "fcntl failed\n";
		return std::unexpected (EReturnValues::FAILURE_FATAL);
	}
	int opt = 1;
	if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(int)) < 0)
		std::cerr << "setsocketop(SO_REUSEADDR) failed\n";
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
	if (bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
	{
		if (errno == EADDRINUSE)
			std::cerr << "bind failed with code EADDRINUSE" << std::endl;
			else
			std::cerr << "bind failed\n";
		return std::unexpected (EReturnValues::FAILURE_FATAL);
	}
	Server newServer(server_fd, configData.getListen(), configData);
	listen(server_fd, 10);
	return newServer;
}

std::map<int, Server>	setup_servers(int epoll_fd)
{
	std::map<int, Server>	serverList;

	logger::trace("Starting server loop");
	for (int i = 0; i < Config::getServerCount(); i++)
	{
		auto	serverConfig = Config::getServerOnIndex(i);
		if (!serverConfig)
		{
			std::cerr << "error locating server config\n";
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
