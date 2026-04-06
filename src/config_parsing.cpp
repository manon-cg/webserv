#include "../include/config_parsing.hpp"
#include "../include/utils_manon.hpp"
#include <stdexcept>
#include <iostream> // for testing
#include <sstream> // for stringstream
#include <map>

/** Server directives. Make sure these are in the same order as the matching
 * enum! Also find a good file to store this in. -> thisis the vector version for []
 */
std::vector<std::string> directivesServVec = {"allow_methods", "autoindex",
	"client_max_body_size", "error_page", "hostname", "index", "listen", "root",
	"upload_path"};

/** Directives allowed in location {}. Differs from server by disallowing 
 * hostname and listen, and allowing return.-> thisis the vector version for []
 */
std::vector<std::string> directivesLocVec = {"allow_methods", "autoindex",
	"client_max_body_size", "error_page", "index", "return", "root",
	"upload_path"};

/** Parse the content string attached to the autoindex directive. If it's 'on', 
 * return true, if it's 'off' return false, and anything else throw an error.
 */
bool parseAutoIndex(std::string str)
{
	if (!str.compare("on"))
		return true;
	else if (!str.compare("off"))
		return false;

	throw invalidDirContent("Config file error: " + str + \
" is not an acceptable argument for autoindex.\n");
}

/** Parses the client_max_body_size and returns it as a long long. Returns an
 * error if the input contains non-digits or is negative.
 */
long long parseMaxSize(std::string str)
{
	char *endPtr;
	long long maxSize = std::strtoll(str.c_str(), &endPtr, 10);

	if (*endPtr != 0)
	{
		throw invalidDirContent("Config file error: " + str + \
" is not an acceptable argument for client_max_body_size.\n");
	}
	// std::cout << "max size found: " << maxSize;

	if (maxSize < 0) // add a max as well?
	{
		throw invalidDirContent\
("Config file error: client_max_body_size needs to be a positive number below xyz.\n");
	}
	return maxSize;	
}

/** Parses the listen port and returns it as a long long. Returns an
 * error if the input contains non-digits or is negative.
 */
long long parseListenPort(std::string str)
{
	char *endPtr;
	long long listenPort = std::strtoll(str.c_str(), &endPtr, 10);

	if (*endPtr != 0)
	{
		throw invalidDirContent("Config file error: " + str + \
" is not an acceptable argument for listen.\n");
	}

	if (listenPort < 0) // add a max as well?
	{
		throw invalidDirContent\
("Config file error: listen needs to be a positive number below xyz.\n");
	}
	return listenPort;	
}

/** Parse the content string attached to the hostname directive. If the hostname
 * contains spaces, an error is thrown saying only one arg is allowed.
 * The relevant directives are: hostname, index, root, upload_path.
 */
std::string parseSingleStringDirective(std::string str, EServerDirectives directive)
{
	(void)directive;
	// std::cout << "examining str: '" << str << "'.\n";
	// if (str.find("\t\n\r ") != std::string::npos)
	if (str.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		std::string errMsg = "Config file error: only one argument allowed for ";
		errMsg += directivesServVec[(int)directive];
		errMsg += ".";
		throw invalidDirContent(errMsg);
	}
	return str;
}

/** Parse the content string attached to the hostname directive. If the hostname
 * contains spaces, an error is thrown saying only one arg is allowed.
 * The relevant directives are: hostname, index, root, upload_path.
 */
std::string parseSingleStringDirectiveLocation(std::string str, ELocationDirectives directive)
{
	(void)directive;
	// std::cout << "examining str: '" << str << "'.\n";
	// if (str.find("\t\n\r ") != std::string::npos)
	if (str.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		std::string errMsg = "Config file error: only one argument allowed for ";
		errMsg += directivesLocVec[(int)directive];
		errMsg += ".";
		throw invalidDirContent(errMsg);
	}
	return str;
}

/** Parse the content string attached to the allow_methods directive. Adds each
 * valid method string to a vector, and returns that vector. If an invalid
 * method is included, the function throws an error.
 */
std::vector<std::string> parseAllowMethods(std::string str)
{
	std::vector<std::string> methods;

	// std::cout << "examining method str: '" << str << "'.\n";
	std::istringstream strStream(str);

	std::string currentMethod;
	while (strStream >> currentMethod)
	{
		// if the method is valid, it is added to the vector
		// if not, throw an error -> currently destroys all valid methods as well
		// also currently allows duplicates; would be an easy check to add, 
		// but idk if we need to since it probably also doesn't hurt us
		if (!currentMethod.compare("GET") || !currentMethod.compare("POST") || \
!currentMethod.compare("DELETE") || !currentMethod.compare("HEAD"))
			methods.push_back(currentMethod);
		else
		{
			throw invalidDirContent(currentMethod + " is not an allowed method.");
		}
	}
	return methods;
}

/** Parse the return by storing the status code and new URL in a pair. */
std::pair<int, std::string> parseReturn(std::string str)
{
	std::pair<int, std::string> returnInfo;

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
		throw invalidDirContent("Config file error: " + code + \
" is not an acceptable status code for return.\n");
	}
	if (rest.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		throw invalidDirContent\
("Config file error: return should contain two arguments: status code and URL.");
	}

	returnInfo.first = codeInt;
	returnInfo.second = rest;
	return returnInfo;
}

/** Parse error pages. Should be in a format of one or multiple error codes
 * (int), followed by a single string with the page location. Will be stored
 * with each error code as a key in the map and the location as the value.
 */
void	parseErrorPages(std::string str, std::map<int, std::string> &currentMap)
{
	// find the final word, store this as page. the rest of the string is stored
	// as codes.
	int finalIndex = str.find_last_of(" \n\t\r\v\f") + 1;
	// std::cout << "string: '" << str << "'\nfinal index: " << finalIndex << "\n";
	std::string page = str.substr(finalIndex);
	std::string codes = str.substr(0, finalIndex);
	trimSpace(codes);
	// std::cout << "page: '" << page << "'\n";
	// std::cout << "codes: '" << codes << "'\n";
	std::istringstream codeStream(codes);
	int codeInt;
	/* TODO: check if invalid ints mess up */
	while (codeStream >> codeInt)
	{
		if (codeInt >= 100 && codeInt < 600)
			currentMap.emplace(codeInt, page);
		else
		{
			/* TODO: decide to throw an error or just print a message and skip to the next*/
			std::cerr << "Not a valid int!\n";
		}
	}
}
