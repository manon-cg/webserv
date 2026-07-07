#ifndef REQUEST_UTILS_HPP
# define REQUEST_UTILS_HPP

# include "epoll_utils.hpp"

void	handleClientEventIn(Client& activeClient, Server& server, int active_fd, int epoll_fd);
void	handleCGIEvent(Client& activeClient, int epoll_fd);

#endif