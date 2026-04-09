#include "Client.hpp"
//#include "colors.hpp"

Client::Client(const int fd): fd_(fd)
{
	//std::cout << GREEN << "Standard Client constructor called" << RESET << std::endl;
}

Client::~Client()
{
	//std::cout << RED << "Standard Client destructor called" << RESET << std::endl;
}

int	Client::getFD(void) const
{
	return (fd_);
}

std::string	Client::getRequest(void) const
{
	return (request_);
}

std::string	Client::getResponse(void) const
{
	return (response_);
}

int	Client::addInputToRequest(const std::string input)
{
	request_.append(input);
	return 0;
}

int	Client::addResponse(const std::string output)
{
	response_.append(output);
	return 0;
}

bool	Client::isRequestComplete()
{
	/*	check to see if request_ ends with /r/n/r/n.
	*	return true if complete*/
	if (request_.find("\r\n\r\n") != request_.npos)
		return true;
	return false;
}
