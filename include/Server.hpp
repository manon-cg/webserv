#ifndef SERVER_HPP
# define SERVER_HPP

# include <iostream>
# include <vector>
# include "Location.hpp"

class Server
{
	public:
		// OCF items

		// getters & setters

	private:
		int locationCount; // number of location{} => just for debugging
		// ^^ eventually vector length should be fine for this
		std::vector<Location> 		locationVec_;
		std::vector<std::string> 	methods_; // could be enum instead of str (e_method in httprequest.hpp)
		int							listen_; // eg 8080
		std::string 				hostname_; 	// eg localhost;
		std::string					root_; // eg /tmp/www
		std::string					upload_path_; // eg /upload;
		std::string					index_; // index.html by default
		long						client_max_body_size;
		bool						autoindex_; // on/off, off by default

		/* response codes? harder to handle. sort of a map but there's multiple keys
		for each item. */

};

#endif /* SERVER_HPP */
