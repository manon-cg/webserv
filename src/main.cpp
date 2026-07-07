#include "Config.hpp"
#include "colors.hpp"
#include "epoll_utils.hpp"
#include "logger.hpp"
#include <fstream>
#include <iostream>

/** Main to take arguments from commandline and parse the config file. */
int main(int argc, char* argv[])
{
	logger::max_level = logger::Level::INFO;

	if (argc > 2)
	{
		logger::error("Usage: ./webserv <config file>");
		return 1;
	}

	std::ifstream config_file;
	if (argc == 2)
	{
		logger::debug("Using config file: ", argv[1]);
		std::filesystem::path path = argv[1];
		if (std::filesystem::is_directory(path))
		{
			logger::error("Provided config file is a directory.");
			return 1;
		}
		config_file.open(argv[1]);
	}
	else
	{
		logger::debug("No argument given, substituting for: configs/default.conf.");
		config_file.open("configs/default.conf");
	}

	if (!config_file.is_open())
	{
		logger::error("Failed to open config file.");
		return 1;
	}

	if (Config::parseConfig(config_file) == (int)EReturnValues::FAILURE_FATAL)
	{
		config_file.close();
		return 1;
	}
	if (Config::debug_mode_) Config::printConfig();

	if (Config::validateListenPorts() == (int)EReturnValues::FAILURE_FATAL)
	{
		config_file.close();
		return 1;
	}
	if (Config::fillOutLocations() == (int)EReturnValues::FAILURE_FATAL)
	{
		config_file.close();
		return 1;
	}

	if (Config::debug_mode_)
	{
		std::cout << "\n" GREEN "AFTER ROUND 2 OF PARSING:" RESET;
		Config::printConfig();
	}
	int						epoll_fd;
	epoll_event				events[MAX_EVENTS];
	epoll_fd = epoll_create1(0);
	runHostingLoop(epoll_fd, events);
	close(epoll_fd);
	config_file.close();
	return 0;
}
