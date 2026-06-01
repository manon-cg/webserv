#include <iostream>
#include <fstream>
#include "Config.hpp"
#include "colors.hpp"
#include "utils_owen.hpp"
#include "HTTPParser.hpp"

// /** Main to take arguments from commandline and parse the config file. Should
//  * be copied to the real final main.
//  */
int main(int argc, char *argv[])
{
	if (argc == 1)
	{
		std::cout << "Using default config...\n";
		ServerConfig defaultServer; // should set everything to default already
		Config::addServer(defaultServer);
		start_server();
		return 0;
	}
	if (argc > 2)
	{
		std::cerr << "Config error: please only include 1 config file.\n";
		return 1;
	}
	if (argc == 2)
	{
		std::cout << "Now going to parse: " << argv[1] << "\n";
	}

	
	std::ifstream configFile(argv[1]);
	if (!configFile.is_open())
	{
		std::cerr << "Config error: failed to open file '" << argv[1] << "'.\n";
		return 1;
	}

	if (Config::parseConfig(configFile) == 2) // change to enum class
		return 1;
	if (Config::debugMode_)
		Config::printConfig();

	if (Config::validateListenPorts() == 2) // or a larger function that this is one part of.
		return 1;
	if (Config::fillOutLocations() == 2)  // change to enum class
		return 1;

	if (Config::debugMode_)
	{
		std::cout << "\n" GREEN "AFTER ROUND 2 OF PARSING:" RESET;
		Config::printConfig();
	}

	// // TEMPORARY, while I figure it out
	start_server();
	configFile.close();

	// testing the config getter
	std::cout << "Autoindex for server at index 2 is: "
		      << Config::getServerBool(2, ServerConfig::EServerDirectives::AUTOINDEX).value()
			  << "\n";

	std::cout << "Listen for server at index 1 is: "
	          << Config::getServerInt(1, ServerConfig::EServerDirectives::LISTEN).value()
			  << "\n";

	std::cout << "Hostname for server at index 0 is: "
	          << Config::getServerStr(0, ServerConfig::EServerDirectives::HOSTNAME).value()
			  << "\n";

	return 0;
}
