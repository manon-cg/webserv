#ifndef EPOLL_UTILS_HPP
# define EPOLL_UTILS_HPP

#include <fcntl.h>
#include <sys/epoll.h>
#include <cstddef>
#include <unistd.h>

#define MAX_EVENTS 128

void	toggleEventIn(int epoll_fd, int active_fd);
void	toggleEventOut(int epoll_fd, int active_fd);
void	removeFDFromLoop(int epoll_fd, int active_fd);

int		runHostingLoop(int& epoll_fd, epoll_event *events);

#endif