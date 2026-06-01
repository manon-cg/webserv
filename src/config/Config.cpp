#include "Config.hpp"
#include "ft.hpp"
#include <algorithm> // for remove_if
#include <fstream>   // for ifstream
#include <iostream>  // for cout

namespace Config
{
	EReturnValues parseConfig(std::ifstream& configFile)
	{
		// read until encountering {
		std::string firstLine;
		std::getline(configFile, firstLine, '{');
		// std::cout << "line: '" << firstLine << "'\n";

		// check for DEBUG mode
		firstLine = ft::trim(firstLine, "\t\n\v\f\r ");
		if (firstLine.find("DEBUG") != std::string::npos)
		{
			std::cout << "DEBUG MODE ON.\n";
			debugMode_ = true;
			firstLine = firstLine.substr(5);
			firstLine = ft::trim(firstLine, "\t\n\v\f\r ");
		}
		if (firstLine.compare("server"))
		{
			std::cerr << "Config file error: your config file needs to contain at least one server context.\n";
			return EReturnValues::FAILURE_FATAL;
		}
		// go into parsing servers
		ServerConfig serverInfo;
		std::string remainder{};
		if (serverInfo.parseServer(configFile, remainder) == EReturnValues::FAILURE_FATAL)
			return EReturnValues::FAILURE_FATAL;

		// std::cout << "\n\nCURRENT SERVER:\n";
		// serverInfo.printServer();

		// add server to vector
		serverVec_.push_back(serverInfo);

		// keeps adding servers until done
		// cut the '}' off the remainder.
		if (remainder.length() > 0) remainder.erase(0, 1);
		while (remainder.length() > 0)
		{
			ServerConfig nextServer;
			if (nextServer.parseServer(configFile, remainder) == EReturnValues::FAILURE_FATAL)
				return EReturnValues::FAILURE_FATAL;

			// std::cout << "\n\nCURRENT SERVER:\n";
			// nextServer.printServer();
			// std::cout << "\n\nCURRENT REMAINDER: " << remainder << "\n";

			serverVec_.push_back(nextServer);
			// cut the '}' off the remainder.
			if (remainder.length() > 0) remainder.erase(0, 1);
		}
		return EReturnValues::SUCCESS;
	}

	/** For each server, check the listen port. If it's a repeat of one that has
	 * previously been used, return a fatal error.
	 */
	EReturnValues validateListenPorts()
	{
		std::vector<int> listenPorts; // TODO: this could be made a variable in config class?
		for (auto& server : config.serverVec_)
		{
			// std::cout << "checking server " << server.getListen() << "\n";
			// std::cout << "CURRENT LISTENPORT LIST:\n";
			// for (auto &v : listenPorts)
			// 	std::cout << v;

			if (find(listenPorts.begin(), listenPorts.end(), server.getListen()) != listenPorts.end())
			{
				std::cout << "Config file error: multiple servers are using listen port " << server.getListen()
						  << ".\n";
				return EReturnValues::FAILURE_FATAL;
			}
			listenPorts.emplace_back(server.getListen());
		}
		return EReturnValues::SUCCESS;
	}

	/** For each location within the config, fill out the variables that were not
	 * set in the config file by copying those from the server containing that
	 * location.
	 */
	void fillOutLocations()
	{
		for (unsigned int i = 0; i < config.serverVec_.size(); i++)
		{
			// std::cout << "\nfill out Server " << i << ":\n";
			config.serverVec_[i].fillOutLocations();
		}
	}
} // namespace Config

/** For each location within the server, fill out the variables that were not
 * set in the config file by copying those from the server.
 */
void ServerConfig::fillOutLocations()
{
	for (unsigned int i = 0; i < locationVec_.size(); i++)
		locationVec_[i].completeFromServer(*this);
}

	/** Check each location directive to see if the values have been provided or need to
	 * be taken from server. The 'return' directive is skipped since the server cannot
	 * have that. If the location contains a 'return' value, nothing else is relevant,
	 * so we only print a warning to make sure the user knows, but don't actually fill
	 * anything in.
	 */
	void LocationConfig::completeFromServer(ServerConfig server)
	{
		if (isDirDefined_[ELocationDirectives::RETURN])
		{
			std::cout << "Warning: since " << name_ << " contains a return value, "
					  << "no other values from this context will be used.\n";
			return;
		}
		for (auto& p : isDirDefined_)
		{
			if (!p.second && p.first != ELocationDirectives::RETURN)
			{
				copyServerData(server, p.first);
			}
		}
	}

/** Adds the server passed as parameter to the end of the config object.
 * Mostly to use to add a default server to an empty config file.
 */
void Config::addServer(ServerConfig serverConfig)
{
	serverVec_.push_back(serverConfig);
}

/** Function to return the amount of servers the config obj contains. */
int Config::getServerCount() const
{
	return serverVec_.size();
}

/** Returns the server object at the passed index. */
std::expected<ServerConfig, EReturnValues> Config::getServerOnIndex(int index) const
{
	if (index >= getServerCount())
	{
		std::cerr << "Index out of bounds\n";
		return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}
	return (serverVec_[index]);
}

/** Function to return the int variable of the server at index idx. (only used
 * for listen). For debugging. */
std::expected<int, EReturnValues> Config::getServerInt(int idx, ServerConfig::EServerDirectives directive) const
{
	if (idx >= getServerCount())
	{
		std::cerr << "Index out of bounds\n";
		return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}
	switch (directive)
	{
		case ServerConfig::EServerDirectives::LISTEN: return serverVec_[idx].getListen(); break;
		default:
			std::cerr << "Directive doesn't return int!\n";
			return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}
}

/** Function to return the bool variable of the server at index idx
 * (only used for autoindex). For debugging. */
std::expected<bool, EReturnValues> Config::getServerBool(int idx, ServerConfig::EServerDirectives directive) const
{
	if (idx >= getServerCount())
	{
		std::cerr << "Index out of bounds\n";
		return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}
	switch (directive)
	{
		case ServerConfig::EServerDirectives::AUTOINDEX: return serverVec_[idx].getAutoindex(); break;
		default:
			std::cerr << "Directive doesn't return bool!\n";
			return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}
}

/** Function to return the string variable of the server at index idx. Used for
 * hostname, index, root and upload path.
 */
std::expected<std::string, EReturnValues> Config::getServerStr(int idx, ServerConfig::EServerDirectives directive) const
{
	if (idx >= getServerCount())
	{
		std::cerr << "Index out of bounds\n";
		return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}

	switch (directive)
	{
		case ServerConfig::EServerDirectives::HOSTNAME: return serverVec_[idx].getHostname(); break;
		case ServerConfig::EServerDirectives::INDEX: return serverVec_[idx].getIndex(); break;
		case ServerConfig::EServerDirectives::ROOT: return serverVec_[idx].getRoot(); break;
		case ServerConfig::EServerDirectives::UPLOAD_PATH: return serverVec_[idx].getUploadPath(); break;
		default:
			std::cerr << "Directive doesn't return string!\n";
			return std::unexpected(EReturnValues::FAILURE_NONFATAL);
	}
}

/** For debugging. Print server info for every server in the config obj. */
void Config::printConfig()
{
	std::cout << "\n\n~Printing the entire config~\n";
	for (unsigned int i = 0; i < serverVec_.size(); i++)
	{
		std::cout << "\nServer " << i << ":\n";
		serverVec_[i].printServer();
	}
}
