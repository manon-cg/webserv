#ifndef CONFIG_HPP
# define CONFIG_HPP

# include "ServerConfig.hpp"
# include <expected>
# include <iostream>
# include <vector>

class Config
{
	public:
		int	parseConfig(std::ifstream &configFile);
		int fillOutLocations(void);
		int validateListenPorts(void);

		// getters
		int											getServerCount(void) const;
		std::expected<int, EReturnValues>			getServerInt(int idx,
			ServerConfig::EServerDirectives directive) const;
		std::expected<std::string, EReturnValues>	getServerStr(int idx,
			ServerConfig::EServerDirectives directive) const;
		std::expected<bool, EReturnValues>			getServerBool(int idx,
			ServerConfig::EServerDirectives directive) const;
		std::expected<ServerConfig, EReturnValues>	getServerOnIndex(int index) const;

		// setters
		void	addServer(ServerConfig serverConfig);

		// for debugging
		void	printConfig(void);
		bool	debugMode_ {false};

	private:
		std::vector<ServerConfig> serverVec_;
};

#endif /* CONFIG_HPP */
