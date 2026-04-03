#ifndef CONFIG_HPP
# define CONFIG_HPP

# include <iostream>
# include <vector>
# include <Server.hpp>

class Config
{
	public:
		void	parseConfig(std::ifstream &configFile);

		// for debugging
		void	printConfig(void);

	private:
		// int serverCount_; // number of servers => just for debugging, eventually
		// // vector length should be fine for this

		std::vector<Server> serverVec_;
		// check: can there be locations directly, without a server context?
		bool	debugMode_ {false}; // could be an int or something if 

};

#endif /* CONFIG_HPP */
