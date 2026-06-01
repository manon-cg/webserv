#ifndef LOCATION_CONFIG_HPP
#define LOCATION_CONFIG_HPP

#include "config_parsing.hpp"
#include <iostream>
#include <map>
#include <vector>

class ServerConfig;

class LocationConfig
{
	public:
		EReturnValues parseLocation(std::ifstream& configFile, std::string serverLine);
		void completeFromServer(ServerConfig server);

		// debugging
		void printLocation(void);

		// constructor
		LocationConfig(void);

		// getters
		std::map<std::string, std::string> getCgiTypes() const;
		std::string getName() const;
		std::vector<std::string> getMethods() const;
		std::string getRoot() const;
		std::string getIndex() const;
		std::string getUploadPath() const;
		bool getAutoIndex() const;

	private:


		/** Location directives. Differs from server by disallowing hostname and listen,
		 * and allowing return and cgi_types. */


		/** For each directive, stores true or false depending on whether it
		 * was defined in the config file. */
		std::map<ELocationDirectives, bool> isDirDefined_;

		// parsing round 1
		EReturnValues parseLine(std::string locationLine);
		EReturnValues parseReturn(std::string str, std::pair<int, std::string>& objReturn);
		EReturnValues parseCGI(std::string str, std::map<std::string, std::string>& objCgiTypes);

		// parsing round 2
		EReturnValues copyServerData(ServerConfig server, ELocationDirectives dirIndex);
};

#endif /* LOCATION_CONFIG_HPP */
