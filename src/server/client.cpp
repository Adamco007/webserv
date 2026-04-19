#include "client.hpp"


Client::Client(int fd, Socket* socket, int epollfd) : _fd(fd), _epollFd(epollfd), _socket(socket), _request(new Request(this)), _response(new Response(this)), _lastActivity(time(NULL))
{
	// Logger::log(Logger::DEBUG, "[Client] Initializing client with fd %d", fd);
}

Client::~Client(void)
{
	if (this->_fd != -1)
		logIfError(close(this->_fd), "[~Client] Faild to close client socket", false);
	if (this->_request != NULL)
		delete this->_request;
	if (this->_response != NULL)
		delete this->_response;
}


void	Client::handleRequest(void)
{
	Logger::log(Logger::DEBUG, "[handleRequest] Handling request from client %d", this->_fd);
	
	char	buffer[CLIENT_READ_BUFFER_SIZE + 1];
	int		bytesRead = 0;
    if (this->_request->getState() == Request::FINISH)
	{
		Logger::log(Logger::DEBUG, "[handleRequest] Request already finished (timeout or error)");
		return;
	}

	memset(buffer, 0, CLIENT_READ_BUFFER_SIZE + 1);
	bytesRead  = recv(this->_fd, buffer, CLIENT_READ_BUFFER_SIZE, 0);
	if (bytesRead > 0)
	{
		Logger::log(Logger::DEBUG, "[handleRequest] Received %d bytes from client %d", bytesRead, this->_fd);
		buffer[bytesRead] = '\0';
	}
	else if (bytesRead < 0)
		throw std::runtime_error("Error with recv function");
	else if (bytesRead == 0)
		throw Client::DisconnectedException();
	
	/*if (this->_request->getState() == Request::FINISH)
		return (Logger::log(Logger::DEBUG, "[handleRequest] Request already finished"));*/

	std::string str(buffer, bytesRead);
	this->_request->parse(str);
}

void Client::handleResponse(int epollFD)
{
    
    if (this->_response->getState() == Response::FINISH)
    {
        Logger::log(Logger::TRACE, "[Client::handleResponse] Response already finished, skipping");
        return;
    }
    
    int result = this->_response->generateResponse(epollFD);
    
    if (result == -1) 
    {
        Logger::log(Logger::TRACE, "[Client::handleResponse] Response not ready yet");
        return;
    }
    
    Logger::log(Logger::DEBUG, "Response to send: \n%s", this->_response->getResponse().c_str());
        
    int bytesSent = -1;
    if (this->getFd() != -1 && !this->_response->getResponse().empty())
    {
        // std::cout << "response: \n" << this->_response->getResponse() << std::endl;
        bytesSent = send(this->getFd(), this->_response->getResponse().c_str(), 
                        this->_response->getResponseSize(), 0);
        // std::cout << "bytes sent are : " << bytesSent << std::endl; 
    }
    
    if (bytesSent < 0)
    {
        throw std::runtime_error("Error with send function");
    }
    else if (bytesSent == 0)
    {
        Logger::log(Logger::WARNING, "Sent 0 bytes to client %d", this->getFd());
    }
    else
    {
        Logger::log(Logger::DEBUG, "Sent %d bytes to client %d", bytesSent, this->getFd());
    }

    if (this->getResponse()->getState() == Response::FINISH)
    {
        Logger::log(Logger::DEBUG, "Response sent to client %d", this->getFd());
        if(this->_request->getStateCode() >= 300)
            throw(Client::DisconnectedException());
        this->reset();
        epoll_event ev;
        ev.events = REQUEST_FLAGS;
        ev.data.fd = this->getFd();
        
        int ret = epoll_ctl(epollFD, EPOLL_CTL_MOD, this->getFd(), &ev);
        if (ret < 0)
        {
            Logger::log(Logger::ERROR, "Error with epoll_ctl function: %s", strerror(errno));
        }
        else
        {
            Logger::log(Logger::DEBUG, "Switched client %d back to request mode", this->getFd());
        }
    }
}

void Client::reset(void)
{
	delete this->_request;
	this->_request = new Request(this);
	delete this->_response;
	this->_response = new Response(this);
}


void Client::checkCgi(void)
{
    Logger::log(Logger::TRACE, "[Client::checkCgi] START - FD: %d", _fd);
    
    if (this->_request == NULL)
    {
        Logger::log(Logger::WARNING, "[Client::checkCgi] No request object");
        return;
    }
    
    if (!this->_request->isCgi())
    {
        Logger::log(Logger::TRACE, "[Client::checkCgi] Not a CGI request");
        return;
    }
    
    Logger::log(Logger::DEBUG, "[Client::checkCgi] CGI request detected");
    
    CgiManager* cgiManager = this->_request->getCgiManager();
    if (cgiManager == NULL)
    {
        Logger::log(Logger::ERROR, "[Client::checkCgi] No CGI manager found");
        return;
    }
    
    Logger::log(Logger::TRACE, "[Client::checkCgi] CGI Manager State: %s", 
               cgiManager->getStateStr(cgiManager->getState()).c_str());
    
    if (cgiManager->isExecuting())
    {
        cgiManager->checkProcess();
        cgiManager->parseOutput();
    }
    
    if (cgiManager->isFinished() && this->_response->getState() != Response::FINISH)
    {
        Logger::log(Logger::DEBUG, "[Client::checkCgi] CGI completed - triggering response");
        Logger::log(Logger::DEBUG, "  Final State: %s", 
                   cgiManager->getStateStr(cgiManager->getState()).c_str());
        epoll_event ev;
        ev.events = EPOLLOUT;
        ev.data.fd = this->_fd;
        int ret = epoll_ctl(this->_epollFd, EPOLL_CTL_MOD, this->_fd, &ev);
        
        if (ret == 0)
        {
            Logger::log(Logger::DEBUG, "[Client::checkCgi] Successfully set EPOLLOUT for client %d", _fd);
        }
        else
        {
            Logger::log(Logger::ERROR, "[Client::checkCgi] Failed to set EPOLLOUT: %s", strerror(errno));
        }
    }
    else
    {
        Logger::log(Logger::TRACE, "[Client::checkCgi] CGI still executing or response already finished");
    }
    
    Logger::log(Logger::TRACE, "[Client::checkCgi] END");
}