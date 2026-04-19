#ifndef RESPONSE_HPP
#define RESPONSE_HPP

#include <iostream>
#include <string>
#include <fstream>
#include <sys/stat.h>
#include <sys/epoll.h>

#include "request.hpp"
#include "client.hpp"
#include "virtualserver.hpp"
#include "utils.hpp"
#include "locationblock.hpp"
#include "errorpage.hpp"
#include "staticlocationblock.hpp"

class Client;
class Request;

#define RESPONSE_READ_BUFFER_SIZE 4096
#define THRESHOLD_LARGE_FILE 100000 // 100KB

class Response
{
public:
    enum e_response_state
    {
        INIT,
        PROCESS,
        CHUNK,
        FINISH
    };

private:
    Request*            _request;
    std::string         _response;
    e_response_state    _state;
    int                 _fileFd;

    void handleGetRequest();
    void handlePostRequest();
    void handleDeleteRequest();

    bool checkLocationRedirect();
    bool isRedirect();
    std::vector<std::string> getAllPathsServer();
    void manageServer();
    void manageLocation();
    void manageNotFound(std::string directoryToCheck);
    std::string findGoodPath(std::vector<std::string> allPaths);
    bool isLargeFile(const std::string& path);
    void prepareStandardResponse(const std::string &path);
    void prepareChunkedResponse(const std::string &path);

    void setState(e_response_state state);
    void setHeaderChunked(const std::string &path);

    int _handleCgi(void);

public:
    Response(Client* client);
    ~Response();

    int getState() const { return _state; }
    std::string getResponse() const { return _response; }
    size_t getResponseSize() const { return _response.size(); }
    int generateResponse(int epollFD);
    std::vector<std::string> getAllPathsLocation();

    void setError(int code, bool generatePage = true);
};

#endif
