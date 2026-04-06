#include <iostream>
#include <fstream>
#include "../include/Config.hpp"

int main(int argc, char *argv[])
{
	if (argc == 2)
	{
		std::cout << "Now going to parse: " << argv[1] << "\n";
	}
	if (argc == 1)
	{
		std::cout << "Going to use default config.\n";
		// implement!
		return 0;
	}
	if (argc > 2)
	{
		std::cerr << "Config error: please only include 1 config file.\n";
		return 1;
	}

	std::ifstream configFile(argv[1]);
	if (!configFile.is_open())
	{
		std::cerr << "Config error: failed to open file '" << argv[1] << "'.\n";
		return 1;
	}

	try
	{	
		Config config;
		config.parseConfig(configFile);
		if (config.debugMode_)
			config.printConfig();
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
		return 1;
	}
	configFile.close();
	return 0;
}
