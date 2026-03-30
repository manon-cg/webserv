#include "../include/Config.hpp"

#include <iostream>
#include <fstream>

/** Return error codes?? */
void	Config::parseConfig(std::ifstream &configFile)
{
	std::string configLine;
	std::getline(configFile, configLine);
	std::cout << "line: " << configLine << "\n";

	/**Basic planning: 
	 * > store the word(s) before {}
	 * > if that word is not server, kill. -> unless we want to accept location only?
	 * > this would also forbid 'user', which idk if we wanna do
	 * > then in that context, go into parse server -> when done add that server to the serverVec
	 * if in there is a location{}, we move into parseLocation instead
	*/

	return ;
}
