#ifndef LOCATION_HPP
# define LOCATION_HPP

# include <iostream>
# include <vector>


// std::vector<std::string> directivesLoc = {"root", "error_page",
// "upload_path", "index", "client_max_body_size", "autoindex", "allow_methods", "return"};

class Location
{
	public:
		void	parseLocation(std::ifstream &configFile, std::string serverLine);
	private:
		// std::vector<std::string> methods_; // could be enum instead of str
		std::string name_; // folder or file for this location

		// std::string content_; // remove later

};

#endif /* LOCATION_HPP */
