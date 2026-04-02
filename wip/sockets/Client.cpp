#include "Client.hpp"
#include "colors.hpp"

Client::Client(std::string name, int grade)
{
	//std::cout << GREEN << "Standard Client constructor called" << RESET << std::endl;
}

Client::Client(const Client& other)
{
	//std::cout << GREEN << "Standard Client copy constructor called" << RESET << std::endl;
}

Client	&Client::operator=(const Client& other)
{
	if (this == &other)
		return (*this);
	//std::cout << "Copy assignment operator for Client called" << std::endl;
	return (*this);
}

Client::~Client()
{
	//std::cout << RED << "Standard Client destructor called" << RESET << std::endl;
}