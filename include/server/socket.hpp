#ifndef SOCKET_HPP
#define SOCKET_HPP

#include "../libraries/webserver.hpp"
#include "virtualserver.hpp"

class VirtualServer;

class Socket
{
private:
    int _fd;                               
    unsigned int _port;                     
    std::string _ip;                        
    struct sockaddr_in _addr;             

    std::vector<VirtualServer*>         _vs;

public:
    Socket();
    Socket(const std::string &ip, unsigned int port);
    ~Socket();


    void init();

    
    void setVirtualServers(std::vector<VirtualServer*> vs);
    const std::vector<VirtualServer*> getVirtualServers() const;

    int getFD() const;
    unsigned int getPort() const;
    const std::string& getIP() const;
    const sockaddr_in& getAddr() const;
};



#endif