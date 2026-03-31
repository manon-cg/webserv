#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <string>

class Client
{
	private:
		const int	_fd;
		std::string	_request;
		std::string	_reply;
	public:
		Client(std::string name, int grade);
		Client(const Client& other);
		Client& operator=(const Client& others);
		~Client();
};

#endif