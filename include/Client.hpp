#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <string>
# include <filesystem>
//# include "enum_utils.hpp"
# include "HTTPRequest.hpp"
# include "HTTPResponse.hpp"

// enum class
// enum class ERequestStatus
// {
// 	COMPLETE,
// 	INCOMPLETE,
// 	TIMEOUT,
// };


class Client
{
	private:
		int						serverFD_; /*the fd linking to the correct server*/
		const int				fd_; /*the file descriptor associated with the client*/
		std::string				request_; /*the (partial) request is store here. Can be replaced with the request object*/
		std::string				response_; /*the reply is store here. Can be replaced with the response object*/
		std::string				activeDirectory_; /*the current directory*/
		HTTPRequest				cRequest_;
		HTTPResponse			cResponse_;
		ERequestStatus			reqStatus_ {ERequestStatus::INCOMPLETE};
		ERequestStatus			repStatus_{ERequestStatus::INCOMPLETE};
	public:
		Client(const int fd, int serverFD, std::string rootDir);
		~Client();
		int			getFD(void) const;
		int			getServerFD(void) const;
		std::string	getRequest(void) const;
		std::string	getResponse(void) const;
		std::string	getCurrentDirectory(void) const;
		int			getResponseLength(void) const;
		void		setServerFD(int newserverfd);
		int			addInputToRequest(const std::string input);
		int			addResponse(const std::string output);
		bool		isRequestComplete();
		bool		isCurrentDirectoryADirectory(std::string path) const;
		ERequestStatus	getRequestStatus(void) const;
		ERequestStatus	getResponseStatus(void) const;
		void			setcurrentDirectory(std::string dir);
		void			setRequestStatus(ERequestStatus status);
		void			setResponseStatus(ERequestStatus status);
		void			resetRequest(void);
		void			resetResponse(void);
};

#endif