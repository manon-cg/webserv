#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <string>

class Client
{
	private:
		const int	_fd; /*the file descriptor associated with the client*/
		std::string	_request; /*the (partial) request is store here*/
		std::string	_reply; /*the reply is store here*/
	public:
		Client(const int fd);
		Client(const Client& other);
		Client& operator=(const Client& others);
		~Client();
};

#endif