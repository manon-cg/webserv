#include "../include/Config.hpp"
#include "../include/Server.hpp"
#include "../include/utils_manon.hpp"
#include "../include/config_parsing.hpp"

#include <iostream> // for cout
#include <fstream> // for ifstream
#include <algorithm> // for remove_if
#include <string_view>

/** Returns SUCCESS or a fatal or non-fatal error code. */
int	Config::parseConfig(std::ifstream &configFile)
{
	// read until encountering {
	std::string firstLine;
	std::getline(configFile, firstLine, '{');
	// std::cout << "line: '" << firstLine << "'\n";

	// check for DEBUG mode
	trimSpace(firstLine);
	if (firstLine.find("DEBUG") != std::string::npos)
	{
		std::cout << "DEBUG MODE ON.\n";
		debugMode_ = true;
		firstLine = firstLine.substr(5);
		trimSpace(firstLine);
	}
	// std::cout << "line: '" << firstLine << "'\n";

	// check if what was found is indeed a server context.
	// if not, end programme (this would also forbid 'user', which idk if we wanna do?)

	// std::cout << "line: '" << firstLine << "'\n";
	if (firstLine.compare("server"))
	{
		std::cerr <<\
"Config file error: your config file needs to contain at least one server context.\n";
		return (int)EReturnValues::FAILURE_FATAL;
	}
	// go into parsing servers
	Server serverInfo;
	std::string remainder {};
	if (serverInfo.parseServer(configFile, remainder) == (int)EReturnValues::FAILURE_FATAL)
		return (int)EReturnValues::FAILURE_FATAL;

	// std::cout << "\n\nCURRENT SERVER:\n";
	// serverInfo.printServer();

	// add server to vector
	serverVec_.push_back(serverInfo);

	// keeps adding servers until done
	// cut the '}' off the remainder.
	if (remainder.length() > 0)
		remainder.erase(0, 1);
	while (remainder.length() > 0)
	{
		Server nextServer;
		if (nextServer.parseServer(configFile, remainder) == (int)EReturnValues::FAILURE_FATAL)
			return (int)EReturnValues::FAILURE_FATAL;
	
		// std::cout << "\n\nCURRENT SERVER:\n";
		// nextServer.printServer();
		// std::cout << "\n\nCURRENT REMAINDER: " << remainder << "\n";

		serverVec_.push_back(nextServer);
		// cut the '}' off the remainder.
		if (remainder.length() > 0)
			remainder.erase(0, 1);
	}
	return (int)EReturnValues::SUCCESS;
}

/** For each server, check the listen port. If it's a double of one that has
 * previously been used, return a fatal error.
*/
int Config::validateListenPorts(void)
{
	std::vector<int> listenPorts; // TODO: this could be made a variable in config class
	// if thats helpful.

	for (auto &server : serverVec_)
	{
		// std::cout << "checking server " << server.getListen() << "\n";	
		// std::cout << "CURRENT LISTENPORT LIST:\n";
		// for (auto &v : listenPorts)
		// 	std::cout << v;

		if (find(listenPorts.begin(), listenPorts.end(), server.getListen()) \
!= listenPorts.end())
		{
			std::cout << "Config file error: multiple servers are using listen post "
			          << server.getListen()
					  << ".\n";
			return (int)EReturnValues::FAILURE_FATAL;
		}
		listenPorts.emplace_back(server.getListen());
	}
	return (int)EReturnValues::SUCCESS;
}

/** For each location within the config, fill out the variables that were not
 * set in the config file by copying those from the server containing that
 * location.
 */
int Config::fillOutLocations(void)
{
	for (unsigned int i = 0; i < serverVec_.size(); i++)
	{
		std::cout << "\nfill out Server " << i << ":\n";
		serverVec_[i].fillOutLocations();
	}
	
	return 0;
}

void	Config::printConfig()
{
	std::cout << "\n\n~Printing the entire config~\n";
	for (unsigned int i = 0; i < serverVec_.size(); i++)
	{
		std::cout << "\nServer " << i << ":\n";
		serverVec_[i].printServer();
	}

}
