#include "../include/Location.hpp"
#include "../include/config_parsing.hpp"
#include "../include/utils_manon.hpp"
#include <iostream>
#include <string>
#include <fstream> // for getline()
#include <sstream> // for stringstream
#include <set>
#include <algorithm> // for count;

/** Directives allowed in location {}. Differs from server by disallowing 
 * hostname and listen, and allowing return.
 */
std::set<std::string> directivesLoc = {"allow_methods", "autoindex",
	"client_max_body_size", "error_page", "index", "return", "root",
	"upload_path"};

/** Parse one line from the server context by splitting into directive name and
 * content, finding if the directive is in the set of server directives, and
 * using a switch case to store the item correctly.
 */
int	Location::parseLine(std::string locationLine)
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
	auto	it = directivesLoc.find(directiveName); // make case insensitve? decide later.
	int		dirIndex = std::distance(directivesLoc.begin(), it);
	// std::cout << "INDEX: " << dirIndex << "\n";
	trimSpace(directiveContent);

	// parse the specific line found and store it in the directive variable.
	try
	{
		switch ((ELocationDirectives)dirIndex) // this seems to work!
		{
			case ELocationDirectives::ALLOW_METHODS:
				// std::cout << "allow_methods handling here!\n";
				methods_ = parseAllowMethods(directiveContent);
				isDirDefined_[ELocationDirectives::ALLOW_METHODS] = true;
				break ;
			case ELocationDirectives::AUTOINDEX:
				// std::cout << "autoindex found !\n";
				autoindex_ = parseAutoIndex(directiveContent);
				isDirDefined_[ELocationDirectives::AUTOINDEX] = true;
				break ;
			case ELocationDirectives::CLIENT_MAX_BODY_SIZE:
				// std::cout << "maxbody found !\n";
				client_max_body_size_ = parseMaxSize(directiveContent);
				isDirDefined_[ELocationDirectives::CLIENT_MAX_BODY_SIZE] = true;
				break ;
			case ELocationDirectives::ERROR_PAGE:
				// std::cout << "error_page handling here!\n";
				parseErrorPages(directiveContent, error_pages_);
				isDirDefined_[ELocationDirectives::ERROR_PAGE] = true;
				break ;
			case ELocationDirectives::INDEX:
				// std::cout << "index found !\n";
				index_ = parseSingleStringDirectiveLocation(directiveContent, ELocationDirectives::INDEX);
				isDirDefined_[ELocationDirectives::INDEX] = true;
				break ;
			case ELocationDirectives::RETURN:
				// std::cout << "return found !\n";
				return_ = parseReturn(directiveContent);
				isDirDefined_[ELocationDirectives::RETURN] = true;
				break ;
			case ELocationDirectives::ROOT:
				// std::cout << "root found !\n";
				root_ = parseSingleStringDirectiveLocation(directiveContent, ELocationDirectives::ROOT);
				isDirDefined_[ELocationDirectives::ROOT] = true;
				break ;
			case ELocationDirectives::UPLOAD_PATH:
				// std::cout << "upload found !\n";
				upload_path_ = parseSingleStringDirectiveLocation(directiveContent, ELocationDirectives::UPLOAD_PATH);
				isDirDefined_[ELocationDirectives::AUTOINDEX] = true;
				break ;
			default:
				std::string errMsg = "Config file error: no known directive " +
					directiveName + " in location context.\n";
				throw invalidDirective(errMsg);
		}
	}
	// if the directive itself doesn't exist, exit parsing. if it's just an invalid
	// argument for a known directive, keep going.
	catch (invalidDirective& e)
	{
		std::cerr << e.what() << '\n';
		return 1;
	}
	catch (invalidDirContent& e)
	{
		std::cerr << e.what() << '\n';
	}
	return 0;
}

/** Parse location context and store info in location object. serverLine variable
 * is the leftovers from reading done by the server context.
 */
int	Location::parseLocation(std::ifstream &configFile, std::string serverLine)
{
	std::istringstream remainder(serverLine);
	std::string skip;
	remainder >> skip >> name_ >> skip;
	if (!name_.compare("{"))
		throw invalidContext("Config file error: location contexts need a name.");

	std::string directive;
	std::getline(remainder, directive); // this just gets a newline, gotta be a cleaner way
	std::getline(remainder, directive);
	trimSpace(directive);
	// error handling options: check if delim == '{'
	
	if (parseLine(directive))
		return 1;

	std::string fullLocation;
	std::getline(configFile, fullLocation, '}');

	// std::cout << "FULL LOCATION: \n" << fullLocation << "\n";

	int count = std::count(fullLocation.begin(), fullLocation.end(), ';');
	std::istringstream locationStream(fullLocation);
	for (int i = 0; i < count; i++)
	{
		getline(locationStream, directive, ';');
		trimSpace(directive);
		if (parseLine(directive))
			return 1;
	}
	return 0;
}

/** Constructor, for initializing the isDirDefined map. */
Location::Location(void)
{
	for (int i = 0; i < 8; i++) // change 8 if we add more location directives!
	{
		isDirDefined_.emplace((ELocationDirectives)i, false);
	}
}

/** Debug function for printing location content more easily. */
void	Location::printLocation(void)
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
	std::cout << "\n";
	std::cout << "RETURN: " << return_.first << " with URL: " << return_.second << "\n";

	std::cout << "ERROR PAGES:\n";
	for (auto& p : error_pages_)
	{
		std::cout << "error code: " << p.first << " & ";
		std::cout << "page: " << p.second << "\n";
	}

	std::cout << "Is defined check:\n";
	for (auto&p : isDirDefined_)
	{
		std::cout << "directive: " << (int)p.first << ": ";
		std::cout << p.second << "\n";
	}

	// not printed :cgi
}
