#include <iostream>
#include <fstream>
#include "Config.hpp"
#include "colors.hpp"
#include "utils_owen.hpp"
#include "HTTPParser.hpp"
#include "logger.hpp"

// /** Main to take arguments from commandline and parse the config file. Should
//  * be copied to the real final main.
//  */
int main(int argc, char *argv[])
{
	if (argc > 2)
	{
		logger::error("Usage: ./webserv <config file>");
		return 1;
	}

	std::ifstream configFile;
	if (argc == 2)
	{
		logger::debug("Using config file: ", argv[1]);
		std::filesystem::path path = argv[1];
		if (std::filesystem::is_directory(path))
		{
			logger::error("Provided config file is a directory.");
			return 1;
		}
		configFile.open(argv[1]);
	}
	else
	{
		logger::debug("No argument given, substituting for: configs/default.conf.");
		configFile.open("configs/default.conf");
	}

	if (!configFile.is_open())
	{
		logger::error("Failed to open config file.");
		return 1;
	}

	if (Config::parseConfig(configFile) == (int)EReturnValues::FAILURE_FATAL)
	{
		configFile.close();
		return 1;
	}
	if (Config::debug_mode_)
		Config::printConfig();

	if (Config::validateListenPorts() == (int)EReturnValues::FAILURE_FATAL)
	{
		configFile.close();
		return 1;
	}
	if (Config::fillOutLocations() == (int)EReturnValues::FAILURE_FATAL)
	{
		configFile.close();
		return 1;
	}

	if (Config::debug_mode_)
	{
		std::cout << "\n" GREEN "AFTER ROUND 2 OF PARSING:" RESET;
		Config::printConfig();
	}

	// // TEMPORARY, while I figure it out
	mainServerLoop();
	configFile.close();

	// // testing the config getter
	// std::cout << "Autoindex for server at index 2 is: "
	// 	      << Config::getServerBool(2, ServerConfig::EServerDirectives::AUTOINDEX).value()
	// 		  << "\n";

	// std::cout << "Listen for server at index 1 is: "
	//           << Config::getServerInt(1, ServerConfig::EServerDirectives::LISTEN).value()
	// 		  << "\n";

	// std::cout << "Hostname for server at index 0 is: "
	//           << Config::getServerStr(0, ServerConfig::EServerDirectives::HOSTNAME).value()
	// 		  << "\n";

	return 0;
}
