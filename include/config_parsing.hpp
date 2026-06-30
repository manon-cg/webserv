#ifndef CONFIG_PARSING_HPP
#define CONFIG_PARSING_HPP

#include <map>
#include <string>
#include <vector>

/** Parsers to be used for both Location and Server */
int parseAutoIndex(std::string str, bool& obj_auto_index);
int parseMaxSize(std::string str, long long& obj_max_size);
int parseAllowMethods(std::string str, std::vector<std::string>& obj_methods);
int parseErrorPages(std::string str, std::map<int, std::string>& current_map);
int parseSingleStringDirective(std::string str, std::string directive,
							   std::string& dir_content);

#endif /* CONFIG_PARSING_HPP */