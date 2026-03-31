#include "../include/config_parsing.hpp"
#include "../include/utils_manon.hpp"
#include <stdexcept>
#include <iostream> // for testing

/** Parse the content string attached to the autoindex directive. If it's 'on', 
 * return true, if it's 'off' return false, and anything else throw an error.
 */
bool parseAutoIndex(std::string str)
{
	trimSpace(str);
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
	trimSpace(str);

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
	trimSpace(str);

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
std::string parseSingleStringDirective(std::string str, int directive)
{
	trimSpace(str);

	std::cout << "examining str: '" << str << "'.\n";
	if (str.find("\t\n\r ") != std::string::npos)
	{
		std::string errMsg = "Config file error: only one argument allowed for ";
		errMsg += directive;
		errMsg += ".";
		throw invalidDirContent(errMsg); // replace directive with the item in the vector
// containing all directives. this DOES require another flag to know which vector to use,
// since locations will have a slightly different one from servers.
	}
	return str;
}
