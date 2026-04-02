#include "../include/Server.hpp"
#include "../include/utils_manon.hpp"
#include "../include/config_parsing.hpp"
#include <iostream> // for cout
#include <fstream> // for ifstream
#include <bits/stdc++.h> // for stringstream
#include <set>
#include <stdexcept>

/** Server directives. Make sure these are in the same order as the matching
 * enum! Also find a good file to store this in.
 */
std::set<std::string> directivesServ = {"allow_methods", "autoindex",
	"client_max_body_size", "error_page", "hostname", "index", "listen", "root",
	"upload_path"};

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
	// std::string remains;
	// serverLineStream >> directiveName >> directiveContent; // only takes one word!
	// // directiveContent += remains;

	serverLineStream >> directiveName;
	std::getline(serverLineStream, directiveContent);

	// std::cout << "NAME: " << directiveName << " CONTENT: " << directiveContent << "\n";

	// compare name to list of options and end with an index of the directive
	auto	it = directivesServ.find(directiveName); // make case insensitve? decide later.
	int		dirIndex = std::distance(directivesServ.begin(), it);
	// std::cout << "INDEX: " << dirIndex << "\n";

	trimSpace(directiveContent);
	// parse the specific line found and store it in the directive variable.
	try
	{
		switch ((EServerDirectives)dirIndex) // this seems to work!
		{
			case EServerDirectives::ALLOW_METHODS:
				// std::cout << "allow_methods handling here!\n";
				methods_ = parseAllowMethods(directiveContent);
				break ;
			case EServerDirectives::AUTOINDEX:
				// std::cout << "autoindex found !\n";
				autoindex_ = parseAutoIndex(directiveContent);
				break ;
			case EServerDirectives::CLIENT_MAX_BODY_SIZE:
				// std::cout << "maxbody found !\n";
				client_max_body_size_ = parseMaxSize(directiveContent);
				break ;
			case EServerDirectives::ERROR_PAGE:
				std::cout << "error_page handling here!\n";
				// do this one last when we decide on a good structure for storing these
				break ;
			case EServerDirectives::HOSTNAME:
				hostname_ = parseSingleStringDirective(directiveContent, EServerDirectives::HOSTNAME);
				// std::cout << "stored hostname: '" << hostname_ << "'.\n";
				break ;
			case EServerDirectives::INDEX:
				// std::cout << "index found !\n";
				index_ = parseSingleStringDirective(directiveContent, EServerDirectives::INDEX);
				break ;
			case EServerDirectives::LISTEN:
				// std::cout << "listen found !\n";
				listen_ = parseListenPort(directiveContent);
				break ;
			case EServerDirectives::ROOT:
				// std::cout << "root found !\n";
				root_ = parseSingleStringDirective(directiveContent, EServerDirectives::ROOT);
				break ;
			case EServerDirectives::UPLOAD_PATH:
				// std::cout << "upload found !\n";
				upload_path_ = parseSingleStringDirective(directiveContent, EServerDirectives::UPLOAD_PATH);
				break ;
			default:
				std::cerr << "Config file error: no known directive "
						<< directiveName << " in server context.\n"; // throw an error
		}
	}
	catch(const std::exception& e) // can catch different types now
	{
		std::cerr << e.what() << '\n';
	}
}

/** Parse a server context from the config file. */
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

		if (serverLine.find('{') != std::string::npos)
		{
			// check if this is a location context		
			trimSpace(serverLine);
			std::string contextName;
			contextName = serverLine.substr(0, serverLine.find_first_of(" \n\t\r\v\f"));
			if (!contextName.compare("location"))
			{
				// set up a location object with the correct name
				// make sure this location is completely empty! now it copies from prev location
				try
				{
					Location location;	
					location.parseLocation(configFile, serverLine);
					locationVec_.push_back(location);
				}
				// need to differentiate by type: context error = fatal, others don't
				// have to be maybe?
				catch(const std::exception& e)
				{
					std::cerr << e.what() << '\n';
				}
			}
			else
			{
				// throw an error instead -> presumably we want to quit the whole program?
				std::cerr << "Config file error: context with name '"
						  << contextName
    				      << "' is invalid.\n";
			}
		}
		else if (serverLine.find('}') != std::string::npos)
		{
			std::cout << "done with the server!\n";
			// watch out ! this could include partial text from the next server !
			// so find a way to pass that on or something
			return ;
		}
		else
			parseLine(serverLine);
	}
}

/** Temp function for printing server content more easily. */
void	Server::printServer(void)
{
	std::cout << "LISTEN: " << listen_ << "\n"
	   << "HOSTNAME: " << hostname_ << "\n"
	   << "ROOT: " << root_ << "\n"
	   << "UPLOAD_PATH: " << upload_path_ << "\n"
	   << "INDEX: " << index_ << "\n"
	   << "MAX BODY SIZE: " << client_max_body_size_<< "\n"
	   << "AUTOINDEX: " << autoindex_ << "\n"
	   << "METHODS: ";

	for (unsigned int i = 0; i < methods_.size(); i++)
		std::cout << methods_[i] << " ";

	std::cout << "\n\n";

	std::cout << "LOCATIONS:\n";
	for (unsigned int i = 0; i < locationVec_.size(); i++)
	{
		std::cout << "\nNext location\n";
		locationVec_[i].printLocation();
	}

	// not printed : error pages, cgi

}