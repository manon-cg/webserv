#ifndef CONFIG_HPP
# define CONFIG_HPP

# include <iostream>
# include <vector>
# include <expected>
# include <ServerConfig.hpp>

class Config
{
	public:
		int	parseConfig(std::ifstream &configFile);
		int fillOutLocations(void);
		int validateListenPorts(void);

		// getters
		// template <typename T> // TODO: doesn't work, but maybe we want to try again in the future
		// T		getServerVariable(int idx, Server::EServerDirectives directive) const;
		int				getServerCount(void) const;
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
		bool	debugMode_ {false}; // could be an int or something if we want multiple debug options

	private:
		std::vector<ServerConfig> serverVec_;

};

#endif /* CONFIG_HPP */
