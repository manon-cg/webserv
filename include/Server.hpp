#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <vector>
# include "Location.hpp"

class Server
{
	public:
		// OCF items


		// getters & setters

		// other
		void	parseServer(std::ifstream &configFile);
		// parseLine does need to be diff for loc & server due to some directives
		// not being allowed in one or the other, so different naming for different functions.
		// altho if we do find a way to combine them that would be more efficient.
		void	parseLine(std::string serverLine);

		void	printServer(void);

	private:
		// int locationCount; // number of location{} => just for debugging
		// ^^ eventually vector length should be fine for this
		std::vector<Location> 		locationVec_;
		std::vector<std::string> 	methods_; // could also be e_method enum but tihs is easier during parsing
		int							listen_; // eg 8080
		std::string 				hostname_; 	// eg localhost;
		std::string					root_; // eg /tmp/www
		std::string					upload_path_; // eg /upload;
		std::string					index_; // index.html by default
		long long					client_max_body_size_;
		bool						autoindex_ {false}; // on/off, off by default
		// error_page? harder to handle. sort of a map but there's multiple keys
		// for each item. seems very resource intensive to store <801, 80x.html>, 
		// <802, 80x.html>, <803, 80x.html> etc..........

};


#endif /* SERVER_HPP */
