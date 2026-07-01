#ifndef CLIENT_HPP
# define CLIENT_HPP

# include "HTTPParser.hpp"
# include "HTTPResponse.hpp"
# include <string>
# include <filesystem>
# include <chrono>
# include <optional>
# include "Server.hpp"

class Server;

// enum class
enum class EClientStatus
{
	IDLE, // = default state (timeout 30 minutes)
	RECEIVING, // = pending response (timeout 60 seconds)
	PROCESSING, // = CGI in action (timeout 15 seconds)
	SENDING, // = response is being sent
	TIMEOUT, // connection timed out (non-idle)
	FATAL,
};

struct CGIProcess
{
		int											cgi_fd_;
		pid_t										cgi_pid_;
		std::chrono::steady_clock::time_point		cgiStartTime_; /*CGI start time*/
		std::string									cgiResponse_;
};

struct chunkedRequest
{
	std::string		request_{};
	int				offset_{0};
};

class Client
{
	private:
		int											serverFD_;
		const int									fd_;
		std::string									clientAddress_;
		int											clientPort_;
		std::string									request_; /*the (partial) request is store here. Can be replaced with the request object*/
		std::string									activeDirectory_; /*the current directory*/
		std::chrono::steady_clock::time_point		lastActivity_; /*last time the client did anything*/
		HTTPParser									cRequest_;
		HTTPResponse								cResponse_;
		std::string									ErrorResponse_;
		chunkedRequest								requestChunked_ {};
		std::optional<CGIProcess>					cgi_{};
		EClientStatus								status_{EClientStatus::IDLE}; /*current status of the client*/
		ERequestStatus								reqStatus_ {ERequestStatus::PENDING};

	public:
		Client(const int fd, int serverFD, std::string root_directory);
		~Client();

		void		parseRequest(int index);
		int			getFD(void) const;
		int			getServerFD(void) const;
		std::string	getClientAddress(void) const;
		int			getClientPort(void) const;
		std::string	getRequest(void) const;
		void		setErrorResponse(std::string string);
		std::string	getErrorResponse(void) const;
		std::string	getResponse(void) const;
		HTTPParser	getcParser(void) const;
		void		prepareResponse();
		void		setUpResponse();
		void		executeRequest();
		HTTPResponse	getcResponse(void) const;
		std::string	getCurrentDirectory(void) const;
		int			getResponseLength(void) const;
		void		setServerFD(int newserverfd);
		void		setClientAddress(std::string address);
		void		setClientPort(int port);
		int			addInputToRequest(const std::string input);
		int			addResponse(const std::string output);
		bool		isCurrentDirectoryADirectory(std::string path) const;

		//CHUNKED
		std::string	getChunkedRequest() const;
		int			getChunkedOffset() const;
		void		setChunkedOffset(int offset);
		void		appendToChunkedRequest(std::string chunk);
		void		resetChunkedRequest();
		void		addChunk(std::string chunk);

		//CGI
		void		configureCgi(int fd, pid_t pid, std::chrono::steady_clock::time_point);
		void		resetCGI(void);
		bool		hasCGIRunning(void) const;
		int			getCgiFD(void) const;
		pid_t		getPid(void) const;
		void		appendCGIResponse(std::string data);
		std::string	getCGIResponse(void) const;
		void		shutdownCGI(void);

		// status related functions
		void			isRequestComplete(void);
		void			setStatusIdle(void);
		void			setClientStatus(EClientStatus status);
		EClientStatus	getClientStatus(void) const;
		ERequestStatus	getRequestStatus(void) const;
		void			setRequestStatus(ERequestStatus status);
		void			resetRequest(void);
		void			resetResponse(void);

		// time tracking functions
		void			updateLastActivity();
		bool			hasTimedOut(int timout_seconds) const;
		bool			hasCGITimedOut(int timeout_seconds) const;
};

#endif