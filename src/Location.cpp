#include "../include/Location.hpp"
#include <iostream>
#include <string>
#include <fstream> // for getline()
#include <sstream> // for stringstream

/** Parse location context and store info in location object. serverLine variable
 * is the leftovers from reading done by the server context.
 */
void	Location::parseLocation(std::ifstream &configFile, std::string serverLine)
{
	std::cout << "remainders: " << serverLine << "\n";
	std::istringstream remainder(serverLine);

	std::string dirName;
	std::string dirContent;
	char		delim;
	remainder >> name_ >> delim >> dirName >> dirContent;
	// error handling options: check if delim == '{'
	
	/** decide here if i'm just copy-pasting  */

	std::string locLine;
	std::getline(configFile, locLine, '}');

	// std::cout << "THE LOCATION CONTEXT WAS: " << locLine << "\n";
	return ;

}
