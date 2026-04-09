#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <vector>
# include "Location.hpp"

class Server
{
	public:
		int	parseServer(std::ifstream &configFile, std::string &remainder);
		int	handleRemains(std::string remainder);
		int fillOutLocations(void);
	
		// parseLine does need to be diff for loc & server due to some directives
		// not being allowed in one or the other, so different naming for different functions.
		// altho if we do find a way to combine them that would be more efficient.
		int		parseLine(std::string serverLine);

		std::string parseSingleStringDirective(std::string str,
			                                   EServerDirectives directive);
		
		// for debugging
		void	printServer(void);

		// getters
		std::vector<std::string>	getMethods() const;
		std::string					getRoot() const;
		std::string					getUploadPath() const;
		int					     	getListen() const;
		std::string			     	getIndex() const;
		long long					getClientMaxBodySize() const;
		bool						getAutoindex() const;
		std::map<int, std::string>	getErrorPages() const;

	private:
		std::vector<Location> 		locationVec_ {}; // default: empty
		std::vector<std::string> 	methods_ {"GET"};
		int							listen_ {8080};
		std::string 				hostname_ {"localhost"};
		std::string					root_ {"/"};
		std::string					upload_path_ {"/upload"};
		std::string					index_ {"index.html"};
		long long					client_max_body_size_ {100};
		bool						autoindex_ {false}; // on/off, off by default
		std::map<int, std::string>	error_pages_; // default?
		// default error page is /error.html, but that's not in thestruct

		/** Server directives. Make sure these are in the same order as the matching
 		* enum! Also find a good file to store this in.
 		*/
		// std::set<std::string> directivesServ = {"allow_methods", "autoindex",
		// "client_max_body_size", "error_page", "hostname", "index", "listen", "root",
		// "upload_path"};

		/** Server directives. Make sure these are in the same order as the matching
		 * enum! Needs to be vector so you can both iterate through it, and grab
		 * items by [index].
		 */
		std::vector<std::string> directivesServ = {"allow_methods", "autoindex",
			"client_max_body_size", "error_page", "hostname", "index", "listen", "root",
			"upload_path"};

};


#endif /* SERVER_HPP */
