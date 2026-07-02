#include "Client.hpp"
#include "Config.hpp"
#include "logger.hpp"
#include <iostream>
#include <signal.h>
#include <fstream>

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

void Client::parseRequest(int index)
{
    cRequest_ = (HTTPParser(getUnparsedRequest(), index));
    if (!cRequest_->parse())
		return ;
	cRequest_->setLocation(Config::serverVec_[index].getLocations());
}

void Client::executeRequest()
{
	cResponse_.executeRequest(activeDirectory_, cRequest_->getMethod(), *this);
}

void Client::setUpResponse()
{
	cResponse_ = HTTPResponse(cRequest_.value(), clientAddress_);
}

void Client::prepareResponse()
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

void	Client::setUnparsedRequest(std::string request)
{
	unparsed_request_ = request;
}

std::string Client::getUnparsedRequest(void) const
{
	return unparsed_request_;
}

void Client::setErrorResponse(std::string string)
{
	ErrorResponse_ += string;
}

std::string Client::getErrorResponse(void) const
{
	return ErrorResponse_;
}

std::string Client::getResponse(void) const
{
	return cResponse_.getResponse();
}

HTTPParser Client::getcParser(void) const
{
	return cRequest_.value();
}

bool Client::getcParserHasValue(void) const
{
	return cRequest_.has_value();
}

HTTPResponse Client::getcResponse(void) const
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
	unparsed_request_.append(input, len);
}

void Client::isRequestComplete()
{
	size_t content_length_pos = ft::ciFind(unparsed_request_, "Content-Length:");
	if (content_length_pos == std::string::npos)
	{
		setRequestStatus(ERequestStatus::RECEIVED);
		return ;
	}
	size_t header_size = unparsed_request_.find("\r\n\r\n") + 4;
	size_t content_length;
	try
	{
		content_length = std::stoul(unparsed_request_.substr(content_length_pos + 15));
	}
	catch (std::exception& e)
	{
		logger::info("Invalid content_length header");
		setRequestStatus(ERequestStatus::FATAL);
		return ;
	}
	// if (request_.find("\r\n\r\n", header_size) != std::string::npos || (request_.size() - header_size) == content_length)
	logger::debug("In isRequestComplete finding a content_length of: ", content_length);
	logger::debug("The measured content length is currently ", unparsed_request_.size() - header_size);
	if ((unparsed_request_.size() - header_size) == content_length)
	{
		setRequestStatus(ERequestStatus::RECEIVED);
	}
	else if ((unparsed_request_.size() - header_size) > content_length)
	{
		logger::info("Request body is larger than its Content-Length indicates, or Content-Length is illegaly high.");
		setRequestStatus(ERequestStatus::FATAL);
		return ;
	}
}

// TODO: move to client.cpp if serious
/** Store the content of the page listed in the config file as corresponding
 * to the status code in body_. Return true if done successfully, false if
 * there was no page listed or if the file doesn't exist/open.
 */
bool Client::grabConfigDefinedPage(EHTTPStatusCode code, std::string& body, std::string& content_type)
{
	std::map<int, std::string> error_pages_;
	logger::debug("currently checking to see if there's pre-defined pages");

	if (cRequest_.has_value() && cRequest_.value().getValidLocation())
	{
		logger::debug("Parser exists & has a location\n");
		error_pages_ = cRequest_.value().getLocation().getErrorPages();
	}
	else
	{
		logger::debug("Parser doesnt exist\n");
		std::cerr << "Server index rn: " << server_idx_ << "\n";
		// auto servertest = Config::serverVec_[serverFD_];
		error_pages_ = Config::serverVec_[server_idx_].getErrorPages();
	}
	auto it = error_pages_.find((int)code);
	if (it != error_pages_.end())
	{
		std::filesystem::path page_path = it->second;
		if (page_path.c_str()[0] == '/') page_path = std::filesystem::relative(page_path, "/");

		std::string extension = page_path.extension();
		content_type = ft::getContentTypeFromExtension(extension).value_or("invalid");
		if (content_type == "invalid")
		{
			logger::info("Found an error page set in config, but its extension is invalid: ", page_path);
			return false;
		}
		if (!std::filesystem::exists(page_path))
		{
			logger::info("Found an error page set in config, but unable to find that page: ", page_path);
			return false;
		}
		std::ifstream page_file;
		page_file.open(page_path);
		if (page_file.fail())
		{
			logger::info("Found an error page set in config, but unable to open that page: ", page_path);
			return false;
		}
		std::string line;
		while (std::getline(page_file, line)) body += line += "\n";
		return true;
	}
	return false;
}

void Client::setStatusIdle()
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

std::string Client::getChunkedRequest() const
{
	return requestChunked_.request_;
}

int Client::getChunkedOffset() const
{
	return requestChunked_.offset_;
}

void Client::setChunkedOffset(int offset)
{
	requestChunked_.offset_ = offset;
}

void Client::appendToChunkedRequest(const char* chunk, ssize_t bytesread)
{
	requestChunked_.request_.append(chunk, bytesread);
}

void Client::resetChunkedRequest()
{
    requestChunked_.offset_ = {};
    requestChunked_.request_ = {};
}

void Client::addChunk(std::string chunk)
{
	requestChunked_.request_ += chunk;
}

ERequestStatus Client::getRequestStatus(void) const
{
	return reqStatus_;
}

void Client::setRequestStatus(ERequestStatus status)
{
	reqStatus_ = status;
	logger::trace("Request marked as: ", toString(reqStatus_));
}

void Client::resetRequest(void)
{
	unparsed_request_.clear();
	cRequest_ = HTTPParser();
	setRequestStatus(ERequestStatus::PENDING);
}

void Client::resetResponse(void)
{
	cResponse_ = HTTPResponse();
}

void    Client::setServerIndex(int index)
{
    server_idx_ = index;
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

pid_t Client::getPid() const
{
	return cgi_->cgi_pid_;
}

void Client::configureCgi(int fd, pid_t pid, std::chrono::steady_clock::time_point start_time)
{
	cgi_ = CGIProcess(fd, pid, start_time, "");
}

void Client::resetCGI(void)
{
	if (hasCGIRunning())
	{
		shutdownCGI();
		cgi_.reset();
	}
}

bool Client::hasCGIRunning(void) const
{
	return cgi_.has_value();
}

void Client::appendCGIResponse(char* data)
{
	cgi_->cgiResponse_ += data;
}

std::string Client::getCGIResponse(void) const
{
	return cgi_->cgiResponse_;
}

void Client::shutdownCGI(void)
{
	if (hasCGIRunning())
	{
		kill(cgi_->cgi_pid_, SIGTERM);
		//close(cgi_->cgi_fd_); removed for now
	}
}

