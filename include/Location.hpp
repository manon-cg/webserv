#ifndef LOCATION_HPP
# define LOCATION_HPP

# include <iostream>
# include <vector>

class Location
{
	public:
		void	parseLocation(std::ifstream &configFile, std::string serverLine);
		void	parseLine(std::string locationLine); // diff name from the one in server?
		// or is it okay since theyre both class functions?

		void	printLocation(void);

	private:
		std::string name_; // folder or file for this location

		std::vector<std::string> 	methods_;
		std::string					root_;  // take from server by default
		std::string					upload_path_;  // take from server by default
		std::string					index_; // take from server by default
		long long					client_max_body_size_;  // take from server by default
		bool						autoindex_; // on/off, take from server by default
		// return_!!

};

#endif /* LOCATION_HPP */
