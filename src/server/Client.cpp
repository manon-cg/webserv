#include "Client.hpp"
#include "Config.hpp"
#include <iostream>
#include <signal.h>
#include "logger.hpp"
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

void    Client::parseRequest(int index)
{
    cRequest_ = (HTTPParser(getRequest(), index));
    auto status = cRequest_.parse();
    if (!status.has_value())
		return ; // add error return, because that's just the nice thing to do
	cRequest_.setLocation(Config::serverVec_[index].getLocations());
}

// void Client::parseRequest(Server& serverInfo)
// {
//  cRequest_ = HTTPParser(*this, serverInfo);
//  auto status = cRequest_.parse();
//  if (!status.has_value())
//      return ; // add error return, because that's just the nice thing to do
//  cRequest_.setLocation(serverInfo.getLocations());
// }

void	Client::executeRequest()
{
	cResponse_.executeRequest(activeDirectory_, cRequest_.getMethod(), *this);
}

void	Client::setUpResponse()
{
	cResponse_ = HTTPResponse(&cRequest_, clientAddress_);
}

void    Client::prepareResponse()
{
	// cResponse_ = HTTPResponse(&cRequest_, clientAddress_);
	cResponse_.buildResponse(*this);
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

bool    Client::getServerError(void) const
{
    return server_error_;
}

void    Client::setServerError(bool err)
{
    server_error_ = err;
}

// void    Client::setParser(HTTPParser* parser)
// {
//     cRequest_ = parser;
// }

// void Client::setExecute(HTTPExecute execute)
// {
//  cExecute_ = execute;
// }

// void    Client::setResponse(HTTPResponse* response)
// {
// 	cResponse_ = *response;
// }

// HTTPExecute  Client::getExecute(void) const
// {
//  return cExecute_;
// }

std::string Client::getRequest(void) const
{
    return request_;
}

std::string Client::getResponse(void) const
{
    return cResponse_.getResponse();
}

HTTPParser	Client::getcParser(void) const
{
    return cRequest_;
}

HTTPResponse	Client::getcResponse(void) const
{
    return cResponse_;
}

std::string Client::getCurrentDirectory(void) const
{
    return activeDirectory_;
}

int Client::getResponseLength(void) const
{
    return (cResponse_.getResponse().length());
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
	logger::info("Request start");
	logger::trace("\n", request_);
	logger::info("Request end");
    if (request_.find("\r\n\r\n") != request_.npos) return true;
    return false;
}

void    Client::setStatusIdle()
{
    status_ = EClientStatus::IDLE;
}

void    Client::setStatusRecieving()
{
    status_ = EClientStatus::RECIEVING;
}

void    Client::setStatusProcessing()
{
    status_ = EClientStatus::PROCESSING;
}

void    Client::setStatusSending()
{
    status_ = EClientStatus::SENDING;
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
	logger::trace("Setting response status to: ", toString(status));
	repStatus_ = status;
}

void Client::resetRequest(void)
{
	request_.clear();
	cRequest_ = HTTPParser();
	setRequestStatus(ERequestStatus::INCOMPLETE);
}

// void Client::resetExecute(void)
// {
//  cExecute_ = HTTPExecute();
// }


void    Client::resetResponse(void)
{
	response_.clear();
	cResponse_ = HTTPResponse();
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

int Client::getCgiFD() const
{
    return cgi_->cgi_fd_;
}

pid_t   Client::getPid() const
{
    return cgi_->cgi_pid_;
}

void    Client::configureCgi(int fd, pid_t pid, std::chrono::steady_clock::time_point start_time)
{
    cgi_ = CGIProcess(fd, pid, start_time, "");
}

void    Client::resetCGI(void)
{
    if (hasCGIRunning())
    {
        shutdownCGI();
        cgi_.reset();
    }
}

bool    Client::hasCGIRunning(void) const
{
    return cgi_.has_value();
}

void    Client::appendCGIResponse(std::string data)
{
    cgi_->cgiResponse_ += data;
}

std::string Client::getCGIResponse(void) const
{
    return cgi_->cgiResponse_;
}

void    Client::shutdownCGI(void)
{
    if (hasCGIRunning())
        kill(cgi_->cgi_pid_, SIGTERM);
}