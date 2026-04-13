#ifndef LOCATION_HPP
# define LOCATION_HPP

# include <iostream>
# include <vector>
# include <map>
# include "config_parsing.hpp" // for directive enum -> maybe move around

class Server;

class Location
{
	private:
		std::string 				name_; // url leading to this location
		std::vector<std::string> 	methods_;
		bool						autoindex_;
		long long					client_max_body_size_;
		std::map<int, std::string>	error_pages_;
		std::string					index_;
		std::pair<int, std::string>	return_;
		std::string					root_;
		std::string					upload_path_;

		/** Directives allowed in location context.
		 * Differs from server by disallowing hostname and listen,
		 * and allowing return. Is a vector to allow both find() and [index].
		 */
		const std::vector<std::string> directivesLoc = {"allow_methods", "autoindex",
			"client_max_body_size", "error_page", "index", "return", "root",
			"upload_path"};
		
		/** Location directives. Make sure these are in the same order as directivesLoc! */
		enum class ELocationDirectives
		{
			ALLOW_METHODS,
			AUTOINDEX,
			CLIENT_MAX_BODY_SIZE,
			ERROR_PAGE,
			INDEX,
			RETURN,
			ROOT,
			UPLOAD_PATH,
			ELOCATIONDIRECTIVES_SIZE
		};	

		/** For each directive, stores true or false depending on whether it
		 * was defined in the config file. */
		std::map<ELocationDirectives, bool>	isDirDefined_;

	public:
		// parsing round 1
		int			parseLocation(std::ifstream &configFile, std::string serverLine);
		int			parseLine(std::string locationLine);
		int 		parseSingleStringDirectiveLocation(std::string str,
	                  ELocationDirectives directive, std::string &dirContent);
		int 		parseReturn(std::string str, std::pair<int, std::string> &objReturn);

		// parsing round 2
		int		completeFromServer(Server server);
		int		copyServerData(Server server, ELocationDirectives dirIndex);

		// debugging
		void	printLocation(void);

		// constructor
		Location(void);

};

#endif /* LOCATION_HPP */
