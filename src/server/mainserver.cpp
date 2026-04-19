#include "mainserver.hpp"
#include "utils.hpp"
#include "webserver.hpp"

volatile sig_atomic_t MainServer::_shouldShutdown = 0;

void MainServer::signalHandler(int sig) {
    (void)sig;
    _shouldShutdown = 1;
}

void MainServer::debugPrint() const {
        std::cout << "**************************************************" << std::endl;
        std::cout << "MAIN SERVER CONFIGURATION DEBUG" << std::endl;
        std::cout << "Status: ";
        if (_status == SERVER_RUN) std::cout << "RUNNING";
        else if (_status == SERVER_STOP) std::cout << "STOPPED";
        else std::cout << "ERROR";
        std::cout << std::endl;
        
        std::cout << "Number of Virtual Servers: " << VServers.size() << std::endl;
        std::cout << "**************************************************" << std::endl;
        
        for (size_t i = 0; i < VServers.size(); i++) {
            std::cout << "Virtual Server #" << (i + 1) << ":" << std::endl;
            VServers[i]->debugPrint();
        }
    }
    
    void MainServer::printSummary() const {
        std::cout << "Server Summary:" << std::endl;
        std::cout << "- Status: ";
        if (_status == SERVER_RUN ) std::cout << "RUNNING";
        else if (_status == SERVER_STOP) std::cout << "STOPPED";
        else std::cout << "ERROR";
        std::cout << std::endl;
        
        std::cout << "- Virtual Servers: " << VServers.size() << std::endl;
        
        for (size_t i = 0; i < VServers.size(); i++) {
            std::cout << "  Server " << i << ": " << VServers[i]->getServerName() 
                      << " (port " << VServers[i]->getListenPort() << ")" << std::endl;
        }
    }
    

MainServer::MainServer() : _status(SERVER_STOP), VServers(0), _epollFd(-1)
{
}

MainServer::~MainServer()
{
        for (size_t i = 0; i < VServers.size(); i++)
            delete VServers[i];

        cleanupSockets();
}

void MainServer::stop()
{
    Logger::log(Logger::ERROR, "stopping server with signal");
    
}

int MainServer::validateConfiguration()
{
    int overallResult = VALID;
    
    if (VServers.empty()) {
        Logger::log(Logger::ERROR, "No virtual servers configured");
        return ERROR_VAL;
    }
    
    Logger::log(Logger::INFO, "Validating %zu virtual server(s)...", VServers.size());
    
    for(size_t i = 0; i < VServers.size(); i++) {
        Logger::log(Logger::INFO, "Validating VirtualServer #%zu (%s)...", 
                   i, VServers[i]->getServerName().c_str());
        
        int serverResult = VServers[i]->validateConfiguration();
        
        if (serverResult == ERROR_VAL) {
            Logger::log(Logger::ERROR, "VirtualServer #%zu (%s) has critical errors and cannot run", 
                       i, VServers[i]->getServerName().c_str());
            overallResult = ERROR_VAL;
        } 
        else if (serverResult == WARNING && overallResult == VALID) {
            Logger::log(Logger::WARNING, "VirtualServer #%zu (%s) has warnings but can run", 
                       i, VServers[i]->getServerName().c_str());
            overallResult = WARNING;
        } 
        else if (serverResult == VALID) {
            Logger::log(Logger::INFO, "✓ VirtualServer #%zu (%s) configuration is valid", 
                       i, VServers[i]->getServerName().c_str());
        }
    }
    
    return overallResult;
}



void MainServer::finalize()
{
    Logger::log(Logger::INFO, "Finalizing configuration - removing invalid entries...");
    
    for (size_t i = 0; i < VServers.size(); i++) {
        VServers[i]->removeInvalidLocations();
    }
    
    std::vector<VirtualServer*> validServers;
    for (size_t i = 0; i < VServers.size(); i++) {
        if (VServers[i]->canLaunch()) {
            validServers.push_back(VServers[i]);
        } else {
            Logger::log(Logger::WARNING, "Removing invalid VirtualServer: %s (port %d)", 
                       VServers[i]->getServerName().c_str(), VServers[i]->getListenPort());
            delete VServers[i];
        }
    }
    VServers = validServers;
    
    Logger::log(Logger::INFO, "Finalization complete. %zu valid VirtualServer(s) remaining.", 
               VServers.size());
}

