#ifndef CONFIG_HPP
#define CONFIG_HPP

#include "ServerConfig.hpp"
#include "enum_utils.hpp"
#include <expected>
#include <iostream>
#include <vector>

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


namespace Config
{
	bool debugMode_{false};
	void printConfig(void);

	struct LocationConfig
	{
			std::string name_; // url leading to this location
			std::vector<std::string> methods_;
			bool autoindex_;
			std::map<std::string, std::string> cgi_types_{}; // default empty
			long long client_max_body_size_;
			std::map<int, std::string> error_pages_;
			std::string index_;
			std::pair<int, std::string> return_;
			std::string root_;
			std::string upload_path_;
	};

	struct ServerConfig
	{
			std::vector<LocationConfig> locationVec_{}; // default: empty
			std::vector<std::string> methods_{"GET"};
			bool autoindex_{false}; // on/off, off by default
			long long client_max_body_size_{8000};
			std::map<int, std::string> error_pages_; // default: empty
			std::string hostname_{"localhost"};
			std::string index_{"index.html"};
			int listen_{8080};
			std::string root_{"/"};
			std::string upload_path_{"/upload"};
	};

	struct Config
	{
			std::vector<ServerConfig> serverVec_;
			void fillOutLocations();
	};

	inline Config config;

	EReturnValues parseConfig(std::ifstream& configFile);
	std::expected<int, EReturnValues> getServerInt(int idx, EServerDirectives directive);
	std::expected<std::string, EReturnValues> getServerStr(int idx, EServerDirectives directive);
	std::expected<bool, EReturnValues> getServerBool(int idx, EServerDirectives directive);
	std::expected<ServerConfig, EReturnValues> getServerOnIndex(int index);
	EReturnValues validateListenPorts(void);
} // namespace Config

// class Config
// {
// 	public:


// 		// getters
// 		int getServerCount(void) const;

// 		// setters
// 		void addServer(ServerConfig serverConfig);

// 		// for debugging
// 		void printConfig(void);

// 	private:
// };

#endif /* CONFIG_HPP */
