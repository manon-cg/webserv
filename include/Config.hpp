#ifndef CONFIG_HPP
#define CONFIG_HPP

#include "ServerConfig.hpp"
#include <expected>
#include <iostream>
#include <vector>

namespace Config
{
	int parseConfig(std::ifstream& configFile);
	int fillOutLocations(void);
	int validateListenPorts(void);

	// getters
	int getServerCount(void);
	std::expected<int, EReturnValues> getServerInt(int idx, ServerConfig::EServerDirectives directive);
	std::expected<std::string, EReturnValues> getServerStr(int idx, ServerConfig::EServerDirectives directive);
	std::expected<bool, EReturnValues> getServerBool(int idx, ServerConfig::EServerDirectives directive);
	std::expected<ServerConfig, EReturnValues> getServerOnIndex(int index);

	// setters
	void addServer(ServerConfig serverConfig);

	// for debugging
	void printConfig(void);
	inline int uri_limit = 2048;
	extern bool debugMode_; // TODO: set to false somewhere
	extern std::vector<ServerConfig> serverVec_;
}; // namespace Config

#endif /* CONFIG_HPP */
