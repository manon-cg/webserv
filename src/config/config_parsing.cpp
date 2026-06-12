#include "config_parsing.hpp"
#include "enum_utils.hpp"
#include "ft.hpp"
#include <bits/stdc++.h>
#include <cmath>    // for pow()
#include <iostream> // for testing
#include <map>
#include <sstream> // for stringstream
#include <stdexcept>
#include "logger.hpp"

/** Parse the content string attached to the autoindex directive. Anything other
 * than on or off is not allowed.
 */
int parseAutoIndex(std::string str, bool& objAutoIndex)
{
	if (!str.compare("on"))
		objAutoIndex = true;
	else if (!str.compare("off"))
		objAutoIndex = false;
	else
	{
		logger::error("Autoindex: '", str, "' is an invalid argument");
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	return (int)EReturnValues::SUCCESS;
}

/** Parses the client_max_body_size and stores it as a long long. Returns an
 * error if the input contains non-digits other than the allowed units, or is negative.
 */
int parseMaxSize(std::string str, long long& obj_max_size)
{
	char*     endPtr;
	long long max_size = std::strtoll(str.c_str(), &endPtr, 10);

	if (*endPtr != 0)
	{
		std::string unit = endPtr;
		unit = ft::trim(unit, " \n\t\r\v\f");
		// check if it's valid
		if (!unit.compare("MB"))
			max_size = max_size * pow(10, 6);
		else if (!unit.compare("kB"))
			max_size = max_size * pow(10, 3);
		else if (!unit.compare("MiB") || !unit.compare("M"))
			max_size = max_size * pow(2, 20);
		else if (!unit.compare("KiB") || !unit.compare("K"))
			max_size = max_size * pow(2, 10);
		else
		{
			logger::error("client_max_body_size: '", str, "is an invalid value");
			return (int)EReturnValues::FAILURE_NONFATAL;
		}
	}

	// TODO: add a max max_size if we want
	if (max_size < 0 || max_size > 100'000'000)
	{
		logger::error("client_max_body_size: '", max_size, "' must be between 0 and 100000000");
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	obj_max_size = max_size;
	return (int)EReturnValues::SUCCESS;
}

/** Parse the content string attached to the allow_methods directive. Adds each
 * valid method string to a vector, and stores that vector. If an invalid
 * method is included, the function returns an error and goes back to default.
 * If a duplicate is included, it is ignored.
 */
int parseAllowMethods(std::string str, std::vector<std::string>& objMethods)
{
	std::vector<std::string> methods;

	std::istringstream strStream(str);
	std::string        currentMethod;
	while (strStream >> currentMethod)
	{
		if (std::find(methods.begin(), methods.end(), currentMethod) != methods.end())
			continue;
		if (!currentMethod.compare("GET") || !currentMethod.compare("POST") || !currentMethod.compare("DELETE") || !currentMethod.compare("HEAD"))
			methods.push_back(currentMethod);
		else
		{
			logger::error(currentMethod, " is an invalid method");
			return (int)EReturnValues::FAILURE_NONFATAL;
		}
	}
	objMethods = methods;
	return (int)EReturnValues::SUCCESS;
}

/** Parse error pages. Should be in a format of one or multiple error codes
 * (int), followed by a single string with the page location. Will be stored
 * with each error code as a key in the map and the location as the value.
 * If users try to include non-ints, anything after that won't be added. If they
 * try to include out of range ints, we will keep looking for valid ints after
 * that.
 */
int parseErrorPages(std::string str, std::map<int, std::string>& currentMap)
{
	int finalIndex = str.find_last_of(" \n\t\r\v\f") + 1;
	std::string page = str.substr(finalIndex);
	std::string codes = str.substr(0, finalIndex);
	codes = ft::trim(codes, " \n\t\r\v\f");
	// std::cout << "page: '" << page << "'\n";
	// std::cout << "codes: '" << codes << "'\n";
	std::istringstream codeStream(codes);
	int                codeInt;
	while (codeStream >> codeInt)
	{
		// std::cout << "int: " << codeInt << "\n";
		if (codeInt >= 100 && codeInt < 600)
			currentMap.emplace(codeInt, page);
		else
		{
			logger::error("error_page: '", codeInt, "' is an invalid value");
		}
	}
	if (!codeInt)
	{
		logger::error("error_page: '", codeInt, "' is an invalid value");
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	return (int)EReturnValues::SUCCESS;
}

/** Parse the content string attached to the hostname directive. If the hostname
 * contains spaces, an error is returned saying only one arg is allowed.
 * The relevant directives are: hostname, index, root, upload_path.
 */
int parseSingleStringDirective(std::string str, std::string directive, std::string& dirContent)
{
	if (str.find_first_of(" \n\t\r\v\f") != std::string::npos)
	{
		std::cerr << "Config file error: only one argument allowed for "
				  << directive << ".\n";
		return (int)EReturnValues::FAILURE_NONFATAL;
	}
	dirContent = str;
	return (int)EReturnValues::SUCCESS;
}
