#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <sys/epoll.h>
#include "Server.hpp"
#include "logger.hpp"

Server::Server(int fd, int port, ServerConfig Config): serverFd_(fd), serverPort_(port)
{
	hostname_ = Config.getHostname();
	root_ = Config.getRoot();
	//uploadPath_ = Config.getUploadPath();
	//locations_ = Config.getLocations();
	bodyLimit_ = Config.getClientMaxBodySize();
	//allowed_methods_ = Config.getMethods();
	index_ = Config.getIndex();
	auto_index_ = Config.getAutoindex();
}

int Server::addClient(int fd, Client& newClient)
{
	clients_.emplace(fd, newClient);
	return 0;
}

int	Server::acceptClient(int epoll_fd, int active_fd)
{
	struct sockaddr_in client_addr;
	socklen_t client_addr_len = sizeof(client_addr);

	int new_client= accept(active_fd, (struct sockaddr *)&client_addr, &client_addr_len);
	if (new_client < 0)
	{
		std::cerr << "Accept failed\n";
		return 1;
	}
	char ip_string[INET_ADDRSTRLEN];
	inet_ntop(AF_INET, &client_addr.sin_addr, ip_string, INET_ADDRSTRLEN);
	std::string client_ip(ip_string);
	int	client_port = ntohs(client_addr.sin_port);
	logger::debug("New client connected: ", client_ip, ":", client_port);
	if (fcntl(new_client, F_SETFL, fcntl(new_client, F_GETFL, 0) | O_NONBLOCK) == -1)
	{
		std::cerr << "fcntl failed\n";
		return 1;
	}
	epoll_event ev = {};
	ev.events = EPOLLIN;
	ev.data.fd = new_client;
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, new_client, &ev) == -1)
	{
		std::cerr << "epoll_ctl failed\n";
		return 1;
	}
	logger::debug("Create client with root: ", getRoot());
	Client newClient(new_client, getServerFD(), getRoot());
	newClient.setClientAddress(client_ip);
	newClient.setClientPort(client_port);
	this->addClient(new_client, newClient);
	logger::debug("After setting and adding, client active dir is: ", newClient.getCurrentDirectory());
	return 0;
}

std::map<int, Client>::iterator Server::removeClient(int fd)
{
	auto target = clients_.find(fd);
	if (target->second.hasCGIRunning())
	{
		target->second.resetCGI();
	}
	return clients_.erase(clients_.find(fd));
}

// Client* Server::getClient(int fd)
// {
// 	auto target = clients_.find(fd);
// 	if (target == clients_.end())
// 	{
// 		std::cerr << "This should not be possible?\n";
// 		return nullptr;
// 	}
// 	return &target->second;
// }

// const Client* Server::getClient(int fd) const
// {
// 	auto target = clients_.find(fd);
// 	if (target == clients_.end())
// 	{
// 		std::cerr << "This should not be possible?\n";
// 		return nullptr;
// 	}
// 	return &target->second;
// }

Client* Server::getClientByFD(int fd)
{
	for(auto& clientList : clients_)
	{
		auto active = &clientList.second;
		if (fd == active->getFD() || (active->getClientStatus() == EClientStatus::PROCESSING && fd == active->getCgiFD()))
			return active;
	}
	return nullptr;
}

void	Server::setServerIndex(int index)
{
	serverConfigIndex_ = index;
}

int Server::getServerFD() const
{
	return serverFd_;
}

int Server::getPort() const
{
	return serverPort_;
}

std::string Server::getHostname() const
{
	return hostname_;
}

std::string Server::getRoot() const
{
	return root_;
}

// std::string Server::getUploadPath() const
// {
// 	return uploadPath_;
// }

// std::vector<LocationConfig> Server::getLocations() const
// {
// 	return locations_;
// }

// LocationConfig Server::getLocationOnIndex(int index) const
// {
//		Leaving this empty for now, as I am not sure this is the right approach
// }

std::map<int, Client>& Server::getClients()
{
	return clients_;
}

const std::map<int, Client>& Server::getClients() const
{
	return clients_;
}

int Server::getClientCount() const
{
	return clients_.size();
}

int Server::getBodyLimit() const
{
	return bodyLimit_;
}

int Server::getFieldlineLimit() const
{
	return fieldlineLimit_;
}

// std::vector<std::string>	Server::getMethods() const
// {
// 	return allowed_methods_;
// }

std::string	Server::getIndex() const
{
	return index_;
}

int	Server::getServerIndex(void) const
{
	return serverConfigIndex_;
}

bool	Server::getAutoIndex() const
{
	return auto_index_;
}
