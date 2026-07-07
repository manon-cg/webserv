#include <sys/socket.h>
#include <sys/wait.h>
#include "Client.hpp"
#include "request_utils.hpp"
#include "response_utils.hpp"
#include "logger.hpp"

void	handleChunkedRequest(Client& activeClient, const char* buffer, ssize_t bytesread)
{
	size_t	scan_position;

	if (activeClient.getChunkedOffset() == 0)
	{
		size_t	header_end = activeClient.getChunkedRequest().find("\r\n\r\n");
		scan_position = header_end + 4;
	}
	else
		scan_position = activeClient.getChunkedOffset();
	if (bytesread != 0)
		activeClient.appendToChunkedRequest(buffer, bytesread);
	if (activeClient.getChunkedRequest().find("\r\n0\r\n\r\n", scan_position) != std::string::npos)
	{
		logger::debug("Found CRLF 0 double CRLF in chunked request.");
		activeClient.setRequestStatus(ERequestStatus::RECEIVED);
		activeClient.setUnparsedRequest(activeClient.getChunkedRequest()); // change this with new variable name
		return ;
	}
	size_t current_pos = activeClient.getChunkedRequest().size();
	activeClient.setChunkedOffset(current_pos >= 7 ? current_pos - 7 : 0);
}

void	checkIfRequestIsChunked(Client& activeClient, std::string buffer)
{
	size_t header_end = buffer.find("\r\n\r\n");

	if (header_end == std::string::npos)
		return;
	if (activeClient.getClientStatus() == EClientStatus::IDLE)
		activeClient.setClientStatus(EClientStatus::RECEIVING);
	const std::size_t transfer_encoding_start = ft::ciFind(buffer, "Transfer-Encoding:");
	if (transfer_encoding_start == std::string_view::npos)
	{
		logger::debug("Set if chunked: no");
		activeClient.setRequestStatus(ERequestStatus::RECEIVE_DEFAULT);
		activeClient.isRequestComplete();
		return ;
	}
	const std::size_t transfer_encoding_len = 18;
	const std::size_t crlf_pos = buffer.find("\r\n", transfer_encoding_start + transfer_encoding_len);
	if (crlf_pos == std::string::npos)
	{
		logger::debug("Set if chunked: no");
		activeClient.setRequestStatus(ERequestStatus::RECEIVE_DEFAULT);
		activeClient.isRequestComplete();
		return ;
	}
	std::string_view transfer_encoding_sv(buffer.data() + transfer_encoding_start + transfer_encoding_len,
										  crlf_pos - (transfer_encoding_start + transfer_encoding_len));
	transfer_encoding_sv = ft::trim(transfer_encoding_sv, " \t");
	if (ft::ciFind(transfer_encoding_sv, "chunked") == std::string::npos)
	{
		logger::debug("Set if chunked: no");
		activeClient.setRequestStatus(ERequestStatus::RECEIVE_DEFAULT);
		activeClient.isRequestComplete();
		return;
	}
	logger::debug("Set if chunked: yes");
	activeClient.setRequestStatus(ERequestStatus::RECEIVE_CHUNKED);
	activeClient.addChunk(activeClient.getUnparsedRequest());
	return;
}

void	handleClientEventIn(Client& activeClient, Server& server, int active_fd, int epoll_fd)
{
	char buffer[4096];
	logger::debug("now in handleclienteventin");
	ssize_t	bytesread = recv(active_fd, buffer, sizeof(buffer) - 1, 0);
	if (bytesread == 0)
	{
		logger::info("client has disconnected");
		removeFDFromLoop(epoll_fd, active_fd);
		server.removeClient(active_fd);
	}
	else if (bytesread > 0)
	{
		buffer[bytesread] = '\0';
		if (activeClient.getRequestStatus() == ERequestStatus::PENDING)
		{
			logger::debug("in handleclienteventin, request status default");
			activeClient.addInputToRequest(buffer, bytesread);
			checkIfRequestIsChunked(activeClient, activeClient.getUnparsedRequest());
		}
		else if (activeClient.getRequestStatus() == ERequestStatus::RECEIVE_CHUNKED)
			handleChunkedRequest(activeClient, buffer, bytesread);
		else if (activeClient.getRequestStatus() == ERequestStatus::RECEIVE_DEFAULT)
		{
			logger::debug("In handlclienteventin, request status incomplete");
			activeClient.addInputToRequest(buffer, bytesread);
			activeClient.isRequestComplete();
		}
		if (activeClient.getRequestStatus() == ERequestStatus::FATAL)
			handleEpollErrors(activeClient, epoll_fd, EHTTPStatusCode::BAD_REQUEST, EClientStatus::FATAL);
		else if (activeClient.getRequestStatus() == ERequestStatus::RECEIVED)
		{
			activeClient.parseRequest(server.getServerIndex());
			activeClient.setUpResponse();
			activeClient.executeRequest();
			if (activeClient.getClientStatus() == EClientStatus::PROCESSING)
			{
				logger::debug("CGI request found");
				epoll_event	ev = {};
				ev.events = EPOLLIN;
				ev.data.fd = activeClient.getCgiFD();
				epoll_ctl(epoll_fd, EPOLL_CTL_ADD, activeClient.getCgiFD(), &ev);
				return ;
			}
			else
			{
				logger::debug("Regular request found");
				activeClient.prepareResponse();
				activeClient.setClientStatus(EClientStatus::SENDING);
				toggleEventOut(epoll_fd, activeClient.getFD());
			}
		}
	}
}

void	handleCGIEvent(Client& activeClient, int epoll_fd)
{
	char	buffer[4096];
	ssize_t	bytes_read = read(activeClient.getCgiFD(), buffer, sizeof(buffer) -1);

	if (bytes_read < 0)
	{
		handleEpollErrors(activeClient, epoll_fd, EHTTPStatusCode::BAD_GATEWAY, EClientStatus::FATAL);
		activeClient.shutdownCGI();
		removeFDFromLoop(epoll_fd, activeClient.getCgiFD());
		return ;
	}
	else if (bytes_read == 0)
	{
		epoll_ctl(epoll_fd, EPOLL_CTL_DEL, activeClient.getCgiFD(), NULL);
		int	status;
		waitpid(activeClient.getPid(), &status, 0);

		if (status)
		{
			activeClient.shutdownCGI();
			handleEpollErrors(activeClient, epoll_fd, EHTTPStatusCode::INTERNAL_SERVER_ERROR, EClientStatus::FATAL);
		}
		activeClient.prepareResponse();
		activeClient.setClientStatus(EClientStatus::SENDING);
		activeClient.shutdownCGI();
		toggleEventOut(epoll_fd, activeClient.getFD());
	}
	else
	{
		buffer[bytes_read] = '\0';
		activeClient.appendCGIResponse(buffer);
	}
}