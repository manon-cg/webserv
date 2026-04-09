#ifndef CONFIG_PARSING_HPP
# define CONFIG_PARSING_HPP

#include <string>
#include <set>
#include <map>
#include <vector>

/** Server directives. Make sure these are in the same order as directivesServ! */
enum class EServerDirectives
{
	ALLOW_METHODS,
	AUTOINDEX,
	CLIENT_MAX_BODY_SIZE,
	ERROR_PAGE,
	HOSTNAME,
	INDEX,
	LISTEN,
	ROOT,
	UPLOAD_PATH,
	ESERVERDIRECTIVES_SIZE
};

/** Location directives. Make sure these are in the same order as directivesLoc! */
enum class ELocationDirectives
{
	ALLOW_METHODS,
	AUTOINDEX,
	CLIENT_MAX_BODY_SIZE,
	ERROR_PAGE,
	INDEX,
	RETURN,
	ROOT,
	UPLOAD_PATH,
	ELOCATIONDIRECTIVES_SIZE
};

/** TODO: Should probably be in a more general hpp file */
enum class EReturnValues
{
	SUCCESS,
	FAILURE_NONFATAL,
	FAILURE_FATAL
};

/** Check out where to put these exception classes! */

/** Class to throw an error upon someone trying to implement an invalid directive
 * in the config file.
 */
class invalidDirective : public std::exception {
private:
    std::string message;
public:
    invalidDirective(std::string msg) : message(msg) {}
    const char* what() const noexcept {
        return message.c_str();
    }
};

/** Class to throw an error upon someone trying to use invalid
 * arguments for one of the directives (either too many, or just the wrong type).
 */
class invalidDirContent : public std::exception {
private:
    std::string message;
public:
	invalidDirContent(std::string msg) : message(msg) {}
    const char* what() const noexcept {
        return message.c_str();
    }
};

/** Class to throw an error upon someone trying to either create a context that
 * is not allowed (so anything other than server or location), or create a 
 * location context without name.
 */
class invalidContext : public std::exception {
private:
    std::string message;
public:
	invalidContext(std::string msg) : message(msg) {}
    const char* what() const noexcept {
        return message.c_str();
    }
};

/** Parsers to be used for both Location and Server */
bool parseAutoIndex(std::string str);
long long parseMaxSize(std::string str);
long long parseListenPort(std::string str); // this one won't be in location i guess,
// so if we decide NOT to combine listen & max_size, then listen can be a server:: function.
// std::string parseSingleStringDirective(std::string str, EServerDirectives directive);
// VERY ugly combination. maybe try passing the enum classes as a template or something
// so we don't need 2 functions.
std::string parseSingleStringDirectiveLocation(std::string str, ELocationDirectives directive);
std::vector<std::string> parseAllowMethods(std::string str);

// this one's technically only for location
std::pair<int, std::string> parseReturn(std::string str);
void	parseErrorPages(std::string str, std::map<int, std::string> &currentMap);

#endif /* CONFIG_PARSING_HPP */