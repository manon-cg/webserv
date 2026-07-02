#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <vector>
# include <map>
# include "Client.hpp"
# include "ServerConfig.hpp"
# include "LocationConfig.hpp"

class Client;

class	Server
{
	int						serverFd_;
	int						serverPort_;
	std::string				hostname_;
	std::string				root_ {"/"};
	//std::string				uploadPath_ {"/uploads"};
	std::map<int, Client>	clients_;
	//std::vector<LocationConfig>	locations_;
	int						bodyLimit_ {8192};
	int						fieldlineLimit_ {8192};
	//std::vector<std::string> 	allowed_methods_;
	std::string				index_;
	int						serverConfigIndex_;
	bool					auto_index_;

	public:
		Server(int fd, int port, ServerConfig config);

		//Client management
		int									addClient(int fd, Client& newClient);
		int									acceptClient(int epoll_fd, int active_fd);
		std::map<int, Client>::iterator		removeClient(int fd);
		// Client								*getClient(int fd);
		// const Client						*getClient(int fd) const;
		Client								*getClientByFD(int fd);

		//Getters, Setters and other Utils
		void							setServerIndex(int index);
		int								getServerFD() const;
		int								getPort() const;
		std::string						getHostname() const;
		std::string						getRoot() const;
		//std::string						getUploadPath() const;
		//std::vector<LocationConfig>		getLocations() const;
		//LocationConfig					getLocationOnIndex(int index) const;
		std::map<int, Client>&			getClients();
		const std::map<int, Client>&	getClients() const;
		int								getClientCount() const;
		int								getBodyLimit() const;
		int								getFieldlineLimit() const;
		//std::vector<std::string>		getMethods() const;
		std::string						getIndex() const;
		int								getServerIndex(void) const;
		bool							getAutoIndex() const;

};

std::map<int, Server>		setup_servers(int epoll_fd);

#endif