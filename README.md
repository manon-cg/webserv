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
Other contexts are not allowed. Generally, an invalid value for an existing directive
sets that directive to its default value. An invalid directive will invalidate the entire config file.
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
- Redirection from one location to another ("return <status code> <new location>"); chaining redirects is not allowed, and the status code must be a redirect status
code (301, 302, 307, 308)
- Index page ("index <index file>")

All request headers will be sent to CGI, but for non-CGI implementation, the following
headers impact functionality:
- Content-Type
- Content-Length
- Host (formatted as <hostname>:<port>)
- Transfer-Encoding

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

[HTTP Server: Everything you need to know to Build a simple HTTP server from scratch](https://medium.com/from-the-scratch/http-server-what-do-you-need-to-know-to-build-a-simple-http-server-from-scratch-d1ef8945e4fa)

[How HTTP works](https://howhttpworks.com/)

[http.dev](https://http.dev/)

[List of HTTP header fields](https://en.wikipedia.org/wiki/List_of_HTTP_header_fields)

[NGINX docs](https://nginx.org/en/docs/example.html)

[NGINX 101](https://nginx101.com/)

[NGINX client_max_body_size: Explained with examples](https://www.slingacademy.com/article/nginx-client_max_body_size-explained-with-examples/)

[How to Configure Nginx to Enable File Browser Mode: Enabling Directory Listing with Autoindex](https://www.codegenes.net/blog/how-to-configure-nginx-to-enable-kinda-file-browser-mode/)

[Wikipedia multiple-byte units](https://en.wikipedia.org/wiki/Byte#Multiple-byte_units)

[Overview of the Common Gateway Interface](https://www.gnu.org/software/cgicc/doc/cgi_overview.html)

[IBM: CGI](https://www.ibm.com/docs/en/i/7.6.0?topic=functionality-cgi)

[Linux man pages](https://man7.org/linux/man-pages/index.html)

## AI usage

- Help with explanation of specific terms and how they're used
- Resolving bugs