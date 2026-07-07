#include "epoll_utils.hpp"

void	toggleEventIn(int epoll_fd, int active_fd)
{
	epoll_event	ev = {};
	ev.events = EPOLLIN;
	ev.data.fd = active_fd;
	epoll_ctl(epoll_fd, EPOLL_CTL_MOD, active_fd, &ev);
}

void	toggleEventOut(int epoll_fd, int active_fd)
{
	epoll_event	ev = {};
	ev.events = EPOLLOUT;
	ev.data.fd = active_fd;
	epoll_ctl(epoll_fd, EPOLL_CTL_MOD, active_fd, &ev);
}

void	removeFDFromLoop(int epoll_fd, int active_fd)
{
	epoll_ctl(epoll_fd, EPOLL_CTL_DEL, active_fd, NULL);
	close(active_fd);
}
