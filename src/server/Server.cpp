#include "Server.hpp"

Server::Server(int fd, int port, ServerConfig Config): serverFd_(fd), serverPort_(port)
{
	hostname_ = Config.getHostname();
	root_ = Config.getRoot();
	uploadPath_ = Config.getUploadPath();
	locations_ = Config.getLocations();
	bodyLimit_ = Config.getClientMaxBodySize();
}

int Server::addClient(int fd, Client& newClient)
{
	clients_.emplace(fd, newClient);
	return 0;
}

int Server::removeClient(int fd)
{
	clients_.erase(fd);
	return 0;
}

const Client* Server::getClient(int fd) const
{
	auto target = clients_.find(fd);
	if (target == clients_.end())
	{
		std::cerr << "This should not be possible?\n";
		return nullptr;
	}
	return &target->second;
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

std::string Server::getUploadPath() const
{
	return uploadPath_;
}

std::vector<LocationConfig> Server::getLocations() const
{
	return locations_;
}

// LocationConfig Server::getLocationOnIndex(int index) const
// {
//		Leaving this empty for now, as I am not sure this is the right approach	
// }

std::map<int, Client> Server::getClients() const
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

int Server::getURILimit() const
{
	return URILimit_;
}

int Server::getFieldlineLimit() const
{
	return fieldlineLimit_;
}