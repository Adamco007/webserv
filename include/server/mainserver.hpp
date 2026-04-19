#ifndef MAINSERVER_HPP
#define MAINSERVER_HPP

#include "../libraries/webserver.hpp"
#include "utils.hpp"
#include "socket.hpp"
#include "virtualserver.hpp"
#include "client.hpp"
#include "socket.hpp"


class Socket;
class Client;
class VirtualServer;

class MainServer
{
private:
    int _status;
    std::vector<VirtualServer*> VServers;
    std::map<int,Socket*> _FdsnSockets;
    std::map<int, Client*> _FdsnClients;
    int _epollFd;

    static volatile sig_atomic_t _shouldShutdown;
    void removeDuplicateServers();
    void cleanupSockets();
public:
    MainServer();
    ~MainServer();
    
    void parse(char *filename);
    void init();
    void run();
    void stop();  
    
    void finalize();
    int validateConfiguration();
    void debugPrint() const;
    void printSummary() const;

    void addClient(int fd);
    void removeClient(Client* client);
    const std::vector<Client*>& getClients() const;


    void handleEvent(epoll_event *events, int i);
    void handleCleintConnection(int fd);
    void handleClientDisconnection(int fd);
    void checkTimeouts(time_t currentTime);


    void setStatus(int status);
    int getStatus() const { return _status;}


    static void signalHandler(int sig);
};

#endif



