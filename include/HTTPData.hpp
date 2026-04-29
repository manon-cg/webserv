#ifndef HTTPData_HPP
# define HTTPData_HPP

# include <iostream>
# include <vector>
# include <expected>
# include "Client.hpp"
# include "enum_utils.hpp"
# include "LocationConfig.hpp"


//deprecated. Kept around for now, in case we need it
class HTTPData
{
	private:
		Client					clientData_;
		std::string				hostname_;
		std::string				root_;
		std::string				uploadPath_;
		std::string				requestString_;	// the (partial)request string
		ERequestStatus			status_ {ERequestStatus::INCOMPLETE};
		int						URILimit_ {2048};
		int						fieldlineLimit_ {120};
		int						bodyLimit_ {1000};
		std::vector<LocationConfig>	locationVec_;
	public:
		HTTPData(Client clientData, std::vector<LocationConfig> locationVec);
		std::string				getRequest() const;
		std::string				getHostname() const;
		std::string				getRoot() const;
		std::string				getUploadPath() const;
		ERequestStatus			getStatus() const;
		int						getURILimit() const;
		int						getFieldlineLimit() const;
		int						getBodyLimit() const;
		std::vector<LocationConfig>	getLocations() const;
		LocationConfig				getLocationOnIndex(int index) const;

};

#endif