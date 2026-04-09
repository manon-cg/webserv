#ifndef CONFIG_HPP
# define CONFIG_HPP

# include <iostream>
# include <vector>
# include <Server.hpp>

class Config
{
	public:
		int	parseConfig(std::ifstream &configFile);
		int fillOutLocations(void);
		int validateListenPorts(void);

		// for debugging
		void	printConfig(void);
		bool	debugMode_ {false}; // could be an int or something if we want multiple debug options

	private:
		// int serverCount_; // number of servers => just for debugging, eventually
		// // vector length should be fine for this

		std::vector<Server> serverVec_;
		// check: can there be locations directly, without a server context?

};

#endif /* CONFIG_HPP */
