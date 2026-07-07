#include <iostream>
#include <fcntl.h>
#include <map>
#include "Client.hpp"
#include "Config.hpp"
#include "Server.hpp"
#include "logger.hpp"
#include "epoll_utils.hpp"
#include "request_utils.hpp"
#include "response_utils.hpp"

Client*	findActiveClient(int targetfd, std::map<int, Server>& serverList)
{
	for (auto& [serverFD, server] : serverList)
	{
		Client* activeClient = server.getClientByFD(targetfd);
		if (activeClient != nullptr)
			return activeClient;
	}
	return nullptr;
}

void	checkClientTimeouts(std::map<int, Server>& serverList, int epoll_fd)
{
	for (auto& [serverFD, server] : serverList)
	{
		auto check = server.getClients().begin();
		while (check != server.getClients().end())
		{
			bool	clientTimedOut = false;
			int		timeoutSeconds = 0;

			switch (check->second.getClientStatus())
			{
				case EClientStatus::IDLE:
				{
					timeoutSeconds = 3000;
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
					{
						logger::debug("client has been idle for too long. Disconnecting to save resources");
						handleEpollErrors(check->second, epoll_fd, EHTTPStatusCode::REQUEST_TIMEOUT, EClientStatus::FATAL);
					}
					break;
				}
				case EClientStatus::PROCESSING:
				{
					timeoutSeconds = 15;
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
					{
						logger::debug("CGI runtime exceeded timout.");
						handleEpollErrors(check->second, epoll_fd, EHTTPStatusCode::INTERNAL_SERVER_ERROR, EClientStatus::FATAL);
						removeFDFromLoop(epoll_fd, check->second.getCgiFD());
						check->second.resetCGI();
					}
					break;
				}
				default:
				{
					timeoutSeconds = 60;
					clientTimedOut = check->second.hasTimedOut(timeoutSeconds);
					if (clientTimedOut)
					{
						logger::debug("client has been idle for too long. Disconnecting to save resources");
						handleEpollErrors(check->second, epoll_fd, EHTTPStatusCode::REQUEST_TIMEOUT, EClientStatus::FATAL);
					}
					break;
				}
			}
				check++;
		}
	}
}

void	epollLoop(int epoll_fd, epoll_event *events, std::map<int, Server>& serverList)
{
	while (true)
	{
		int nfds = epoll_wait(epoll_fd, events, MAX_EVENTS, 5000);
		if (nfds == -1)
		{
			logger::error("epoll_wait has failed. shutting down");
			break ;
		}
		if (nfds == 0)
			checkClientTimeouts(serverList, epoll_fd);
		// the following lines are here to allow for a graceful exit if desired.
		// --------------------------------------------------------------------
		// std::string read_from_stdin;
		// std::cin >> read_from_stdin;
		// if (read_from_stdin == "exit")
		// {
		// 	logger::debug("Exit read!");
		// 	return ;
		// }
		// else
		// 	 std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		// --------------------------------------------------------------------
		for (int i = 0; i < nfds; i++)
		{
			int	active_fd = events[i].data.fd;
			auto server_it = serverList.find(active_fd);
			if (server_it != serverList.end() && (events[i].events & EPOLLIN))
			{
				if (server_it->second.acceptClient(epoll_fd, active_fd) == 1)
				{
					logger::error("error adding client.");
					continue;
				}
			}
			else if (events[i].events & (EPOLLIN | EPOLLOUT))
			{
				auto active_client = findActiveClient(active_fd, serverList);
				if (active_client == nullptr)
				{
					logger::error("Requested client not found");
					continue;
				}
				auto matching_server = serverList.find(active_client->getServerFD());
				if (matching_server == serverList.end())
				{
					logger::error("Server not found for client");
					removeFDFromLoop(epoll_fd, active_client->getServerFD());
					continue;
				}
				active_client->setServerIndex(matching_server->second.getServerIndex());
				logger::trace("Server index set to: ", matching_server->second.getServerIndex());
				if (active_client->hasCGIRunning() && active_client->getCgiFD() == active_fd)
					handleCGIEvent(*active_client, epoll_fd);
				else if (events[i].events & EPOLLIN)
				{
					active_client->updateLastActivity();
					if (active_client->getClientStatus() == EClientStatus::PROCESSING)
					{
						logger::debug("Client status after EPOLLIN is Processing");
						continue ;
					}
					handleClientEventIn(*active_client, matching_server->second ,active_fd, epoll_fd);
				}
				else if (events[i].events & EPOLLOUT)
				{
					auto status = active_client->getClientStatus();
					if (status == EClientStatus::SENDING || status == EClientStatus::FATAL || status == EClientStatus::NON_FATAL)
					{
						sendResponse(*active_client, active_fd, epoll_fd);
						if (status == EClientStatus::FATAL)
						{
							removeFDFromLoop(epoll_fd, active_client->getFD());
							logger::info("disconnecting client");
							matching_server->second.removeClient(active_client->getFD());
						}
						active_client->updateLastActivity();
					}
				}
			}
		}
	}
}

int	runHostingLoop(int& epoll_fd, epoll_event *events)
{
	std::map<int, Server>	serverList;
	serverList = setup_servers(epoll_fd);
	if (serverList.empty())
		return -1;
	epollLoop(epoll_fd, events, serverList);
	for (auto& [serverFD, server] : serverList)
	{
		close(serverFD);
	}
	serverList.clear();
	return 0;
}
