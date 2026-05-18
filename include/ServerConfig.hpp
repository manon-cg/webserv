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
		enum class EServerDirectives
		{
			ALLOW_METHODS,
			AUTOINDEX,
			CLIENT_MAX_BODY_SIZE,
			ERROR_PAGE,
			HOSTNAME,
			INDEX,
			LISTEN,
			ROOT,
			UPLOAD_PATH,
			ESERVERDIRECTIVES_SIZE
		};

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
		int parseServer(std::ifstream& configFile, std::string& remainder);
		int parseLine(std::string serverLine);
		int handleRemains(std::string remainder);
		int parseListenPort(std::string str, int& objListen);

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
		std::vector<LocationConfig> locationVec_{}; // default: empty
		std::vector<std::string>    methods_{"GET"};
		bool                        autoindex_{false}; // on/off, off by default
		long long                   client_max_body_size_{8000};
		std::map<int, std::string>  error_pages_; // default: empty
		std::string                 hostname_{"localhost"};
		std::string                 index_{"index.html"};
		int                         listen_{8080};
		std::string                 root_{"/"};
		std::string                 upload_path_{"/upload"};

};

#endif /* SERVER_CONFIG_HPP */