void MainServer::removeDuplicateServers()
{
    Logger::log(Logger::INFO, "Checking for duplicate virtual servers...");
    
    std::map<std::string, VirtualServer*> uniqueServers;
    std::vector<VirtualServer*> serversToKeep;
    std::vector<VirtualServer*> serversToDelete;
    
    for (size_t i = 0; i < VServers.size(); i++)
    {
        VirtualServer* server = VServers[i];
        
        std::string key = server->getHost() + ":" + 
                         intToString(server->getListenPort()) + ":" + 
                         server->getServerName();
        
        if (uniqueServers.find(key) != uniqueServers.end())
        {
            Logger::log(Logger::WARNING, 
                       "Duplicate server detected: %s on %s:%d (removing duplicate)",
                       server->getServerName().c_str(),
                       server->getHost().c_str(),
                       server->getListenPort());
            
            serversToDelete.push_back(server);
        }
        else
        {
            uniqueServers[key] = server;
            serversToKeep.push_back(server);
            
            Logger::log(Logger::TRACE, 
                       "Keeping server: %s on %s:%d",
                       server->getServerName().c_str(),
                       server->getHost().c_str(),
                       server->getListenPort());
        }
    }
    
    for (size_t i = 0; i < serversToDelete.size(); i++)
    {
        delete serversToDelete[i];
    }
    
    VServers = serversToKeep;
    
    if (serversToDelete.size() > 0)
    {
        Logger::log(Logger::WARNING, 
                   "Removed %zu duplicate server(s). %zu unique server(s) remaining.",
                   serversToDelete.size(), VServers.size());
    }
    else
    {
        Logger::log(Logger::INFO, "No duplicate servers found. All %zu servers are unique.", 
                   VServers.size());
    }
}



void MainServer::init()
{
    if (validateConfiguration() == ERROR_VAL)
    {
        _status = SERVER_STOP;
        throw std::runtime_error("Invalid configuration");
    }
    
    finalize();
    
    removeDuplicateServers();
    
    if (VServers.empty())
    {
        Logger::log(Logger::ERROR, "No valid virtual servers after removing duplicates");
        _status = SERVER_STOP;
        throw std::runtime_error("No valid virtual servers");
    }
    
    std::map<std::pair<std::string, int>, std::vector<VirtualServer*> > listenGroups;
    
    for (size_t i = 0; i < VServers.size(); i++)
    {
        std::string host = VServers[i]->getHost();
        int port = VServers[i]->getListenPort();        
        std::pair<std::string, int> key = std::make_pair(host, port);
        listenGroups[key].push_back(VServers[i]);
    }
    
    Logger::log(Logger::INFO, "Grouped %zu servers into %zu unique host:port combinations",
               VServers.size(), listenGroups.size());
    
    for (std::map<std::pair<std::string, int>, std::vector<VirtualServer*> >::iterator it = listenGroups.begin(); 
         it != listenGroups.end(); ++it)
    {
        std::string host = it->first.first;
        int port = it->first.second;
        size_t serverCount = it->second.size();
        
        Logger::log(Logger::INFO, "  %s:%d -> %zu server(s)", 
                   host.c_str(), port, serverCount);
        
        for (size_t i = 0; i < it->second.size(); i++)
        {
            Logger::log(Logger::TRACE, "    - %s", it->second[i]->getServerName().c_str());
        }
    }
    
    for (std::map<std::pair<std::string, int>, std::vector<VirtualServer*> >::iterator it = listenGroups.begin(); 
         it != listenGroups.end(); ++it)
    {
        std::string host = it->first.first;
        int port = it->first.second;
        
        Socket* socket = new Socket(host, port);
        
        try {
            socket->init();
            std::vector<VirtualServer*> servers = it->second;
            socket->setVirtualServers(servers);
            _FdsnSockets[socket->getFD()] = socket;
            
            std::cout << "✓ Created socket FD " << socket->getFD() 
                      << " for " << host << ":" << port 
                      << " (" << servers.size() << " virtual server" 
                      << (servers.size() != 1 ? "s" : "") << ")" << std::endl;
            
        } catch (const std::exception& e)
        {
            std::cerr << "✗ Failed to initialize socket for " 
                      << host << ":" << port << ": " << e.what() << std::endl;
            delete socket;
            cleanupSockets();
            throw std::runtime_error("Socket initialization failed");
        }
    }
    _epollFd = epoll_create(1024);
    if (_epollFd < 0) {
        cleanupSockets();
        throw std::runtime_error("Failed to create epoll instance");
    }
    for (std::map<int, Socket*>::iterator it = _FdsnSockets.begin(); 
         it != _FdsnSockets.end(); ++it)
    {
        struct epoll_event ev;
        memset(&ev, 0, sizeof(ev));
        ev.events = EPOLLIN;
        ev.data.fd = it->first;
        
        if (epoll_ctl(_epollFd, EPOLL_CTL_ADD, it->first, &ev) < 0)
        {
            cleanupSockets();
            close(_epollFd);
            _epollFd = -1;
            throw std::runtime_error("Failed to add socket FD " + intToString(it->first) + " to epoll");
        }
        
        //std::cout << "✓ Added socket FD " << it->first << " to epoll" << std::endl;
    }
    
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);

    _status = SERVER_READY;
    
    std::cout << "==========================================" << std::endl;
    std::cout << "SERVER INITIALIZATION COMPLETE" << std::endl;
    std::cout << "Status: RUNNING" << std::endl;
    std::cout << "Listening sockets: " << _FdsnSockets.size() << std::endl;
    std::cout << "Virtual servers: " << VServers.size() << std::endl;
    std::cout << "Epoll FD: " << _epollFd << std::endl;
    std::cout << "==========================================" << std::endl;
}


