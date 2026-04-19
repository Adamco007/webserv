#ifndef VIRTUALSERVER_HPP
#define VIRTUALSERVER_HPP

#include "../libraries/webserver.hpp"
#include "utils.hpp"
#include "errorpage.hpp"
#include "mainserver.hpp"
#include "locationblock.hpp"


class LocationBlock;


class VirtualServer
{
private:
    bool                            _canLaunch;
    std::string                     _serverName;
    int                             _listenPort;
    std::string                     _host;
    std::string                     _root;
    size_t                          _max_body_size;
    bool                            _autoIndex;
    std::vector<std::string>        _indexFiles;
    int                             _clientTimeout;
    std::vector<LocationBlock*>     _locations;
    std::vector<ErrorPage>          _errorPages;
    std::map<std::string, bool>     _parsedDirectives;

public:
    VirtualServer();
    VirtualServer(const VirtualServer& other);
    VirtualServer& operator=(const VirtualServer& other);
    ~VirtualServer();
    
    void parse(std::ifstream &file, std::string startLine, int &braceCount);
    void addLocation(LocationBlock* loc);
    const std::vector<LocationBlock*>& getLocations() const;
    LocationType defineType(const std::string &line);

    void removeInvalidLocations();
    void setListenPort(int port);
    void setServerName(const std::string &str);
    void setAutoIndex(const std::string &str);
    void setMaxBodySize(int size);
    void setRoot(const std::string &str);
    void setIndexFiles(const std::string &files);
    void addErrorPage(const std::string &line);
    void setClientTimeout(int timeout);
    void setHost(const std::string &str);
    
    std::string getRoot() const { return _root;}
    int getListenPort() const;
    std::vector<std::string> getIndexFiles()const {return _indexFiles;}
    const std::string& getServerName() const;
    std::vector<ErrorPage> getErrorPages() const {return _errorPages;}
    std::string getHost() const;
    size_t getMaxBodySize() const{ return _max_body_size;}
    bool canLaunch() const;
    int validateConfiguration();
    void debugPrint() const;

    bool isAlreadyParsed(const std::string& directive) const;
    void markAsParsed(const std::string& directive);
    void resetParsingTracker();
};

#endif