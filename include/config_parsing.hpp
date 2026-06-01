#ifndef CONFIG_PARSING_HPP
#define CONFIG_PARSING_HPP

#include <map>
#include <string>
#include <vector>

/** Parsers to be used for both Location and Server */
EReturnValues parseAutoIndex(std::string str, bool& objAutoIndex);
EReturnValues parseMaxSize(std::string str, long long& objMaxSize);
EReturnValues parseAllowMethods(std::string str, std::vector<std::string>& objMethods);
EReturnValues parseErrorPages(std::string str, std::map<int, std::string>& currentMap);
EReturnValues parseSingleStringDirective(std::string str, std::string directive, std::string& dirContent);

#endif /* CONFIG_PARSING_HPP */