#include "HTTPData.hpp"


HTTPData::HTTPData(Client clientData, std::vector<Location> locationVec): clientData_(clientData), locationVec_(locationVec)
{

}

std::string	HTTPData::getRequest() const
{
	return requestString_;
}

std::string	HTTPData::getHostname() const
{
	return hostname_;
}

std::string	HTTPData::getRoot() const
{
	return root_;
}

std::string	HTTPData::getUploadpath() const
{
	return uploadPath_
}

ERequestStatus	HTTPData::getStatus() const
{
	return status_;
}

int	HTTPData::getURILimit() const
{
	return URILimit_;
}

int	HTTPData::getFieldlineLimit() const
{
	return fieldlineLimit_;
}

int	HTTPData::getBodyLimit() const
{
	return bodyLimit_;
}

std::vector<Location>	HTTPData::getLocations() const
{
	return locationVec_;
}

Location	HTTPData::getLocationOnIndex(int index) const
{
	if (index < locationVec_.size())
		// this should never even happen lmao
		return locationVec_[0];
	return locationVec_[index];
}