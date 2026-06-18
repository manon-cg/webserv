#include "ServerConfig.hpp"
#include "config_parsing.hpp"
#include "ft.hpp"
#include <bits/stdc++.h> // for stringstream
#include <expected>
#include <fstream>  // for ifstream
#include <iostream> // for cout
#include <stdexcept>

/** Parse one line from the server context by splitting into directive name and
 * content, finding if the directive is in the set of server directives, and
 * using a switch case to store the item correctly.
 */
int ServerConfig::parseLine(std::string serverLine)
{
	// std::cout << "now trying to parse: " << serverLine << "\n";

	// split into name & option (content)
	std::string        directiveName;
	std::string        directiveContent;
	std::istringstream serverLineStream(serverLine);

	serverLineStream >> directiveName;
	std::getline(serverLineStream, directiveContent, '\0');
	// std::cout << "NAME: " << directiveName << " CONTENT: " << directiveContent << "\n";

	// compare name to list of options and end with an index of the directive
	auto directive = directivesServ.find(directiveName);
	if (directive == directivesServ.end())
	{
		std::cout << "Config file error: no known directive '"
				  << directiveName << "' in location context.\n";
		return (int)EReturnValues::FAILURE_FATAL;
	}
	directiveContent = ft::trim(directiveContent, " \n\t\r\v\f");
	// parse the specific line found and store it in the directive variable.
	switch (directive->second)
	{
		case EServerDirectives::ALLOW_METHODS:
			if (parseAllowMethods(directiveContent, methods_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			break;
		case EServerDirectives::AUTOINDEX:
			if (parseAutoIndex(directiveContent, autoindex_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			break;
		case EServerDirectives::CLIENT_MAX_BODY_SIZE:
			if (parseMaxSize(directiveContent, client_max_body_size_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			break;
		case EServerDirectives::ERROR_PAGE:
			parseErrorPages(directiveContent, error_pages_);
			break;
		case EServerDirectives::HOSTNAME:
			if (parseSingleStringDirective(directiveContent, "hostname", hostname_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			break;
		case EServerDirectives::INDEX:
			if (parseSingleStringDirective(directiveContent, "index", index_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			break;
		case EServerDirectives::LISTEN:
			if (parseListenPort(directiveContent, listen_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			break;
		case EServerDirectives::ROOT:
			if (parseSingleStringDirective(directiveContent, "root", root_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			break;
		case EServerDirectives::UPLOAD_PATH:
			if (parseSingleStringDirective(directiveContent, "upload_path", upload_path_) != (int)EReturnValues::SUCCESS)
				return (int)EReturnValues::FAILURE_NONFATAL;
			break;
		default:
			std::cerr << "Config file error: no known directive '"
					  << directiveName << "' in server context.\n";
			return (int)EReturnValues::FAILURE_FATAL;
	}
	return (int)EReturnValues::SUCCESS;
}

/** Takes the remains from a config file read for the previous server and stores
 * the contents in the current server. The remains should be formatted as one line
 * containing "server {" and one line containing a directive.
 */
int ServerConfig::handleRemains(std::string remainder)
{
	remainder = ft::trim(remainder, " \n\t\r\v\f");
	std::istringstream remainStream(remainder);
	std::string        serverStart;
	std::string        directiveLine;

	// get the context line and cut off the { and any whitespaces
	getline(remainStream, serverStart);
	if (serverStart.find('{') != std::string::npos)
		serverStart.erase(serverStart.find('{'));
	serverStart = ft::trim(serverStart, " \n\t\r\v\f");
	if (serverStart.compare("server"))
	{
		std::cerr << "Config file error: config does not support context with name '"
				  << serverStart << "' inside location or outside server.\n";
		return (int)EReturnValues::FAILURE_FATAL;
	}
	getline(remainStream, directiveLine);
	directiveLine = ft::trim(directiveLine, " \n\t\r\v\f");

	// std::cout << "server start: " << serverStart
	// 			<< "directive line: " << directiveLine << "\n";

	if (parseLine(directiveLine))
		return (int)EReturnValues::FAILURE_NONFATAL;
	return (int)EReturnValues::SUCCESS;
}

/** Parse a server context from the config file. Returns a string of the reads
 * it did after the server ended.
 */
int ServerConfig::parseServer(std::ifstream& configFile, std::string& remainder)
{
	// handle the remainder from the previous server
	if (remainder.length() > 0)
	{
		if (handleRemains(remainder) == (int)EReturnValues::FAILURE_FATAL)
			return (int)EReturnValues::FAILURE_FATAL;
	}

	// keep reading until:
	// a: opening bracket found -> meaning go into location parsing
	// b: closing bracket found -> meaning server COMPLETE, go back into configparsing
	std::string serverLine;
	while (true)
	{
		std::getline(configFile, serverLine, ';');
		// std::cout << "line: '" << serverLine << "'\n";
		serverLine = ft::trim(serverLine, " \n\t\r\v\f");
		if (serverLine.find('}') != std::string::npos || !serverLine.length())
		{
			if (count(serverLine.begin(), serverLine.end(), '}') > 1)
			{
				std::cerr << "Config file error: multiple context closing brackets "
						  << "found without opening brackets or (valid) directives.\n";
				return (int)EReturnValues::FAILURE_FATAL;
			}
			remainder = serverLine;
			return (int)EReturnValues::SUCCESS;
		}
		else if (serverLine.find('{') != std::string::npos)
		{
			serverLine = ft::trim(serverLine, " \n\t\r\v\f");
			std::string contextName;
			contextName = serverLine.substr(0, serverLine.find_first_of(" \n\t\r\v\f"));
			// std::cout << "context name: " << contextName << "\n";
			if (!contextName.compare("location"))
			{
				// set up a location object with the correct name
				LocationConfig location;
				if (location.parseLocation(configFile, serverLine) == (int)EReturnValues::FAILURE_FATAL)
					return (int)EReturnValues::FAILURE_FATAL;
				locationVec_.push_back(location);
			}
			else
			{
				std::cerr << "Config file error: config does not support context with name '"
						  << contextName << "' in server.\n";
				return (int)EReturnValues::FAILURE_FATAL;
			}
		}
		else
		{
			if (parseLine(serverLine) == (int)EReturnValues::FAILURE_FATAL)
				return (int)EReturnValues::FAILURE_FATAL; // already prints error message inside
		}
	}
	return (int)EReturnValues::SUCCESS;
	;
}

/** Parses the listen port and returns it as a long long. Returns an
 * error if the input contains non-digits or is negative.
 */
int ServerConfig::parseListenPort(std::string str, int& objListen)
{
	char*     endPtr;
	long long listenPort = std::strtoll(str.c_str(), &endPtr, 10);

	if (*endPtr != 0)
	{
		std::cerr << "Config file error: '" << str
				  << "' is not an acceptable argument for listen.\n";
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	if (listenPort < 0 || listenPort > INT64_MAX) // TODO: decide what we want the max to be
	{
		std::cerr << "Config file error: listen needs to be a positive number below xyz.\n";
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	objListen = (int)listenPort;
	return (int)EReturnValues::SUCCESS;
}

/** For each location within the server, fill out the variables that were not
 * set in the config file by copying those from the server.
 */
int ServerConfig::fillOutLocations(void)
{
	for (unsigned int i = 0; i < locationVec_.size(); i++)
	{
		if (locationVec_[i].completeFromServer(*this) == (int)EReturnValues::FAILURE_FATAL)
			return (int)EReturnValues::FAILURE_FATAL;
	}
	return (int)EReturnValues::SUCCESS;
}

/* Getters */
int ServerConfig::getListen() const
{
	return listen_;
}

const std::vector<std::string>& ServerConfig::getMethods() const
{
	return methods_;
}

std::string ServerConfig::getRoot() const
{
	return root_;
}

std::string ServerConfig::getHostname() const
{
	return hostname_;
}

std::string ServerConfig::getUploadPath() const
{
	return upload_path_;
}

std::string ServerConfig::getIndex() const
{
	return index_;
}

long long ServerConfig::getClientMaxBodySize() const
{
	return client_max_body_size_;
}

bool ServerConfig::getAutoindex() const
{
	return autoindex_;
}

std::map<int, std::string> ServerConfig::getErrorPages() const
{
	return error_pages_;
}

/** Returns the index in locationVec_ of the name given as argument. Returns -1
 * if loc_name is not present as a Location name.
*/
int	ServerConfig::getLocationIndex(std::string loc_name) const
{
	int i = 0;
	for (auto loc : locationVec_)
	{
		if (loc.getName() == loc_name)
			return i;
		i++;
	}
	return -1;
}

std::vector<LocationConfig> ServerConfig::getLocations() const
{
	return locationVec_;
}

/** Debug function to print server content. */
void ServerConfig::printServer(void)
{
	std::cout << "LISTEN: " << listen_ << "\n"
			  << "HOSTNAME: " << hostname_ << "\n"
			  << "ROOT: " << root_ << "\n"
			  << "UPLOAD_PATH: " << upload_path_ << "\n"
			  << "INDEX: " << index_ << "\n"
			  << "MAX BODY SIZE: " << client_max_body_size_ << "\n"
			  << "AUTOINDEX: " << autoindex_ << "\n"
			  << "METHODS: ";

	for (unsigned int i = 0; i < methods_.size(); i++)
		std::cout << methods_[i] << " ";

	std::cout << "\n\n";

	std::cout << "ERROR PAGES:\n";
	for (auto& p : error_pages_)
	{
		std::cout << "error code: " << p.first << " & ";
		std::cout << "page: " << p.second << "\n";
	}

	std::cout << "LOCATIONS:\n";
	for (unsigned int i = 0; i < locationVec_.size(); i++)
	{
		std::cout << "\nNext location\n";
		locationVec_[i].printLocation();
	}
}
