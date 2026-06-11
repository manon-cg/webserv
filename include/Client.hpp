#ifndef CLIENT_HPP
# define CLIENT_HPP

# include "HTTPParser.hpp"
# include "HTTPResponse.hpp"
# include <string>
# include <filesystem>
# include <chrono>
# include <optional>
//# include "enum_utils.hpp"
# include "Server.hpp"
// # include "HTTPParser.hpp"
// # include "HTTPResponse.hpp"

class Server;

// enum class
enum class EClientStatus
{
	IDLE, // = default state (timeout 30 minutes)
	RECIEVING, // = pending response (timeout 30 minutes)
	PROCESSING, // = CGI in action (timeout 15 seconds)
	SENDING // = response is being sent
};

struct CGIProcess
{
		int											cgi_fd_;
		pid_t										cgi_pid_;
		std::chrono::steady_clock::time_point		cgiStartTime_; /*CGI start time*/
		std::string									cgiResponse_;
};


class Client
{
	private:
		int											serverFD_; /*the fd linking to the correct server*/
		const int									fd_; /*the file descriptor associated with the client*/
		std::string									clientAddress_;
		int											clientPort_;
		std::string									request_; /*the (partial) request is store here. Can be replaced with the request object*/
		std::string									response_; /*the reply is store here. Can be replaced with the response object*/
		std::string									activeDirectory_; /*the current directory*/
		std::chrono::steady_clock::time_point		lastActivity_; /*last time the client did anything*/
		HTTPParser									cRequest_;
		HTTPResponse								cResponse_;
		std::optional<CGIProcess>					cgi_;
		EClientStatus								status_; /*current status of the client*/
		ERequestStatus								reqStatus_ {ERequestStatus::INCOMPLETE};
		ERequestStatus								repStatus_{ERequestStatus::INCOMPLETE};
		bool										server_error_ {false}; // set to 'true' if any part of execute leads to a server error
	public:
		Client(const int fd, int serverFD, std::string rootDir);
		~Client();

		void		parseRequest(int index);
		int			getFD(void) const;
		int			getServerFD(void) const;
		std::string	getClientAddress(void) const;
		int			getClientPort(void) const;
		std::string	getRequest(void) const;
		std::string	getResponse(void) const;
		//void		setParser(HTTPParser* parser);
		//void		setExecute(HTTPExecute execute);
		//void		setResponse(HTTPResponse* response);
		HTTPParser	getcParser(void) const;
		//HTTPExecute	getExecute(void) const;
		void		prepareResponse();
		void		setUpResponse();
		void		executeRequest(); // return val?
		HTTPResponse	getcResponse(void) const;
		std::string	getCurrentDirectory(void) const;
		int			getResponseLength(void) const;
		void		setServerFD(int newserverfd);
		void		setClientAddress(std::string address);
		void		setClientPort(int port);
		int			addInputToRequest(const std::string input);
		int			addResponse(const std::string output);
		bool		isCurrentDirectoryADirectory(std::string path) const;
		void		setcurrentDirectory(std::string dir);

		//CGI
		void		configureCgi(int fd, pid_t pid, std::chrono::steady_clock::time_point);
		void		resetCGI(void);
		bool		hasCGIRunning(void) const;
		int			getCgiFD(void) const;
		pid_t		getPid(void) const;
		void		appendCGIResponse(std::string data);
		std::string	getCGIResponse(void) const;
		void		shutdownCGI(void);
		bool		getServerError(void) const;
		void    	setServerError(bool err);

		// status related functions
		bool			isRequestComplete(void) const;
		void			setStatusIdle(void);
		void			setStatusRecieving(void);
		void			setStatusProcessing(void);
		void			setStatusSending(void);
		EClientStatus	getClientStatus(void) const;
		ERequestStatus	getRequestStatus(void) const;
		ERequestStatus	getResponseStatus(void) const;
		void			setRequestStatus(ERequestStatus status);
		void			setResponseStatus(ERequestStatus status);
		void			resetRequest(void);
		//void			resetExecute(void);
		void			resetResponse(void);

		// time tracking functions
		void			updateLastActivity();
		bool			hasTimedOut(int timout_seconds) const;
		bool			hasCGITimedOut(int timeout_seconds) const;
};

#endif