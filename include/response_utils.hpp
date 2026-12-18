#ifndef RESPONSE_UTILS_HPP
# define RESPONSE_UTILS_HPP

# include "Client.hpp"

void	handleEpollErrors(Client& activeClient, int epoll_fd, EHTTPStatusCode code, EClientStatus status);
void	sendResponse(Client& activeClient, int active_fd, int epoll_fd);

#endif