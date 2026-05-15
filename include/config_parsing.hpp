#ifndef CONFIG_PARSING_HPP
# define CONFIG_PARSING_HPP

#include <string>
#include <map>
#include <vector>

/** TODO: Should probably be in a more general hpp file */
enum class EReturnValues
{
	SUCCESS,
	FAILURE_NONFATAL,
	FAILURE_FATAL
};

// /** Class to throw an error upon someone trying to use invalid
//  * arguments for one of the directives (either too many, or just the wrong type).
//  */
// class invalidDirContent : public std::exception {
// private:
//     std::string message;
// public:
// 	invalidDirContent(std::string msg) : message(msg) {}
//     const char* what() const noexcept {
//         return message.c_str();
//     }
// };

// /** Class to throw an error upon someone trying to either create a context that
//  * is not allowed (so anything other than server or location), or create a 
//  * location context without name.
//  */
// class invalidContext : public std::exception {
// private:
//     std::string message;
// public:
// 	invalidContext(std::string msg) : message(msg) {}
//     const char* what() const noexcept {
//         return message.c_str();
//     }
// };

// /** Class to throw an error upon someone trying to implement an invalid directive
//  * in the config file.
//  */
// class invalidDirective : public std::exception {
// private:
//     std::string message;
// public:
//     invalidDirective(std::string msg) : message(msg) {}
//     const char* what() const noexcept {
//         return message.c_str();
//     }
// };

/** Parsers to be used for both Location and Server */
int 	parseAutoIndex(std::string str, bool &objAutoIndex);
int		parseMaxSize(std::string str, long long &objMaxSize);
int		parseAllowMethods(std::string str, std::vector<std::string> &objMethods);
int		parseErrorPages(std::string str, std::map<int, std::string> &currentMap);
int		parseSingleStringDirective(std::string str, std::string directive,
											std::string &dirContent);

#endif /* CONFIG_PARSING_HPP */