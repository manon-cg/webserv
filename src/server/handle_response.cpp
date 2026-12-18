#include "response_utils.hpp"
#include "epoll_utils.hpp"
#include "logger.hpp"

static void fasttrackErrorPageGeneration(Client& activeClient, EHTTPStatusCode code)
{
	std::string body;
	std::string content_type;

	std::string response = "HTTP/1.1 " + toString(code) + "\r\n";
	if (activeClient.grabConfigDefinedPage(code, body, content_type))
	{
		logger::debug("Grabbed a pre-defined error page\n");
		logger::debug("Body:", body);
		response += "Content-Type: " + content_type + "\r\n";
	}
	else
	{
		body = ft::buildGenericErrorPage(code, "");
		response += "Content-Type: text/html\r\n";
	}
	response += "Content-Length: " + std::to_string(body.size()) + "\r\n";
	response += "\r\n";
	if (!activeClient.getcParserHasValue() || activeClient.getcParser().getMethod() != EMethod::HEAD) response += body;
	activeClient.setErrorResponse(response);
}

void	handleEpollErrors(Client& activeClient, int epoll_fd, EHTTPStatusCode code, EClientStatus status)
{
	fasttrackErrorPageGeneration(activeClient, code);
	activeClient.setClientStatus(status);
	toggleEventOut(epoll_fd, activeClient.getFD());
}

void	sendResponse(Client& activeClient, int active_fd, int epoll_fd)
{
	ssize_t written = 0;
	if (activeClient.getClientStatus() == EClientStatus::FATAL)
		written = write(active_fd, activeClient.getErrorResponse().c_str(), activeClient.getErrorResponse().size());
	else
		written = write(active_fd, activeClient.getResponse().c_str(), activeClient.getResponseLength());
	if (written < 0)
	{
		logger::error("failed to write to given FD.");
		return ;
	}
	if (written == 0)
	{
		logger::info("no data written to fd");
		return ;
	}
	activeClient.resetRequest();
	activeClient.resetResponse();
	logger::trace("Response sent, resetting fd");
	activeClient.setStatusIdle();
	toggleEventIn(epoll_fd, active_fd);
}
