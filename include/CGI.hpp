#ifndef CGI_HPP
# define CGI_HPP

# include "HTTPRequest.hpp"

class CGI
{
	public:
		CGI(const HTTPRequest& request);

		static int readFromPipe(int fd, std::string &content); // TODO: make nonstatic??
		void generateEnv() noexcept;

		std::vector<std::string> getEnvpVec() const;
		std::vector<const char*> getEnvp() const;

	private:
		static constexpr int READSIZE {100};
		HTTPRequest request_;

		std::vector<std::string> envp_vec_;
		std::vector<const char*> envp_;
		std::unordered_set<std::string_view> added_meta_variables_;
		std::unordered_set<std::string_view>::const_iterator meta_variable_it_ {http::meta_variable_names.begin()};


		void generateEnvRemaining() noexcept;
		std::string generateEnvRequest(std::string_view meta_variable) noexcept;
};

#endif /* CGI_HPP */
