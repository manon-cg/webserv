#include <string>
#include <iostream>
#include <dirent.h>
#include <sys/types.h>

#include "colors.hpp"

/** Generate a HTML page containing an index page for the folder in folderName.
 * Currently prints that page, eventually the page should probably be a string
 * stored in a response body_ variable.
*/
void	generateAutoIndex(std::string folderName)
{
	std::cout << "generating autoindex for: " << folderName << "\n";
	
	std::string pageContent = "<!DOCTYPE html>\n<html>\n<body>\n";
	pageContent += "<h1>Autoindex " + folderName + "</h1>\n<p>\n<ul>\n";

	// open folder
	// returns a pointer to the first item in the directory with name
	DIR *dir;
	dir = opendir(folderName.c_str());
	// fail handler!!

	// keeps reading and storing in dirstruct, then storing the name in pageContent
	while (1)
	{
		struct dirent *dirstruct = readdir(dir);
		if (!dirstruct)
			break ;
		pageContent += "<li>";
		pageContent += dirstruct->d_name;
		pageContent += "</li>\n";
	}

	// free dir created by opendir() -> free() is not in allowed functions
	closedir(dir);
				
	pageContent += "</ul>\n</p>\n</body>\n</html>\n";

	std::cout << BRIGHT_YELLOW "AUTOINDEX:\n" RESET;
	std::cout << pageContent;
	std::cout << BRIGHT_YELLOW "---------\nEND AUTOINDEX:\n" RESET;

	return ; // success
}