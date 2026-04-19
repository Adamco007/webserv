#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <sys/socket.h>
# include <netinet/in.h>
# include <ctime>

# include "utils.hpp"
# include "request.hpp"
# include "socket.hpp"
# include "response.hpp"

# define CLIENT_READ_BUFFER_SIZE 8192  // 4096

class Request;
class Response;


class Client
{
	private:
		int						_fd;
		int						_epollFd;
		Socket*					_socket;
		Request*				_request;
		Response*				_response;
		time_t					_lastActivity;

	public:
		Client(int fd, Socket* socket, int epollfd);
		~Client(void);

		void		handleRequest(void);
		void 		handleResponse(int epollFD);
		
		void 		reset(void);

		int 		getFd(void) const { return _fd; }
		int			getEpollFd(void) const { return _epollFd;}
		Request* 	getRequest(void) const { return _request; }
		Socket*		getSocket(void) const { return _socket; }
		Response*	getResponse(void) const { return _response; }

		time_t 		getLastActivity() const { return _lastActivity; }
		void		updateLastActivity() { _lastActivity = time(NULL); }

		void		checkCgi(void);

		class DisconnectedException : public std::exception
		{
			public:
				virtual const char* what() const throw()
				{
					return "Client disconnected";
				}
		};
};

#endif
