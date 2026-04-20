#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <string>

class Client
{
	private:
		const int	fd_; /*the file descriptor associated with the client*/
		// const int 	server_;
		// int			status_;
		std::string	request_; /*the (partial) request is store here*/
		std::string	response_; /*the reply is store here*/
	public:
		Client(const int fd);
		~Client();
		int			getFD(void) const;
		std::string	getRequest(void) const;
		std::string	getResponse(void) const;
		int			getResponseLength(void) const;
		int			addInputToRequest(const std::string input);
		int			addResponse(const std::string output);
		bool		isRequestComplete();
};

#endif