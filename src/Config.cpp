#include "Config.hpp"
#include "utils_manon.hpp"
#include "config_parsing.hpp"

#include <iostream> // for cout
#include <fstream> // for ifstream
#include <algorithm> // for remove_if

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
	ServerConfig serverInfo;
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
		ServerConfig nextServer;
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
			std::cout << "Config file error: multiple servers are using listen port "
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
		// std::cout << "\nfill out Server " << i << ":\n";
		serverVec_[i].fillOutLocations();
	}
	
	return 0;
}

/** Function to return the amount of servers the config obj contains. */
int		Config::getServerCount() const
{
	return serverVec_.size();
}

std::expected<ServerConfig, EReturnValues>	Config::getServerOnIndex(int index) const
{
	if (index >= getServerCount())
	{
		std::cerr << "Index out of bounds\n";
		return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}
	return(serverVec_[index]);
}


/** Function to return the int variable of the server at index idx. (only used
 * for listen so we might shorten it). */
std::expected<int, EReturnValues>	Config::getServerInt(int idx, ServerConfig::EServerDirectives directive) const
{
	if (idx >= getServerCount())
	{
		std::cerr << "Index out of bounds\n";
		// find a way to return error code, maybe use expected here
		return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}

	switch (directive)
	{
		case ServerConfig::EServerDirectives::LISTEN:
			return serverVec_[idx].getListen();
			break ;
		default:
			std::cerr << "Directive doesn't return int!\n";
			// find a way to return error code, maybe use expected here
			return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}
}

/** Function to return the int variable of the server at index idx. (only used
 * for autoindex so we might shorten it). */
std::expected<bool, EReturnValues>	Config::getServerBool(int idx, ServerConfig::EServerDirectives directive) const
{
	if (idx >= getServerCount())
	{
		std::cerr << "Index out of bounds\n";
		// find a way to return error code, maybe use expected here
		return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}

	switch (directive)
	{
		case ServerConfig::EServerDirectives::AUTOINDEX:
			return serverVec_[idx].getAutoindex();
			break ;
		default:
			std::cerr << "Directive doesn't return bool!\n";
			// find a way to return error code, maybe use expected here
			return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}
}

/** Function to return the string variable of the server at index idx. Used for
 * hostname, index, root and upload path.
 */
std::expected<std::string, EReturnValues>	Config::getServerStr(int idx, ServerConfig::EServerDirectives directive) const
{
	if (idx >= getServerCount())
	{
		std::cerr << "Index out of bounds\n";
		// find a way to return error code, maybe use expected here
		return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}

	switch (directive)
	{
		case ServerConfig::EServerDirectives::HOSTNAME:
			return serverVec_[idx].getHostname();
			break ;
		case ServerConfig::EServerDirectives::INDEX:
			return serverVec_[idx].getIndex();
			break ;
		case ServerConfig::EServerDirectives::ROOT:
			return serverVec_[idx].getRoot();
			break ;
		case ServerConfig::EServerDirectives::UPLOAD_PATH:
			return serverVec_[idx].getUploadPath();	
			break ;
		default:
			std::cerr << "Directive doesn't return string!\n";
			// find a way to return error code, maybe use expected here
			return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}
}

/** Adds the server passed as parameter to the end of the config object.
 * Mostly to use to add a default server to an empty config file.
 */
void	Config::addServer(ServerConfig serverConfig)
{
	serverVec_.push_back(serverConfig);
}

/** For debugging. Print server info for every server in the config obj. */
void	Config::printConfig()
{
	std::cout << "\n\n~Printing the entire config~\n";
	for (unsigned int i = 0; i < serverVec_.size(); i++)
	{
		std::cout << "\nServer " << i << ":\n";
		serverVec_[i].printServer();
	}

}