// 42 header ?

#ifndef HTTP_REQUEST_HPP
# define HTTP_REQUEST_HPP

#include <string>
#include <map>

/** HTTP request methods */
enum e_method
{
    GET,
    POST,
    DELETE,
    HEAD,
     // can specify each specific method when we decide which we're handling
    OTHER_METHOD
};

/** Class for storing HTTP requests received by the server. */
class HttpRequest
{
    public:
        HttpRequest(void) = delete;
		HttpRequest(std::string requestInput); // are we taking input as a giant string?
        /* parsing: should be split with CRLF, and then have 3 parsing functions,
        one for request line, one for all the headers, one for body. 

        chunking: probably combine all the chunks first before we get into the parsing?
        */
		HttpRequest(const HttpRequest &toCopy);
		HttpRequest& operator=(const HttpRequest &toCopy);
		~HttpRequest(void);

        // getters/setters

    private:
        // in the request line:
        int         method_; // (could be str instead of enum)
        std::string target_; // resource path, query string
        std::string version_; // HTTP version (eg HTTP/1.1)
        
        // in the header:
        std::map<std::string, std::string> headers_; // store each possible header type?
        /* example: <host, www.host.nl>, <accept, text/html> 
        Could run into trouble if the header item contains multiple strings, in which case
        a std::map<string, string[]> might be more appropriate? */

        // in the body [not all requests have this]:
        std::string body_; // could be anything :|
};

# endif
