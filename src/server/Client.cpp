#include "Client.hpp"
#include <iostream>

//#include "colors.hpp"

Client::Client(const int fd, int serverFD, std::string rootDir) :
	serverFD_(serverFD),
	fd_(fd),
	activeDirectory_(rootDir)
{
	// std::cout << GREEN << "Standard Client constructor called" << RESET << std::endl;
	lastActivity_ = std::chrono::steady_clock::now();
}

Client::~Client()
{
	// std::cout << RED << "Standard Client destructor called" << RESET << std::endl;
}

int Client::getFD(void) const
{
	return fd_;
}

int Client::getServerFD(void) const
{
	return serverFD_;
}

std::string Client::getClientAddress(void) const
{
	return clientAddress_;
}

int Client::getClientPort(void) const
{
	return clientPort_;
}

std::string Client::getRequest(void) const
{
	return request_;
}

std::string Client::getResponse(void) const
{
	return response_;
}

std::string Client::getCurrentDirectory(void) const
{
	return activeDirectory_;
}

int Client::getResponseLength(void) const
{
	return (response_.length());
}

void Client::setServerFD(int newserverfd)
{
	serverFD_ = newserverfd;
}

void Client::setClientAddress(std::string address)
{
	clientAddress_ = address;
}

void Client::setClientPort(int port)
{
	clientPort_ = port;
}

int Client::addInputToRequest(const std::string input)
{
	request_.append(input);
	return 0;
}

int Client::addResponse(const std::string output)
{
	response_.append(output);
	return 0;
}

bool Client::isRequestComplete() const
{
	std::cout << request_ << std::endl;
	if (request_.find("\r\n\r\n") != request_.npos) return true;
	return false;
}

void Client::setStatusDefault()
{
	status_ = EClientStatus::LISTENING;
}

void Client::setStatusPending()
{
	status_ = EClientStatus::PENDING;
}

void Client::setStatusWorking()
{
	status_ = EClientStatus::WORKING;
}

EClientStatus Client::getClientStatus() const
{
	return status_;
}

bool Client::isCurrentDirectoryADirectory(std::string dir) const
{
	return std::filesystem::is_directory(dir);
}

ERequestStatus Client::getRequestStatus(void) const
{
	return reqStatus_;
}

ERequestStatus Client::getResponseStatus(void) const
{
	return repStatus_;
}

void Client::setRequestStatus(ERequestStatus status)
{
	reqStatus_ = status;
}

void Client::setResponseStatus(ERequestStatus status)
{
	repStatus_ = status;
}

void Client::resetRequest(void)
{
	request_.clear();
	// cRequest_ = HTTPParser(*this, );
	setRequestStatus(ERequestStatus::INCOMPLETE);
}

void Client::resetResponse(void)
{
	response_.clear();
	// cResponse_ = HTTPResponse(cRequest_, *this);
	setResponseStatus(ERequestStatus::INCOMPLETE);
}

void Client::updateLastActivity()
{
	lastActivity_ = std::chrono::steady_clock::now();
}

bool Client::hasTimedOut(int timeout_seconds) const
{
	auto now = std::chrono::steady_clock::now();
	auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - lastActivity_).count();
	return elapsed > timeout_seconds;
}
