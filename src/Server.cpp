#include "../include/Server.hpp"
#include "../include/utils_manon.hpp"
#include <iostream> // for cout
#include <fstream> // for ifstream
#include <bits/stdc++.h> // for stringstream
#include <set>
#include <stdexcept>

/** Server directives. Make sure these are in the same order as the matching
 * enum!
 */
std::set<std::string> directivesServ = {"allow_methods", "autoindex",
	"client_max_body_size", "error_page", "hostname", "index", "listen", "root",
	"upload_path"};

/** Server directives. Make sure these are in the same order as directivesServ! */
enum e_server_directives
{
	ALLOW_METHODS,
	AUTOINDEX,
	CLIENT_MAX_BODY_SIZE,
	ERROR_PAGE,
	HOSTNAME,
	INDEX,
	LISTEN,
	ROOT,
	UPLOAD_PATH
};

/** These parsers for specific directives could probably be in a general header
 * somewhere, since most will be used for both Server and Location.
 */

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
	
	// build another error!
	throw std::runtime_error("Config file error: not an acceptable argument \\
for autoindex.\n");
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
		// build another error!
		throw std::runtime_error("Config file error: not an acceptable argument \\
for client_max_body_size.\n");
	}
	// std::cout << "max size found: " << maxSize;

	if (maxSize < 0) // add a max as well?
	{
		throw std::runtime_error("Config file error: client_max_body_size \\
needs to be a positive number below xyz.\n");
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
		// build another error!
		throw std::runtime_error("Config file error: not an acceptable argument \\
for listen.\n");
	}

	if (listenPort < 0) // add a max as well?
	{
		throw std::runtime_error("Config file error: listen \\
needs to be a positive number below xyz.\n");
	}
	return listenPort;	
}

/** Parse the content string attached to the hostname directive. If the hostname
 * contains spaces, an error is thrown saying only one arg is allowed.
 */
std::string parseSingleStringDirective(std::string str, int directive)
{
	trimSpace(str);

	(void)directive; // use this later to return the proper error message!

	// std::cout << "examining str: '" << str << "'.\n";
	if (str.find("\t\n\r ") != std::string::npos)
	{
		throw std::runtime_error\
("Config file error: only one argument allowed for [whichever, use directive input].\n");
	}
	return str;
}

/** Parse one line from the server context by splitting into directive name and
 * content, finding if the directive is in the set of server directives, and
 * using a switch case to store the item correctly.
 */
void	Server::parseLine(std::string serverLine)
{
	// std::cout << "now trying to parse: " << serverLine << "\n";

	// split into name & option
	std::string directiveName;
	std::string directiveContent;

	std::istringstream serverLineStream(serverLine);
	serverLineStream >> directiveName >> directiveContent;

	// std::cout << "NAME: " << directiveName << " CONTENT: " << directiveContent << "\n";

	// compare name to list of options and end with an index of the directive
	auto	it = directivesServ.find(directiveName);
	int		dirIndex = std::distance(directivesServ.begin(), it);
	// std::cout << "INDEX: " << dirIndex << "\n";

	// parse the specific line found and store it in the directive variable.
	try
	{
		switch (dirIndex)
		{
			case ALLOW_METHODS:
				std::cout << "allow_methods handling here!\n";
				// do this one last when we decide on strings or enums
				break ;
			case AUTOINDEX:
				// std::cout << "autoindex found !\n";
				autoindex_ = parseAutoIndex(directiveContent);
				break ;
			case CLIENT_MAX_BODY_SIZE:
				// std::cout << "maxbody found !\n";
				client_max_body_size_ = parseMaxSize(directiveContent);
				break ;
			case ERROR_PAGE:
				std::cout << "error_page handling here!\n";
				// do this one last when we decide on a good structure for storing these
				break ;
			case HOSTNAME:
				hostname_ = parseSingleStringDirective(directiveContent, HOSTNAME);
				// std::cout << "stored hostname: '" << hostname_ << "'.\n";
				break ;
			case INDEX:
				// std::cout << "index found !\n";
				index_ = parseSingleStringDirective(directiveContent, INDEX);
				break ;
			case LISTEN:
				// std::cout << "listen found !\n";
				listen_ = parseListenPort(directiveContent);
				break ;
			case ROOT:
				// std::cout << "root found !\n";
				root_ = parseSingleStringDirective(directiveContent, ROOT);
				break ;
			case UPLOAD_PATH:
				// std::cout << "upload found !\n";
				upload_path_ = parseSingleStringDirective(directiveContent, UPLOAD_PATH);
				break ;
			default:
				std::cerr << "Config file error: no known directive "
						<< directiveName << " in server context.\n"; // throw an error
		}
	}
	catch(const std::exception& e)
	{
		std::cerr << e.what() << '\n';
	}

}

void	Server::parseServer(std::ifstream &configFile)
{
	// keep reading until:
	// a: opening bracket found -> meaning go into location parsing
	// b: closing bracket found -> meaning server COMPLETE, go back into configparsing
	std::string serverLine;

	while(true)
	{
		std::getline(configFile, serverLine, ';');
		// std::cout << "line: '" << serverLine << "'\n";
		trimSpace(serverLine);

		if (serverLine.find('}') != std::string::npos)
		{
			std::cout << "done with the server!\n";
			return ;
		}
		if (serverLine.find('{') != std::string::npos)
		{
			// if it says location: 
			std::cout << "now going into location parsing!!\n";
			// set up a location object with the correct name
			Location locTest;
			locTest.parseLocation(configFile);

			// if it doesn't say location:
			std::cerr << "Config file error: context with name '" << "[cleaned string]"
					<< "' is invalid.\n";
		}
		parseLine(serverLine);
	}

}

void	Server::printServer(void)
{
	std::cout << "LISTEN: " << listen_ << "\n"
	   << "HOSTNAME: " << hostname_ << "\n"
	   << "ROOT: " << root_ << "\n"
	   << "UPLOAD_PATH: " << upload_path_ << "\n"
	   << "INDEX: " << index_ << "\n"
	   << "MAX BODY SIZE: " << client_max_body_size_<< "\n"
	   << "AUTOINDEX: " << autoindex_ << "\n";
	// not printed : methods, locations, error pages

}