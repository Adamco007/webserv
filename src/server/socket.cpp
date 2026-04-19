#include "socket.hpp"

int Socket::getFD() const
{
    return _fd;
}

unsigned int Socket::getPort() const
{
    return _port;
}
    
const std::string& Socket::getIP() const
{
    return _ip;
}

const sockaddr_in& Socket::getAddr() const
{
    return _addr;
}

const std::vector<VirtualServer*> Socket::getVirtualServers() const
{
    return _vs;
}

Socket::Socket() : _fd(-1), _port(0), _ip("0.0.0.0")
{
    memset(&_addr, 0, sizeof(_addr));
}

Socket::Socket(const std::string &ip, unsigned int port) : _fd(-1), _port(port), _ip(ip) {
    memset(&_addr, 0, sizeof(_addr));
}

Socket::~Socket() {
    if (_fd != -1) {
        close(_fd);
    }
}


void Socket::init()
{
    _fd = socket(AF_INET, SOCK_STREAM, 0);
    if (_fd < 0) {
        throw std::runtime_error("Failed to create socket");
    }
    
    int enable = 1;
    if (setsockopt(_fd, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable)) < 0) {
        close(_fd);
        _fd = -1;
        throw std::runtime_error("Failed to set SO_REUSEADDR");
    }
    
    _addr.sin_family = AF_INET;
    _addr.sin_port = htons(_port);
    
    if (_ip.empty() || _ip == "0.0.0.0") {
        _addr.sin_addr.s_addr = INADDR_ANY;
    } else {
        _addr.sin_addr.s_addr = inet_addr(_ip.c_str());
        if (_addr.sin_addr.s_addr == INADDR_NONE) {
            close(_fd);
            _fd = -1;
            throw std::runtime_error("Invalid IP address: " + _ip);
        }
    }
    
    if (bind(_fd, (struct sockaddr*)&_addr, sizeof(_addr)) < 0) {
        close(_fd);
        _fd = -1;
        throw std::runtime_error("Failed to bind socket");
    }
    int flags = fcntl(_fd, F_GETFL, 0);
    if (flags < 0) {
        close(_fd);
        _fd = -1;
        throw std::runtime_error("Failed to get socket flags");
    }
    
    if (fcntl(_fd, F_SETFL, flags | O_NONBLOCK) < 0) {
        close(_fd);
        _fd = -1;
        throw std::runtime_error("Failed to set socket non-blocking");
    }
    
    if (listen(_fd, 128) < 0) {
        close(_fd);
        _fd = -1;
        throw std::runtime_error("Failed to listen on socket");
    }
}


void Socket::setVirtualServers(std::vector<VirtualServer*> vs)
{
    _vs = vs;
}

