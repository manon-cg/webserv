#include "LocationConfig.hpp"
#include "config_parsing.hpp"
#include "utils_manon.hpp"
#include "ServerConfig.hpp"

#include <iostream>
#include <string>
#include <fstream> // for getline()
#include <sstream> // for stringstream
#include <algorithm> // for count;

/** Parse one line from the server context by splitting into directive name and
 * content, finding if the directive is in the set of server directives, and
 * using a switch case to store the item correctly.
 */
int	LocationConfig::parseLine(std::string locationLine)
{
	// std::cout << "now trying to parse: " << serverLine << "\n";

	// split into name & option
	std::string directiveName;
	std::string directiveContent;

	std::istringstream locationLineStream(locationLine);
	// std::string remains;
	// serverLineStream >> directiveName >> directiveContent; // only takes one word!
	// // directiveContent += remains;

	locationLineStream >> directiveName;
	std::getline(locationLineStream, directiveContent);

	// std::cout << "NAME: " << directiveName << " CONTENT: " << directiveContent << "\n";

	// compare name to list of options and end with an index of the directive
	auto	it = find(directivesLoc.begin(), directivesLoc.end(), directiveName); // make case insensitve? decide later.
	int		dirIndex = std::distance(directivesLoc.begin(), it);
	// std::cout << "INDEX: " << dirIndex << "\n";
	trimSpace(directiveContent);

	// parse the specific line found and store it in the directive variable.
	switch ((ELocationDirectives)dirIndex) // this seems to work!
	{
		case ELocationDirectives::ALLOW_METHODS:
			// std::cout << "allow_methods handling here!\n";
			if (parseAllowMethods(directiveContent, methods_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::ALLOW_METHODS] = true;
			break ;
		case ELocationDirectives::AUTOINDEX:
			// std::cout << "autoindex found !\n";
			if (parseAutoIndex(directiveContent, autoindex_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::AUTOINDEX] = true;
			break ;
		case ELocationDirectives::CGI_TYPES:
			// std::cout << "cgi types found !\n";
			if (parseCGI(directiveContent, cgi_types_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::CGI_TYPES] = true;
			break ;
		case ELocationDirectives::CLIENT_MAX_BODY_SIZE:
			// std::cout << "maxbody found !\n";
			if (parseMaxSize(directiveContent, client_max_body_size_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::CLIENT_MAX_BODY_SIZE] = true;
			break ;
		case ELocationDirectives::ERROR_PAGE:
			// std::cout << "error_page handling here!\n";
			parseErrorPages(directiveContent, error_pages_);
			// currently not doing anything with the returns from this since parsing is VERY lenient here
			// TODO: decide if we want to keep it that way
			isDirDefined_[ELocationDirectives::ERROR_PAGE] = true;
			break ;
		case ELocationDirectives::INDEX:
			// std::cout << "index found !\n";
			if (parseSingleStringDirectiveLocation(directiveContent, ELocationDirectives::INDEX, index_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::INDEX] = true;
			break ;
		case ELocationDirectives::RETURN:
			// std::cout << "return found !\n";
			if (parseReturn(directiveContent, return_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::RETURN] = true;
			break ;
		case ELocationDirectives::ROOT:
			// std::cout << "root found !\n";
			if (parseSingleStringDirectiveLocation(directiveContent, ELocationDirectives::ROOT, root_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::ROOT] = true;
			break ;
		case ELocationDirectives::UPLOAD_PATH:
			// std::cout << "upload found !\n";
			if (parseSingleStringDirectiveLocation(directiveContent, ELocationDirectives::UPLOAD_PATH, upload_path_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			isDirDefined_[ELocationDirectives::UPLOAD_PATH] = true;
			break ;
		default:
			std::cout << "Config file error: no known directive '"
						<< directiveName << "' in location context.\n";
			return (int)EReturnValues::FAILURE_FATAL;
	}
	return (int)EReturnValues::SUCCESS;
}

/** Parse location context and store info in location object. serverLine variable
 * is the leftovers from reading done by the server context.
 */
int	LocationConfig::parseLocation(std::ifstream &configFile, std::string serverLine)
{
	std::istringstream remainder(serverLine);
	std::string skip;
	remainder >> skip >> name_ >> skip;
	if (!name_.compare("{"))
	{
		std::cerr << "Config file error: location contexts need a name.";
		return (int)EReturnValues::FAILURE_FATAL;
	}

	std::string directive;
	std::getline(remainder, directive); // this just gets a newline, gotta be a cleaner way
	std::getline(remainder, directive);
	trimSpace(directive);
	// TODO: specific error handling options: check if delim == '{'

	if (parseLine(directive) == (int)EReturnValues::FAILURE_FATAL)
		return (int)EReturnValues::FAILURE_FATAL;

	std::string fullLocation;
	std::getline(configFile, fullLocation, '}');

	// std::cout << "FULL LOCATION: \n" << fullLocation << "\n";

	int count = std::count(fullLocation.begin(), fullLocation.end(), ';');
	std::istringstream locationStream(fullLocation);
	for (int i = 0; i < count; i++)
	{
		getline(locationStream, directive, ';');
		trimSpace(directive);
		if (parseLine(directive) == (int)EReturnValues::FAILURE_FATAL)
			return (int)EReturnValues::FAILURE_FATAL;
	}
	return (int)EReturnValues::SUCCESS;
}

/** Parse the content string attached to the hostname directive. If the hostname
 * contains spaces, an error is returned saying only one arg is allowed.
 * The relevant directives are: hostname, index, root, upload_path.
 */
int LocationConfig::parseSingleStringDirectiveLocation(std::string str,
	                  ELocationDirectives directive, std::string &dirContent)
{
	// std::cout << "examining str: '" << str << "'.\n";
	// if (str.find("\t\n\r ") != std::string::npos)
	if (str.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		std::cerr << "Config file error: only one argument allowed for "
		          << directivesLoc[(int)directive]
				  << ".\n";
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	dirContent = str;
	return (int)EReturnValues::SUCCESS;
}

/** Parse the return by storing the status code and new URL in a pair. */
int LocationConfig::parseReturn(std::string str, std::pair<int, std::string> &objReturn)
{
	// std::cout << "RETURN STRING TO PARSE: '" << str << "'\n";

	std::istringstream	strStream(str);
	std::string			code;
	std::string			rest;

	strStream >> code;
	getline(strStream, rest);

	char *endPtr;
	int codeInt = std::strtoll(code.c_str(), &endPtr, 10);

	trimSpace(rest);
	if (*endPtr != 0 || codeInt < 0)
	{
		std::cerr << "Config file error: " << code
		          << " is not an acceptable status code for return.\n";
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	if (rest.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		std::cerr << "Config file error: return should contain two arguments: "
		          << "status code and URL.";
		return (int)EReturnValues::FAILURE_NONFATAL;
	}

	objReturn.first = codeInt;
	objReturn.second = rest;
	return (int)EReturnValues::SUCCESS;
}

/** Parse the content string attached to the cgi directive. Checks if cgi type 
 * and path are both one word, if not returns an error. If someone tries to add
 * a cgi type that already has a path, overwrites it and gives a warning.
 */
int LocationConfig::parseCGI(std::string str, std::map<std::string, std::string> &objCgiTypes)
{
	// std::cout << "examining cgi str: '" << str << "'.\n";

	int spaceIndex = str.find_first_of(" \n\t\r\v\f");
	std::string cgiPath = str.substr(spaceIndex);
	std::string cgiType = str.substr(0, spaceIndex);
	trimSpace(cgiType);
	trimSpace(cgiPath);

	// if the cgi is valid, it is added to the vector -> TODO: broaden this list; check if we even want a list
	// if (!cgiType.compare(".py") || !cgiType.compare(".php"))
	// {
	if (cgiPath.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		std::cerr << "Config error: '" << str << "' is not a valid CGI value.\n";
		return (int)EReturnValues::FAILURE_NONFATAL;
	}

	if (objCgiTypes.find(cgiType) != objCgiTypes.end())
	{
		std::cerr << "Config warning: CGI type " << cgiType
					<< " defined multiple times in the same location and overwritten.\n";
		objCgiTypes[cgiType] = cgiPath;
	}
	else
		objCgiTypes.emplace(cgiType, cgiPath);

	// }
	// else
	// {
	// 	std::cerr << "'" << str << "' is not an allowed CGI type.\n";
	// 	return (int)EReturnValues::FAILURE_NONFATAL;
	// }
	return (int)EReturnValues::SUCCESS;
}

/** Check which directive is missing and copy its value from the server. */
int		LocationConfig::copyServerData(ServerConfig server, ELocationDirectives dirIndex)
{
	switch (dirIndex)
	{
		case ELocationDirectives::ALLOW_METHODS:
			methods_ = server.getMethods();
			break ;
		case ELocationDirectives::AUTOINDEX:
			autoindex_ = server.getAutoindex();
			break ;
		case ELocationDirectives::CLIENT_MAX_BODY_SIZE:
			client_max_body_size_ = server.getClientMaxBodySize();
			break ;
		case ELocationDirectives::ERROR_PAGE:
			error_pages_ = server.getErrorPages();
			break ;
		case ELocationDirectives::INDEX:
			index_ = server.getIndex();
			break ;
		case ELocationDirectives::ROOT:
			root_ = server.getRoot();
			break ;
		case ELocationDirectives::UPLOAD_PATH:
			upload_path_ = server.getUploadPath();
			break ;
		default: // this should not be able to happen
			return 1;
	}
	return 0;
}

/** Check each location directive to see if the values have been provided or need to
 * be taken from server. The 'return' directive is skipped since the server cannot
 * have that. If the location contains a 'return' value, nothing else is relevant,
 * so we only print a warning to make sure the user knows, but don't actually fill
 * anything in.
 * TODO: i dont' think this needs a return value? unless i;m missing possible errors
 */
int		LocationConfig::completeFromServer(ServerConfig server)
{
	if (isDirDefined_[ELocationDirectives::RETURN])
	{
		/** TODO: or only print this if they actually tried to submit other values?
		 * would be more computing.
		*/
		std::cout << "Warning: since " << name_
		          << " contains a return value, "
				  << "no other values from this context will be used.\n";
		return 0;
	}
	for (auto& p : isDirDefined_)
	{
		if (!p.second && p.first != ELocationDirectives::RETURN)
		{
			copyServerData(server, p.first);
		}
	}
	return 0;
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
std::map<std::string, std::string>	LocationConfig::getCgiTypes() const
{
	return cgi_types_;
}

std::string	LocationConfig::getName() const
{
	return name_;
}

std::vector<std::string>	LocationConfig::getMethods() const
{
	return methods_;
}

std::string	LocationConfig::getRoot() const
{
	return root_;
}

std::string	LocationConfig::getIndex() const
{
	return index_;
}

std::string	LocationConfig::getUploadPath() const
{
	return upload_path_;
}

bool	LocationConfig::getAutoIndex() const
{
	return autoindex_;
}

/** Debug function for printing location content more easily. */
void	LocationConfig::printLocation(void)
{
	std::cout << "NAME: " << name_  << "\n"
	   << "ROOT: " << root_ << "\n"
	   << "UPLOAD_PATH: " << upload_path_ << "\n"
	   << "INDEX: " << index_ << "\n"
	   << "MAX BODY SIZE: " << client_max_body_size_<< "\n"
	   << "AUTOINDEX: " << autoindex_ << "\n"
	   << "METHODS: ";
	for (unsigned int i = 0; i < methods_.size(); i++)
		std::cout << methods_[i] << " ";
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

	std::cout << "Is defined check:\n";
	for (auto& p : isDirDefined_)
	{
		std::cout << "directive: " << directivesLoc[(int)p.first] << ": ";
		std::cout << p.second << "\n";
	}

}
