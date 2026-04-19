#include <iostream>
#include <fstream>
#include "Config.hpp"
#include "colors.hpp"
#include "utils_owen.hpp"
#include "HTTPRequest.hpp"

/** Main to take arguments from commandline and parse the config file. Should
 * be copied to the real final main.
 */
int main(int argc, char *argv[])
{
	std::string str = "POST /users HTTP/1.1\r\nHost: example.com\r\nContent-Type: application/x-www-form-urlencoded\r\nuser-agent: me\r\nContent-Length: 49\r\n\r\nname=FirstName+LastName&email=bsmth%40example";
	HTTPRequest request(str);
	auto ret = request.parseHTTPRequest();
	if (!ret.has_value())
	{
		std::cout << "fail\n";
	}
	else if (ret.value() == false)
	{
		std::cout << "incomplete\n";
	}
	else
	{
		std::cout << "success\n";
	}
	std::string append = "POST /users HTTP/1.1\r\nHost: example.com\r\nContent-Type: application/x-www-form-urlencoded\r\nuser-agent: me\r\nContent-Length: 49\r\n\r\nname=FirstName+LastName&email=bsmth%40example.com";
	request.addMessageBody(append, ERequestStatus::TIMEOUT);
	ret = request.parseHTTPRequest();
	if (!ret.has_value())
	{
		std::cout << "fail\n";
	}
	else if (ret.value() == false)
	{
		std::cout << "incomplete\n";
	}
	else
	{
		std::cout << "success\n";
	}

	// if (argc == 2)
	// {
	// 	std::cout << "Now going to parse: " << argv[1] << "\n";
	// }
	// if (argc == 1)
	// {
	// 	std::cout << "Going to use default config.\n";
	// 	Config config; // should set everything to default already
	// 	return 0;
	// }
	// if (argc > 2)
	// {
	// 	std::cerr << "Config error: please only include 1 config file.\n";
	// 	return 1;
	// }

	// std::ifstream configFile(argv[1]);
	// if (!configFile.is_open())
	// {
	// 	std::cerr << "Config error: failed to open file '" << argv[1] << "'.\n";
	// 	return 1;
	// }

	// Config config;
	// if (config.parseConfig(configFile) == 2) // change to enum class
	// 	return 1;
	// if (config.debugMode_)
	// 	config.printConfig();

	// if (config.validateListenPorts() == 2) // or a larger function that this is one part of.
	// 	return 1;
	// if (config.fillOutLocations() == 2)  // change to enum class
	// 	return 1;

	// if (config.debugMode_)
	// {
	// 	std::cout << "\n" GREEN "AFTER ROUND 2 OF PARSING:" RESET;
	// 	config.printConfig();
	// }

	// // TEMPORARY, while I figure it out
	// placeholder_start_server(config);
	// configFile.close();

	// // testing the config getter
	// std::cout << "Autoindex for server at index 2 is: "
	// 	      << config.getServerBool(2, Server::EServerDirectives::AUTOINDEX).value()
	// 		  << "\n";

	// std::cout << "Listen for server at index 1 is: "
	//           << config.getServerInt(1, Server::EServerDirectives::LISTEN).value()
	// 		  << "\n";

	// std::cout << "Hostname for server at index 0 is: "
	//           << config.getServerStr(0, Server::EServerDirectives::HOSTNAME).value()
	// 		  << "\n";


	return 0;
}
