#include "../include/Location.hpp"
#include <iostream>
#include <string>
#include <fstream> // for getline()

void	Location::parseLocation(std::ifstream &configFile)
{
	std::string locLine;

	std::getline(configFile, locLine, '}');
	return ;

}
