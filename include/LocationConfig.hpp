#ifndef LOCATION_CONFIG_HPP
# define LOCATION_CONFIG_HPP

# include <iostream>
# include <vector>
# include <map>
# include "config_parsing.hpp"

class ServerConfig;

class LocationConfig
{
	private:
		std::string 				name_; // url leading to this location
		std::vector<std::string> 	methods_;
		bool						autoindex_;
		std::map<std::string, std::string> 	cgi_types_ {}; // default empty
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
		std::vector<std::string> directivesLoc = {"allow_methods", "autoindex",
			"cgi", "client_max_body_size", "error_page", "index", "return", "root",
			"upload_path"};
			/** TODO: this makes more sense as const, but because of that it would
			 * implicitly delete copy assignment operator for LocationConfig, which
			 * since we use LocationConfig in HTTPParser would also delete it from that class.
			 * */

		/** Location directives. Make sure these are in the same order as directivesLoc! */
		enum class ELocationDirectives
		{
			ALLOW_METHODS,
			AUTOINDEX,
			CGI_TYPES,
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
		int 		parseCGI(std::string str, std::map<std::string, std::string> &objCgiTypes);

		// parsing round 2
		int		completeFromServer(ServerConfig server);
		int		copyServerData(ServerConfig server, ELocationDirectives dirIndex);

		// debugging
		void	printLocation(void);

		// constructor
		LocationConfig(void);

		// getters - TODO: eval which we need
		std::map<std::string, std::string>	getCgiTypes() const;
		std::string	getName() const;
		std::vector<std::string> 	getMethods() const;
		std::string getRoot() const;
		std::string getIndex() const;
		std::string	getUploadPath() const;
		bool		getAutoIndex() const;

};

#endif /* LOCATION_CONFIG_HPP */
