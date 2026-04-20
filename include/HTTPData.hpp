#ifndef HTTPData_HPP
# define HTTPData_HPP

# include <iostream>
# include <vector>
# include <expected>
# include "enum_utils.hpp"
# include "Location.hpp"

class HTTPData
{
	private:
		std::string				requestString_;	// the (partial)request string
		ERequestStatus			status_;
		int						URILimit_;
		int						fieldlineLimit_;
		int						bodyLimit_;
		std::vector<Location>	locationVec_;
	public:
	

};

#endif