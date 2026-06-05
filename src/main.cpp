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
	if (argc > 2)
	{
		std::cerr << "Config error: please only include 1 config file.\n";
		return 1;
	}

	std::ifstream configFile;
	if (argc == 2)
	{
		std::cout << "Going to use config file: " << argv[1] << "\n";
		configFile.open(argv[1]);
	}
	else
	{
		std::cout << "Going to use config file: configs/default.conf\n";
		configFile.open("configs/default.conf");
	}

	if (!configFile.is_open())
	{
		std::cerr << "Config error: failed to open config file.\n";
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
	mainServerLoop();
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
