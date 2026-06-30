#ifndef LOCATION_CONFIG_HPP
# define LOCATION_CONFIG_HPP

#include "config_parsing.hpp"
#include <iostream>
#include <map>
#include <vector>

class ServerConfig;

class LocationConfig
{
	public:
		int		parseLocation(std::ifstream& configFile, std::string server_line);
		int		completeFromServer(ServerConfig server);

		// debugging
		void printLocation(void);

		// constructor
		LocationConfig(void);

		// getters
		std::map<std::string, std::string> getcgi_types() const;
		std::string                        getName() const;
		const std::vector<std::string>&    getMethods() const;
		std::string                        getRoot() const;
		std::string                        getIndex() const;
		std::string                        getUploadPath() const;
		std::map<int, std::string>  		getErrorPages() const;
		bool								getAutoIndex() const;
		std::pair<int, std::string>			getReturn() const;

	private:
		std::string                        name_; // url leading to this location
		std::vector<std::string>           methods_;
		bool                               autoindex_;
		std::map<std::string, std::string> cgi_types_{}; // default empty
		long long                          client_max_body_size_;
		std::map<int, std::string>         error_pages_;
		std::string                        index_;
		std::pair<int, std::string>        return_;
		std::string                        root_;
		std::string                        upload_path_;

		/** Location directives. Differs from server by disallowing hostname and listen,
		 * and allowing return and cgi_types. */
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

		/** Location directives stored by {name, enum} */
		std::map<std::string, ELocationDirectives> directivesLoc = {
			{"allow_methods", ELocationDirectives::ALLOW_METHODS},
			{"autoindex", ELocationDirectives::AUTOINDEX},
			{"cgi", ELocationDirectives::CGI_TYPES},
			{"client_max_body_size", ELocationDirectives::CLIENT_MAX_BODY_SIZE},
			{"error_page", ELocationDirectives::ERROR_PAGE},
			{"index", ELocationDirectives::INDEX},
			{"return", ELocationDirectives::RETURN},
			{"root", ELocationDirectives::ROOT},
			{"upload_path", ELocationDirectives::UPLOAD_PATH}};

		/** For each directive, stores true or false depending on whether it
		 * was defined in the config file. */
		std::map<ELocationDirectives, bool> isDirDefined_;

		// parsing round 1
		int parseLine(std::string locationLine);
		int parseReturn(std::string str, std::pair<int, std::string>& obj_return);
		int parseCGI(std::string str, std::map<std::string, std::string>& obj_cgi_types);

		// parsing round 2
		int copyServerData(ServerConfig server, ELocationDirectives dir_index);
};

#endif /* LOCATION_CONFIG_HPP */
