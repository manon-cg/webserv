#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <vector>
# include "Location.hpp"

class Server
{
	private:
		/** Server directives. Make sure these are in the same order as the matching
		 * enum! Needs to be vector so you can both iterate through it, and grab
		 * items by [index].
		 */
		const std::vector<std::string> directivesServ = {"allow_methods", "autoindex",
			"client_max_body_size", "error_page", "hostname", "index", "listen", "root",
			"upload_path"};

		std::vector<Location> 		locationVec_ {}; // default: empty
		std::vector<std::string> 	methods_ {"GET"};
		int							listen_ {8080};
		std::string 				hostname_ {"localhost"};
		std::string					root_ {"/"};
		std::string					upload_path_ {"/upload"};
		std::string					index_ {"index.html"};
		long long					client_max_body_size_ {1000};
		bool						autoindex_ {false}; // on/off, off by default
		std::map<int, std::string>	error_pages_; // default: empty

	public:
		// TODO: has to be public if we're using it in config; if not, move back to private
		/** Server directives. Make sure these are in the same order as directivesServ! */
		enum class EServerDirectives
		{
			ALLOW_METHODS,
			AUTOINDEX,
			CLIENT_MAX_BODY_SIZE,
			ERROR_PAGE,
			HOSTNAME,
			INDEX,
			LISTEN,
			ROOT,
			UPLOAD_PATH,
			ESERVERDIRECTIVES_SIZE
		};

		// parsing round 1	
		int			parseServer(std::ifstream &configFile, std::string &remainder);
		int			parseLine(std::string serverLine);
		int			handleRemains(std::string remainder);
		int			parseSingleStringDirective(std::string str,
			                                   EServerDirectives directive, std::string &dirContent);
		int 		parseListenPort(std::string str, int &objListen);
		
		// parsing round 2
		int fillOutLocations(void);

		// debugging
		void	printServer(void);

		// getters
		std::vector<std::string>	getMethods() const;
		std::string					getRoot() const;
		std::string					getHostname() const;
		std::string					getUploadPath() const;
		int					     	getListen() const;
		std::string			     	getIndex() const;
		long long					getClientMaxBodySize() const;
		bool						getAutoindex() const;
		std::map<int, std::string>	getErrorPages() const;

};

#endif /* SERVER_HPP */
