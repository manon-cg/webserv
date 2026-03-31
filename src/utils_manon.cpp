#include <string>
#include <iostream>

void	trimSpace(std::string &inputStr)
{
	// std::cout << "GOING TO TRIM : '" << inputStr << "'.\n";
	inputStr.erase(inputStr.find_last_not_of(" \n\r\t") + 1);
	// std::cout << "NOW: '" << inputStr << "'.\n";
	inputStr.erase(0, inputStr.find_first_not_of(" \n\r\t"));
	// std::cout << "END: '" << inputStr << "'.\n";
}