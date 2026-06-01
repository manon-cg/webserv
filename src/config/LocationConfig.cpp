#include "LocationConfig.hpp"
#include "ServerConfig.hpp"
#include "config_parsing.hpp"
#include "ft.hpp"
#include <algorithm> // for count;
#include <fstream>   // for getline()
#include <iostream>
#include <sstream> // for stringstream
#include <string>

namespace Config
{
	/** Check which directive is missing and copy its value from the server. */
	EReturnValues copyServerData(ServerConfig server, ELocationDirectives dirIndex)
	{
		switch (dirIndex)
		{
			case ELocationDirectives::ALLOW_METHODS: methods_ = server.getMethods(); break;
			case ELocationDirectives::AUTOINDEX: autoindex_ = server.getAutoindex(); break;
			case ELocationDirectives::CLIENT_MAX_BODY_SIZE:
				client_max_body_size_ = server.getClientMaxBodySize();
				break;
			case ELocationDirectives::ERROR_PAGE: error_pages_ = server.getErrorPages(); break;
			case ELocationDirectives::INDEX: index_ = server.getIndex(); break;
			case ELocationDirectives::ROOT: root_ = server.getRoot(); break;
			case ELocationDirectives::UPLOAD_PATH: upload_path_ = server.getUploadPath(); break;
			default: break;
		}
	}

	/** Check each location directive to see if the values have been provided or need to
	 * be taken from server. The 'return' directive is skipped since the server cannot
	 * have that. If the location contains a 'return' value, nothing else is relevant,
	 * so we only print a warning to make sure the user knows, but don't actually fill
	 * anything in.
	 */
	void completeFromServer(ServerConfig server)
	{
		if (isDirDefined_[ELocationDirectives::RETURN])
		{
			std::cout << "Warning: since " << name_ << " contains a return value, "
					  << "no other values from this context will be used.\n";
			return;
		}
		for (auto& p : isDirDefined_)
		{
			if (!p.second && p.first != ELocationDirectives::RETURN)
			{
				copyServerData(server, p.first);
			}
		}
	}
} // namespace Config

/** Parse one line from the server context by splitting into directive name and
 * content, finding if the directive is in the set of server directives, and
 * using a switch case to store the item correctly.
 */
EReturnValues LocationConfig::parseLine(std::string locationLine)
{
	// std::cout << "now trying to parse: " << serverLine << "\n";

	// split into name & option
	std::string directiveName;
	std::string directiveContent;

	std::istringstream locationLineStream(locationLine);
	locationLineStream >> directiveName;
	std::getline(locationLineStream, directiveContent);

	// std::cout << "NAME: " << directiveName << " CONTENT: " << directiveContent << "\n";

	// compare name to list of options and end with an index of the directive
	auto directive = directivesLoc.find(directiveName);
	if (directive == directivesLoc.end())
	{
		std::cout << "Config file error: no known directive '" << directiveName << "' in location context.\n";
		return EReturnValues::FAILURE_FATAL;
	}
	directiveContent = ft::trim(directiveContent, "\t\n\v\f\r ");
	switch (directive->second)
	{
		case ELocationDirectives::ALLOW_METHODS:
			if (parseAllowMethods(directiveContent, methods_) != EReturnValues::SUCCESS)
				return EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::ALLOW_METHODS] = true;
			break;
		case ELocationDirectives::AUTOINDEX:
			if (parseAutoIndex(directiveContent, autoindex_) != EReturnValues::SUCCESS)
				return EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::AUTOINDEX] = true;
			break;
		case ELocationDirectives::CGI_TYPES:
			if (parseCGI(directiveContent, cgi_types_) != EReturnValues::SUCCESS)
				return EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::CGI_TYPES] = true;
			break;
		case ELocationDirectives::CLIENT_MAX_BODY_SIZE:
			if (parseMaxSize(directiveContent, client_max_body_size_) != EReturnValues::SUCCESS)
				return EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::CLIENT_MAX_BODY_SIZE] = true;
			break;
		case ELocationDirectives::ERROR_PAGE:
			parseErrorPages(directiveContent, error_pages_);
			isDirDefined_[ELocationDirectives::ERROR_PAGE] = true;
			break;
		case ELocationDirectives::INDEX:
			if (parseSingleStringDirective(directiveContent, "index", index_) != EReturnValues::SUCCESS)
				return EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::INDEX] = true;
			break;
		case ELocationDirectives::RETURN:
			if (parseReturn(directiveContent, return_) != EReturnValues::SUCCESS)
				return EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::RETURN] = true;
			break;
		case ELocationDirectives::ROOT:
			if (parseSingleStringDirective(directiveContent, "root", root_) != EReturnValues::SUCCESS)
				return EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::ROOT] = true;
			break;
		case ELocationDirectives::UPLOAD_PATH:
			if (parseSingleStringDirective(directiveContent, "upload_path", upload_path_) != EReturnValues::SUCCESS)
				return EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::UPLOAD_PATH] = true;
			break;
		default:
			std::cout << "Config file error: no known directive '" << directiveName << "' in location context.\n";
			return EReturnValues::FAILURE_FATAL;
	}
	return EReturnValues::SUCCESS;
}

