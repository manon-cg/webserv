#ifndef CGI_HPP
# define CGI_HPP

#include "HTTPExecute.hpp"
#include "http_utils.hpp"
#include <vector>
#include <unordered_set>
// class HTTPExecute;

class CGI
{
	public:
		CGI(const HTTPExecute& executor);

		static int readFromPipe(int fd, std::string &content); // TODO: make nonstatic??
		void generateEnv() noexcept;

		std::vector<std::string> getEnvpVec() const;
		std::vector<char*> getEnvp() const;

		// void	setCgiResponse(std::string str);

	private:
		static constexpr int READSIZE {100};
		HTTPExecute executor_;

		std::vector<std::string> envp_vec_;
		std::vector<char*> envp_;
		std::unordered_set<std::string_view> added_meta_variables_;
		std::unordered_set<std::string_view>::const_iterator meta_variable_it_ {http::meta_variable_names.begin()};
		// std::string cgi_response_ {}; // string read from CGI

		std::string generateEnvRequest(std::string_view meta_variable) noexcept;
		std::string generateEnvConfig(std::string_view meta_variable) noexcept;
		std::string generateEnvNetwork(std::string_view meta_variable) noexcept;
		void generateEnvRemaining() noexcept;
};

#endif /* CGI_HPP */
