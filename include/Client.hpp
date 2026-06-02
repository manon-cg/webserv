#ifndef CLIENT_HPP
# define CLIENT_HPP

# include "HTTPParser.hpp"
# include "HTTPResponse.hpp"
# include <string>
# include <filesystem>
# include <chrono>
//# include "enum_utils.hpp"
// # include "HTTPParser.hpp"
// # include "HTTPResponse.hpp"

// enum class
enum class EClientStatus
{
	LISTENING, // = default state (timeout 30 minutes)
	PENDING, // = pending response (timeout 30 minutes)
	WORKING, // = CGI in action (timeout 15 seconds)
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
		std::chrono::steady_clock::time_point		cgiStartTime_; /*CGI start time*/
		HTTPParser*									cRequest_ {nullptr};
		HTTPResponse*								cResponse_ {nullptr};
		EClientStatus								status_; /*current status of the client*/
		ERequestStatus								reqStatus_ {ERequestStatus::INCOMPLETE};
		ERequestStatus								repStatus_{ERequestStatus::INCOMPLETE};
	public:
		Client(const int fd, int serverFD, std::string rootDir);
		~Client();

		int			getFD(void) const;
		int			getServerFD(void) const;
		std::string	getClientAddress(void) const;
		int			getClientPort(void) const;
		std::string	getRequest(void) const;
		std::string	getResponse(void) const;
		std::string	getCurrentDirectory(void) const;
		int			getResponseLength(void) const;
		void		setServerFD(int newserverfd);
		void		setClientAddress(std::string address);
		void		setClientPort(int port);
		int			addInputToRequest(const std::string input);
		int			addResponse(const std::string output);
		bool		isCurrentDirectoryADirectory(std::string path) const;
		void			setcurrentDirectory(std::string dir);


		// status related functions
		bool			isRequestComplete(void) const;
		void			setStatusDefault(void);
		void			setStatusPending(void);
		void			setStatusWorking(void);
		EClientStatus	getClientStatus(void) const;
		ERequestStatus	getRequestStatus(void) const;
		ERequestStatus	getResponseStatus(void) const;
		void			setRequestStatus(ERequestStatus status);
		void			setResponseStatus(ERequestStatus status);
		void			resetRequest(void);
		void			resetResponse(void);

		// time tracking functions
		void			updateLastActivity();
		bool			hasTimedOut(int timout_seconds) const;
		/* void			setPid(pid_t pid);
		** pid_t		getPid(void) const;
		** void			setCGIStartTime();
		** bool			hasCGITimedOut(int timeout_seconds) const; */
};

#endif