/** Parse location context and store info in location object. serverLine variable
 * is the leftovers from reading done by the server context.
 */
EReturnValues LocationConfig::parseLocation(std::ifstream& configFile, std::string serverLine)
{
	std::istringstream remainder(serverLine);
	std::string skip;
	remainder >> skip >> name_ >> skip;
	if (!name_.compare("{"))
	{
		std::cerr << "Config file error: location contexts need a name.";
		return EReturnValues::FAILURE_FATAL;
	}
	std::string directive;
	std::getline(remainder, directive); // this just gets a newline, gotta be a cleaner way
	std::getline(remainder, directive);
	directive = ft::trim(directive, "\t\n\v\f\r ");
	if (parseLine(directive) == EReturnValues::FAILURE_FATAL) return EReturnValues::FAILURE_FATAL;

	std::string fullLocation;
	std::getline(configFile, fullLocation, '}');
	int count = std::count(fullLocation.begin(), fullLocation.end(), ';');
	std::istringstream locationStream(fullLocation);
	for (int i = 0; i < count; i++)
	{
		getline(locationStream, directive, ';');
		directive = ft::trim(directive, "\t\n\v\f\r ");
		if (parseLine(directive) == EReturnValues::FAILURE_FATAL) return EReturnValues::FAILURE_FATAL;
	}
	return EReturnValues::SUCCESS;
}

/** Parse the return by storing the status code and new URL in a pair. */
EReturnValues LocationConfig::parseReturn(std::string str, std::pair<int, std::string>& objReturn)
{
	// std::cout << "RETURN STRING TO PARSE: '" << str << "'\n";

	std::istringstream strStream(str);
	std::string code;
	std::string rest;

	strStream >> code;
	getline(strStream, rest);

	char* endPtr;
	int codeInt = std::strtoll(code.c_str(), &endPtr, 10);

	rest = ft::trim(rest, "\t\n\v\f\r ");
	if (*endPtr != 0 || codeInt < 0)
	{
		std::cerr << "Config file error: " << code << " is not an acceptable status code for return.\n";
		return EReturnValues::FAILURE_NONFATAL;
	}
	if (rest.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		std::cerr << "Config file error: return should contain two arguments: "
				  << "status code and URL.";
		return EReturnValues::FAILURE_NONFATAL;
	}

	objReturn.first = codeInt;
	objReturn.second = rest;
	return EReturnValues::SUCCESS;
}

/** Parse the content string attached to the cgi directive. Checks if cgi type
 * and path are both one word, if not returns an error. If someone tries to add
 * a cgi type that already has a path, overwrites it and gives a warning.
 */
EReturnValues LocationConfig::parseCGI(std::string str, std::map<std::string, std::string>& objCgiTypes)
{
	int spaceIndex = str.find_first_of(" \n\t\r\v\f");
	std::string cgiPath = str.substr(spaceIndex);
	std::string cgiType = str.substr(0, spaceIndex);
	cgiType = ft::trim(cgiType, "\t\n\v\f\r ");
	cgiPath = ft::trim(cgiPath, "\t\n\v\f\r ");
	if (cgiPath.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		std::cerr << "Config error: '" << str << "' is not a valid CGI value.\n";
		return EReturnValues::FAILURE_NONFATAL;
	}

	if (objCgiTypes.find(cgiType) != objCgiTypes.end())
	{
		std::cerr << "Config warning: CGI type " << cgiType
				  << " defined multiple times in the same location and overwritten.\n";
		objCgiTypes[cgiType] = cgiPath;
	}
	else
		objCgiTypes.emplace(cgiType, cgiPath);
	return EReturnValues::SUCCESS;
}

/** Constructor, for initializing the isDirDefined map. */
LocationConfig::LocationConfig(void)
{
	for (int i = 0; i < (int)ELocationDirectives::ELOCATIONDIRECTIVES_SIZE; i++)
	{
		isDirDefined_.emplace((ELocationDirectives)i, false);
	}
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
