#include "Config.hpp"
#include "HTTPParser.hpp"
#include "colors.hpp"
#include "utils_owen.hpp"
#include <fstream>
#include <iostream>

// /** Main to take arguments from commandline and parse the config file. Should
//  * be copied to the real final main.
//  */
int main(int argc, char* argv[])
{
	if (argc != 2)
	{
		std::cerr << ERROR "\n"
				  << "Usage: ./webserv <filename>\n";
		return EXIT_FAILURE;
	}
	std::cout << "Parsing '" << argv[1] << "'\n";
	// if (argc == 1)
	// {
	// 	std::cout << "Going to use default config.\n";
	// 	Config config;
	// 	ServerConfig defaultServer;      // should set everything to default already
	// 	config.addServer(defaultServer); // add default server to config object
	// 	start_server(config);
	// 	return 0;
	// }

	std::ifstream configFile(argv[1]);
	if (!configFile.is_open())
	{
		std::cerr << ERROR "Couldn't open '" << argv[1] << "'.\n";
		return EXIT_FAILURE;
	}


	if (Config::parseConfig(configFile) == EReturnValues::FAILURE_FATAL) // change to enum class
		return EXIT_FAILURE;
	if (Config::debugMode_) Config::printConfig();

	if (Config::validateListenPorts() == EReturnValues::FAILURE_FATAL) // or a larger function that this is one part of.
		return EXIT_FAILURE;
	Config::fillOutLocations();

	if (config.debugMode_)
	{
		std::cout << "\n" GREEN "AFTER ROUND 2 OF PARSING:" RESET;
		config.printConfig();
	}

	// // TEMPORARY, while I figure it out
	start_server(config);
	configFile.close();

	// testing the config getter
	std::cout << "Autoindex for server at index 2 is: "
			  << config.getServerBool(2, ServerConfig::EServerDirectives::AUTOINDEX).value() << "\n";

	std::cout << "Listen for server at index 1 is: "
			  << config.getServerInt(1, ServerConfig::EServerDirectives::LISTEN).value() << "\n";

	std::cout << "Hostname for server at index 0 is: "
			  << config.getServerStr(0, ServerConfig::EServerDirectives::HOSTNAME).value() << "\n";

	return 0;
}
