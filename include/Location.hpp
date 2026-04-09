#ifndef LOCATION_HPP
# define LOCATION_HPP

# include <iostream>
# include <vector>
# include <map>
# include "config_parsing.hpp" // for directive enum -> maybe move around

class Server;

class Location
{
	public:
		int		parseLocation(std::ifstream &configFile, std::string serverLine);
		int		parseLine(std::string locationLine);
		// should this be a diff name from the one in server?
		// or is it okay since theyre both class functions?

		std::string parseSingleStringDirectiveLocation(std::string str,
							                     ELocationDirectives directive);

		int		completeFromServer(Server server);
		int		copyServerData(Server server, ELocationDirectives dirIndex);

		void	printLocation(void);

		Location(void);

	private:
		std::string name_; // folder or file for this location

		std::vector<std::string> 	methods_;
		std::string					root_;  // take from server by default
		std::string					upload_path_;  // take from server by default
		std::string					index_; // take from server by default
		long long					client_max_body_size_;  // take from server by default
		bool						autoindex_ {false};// test; should make sure default is
		std::pair<int, std::string>	return_; // redirect to the page in the string, and give code in the int
		std::map<int, std::string>	error_pages_;

		std::map<ELocationDirectives, bool>	isDirDefined_;

		/** Directives allowed in location {}. Differs from server by disallowing 
		 * hostname and listen, and allowing return. Vector to allow both find()
		 * and [index].
		 */
		const std::vector<std::string> directivesLoc = {"allow_methods", "autoindex",
			"client_max_body_size", "error_page", "index", "return", "root",
			"upload_path"};
};

#endif /* LOCATION_HPP */
