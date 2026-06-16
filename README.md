*This project has been created as a part of the 42 curriculum by dbakker, mgroos, owhearn*

# Description

Webserv is a HTTP/1.1 server written in c++23. It supports .py and .php cgi types.
It allows multiple servers.
It is non-blocking and implemented using epoll.

The following can be edited in the config files
- Port
- Hostname
- Server root
- Custom error pages
- Maxiumum body size
- autoindexing
- upload paths
- supported cgi types
- allowed methods
- locations within servers
- rediretion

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

# Resources

[Mozillas' HTTP guidelines](https://developer.mozilla.org/en-US/docs/Web/HTTP)

[RFC 3875: The Common Gateway Interface (CGI)](https://www.rfc-editor.org/info/rfc3875/)

[RFC 9110: HTTP Semantics](https://www.rfc-editor.org/info/rfc9110/)

[RFC 9112: HTTP/1.1](https://www.rfc-editor.org/info/rfc9112/)

## AI usage

- Help with explanation of specific terms and how they're used
- Resolving bugs