#ifndef SERVER_CONFIG_HPP
# define SERVER_CONFIG_HPP

#include "Client.hpp"
#include "LocationConfig.hpp"
#include "ServerConfig.hpp"
#include <iostream>
#include <map>
#include <vector>

class ServerConfig
{
	public:
		// TODO: has to be public if we're using it in config; if not, move back to private
		/** Server directives. Make sure these are in the same order as directivesServ! */


		const std::map<std::string, EServerDirectives> directivesServ = {
			{"allow_methods", EServerDirectives::ALLOW_METHODS},
			{"autoindex", EServerDirectives::AUTOINDEX},
			{"client_max_body_size", EServerDirectives::CLIENT_MAX_BODY_SIZE},
			{"error_page", EServerDirectives::ERROR_PAGE},
			{"hostname", EServerDirectives::HOSTNAME},
			{"index", EServerDirectives::INDEX},
			{"listen", EServerDirectives::LISTEN},
			{"root", EServerDirectives::ROOT},
			{"upload_path", EServerDirectives::UPLOAD_PATH}};

		// parsing round 1
		EReturnValues parseServer(std::ifstream& configFile, std::string& remainder);
		EReturnValues parseLine(std::string serverLine);
		EReturnValues handleRemains(std::string remainder);
		EReturnValues parseListenPort(std::string str, int& objListen);

		// parsing round 2
		int fillOutLocations(void);

		// debugging
		void printServer(void);

		// getters
		std::vector<std::string>    getMethods() const;
		bool                        getAutoindex() const;
		long long                   getClientMaxBodySize() const;
		std::map<int, std::string>  getErrorPages() const;
		std::string                 getHostname() const;
		std::string                 getIndex() const;
		int                         getListen() const;
		std::string                 getRoot() const;
		std::string                 getUploadPath() const;
		std::vector<LocationConfig> getLocations() const;

	private:


};

#endif /* SERVER_CONFIG_HPP */
