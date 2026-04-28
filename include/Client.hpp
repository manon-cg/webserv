#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <string>
# include "enum_utils.hpp"

class Client
{
	/* to do: change this to hold both request and response classes*/
	private:
		int						serverFD_; /*the fd linking to the correct server*/
		const int				fd_; /*the file descriptor associated with the client*/
		std::string				request_; /*the (partial) request is store here. Can be replaced with the request object*/
		std::string				response_; /*the reply is store here. Can be replaced with the response object*/
		ERequestStatus			status_ {ERequestStatus::INCOMPLETE};
	public:
		Client(const int fd, int serverFD);
		~Client();
		int			getFD(void) const;
		std::string	getRequest(void) const;
		std::string	getResponse(void) const;
		int			getResponseLength(void) const;
		int			setServerFD(int newserverfd);
		int			addInputToRequest(const std::string input);
		int			addResponse(const std::string output);
		bool		isRequestComplete();
};

#endif