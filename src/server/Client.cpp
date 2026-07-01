#include "Client.hpp"
#include "Config.hpp"
#include <iostream>
#include <signal.h>
#include "logger.hpp"
//#include "colors.hpp"

Client::Client(const int fd, int serverFD, std::string root_directory) :
    serverFD_(serverFD),
    fd_(fd),
    activeDirectory_(root_directory)
{
    lastActivity_ = std::chrono::steady_clock::now();
}

Client::~Client()
{

}

void    Client::parseRequest(int index)
{
    cRequest_ = (HTTPParser(getRequest(), index));
    if (!cRequest_.parse())
		return ;
	cRequest_.setLocation(Config::serverVec_[index].getLocations());
}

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

std::string Client::getRequest(void) const
{
    return request_;
}

void Client::setErrorResponse(std::string string)
{
    ErrorResponse_ += string;
}

std::string	Client::getErrorResponse(void) const
{
    return ErrorResponse_;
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

void Client::isRequestComplete() // make this a void?
{
	logger::info("Request start");
	logger::trace("\n", request_);
	logger::info("Request end");
	size_t content_length_pos = request_.find("Content-Length");
	if (content_length_pos == std::string::npos)
	{
		setRequestStatus(ERequestStatus::RECEIVED);
		return ;
	}
	size_t	header_size = request_.find("\r\n\r\n") + 4;
	size_t content_length = std::stoul(request_.substr(content_length_pos + 16));
	//if (request_.find("\r\n\r\n", header_size) != std::string::npos || (request_.size() - header_size) == content_length)
    logger::debug("In isRequestComplete finding a content_length of: ", content_length);
	if ((request_.size() - header_size) == content_length)
	{
		setRequestStatus(ERequestStatus::RECEIVED);
	}
	else if ((request_.size() - header_size) > content_length)
	{
		std::cerr << "request body exceeds size?" << std::endl;
		setRequestStatus(ERequestStatus::FATAL);
	}
}

void    Client::setStatusIdle()
{
    status_ = EClientStatus::IDLE;
}

void	Client::setClientStatus(EClientStatus status)
{
	status_ = status;
}

EClientStatus Client::getClientStatus() const
{
    return status_;
}

bool Client::isCurrentDirectoryADirectory(std::string dir) const
{
    return std::filesystem::is_directory(dir);
}

std::string	Client::getChunkedRequest() const
{
	return requestChunked_.request_;
}

int	Client::getChunkedOffset() const
{
	return requestChunked_.offset_;
}

void	Client::setChunkedOffset(int offset)
{
	requestChunked_.offset_ = offset;
}
void	Client::appendToChunkedRequest(std::string chunk)
{
	requestChunked_.request_ += chunk;
}

void	Client::resetChunkedRequest()
{
    requestChunked_.offset_ = {};
    requestChunked_.request_ = {};
}

void	Client::addChunk(std::string chunk)
{
	logger::debug("Now trying to add chunk to requestChunked_.request_");
    logger::debug("Current request_: ", requestChunked_.request_);
    requestChunked_.request_  += chunk;
}

ERequestStatus Client::getRequestStatus(void) const
{
    return reqStatus_;
}

void Client::setRequestStatus(ERequestStatus status)
{
	logger::trace("Request marked as: ", toString(status));
    reqStatus_ = status;
    logger::debug("Request has been marked as ", (int)status);
}

void Client::resetRequest(void)
{
	request_.clear();
	cRequest_ = HTTPParser();
	setRequestStatus(ERequestStatus::PENDING);
}

void    Client::resetResponse(void)
{
	//response_.clear();
	cResponse_ = HTTPResponse();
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