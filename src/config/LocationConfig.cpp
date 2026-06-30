#include "LocationConfig.hpp"
#include "ServerConfig.hpp"
#include "config_parsing.hpp"
#include "ft.hpp"
#include "logger.hpp"
#include <algorithm> // for count;
#include <fstream>   // for getline()
#include <iostream>
#include <sstream> // for stringstream
#include <string>

/** Parse one line from the server context by splitting into directive name and
 * content, finding if the directive is in the set of server directives, and
 * using a switch case to store the item correctly.
 */
int LocationConfig::parseLine(std::string location_line)
{
	// split into name & option
	std::string directiveName;
	std::string directiveContent;

	std::istringstream location_lineStream(location_line);
	location_lineStream >> directiveName;
	std::getline(location_lineStream, directiveContent, '\0');

	// compare name to list of options and end with an index of the directive
	auto directive = directivesLoc.find(directiveName);
	if (directive == directivesLoc.end())
	{
		logger::warn("Config file error: no known directive '", directiveName, "' in location context.");
		return (int)EReturnValues::FAILURE_FATAL;
	}
	directiveContent = ft::trim(directiveContent, " \n\t\r\v\f");
	switch (directive->second)
	{
		case ELocationDirectives::ALLOW_METHODS:
			if (parseAllowMethods(directiveContent, methods_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::ALLOW_METHODS] = true;
			break;
		case ELocationDirectives::AUTOINDEX:
			if (parseAutoIndex(directiveContent, autoindex_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::AUTOINDEX] = true;
			break;
		case ELocationDirectives::CGI_TYPES:
			if (parseCGI(directiveContent, cgi_types_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::CGI_TYPES] = true;
			break;
		case ELocationDirectives::CLIENT_MAX_BODY_SIZE:
			if (parseMaxSize(directiveContent, client_max_body_size_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::CLIENT_MAX_BODY_SIZE] = true;
			break;
		case ELocationDirectives::ERROR_PAGE:
			parseErrorPages(directiveContent, error_pages_);
			isDirDefined_[ELocationDirectives::ERROR_PAGE] = true;
			break;
		case ELocationDirectives::INDEX:
			if (parseSingleStringDirective(directiveContent, "index", index_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::INDEX] = true;
			break;
		case ELocationDirectives::RETURN:
			if (parseReturn(directiveContent, return_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::RETURN] = true;
			break;
		case ELocationDirectives::ROOT:
			if (parseSingleStringDirective(directiveContent, "root", root_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::ROOT] = true;
			break;
		case ELocationDirectives::UPLOAD_PATH:
			if (parseSingleStringDirective(directiveContent, "upload_path", upload_path_)
				!= (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::UPLOAD_PATH] = true;
			break;
		default:
			logger::warn("Config file error: no known directive '", directiveName, "' in location context.");
			return (int)EReturnValues::FAILURE_FATAL;
	}
	return (int)EReturnValues::SUCCESS;
}

/** Parse location context and store info in location object. server_line variable
 * is the leftovers from reading done by the server context.
 */
int LocationConfig::parseLocation(std::ifstream& config_file, std::string server_line)
{
	std::istringstream remainder(server_line);
	std::string skip;
	remainder >> skip >> name_ >> skip;
	if (!name_.compare("{"))
	{
		logger::warn("Config file error: location contexts need a name.");
		return (int)EReturnValues::FAILURE_FATAL;
	}
	std::string directive;
	std::getline(remainder, directive);
	std::getline(remainder, directive);
	directive = ft::trim(directive, " \n\t\r\v\f");
	if (parseLine(directive) == (int)EReturnValues::FAILURE_FATAL) return (int)EReturnValues::FAILURE_FATAL;

	std::string fullLocation;
	std::getline(config_file, fullLocation, '}');
	int count = std::count(fullLocation.begin(), fullLocation.end(), ';');
	std::istringstream locationStream(fullLocation);
	for (int i = 0; i < count; i++)
	{
		getline(locationStream, directive, ';');
		directive = ft::trim(directive, " \n\t\r\v\f");
		if (parseLine(directive) == (int)EReturnValues::FAILURE_FATAL) return (int)EReturnValues::FAILURE_FATAL;
	}
	return (int)EReturnValues::SUCCESS;
}

/** Parse the return by storing the status code and new URL in a pair. */
int LocationConfig::parseReturn(std::string str, std::pair<int, std::string>& obj_return)
{
	std::istringstream str_stream(str);
	std::string code;
	std::string rest;

	str_stream >> code;
	getline(str_stream, rest);

	char* end_ptr;
	int code_int = std::strtoll(code.c_str(), &end_ptr, 10);

	rest = ft::trim(rest, " \n\t\r\v\f");
	if (*end_ptr != 0 || (code_int != 301 && code_int != 302 && code_int != 307 && code_int != 308))
	{
		logger::info("Config file error: ", code, " is not an acceptable status code for return.");
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	if (rest.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		logger::info("Config file error: return should contain two arguments: status code and URL.");
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	obj_return.first = code_int;
	obj_return.second = rest;
	return (int)EReturnValues::SUCCESS;
}

/** Parse the content string attached to the cgi directive. Checks if cgi type
 * and path are both one word, if not returns an error. If someone tries to add
 * a cgi type that already has a path, overwrites it and gives a warning.
 */
int LocationConfig::parseCGI(std::string str, std::map<std::string, std::string>& obj_cgi_types)
{
	int space_index = str.find_first_of(" \n\t\r\v\f");
	std::string cgi_path = str.substr(space_index);
	std::string cgi_type = str.substr(0, space_index);
	cgi_type = ft::trim(cgi_type, " \n\t\r\v\f");
	cgi_path = ft::trim(cgi_path, " \n\t\r\v\f");
	if (cgi_path.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		logger::info("Config error: '", str, "' is not a valid CGI value.");
		return (int)EReturnValues::FAILURE_NONFATAL;
	}

	if (obj_cgi_types.find(cgi_type) != obj_cgi_types.end())
	{
		logger::info("Config warning: CGI type ", cgi_type,
			" defined multiple times in the same location and overwritten.");
		obj_cgi_types[cgi_type] = cgi_path;
	}
	else
		obj_cgi_types.emplace(cgi_type, cgi_path);
	return (int)EReturnValues::SUCCESS;
}

/** Check which directive is missing and copy its value from the server. */
int LocationConfig::copyServerData(ServerConfig server, ELocationDirectives dir_index)
{
	switch (dir_index)
	{
		case ELocationDirectives::ALLOW_METHODS: methods_ = server.getMethods(); break;
		case ELocationDirectives::AUTOINDEX: autoindex_ = server.getAutoindex(); break;
		case ELocationDirectives::CLIENT_MAX_BODY_SIZE: client_max_body_size_ = server.getClientMaxBodySize(); break;
		case ELocationDirectives::ERROR_PAGE: error_pages_ = server.getErrorPages(); break;
		case ELocationDirectives::INDEX: index_ = server.getIndex(); break;
		case ELocationDirectives::ROOT: root_ = server.getRoot(); break;
		case ELocationDirectives::UPLOAD_PATH: upload_path_ = server.getUploadPath(); break;
		default:
			return 1;
	}
	return 0;
}

/** Check each location directive to see if the values have been provided or need to
 * be taken from server. The 'return' directive is skipped since the server cannot
 * have that. If the location contains a 'return' value, nothing else is relevant,
 * so we only print a warning to make sure the user knows, but don't actually fill
 * anything in.
 */
int LocationConfig::completeFromServer(ServerConfig server)
{
	if (isDirDefined_[ELocationDirectives::RETURN])
	{
		logger::info(name_, " contains a return value. No other values from this context will be used");
		int loc_index = server.getLocationIndex(return_.second);
		if (loc_index == -1)
		{
			logger::warn("Config error: ", name_, " redirects to non-existent location ", return_.second);
			return (int)EReturnValues::FAILURE_FATAL;
		}
		if (server.getLocations()[loc_index].getReturn().second != "")
		{
			logger::warn("Config error: ", name_, " redirects to location ", return_.second,
				" which also contains a redirect. Queued redirects are not allowed.");
			return (int)EReturnValues::FAILURE_FATAL;
		}
		return (int)EReturnValues::SUCCESS;
	}
	for (auto& p : isDirDefined_)
	{
		if (!p.second && p.first != ELocationDirectives::RETURN)
			copyServerData(server, p.first);
	}
	return (int)EReturnValues::SUCCESS;
}

/** Constructor, for initializing the isDirDefined map. */
LocationConfig::LocationConfig(void)
{
	for (int i = 0; i < (int)ELocationDirectives::ELOCATIONDIRECTIVES_SIZE; i++)
	{
		isDirDefined_.emplace((ELocationDirectives)i, false);
	}
}

/** Getter for CGI types */
std::map<std::string, std::string> LocationConfig::getCgiTypes() const
{
	return cgi_types_;
}

std::string LocationConfig::getName() const
{
	return name_;
}

const std::vector<std::string>& LocationConfig::getMethods() const
{
	return methods_;
}

std::string LocationConfig::getRoot() const
{
	return root_;
}

std::string LocationConfig::getIndex() const
{
	return index_;
}

std::string LocationConfig::getUploadPath() const
{
	return upload_path_;
}

bool LocationConfig::getAutoIndex() const
{
	return autoindex_;
}

std::map<int, std::string> LocationConfig::getErrorPages() const
{
	return error_pages_;
}

std::pair<int, std::string> LocationConfig::getReturn() const
{
	return return_;
}

/** Debug function for printing location content more easily. */
void LocationConfig::printLocation(void)
{
	std::cout << "NAME: " << name_ << "\n"
			  << "ROOT: " << root_ << "\n"
			  << "UPLOAD_PATH: " << upload_path_ << "\n"
			  << "INDEX: " << index_ << "\n"
			  << "MAX BODY SIZE: " << client_max_body_size_ << "\n"
			  << "AUTOINDEX: " << autoindex_ << "\n"
			  << "METHODS: ";
	for (unsigned int i = 0; i < methods_.size(); i++) std::cout << methods_[i] << " ";
	std::cout << "\n\n";
	std::cout << "CGI TYPES:\n";
	for (auto& p : cgi_types_)
	{
		std::cout << "cgi type: " << p.first << " & ";
		std::cout << "path: " << p.second << "\n";
	}
	std::cout << "\n\n";

	std::cout << "\n";
	std::cout << "RETURN: " << return_.first << " with URL: " << return_.second << "\n";

	std::cout << "ERROR PAGES:\n";
	for (auto& p : error_pages_)
	{
		std::cout << "error code: " << p.first << " & ";
		std::cout << "page: " << p.second << "\n";
	}
}
