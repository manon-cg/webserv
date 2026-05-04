#include "config_parsing.hpp"
#include "utils_manon.hpp"
#include <stdexcept>
#include <iostream> // for testing
#include <sstream> // for stringstream
#include <map>
#include <cmath> // for pow()

/** Parse the content string attached to the autoindex directive. If it's 'on', 
 * return true, if it's 'off' return false, and anything else returns an error.
 */
int parseAutoIndex(std::string str, bool &objAutoIndex)
{
	if (!str.compare("on"))
		objAutoIndex = true;
	else if (!str.compare("off"))
		objAutoIndex = false;
	else
	{
		std::cerr << "Config file error: '" << str
		          << "' is not an acceptable argument for autoindex.\n";
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	return (int)EReturnValues::SUCCESS;
}

/** Parses the client_max_body_size and returns it as a long long. Returns an
 * error if the input contains non-digits other than the allowed units, or is negative.
 */
int parseMaxSize(std::string str, long long &objMaxSize)
{
	char *endPtr;
	long long maxSize = std::strtoll(str.c_str(), &endPtr, 10);

	if (*endPtr != 0)
	{
		// std::cout << "endptr: '" << endPtr << "'\n";
		// std::cout << "maxsize: '" << maxSize << "'\n";
		std::string unit = endPtr;
		trimSpace(unit);
		// check if it's valid
		if (!unit.compare("MB"))
			maxSize = maxSize * pow(10, 6);
		else if (!unit.compare("kB"))
			maxSize = maxSize * pow(10, 3);
		else if (!unit.compare("MiB") || !unit.compare("M"))
			maxSize = maxSize * pow(2, 20);
		else if (!unit.compare("KiB") || !unit.compare("K"))
			maxSize = maxSize * pow(2, 10);
		else
		{
			std::cerr << "Config file error: '" << str
					<< "' is not an acceptable argument for client_max_body_size.\n";
			return (int)EReturnValues::FAILURE_NONFATAL;
		}
	}

	// TODO: add a max max_size if we want
	if (maxSize < 0)
	{
		std::cerr << "Config file error: client_max_body_size needs to be "
		          << "a positive number below [xyz].\n";
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	objMaxSize = maxSize;
	return (int)EReturnValues::SUCCESS;
}

/** Parse the content string attached to the allow_methods directive. Adds each
 * valid method string to a vector, and returns that vector. If an invalid
 * method is included, the function returns an error.
 */
int parseAllowMethods(std::string str, std::vector<std::string> &objMethods)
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
			std::cerr << currentMethod << " is not an allowed method.";
			return (int)EReturnValues::FAILURE_NONFATAL;		
		}
	}
	objMethods = methods;
	return (int)EReturnValues::SUCCESS;
}

/** Parse the content string attached to the allow_methods directive. Adds each
 * valid method string to a vector, and returns that vector. If an invalid
 * method is included, the function returns an error.
 */
int parseCGI(std::string str, std::vector<std::string> &objCgiTypes)
{
	std::vector<std::string> cgiTypes;

	// std::cout << "examining method str: '" << str << "'.\n";
	std::istringstream strStream(str);

	std::string currentCgi;
	while (strStream >> currentCgi)
	{
		// if the method is valid, it is added to the vector
		// if not, throw an error -> currently destroys all valid methods as well
		// also currently allows duplicates; would be an easy check to add, 
		// but idk if we need to since it probably also doesn't hurt us
		if (!currentCgi.compare(".py") || !currentCgi.compare(".php"))
			cgiTypes.push_back(currentCgi);
		else
		{
			std::cerr << currentCgi << " is not an allowed CGI type.";
			return (int)EReturnValues::FAILURE_NONFATAL;		
		}
	}
	objCgiTypes = cgiTypes;
	return (int)EReturnValues::SUCCESS;
}

/** Parse error pages. Should be in a format of one or multiple error codes
 * (int), followed by a single string with the page location. Will be stored
 * with each error code as a key in the map and the location as the value.
 * If people try to include non-ints, anything after that won't be added. If they
 * try to include out of range ints, we will keep looking for valid ints after
 * that.
 */
int	parseErrorPages(std::string str, std::map<int, std::string> &currentMap)
{
	int finalIndex = str.find_last_of(" \n\t\r\v\f") + 1;
	// std::cout << "string: '" << str << "'\nfinal index: " << finalIndex << "\n";
	std::string page = str.substr(finalIndex);
	std::string codes = str.substr(0, finalIndex);
	trimSpace(codes);
	// std::cout << "page: '" << page << "'\n";
	// std::cout << "codes: '" << codes << "'\n";
	std::istringstream codeStream(codes);
	int codeInt;
	while (codeStream >> codeInt)
	{
		// std::cout << "int: " << codeInt << "\n";
		if (codeInt >= 100 && codeInt < 600)
			currentMap.emplace(codeInt, page);
		else
		{
			std::cerr << "Config file error: "
			          << "Make sure to only include valid ints in the 100, 200, 300,"
				      << " 400 and 500 ranges for the error pages.\n";
		}
	}
	if (!codeInt)
	{
		std::cerr << "Config file error: "
		          << "Make sure to only include valid ints in the 100, 200, 300,"
				  << " 400 and 500 ranges for the error pages.\n";
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	return (int)EReturnValues::SUCCESS;		
}