void MainServer::cleanupSockets()
{
    for (std::map<int, Socket*>::iterator it = _FdsnSockets.begin(); 
         it != _FdsnSockets.end(); ++it) {
        delete it->second;
    }
    _FdsnSockets.clear();
    for (std::map<int, Client*>::iterator it = _FdsnClients.begin(); 
         it != _FdsnClients.end(); ++it) {
        delete it->second;
    }
    _FdsnClients.clear();
    if (_epollFd >= 0) {
        close(_epollFd);
        _epollFd = -1;
    }
}

void MainServer::parse(char *filename)
{
    Logger::log(Logger::INFO, "MainServer parsing");
    std::string configfile = filename;
    std::ifstream file(filename);
    if (!file.is_open())
    {
        Logger::log(Logger::ERROR, "ERROR: Cannot open config file: %s.", configfile.c_str());
        _status = SERVER_STOP;
        return;
    }

    std::string line;
    int braceCount = 0;
    
    while (std::getline(file, line))
    {
        trim(line);
        
        if (line.empty() || line[0] == '#') 
            continue;
        if (line.find("server") != std::string::npos) {
            std::vector<std::string> tokens = split_string(line, " \t");
            if (tokens.empty() || tokens[0] != "server")
                continue;
            
            VirtualServer* vserver = new VirtualServer();

            try {
                vserver->parse(file, line, braceCount);
                
                if(vserver->canLaunch()) {
                    VServers.push_back(vserver);
                    Logger::log(Logger::INFO, "✓ Stored VirtualServer: %s (port %d)", 
                               vserver->getServerName().c_str(), 
                               vserver->getListenPort());
                } else {
                    Logger::log(Logger::WARNING, "✗ VirtualServer failed validation, skipping");
                    delete vserver;
                }
            } catch (const std::exception& e) {
                Logger::log(Logger::ERROR, "✗ Failed to parse VirtualServer: %s", e.what());
                delete vserver;
            }
        }
    }

    file.close();
    
    if (braceCount != 0) {
        Logger::log(Logger::ERROR, "Mismatched braces in configuration file (count: %d)", braceCount);
        _status = SERVER_STOP;
        return;
    }
    
    if(!VServers.empty())
        _status = SERVER_RUN;
    else
        _status = SERVER_STOP;
        
    Logger::log(Logger::INFO, "Config file parsing completed, virtual servers loaded: %zu", VServers.size());
}


void MainServer::handleCleintConnection(int fd)
{
    Logger::log(Logger::TRACE, "[Server::handleCleintConnection] New client connected on file descriptor %d", fd);

    struct sockaddr_in addr;
    socklen_t addrLen = sizeof(addr);

    int clientFD = logIfError(accept(fd, (struct sockaddr *)&addr, &addrLen), "Error with accept function", true);
    
    this->_FdsnClients[clientFD] = new Client(clientFD, this->_FdsnSockets[fd], this->_epollFd);
    logIfError(fcntl(clientFD, F_SETFL, O_NONBLOCK), "Error with fcntl function", true);
    epoll_event ev;
    ev.events = REQUEST_FLAGS;
    ev.data.fd = clientFD;
    logIfError(epoll_ctl(_epollFd, EPOLL_CTL_ADD, clientFD, &ev), "Error with epoll_ctl function", false);
}

