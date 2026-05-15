#include "CGI.hpp"
#include "http_utils.hpp"
#include <iostream>
#include <unistd.h>
#include <charconv>

CGI::CGI(const HTTPExecute& executor) : executor_(executor)
{
	std::cout << "CGI Constructor called\n";
}

void CGI::generateEnv() noexcept
{
	envp_vec_.reserve(http::meta_variable_names.size());

	while (meta_variable_it_ != http::meta_variable_names.end())
	{
		std::string_view meta_variable = *meta_variable_it_++;

		std::string str(meta_variable);
		added_meta_variables_.insert(str);
		str += "=";

		if (http::hardcoded_meta_values.count(meta_variable))
		{
			str += http::hardcoded_meta_values.find(meta_variable)->second;
		}
		else if (http::config_meta_values.count(meta_variable))
		{
			str += generateEnvConfig(meta_variable);
		}
		else if (http::request_meta_values.count(meta_variable))
		{
			str += generateEnvRequest(meta_variable);
		}
		else if (http::network_meta_values.count(meta_variable))
		{
			str += generateEnvNetwork(meta_variable);
		}
		else if (http::unsupported_meta_values.count(meta_variable))
		{
			; // Values of those meta variables will always be empty
		}

		envp_vec_.push_back(str);
	}

	generateEnvRemaining();

	envp_.reserve(envp_vec_.size() + 1);
	for (auto& env : envp_vec_)
	{
		envp_.push_back(env.data());
	}
	envp_.push_back(nullptr);
}

std::string CGI::generateEnvRequest(std::string_view meta_variable) noexcept
{
	if (meta_variable == "REQUEST_METHOD")
	{
		return toString(executor_.getMethod());
	}
	else if (meta_variable == "QUERY_STRING")
	{
		std::size_t questionmark_pos = executor_.getRequestTarget().find("?");
		if (questionmark_pos == std::string_view::npos)
			return {};

		return std::string(executor_.getRequestTarget().substr(questionmark_pos + 1));
	}
	else if (meta_variable == "SCRIPT_NAME")
	{
		std::size_t questionmark_pos = executor_.getRequestTarget().find("?");
		if (questionmark_pos == std::string_view::npos)
			return {};

		return std::string(executor_.getRequestTarget().substr(0, questionmark_pos));
	}
	else if (meta_variable == "CONTENT_TYPE")
	{
		if (executor_.getFieldLineMap().find("Content-Type") == executor_.getFieldLineMap().end())
			return {};

		return std::string(http::findHeaderValue(executor_.getFieldLine(), "Content-Type"));
	}
	else if (meta_variable == "CONTENT_LENGTH")
	{
		char buf[20];
		auto [ptr, error_code] = std::to_chars(buf, buf + sizeof(buf), executor_.getContentLength());
		return std::string(buf, ptr);
	}

	return {};
}

std::string CGI::generateEnvConfig(std::string_view meta_variable) noexcept
{
	// inline const std::unordered_set config_meta_values =
	// {
	// 	"PATH_INFO"sv,
	// 	"PATH_TRANSLATED"sv,
	// 	"SERVER_NAME"sv,
	// 	"SERVER_PORT"sv,
	// };
	if (meta_variable == "PATH_INFO")
	{

	}
	else if (meta_variable == "PATH_TRANSLATED")
	{

	}
	else if (meta_variable == "SERVER_NAME")
	{

	}
	else if (meta_variable == "SERVER_PORT")
	{

	}

	return {};
}

std::string CGI::generateEnvNetwork(std::string_view meta_variable) noexcept
{
	// inline const std::unordered_set network_meta_values =
	// {
	// 	"REMOTE_ADDR"sv,
	// 	"REMOTE_HOST"sv,
	// };
	if (meta_variable == "REMOTE_ADDR")
	{

	}
	else if (meta_variable == "REMOTE_HOST")
	{

	}

	return {};
}

void CGI::generateEnvRemaining() noexcept
{
	for (const auto& field_line : executor_.getFieldLineMap())
	{
		std::string env_str = "HTTP_";

		std::string var_name(field_line.first);
		std::transform(var_name.begin(), var_name.end(), var_name.begin(), ft::toupper);
		ft::strreplace(var_name, "-", "_");

		if (http::meta_variable_names.count(var_name))
			continue;

		env_str += var_name + "=";
		env_str += field_line.second.front();
		for (std::size_t idx = 1; idx < field_line.second.size(); idx += 1)
		{
			env_str += ",";
			env_str += field_line.second[idx];
		}

		envp_vec_.push_back(env_str);
	}
}

/** Reads all input from pipe and stores in a string. Could be a general function? */
int CGI::readFromPipe(int fd, std::string &content)
{
	char readContent[READSIZE];
	int readAmount = 0;
	// keep reading until no longer reaching readsize
	int readReturn = READSIZE;
	while (readReturn == READSIZE)
	{
		readReturn = read(fd, readContent, READSIZE);
		if (readReturn < 0)
			return -1;
		content += readContent;
		readAmount++;
	}
	// cut off the final read if incomplete
	int actualSize = readAmount * READSIZE - (READSIZE - readReturn);
	content = content.substr(0, actualSize);
	return 0;
}

// /** Store string as cgi_response_ variable. */
// void	CGI::setCgiResponse(std::string str)
// {
// 	str = cgi_response_;
// }

std::vector<std::string> CGI::getEnvpVec() const
{
	return envp_vec_;
}

std::vector<char*> CGI::getEnvp() const
{
	return envp_;
}
