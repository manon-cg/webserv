#include "../include/Config.hpp"
#include "../include/Server.hpp"
#include "../include/utils_manon.hpp"

#include <iostream> // for cout
#include <fstream> // for ifstream
#include <algorithm> // for remove_if
#include <string_view>

/** Return error codes?? */
void	Config::parseConfig(std::ifstream &configFile)
{
	// read until encountering {
	std::string firstLine;
	std::getline(configFile, firstLine, '{');
	// std::cout << "line: '" << firstLine << "'\n";

	// strip whitespace & check if what was found is indeed a server context.
	// if not, end programme (this would also forbid 'user', which idk if we wanna do?)
	// firstLine.erase(std::remove_if(firstLine.begin(), firstLine.end(), isspace), firstLine.end());
	trimSpace(firstLine);
	// std::cout << "line: '" << firstLine << "'\n";
	if (firstLine.compare("server"))
	{
		std::cerr << "Config file error:" <<
					 "your config file needs to contain at least one server context.\n";
		return ;
	}
	// go into parsing servers
	Server serverInfo;
	serverInfo.parseServer(configFile);

	// print test
	std::cout << "\n\nCURRENT SERVER:\n";
	serverInfo.printServer();
	// add server to vector
	serverVec_.push_back(serverInfo);

	// add some sort of loop from here? or earlier?

	return ;
}
