#include "HTTPData.hpp"


HTTPData::HTTPData(Client clientData, std::vector<LocationConfig> locationVec): clientData_(clientData), locationVec_(locationVec)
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

std::string	HTTPData::getUploadPath() const
{
	return uploadPath_;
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

std::vector<LocationConfig>	HTTPData::getLocations() const
{
	return locationVec_;
}

LocationConfig	HTTPData::getLocationOnIndex(int index) const
{
	if (static_cast<unsigned long>(index) < locationVec_.size())
		// this should never even happen lmao
		return locationVec_[0];
	return locationVec_[index];
}