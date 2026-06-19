*This project has been created as a part of the 42 curriculum by dbakker, mgroos, owhearn*

# Description

Webserv is a HTTP/1.1 server written in c++23. It supports any CGI type that can be
run through execve().
It allows multiple servers.
It is non-blocking and implemented using epoll.
It takes a config file as argument, or defaults back to the file configs/default.conf.
For a list of what can be customized in the config file, see # Instructions.

# Instructions

clang version 21.1.8 or later is required. If unavailable, it can be locally installed with `make install_cpp23`.

The following make rules are available:
- `make` or `make all` - Compile the code
- `make clean` - Remove object files
- `make fclean` - Remove everything
- `make re` - Remove everything and compile the code

Commands to get started
- `git clone <repository url> Webserv`
- `cd Webserv`
- `make`
- `./webserv <config_file>`

The config file allows you to set directives for the server generally and for
specific locations within the server.
The config file should be filled in in a case-sensitive manner. 
Multiple servers can be included by writing multiple server contexts (server { … directives … }).
Each server is allowed to contain multiple location contexts (location /locationname { … directives … }).
Other contexts are not allowed.
The following directives are implemented:
- Port ("listen <port number>")
- Hostname ("hostname <hostname>")
- Root directory ("root <root>")
- Custom error pages ("error_page <status code> <full path>")
- Maximum body size ("client_max_body_size <size, can be appended with M, K, MB, MiB, kB, KiB>")
- Autoindexing ("autoindex off" or "autoindex on")
- Upload path ("upload_path" <full path>")
- Supported cgi types  ("cgi <extension> <path to executable>"); only in a location, not in the server context
- Allowed methods ("allow_methods [METHOD 1] [METHOD 2] [METHOD 3]")
- Redirection from one location to another ("return <status code> <new location>"); chaining redirects is not allowed
- Index page ("index <index file>")

All request headers will be sent to CGI, but for non-CGI implementation, the following
headers impact functionality:
- Content-Type
- Content-Length
- Host (formatted as <hostname>:<port)
- Transfer-Encoding
- TODO: add rest?

Request types:
- GET: For a non-CGI GET request, the content of the file in the request target is 
returned in the response body. If the target is a folder, first the index page is served.
If the index page is not found but autoindex is on, an autoindex is generated. To
run a CGI script, the script should be the target, and its executable should be listed
in the cgi directive in the config, matching to the file extension of the script.
- POST: For a non-CGI POST request, a new file is created in the upload_path directory
of the location or server, containing the body of the request, and with the extension
matching the type listed in content-type. To run a CGI script, the script should be the target,
and its executable should be listed in the cgi directive in the config,
matching to the file extension of the script. The body of the request will be available
to the CGI.
- DELETE: CGI is not implemented. The file is deleted if permissions allow it, and 
the file is of a content type that we've implemented.

# Resources

[Mozillas' HTTP guidelines](https://developer.mozilla.org/en-US/docs/Web/HTTP)

[RFC 3875: The Common Gateway Interface (CGI)](https://www.rfc-editor.org/info/rfc3875/)

[RFC 9110: HTTP Semantics](https://www.rfc-editor.org/info/rfc9110/)

[RFC 9112: HTTP/1.1](https://www.rfc-editor.org/info/rfc9112/)

## AI usage

- Help with explanation of specific terms and how they're used
- Resolving bugs