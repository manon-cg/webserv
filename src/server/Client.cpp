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
    // std::cout << GREEN << "Standard Client constructor called" << RESET << std::endl;
    lastActivity_ = std::chrono::steady_clock::now();
	// breakItOnPurpose();
}

Client::~Client()
{
    // std::cout << RED << "Standard Client destructor called" << RESET << std::endl;
}

void    Client::parseRequest(int index)
{
    cRequest_ = (HTTPParser(getRequest(), index));
	logger::info("Parse Request Start");
    if (!cRequest_->parse())
    {
		logger::info("Parse Request End");
        logger::debug("Failed to parse.");
        return ; // add error return, because that's just the nice thing to do
    }
	logger::info("Parse Request End");
    logger::debug("Setting location.");
	cRequest_->setLocation(Config::serverVec_[index].getLocations());
    logger::debug("Done setting location.");
}

void	Client::executeRequest()
{
	cResponse_.executeRequest(activeDirectory_, cRequest_->getMethod(), *this);
}

void	Client::setUpResponse()
{
	cResponse_ = HTTPResponse(cRequest_.value(), clientAddress_);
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

void    Client::setServerIndex(int index)
{
    server_idx_ = index;
}

void Client::setRequest(std::string request)
{
	request_ = request;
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
    return cRequest_.value();
}

bool	Client::getcParserHasValue(void) const
{
    return cRequest_.has_value();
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

void Client::addInputToRequest(const char* input, ssize_t len)
{
    request_.append(input, len);
}

int Client::addResponse(const std::string output)
{
    response_.append(output);
    return 0;
}

bool Client::isRequestComplete() // make this a void?
{
    // return false; // for testing
    // logger::info("Request start");
	// logger::trace("\n", request_);
	// logger::info("Request end");
	size_t content_length_pos = request_.find("Content-Length"); // TODO: this should be case insensitive
	if (content_length_pos == std::string::npos)
	{
		setRequestStatus(ERequestStatus::COMPLETE);
		return true;
	}
	size_t	header_size = request_.find("\r\n\r\n") + 4;
    size_t content_length;
	try
    {
       content_length = std::stoul(request_.substr(content_length_pos + 15));
    }
    catch (std::exception &e)
    {
        logger::info("Invalid content_length header");
        setRequestStatus(ERequestStatus::BAD_REQUEST);
		return true;
    }
    // if (request_.find("\r\n\r\n", header_size) != std::string::npos || (request_.size() - header_size) == content_length)
    logger::debug("In isRequestComplete finding a content_length of: ", content_length);
    logger::debug("The measured content length is currently ", request_.size() - header_size);
    if ((request_.size() - header_size) == content_length)
    {
        setRStatus(EPlaceholder::BODY_RECEIVED);
        setRequestStatus(ERequestStatus::COMPLETE);
        return true;
    }
    else if ((request_.size() - header_size) > content_length || content_length > (size_t)Config::max_max_body_size)
    {
        logger::info("Request body is larger than its Content-Length indicates, or Content-Length is illegaly high.");
        setRequestStatus(ERequestStatus::BAD_REQUEST);
        return true;
    }
	return false;
}

void    Client::setStatusIdle()
{
    status_ = EClientStatus::IDLE;
}

void    Client::setStatusReceiving()
{
    status_ = EClientStatus::RECEIVING;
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
void	Client::appendToChunkedRequest(const char* chunk, ssize_t bytesread)
{
	logger::debug("Appending ", bytesread, " bytes of'\n" BG_CYAN, chunk, RESET "\n'to'\n" BG_BLUE, requestChunked_.request_, RESET "\n'");
	requestChunked_.request_.append(chunk, bytesread);
}

void	Client::resetChunkedRequest()
{
	// if (requestChunked_.has_value())
	// 	requestChunked_.reset();
    requestChunked_.offset_ = {};
    requestChunked_.request_ = {};
}

void	Client::addChunk(std::string chunk)
{
	logger::debug("Now trying to add chunk to requestChunked_.request_");
    logger::debug("Current request_: ", requestChunked_.request_);
    requestChunked_.request_  += chunk;
    logger::debug("After adding, current request_: ", requestChunked_.request_);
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
	logger::trace("Request marked as: ", toString(reqStatus_));
}

void Client::setResponseStatus(ERequestStatus status)
{
	repStatus_ = status;
	logger::trace("Response marked as: ", toString(repStatus_));
}

void	Client::setRStatus(EPlaceholder	status)
{
	//std::cout << "-------------------setting RStatus to: " << (int)status << std::endl;
	RStatus_ = status;
}

EPlaceholder	Client::getRStatus(void) const
{
	return RStatus_;
}

void Client::resetRequest(void)
{
	request_.clear();
	cRequest_ = HTTPParser();
	setRequestStatus(ERequestStatus::INCOMPLETE);
}

void    Client::resetResponse(void)
{
	response_.clear();
	cResponse_ = HTTPResponse();
	setResponseStatus(ERequestStatus::INCOMPLETE);
}

void Client::breakItOnPurpose()
{
	//std::cout << "We going back in time with this one" << std::endl;
	lastActivity_ = std::chrono::steady_clock::now() - std::chrono::seconds(120);
}

void Client::updateLastActivity()
{
	//std::cout << "We going good in time with this one" << std::endl;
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

void    Client::appendCGIResponse(char *data)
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