void MainServer::handleClientDisconnection(int fd)
{
    Logger::log(Logger::TRACE, "[Server::handleCleintDisconnection] Client disconnected on file discriptor %d", fd);
    epoll_event ev;
    ev.data.fd = fd;
    logIfError(epoll_ctl(_epollFd, EPOLL_CTL_DEL, fd, &ev), "Error with epoll_ctl function", false);
    std::map<int, Client *>::iterator it = this->_FdsnClients.find(fd);
    if(it != this->_FdsnClients.end())
    {
        delete it->second;
        this->_FdsnClients.erase(it);
    }
}



void MainServer::handleEvent(epoll_event *events, int i)
{
    uint32_t event = events[i].events;
    int fd = events[i].data.fd;

    try {
        if(event &(EPOLLHUP | EPOLLERR | EPOLLRDHUP))
            throw Client::DisconnectedException();
        if(event &EPOLLIN)
        {
            if(this->_FdsnClients.find(fd) == this->_FdsnClients.end())
            {
                //this->_FdsnClients[fd]->updateLastActivity();
                handleCleintConnection(fd);
            }
                
            else
            {
                // this->_FdsnClients[fd]->updateActivity();
                this->_FdsnClients[fd]->updateLastActivity();
                this->_FdsnClients[fd]->handleRequest();
            }
        }
        if(event &EPOLLOUT)
        {
            this->_FdsnClients[fd]->updateLastActivity();
            this->_FdsnClients[fd]->checkCgi();
            this->_FdsnClients[fd]->handleResponse(this->_epollFd);
        }
    }
    catch (ChildProcessException &e)
    {
        throw ChildProcessException();
    }
    catch (Client::DisconnectedException &e)
    {
        this->handleClientDisconnection(fd);
    }
    catch (const std::exception &e)
    {
        Logger::log(Logger::ERROR, "[Server::handleEvent] Error with client %d : %s", fd, e.what());
        this->handleClientDisconnection(fd);
    }
}



void MainServer::checkTimeouts(time_t currectTime)
{
    std::map<int, Client*>::iterator it = this->_FdsnClients.begin();
    while (it != this->_FdsnClients.end())
    {
        it->second->getRequest()->checkTimeout();
        if(currectTime - it->second->getLastActivity() > INACTIVITY_TIMEOUT)
        {
            Logger::log(Logger::TRACE, "[Server::checkTimeouts] Client %d timed out", it->first);
            epoll_event ev;
            ev.data.fd = it->first;
            logIfError(epoll_ctl(_epollFd, EPOLL_CTL_DEL, it->first, &ev), "Error with epoll_ctl function",false);
            delete it->second;
            this->_FdsnClients.erase(it++);
        }
        else
            ++it;
    }
    
}



void MainServer::run()
{
    if(this->getStatus() != SERVER_READY && !this->VServers.empty())
        Logger::log(Logger::FATAL, "Server is not ready to run");
    this->setStatus(SERVER_RUN);
    time_t lastTimeoutCheck = time(NULL);
    epoll_event events[MAX_EVENTS];
    while (_shouldShutdown != 1)
    {
        int fds = logIfError(epoll_wait(this->_epollFd, events, MAX_EVENTS, SERVER_DEFAULT_EPOLL_WAIT), "Error with epoll_wait function", false);
        Logger::log(Logger::DEBUG, "[Server::run] there are %d file descritptors ready for I/O after epoll wait", fds);
        
        for(int i = 0; i < fds; i++)
            handleEvent(events, i);
        
        time_t currentTime = time(NULL);
        if(currentTime - lastTimeoutCheck >= TIMEOUT_CHECK_INTERVAL)
        {
            this->checkTimeouts(currentTime);
            lastTimeoutCheck = currentTime;
        }
    }
}

void MainServer::setStatus(int status)
{
    if(status == SERVER_INIT)
        Logger::log(Logger::INFO, "Parsing completerd");
    else if(status == SERVER_READY)
        Logger::log(Logger::INFO, "Server is ready to run");
    else if(status == SERVER_RUN)
        Logger::log(Logger::INFO, "Server is running");
    else if(status == SERVER_STOP)
        Logger::log(Logger::INFO, "Server is stopping");

    this->_status = status;
}

