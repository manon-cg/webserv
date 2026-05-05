#ifndef HTTPTEMP_HPP
# define HTTPTEMP_HPP

# include "HTTPResponse.hpp"

class HTTPTemp
{
	public:
		HTTPResponse generateHTTPResponse();
		void executeRequest(std::string activeDirectory);
		int readFromPipe(int fd, std::string &content);

		std::string getResponseBody() const;
		std::filesystem::path getTargetPath() const;

	private:
		std::string response_body_; // if execute() generates a body to be used in response
		std::filesystem::path target_path_;

		void handlePOST() noexcept;
		void handleGET();

};

#endif /* HTTPTEMP_HPP */
