#ifndef CONFIG_PARSING_HPP
#define CONFIG_PARSING_HPP

#include <map>
#include <string>
#include <vector>

/** Parsers to be used for both Location and Server */
int parseAutoIndex(std::string str, bool& objAutoIndex);
int parseMaxSize(std::string str, long long& objMaxSize);
int parseAllowMethods(std::string str, std::vector<std::string>& objMethods);
int parseErrorPages(std::string str, std::map<int, std::string>& currentMap);
int parseSingleStringDirective(std::string str, std::string directive,
							   std::string& dirContent);

#endif /* CONFIG_PARSING_HPP */