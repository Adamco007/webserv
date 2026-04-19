#ifndef WEBSERVER_HPP
#define WEBSERVER_HPP

#include <iostream>
#include <string>
#include <map>
#include <vector>
#include <fstream>
#include <fcntl.h>
#include <sys/epoll.h>
#include <stdexcept>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>
#include <cstdlib>
#include <algorithm>
#include <sstream>
#include <signal.h>
#include <dirent.h>
#include "logger.hpp"
#include "utils.hpp"
#include <set>



enum ServerStatus {
    SERVER_INIT = 0,
    SERVER_READY,
    SERVER_RUN,
    SERVER_STOP
};

enum ValidationResult {
    VALID = 0,
    WARNING = 1,
    ERROR_VAL = -1
};

enum LocationType
{
    LOC_STATIC,
    LOC_NONSTATIC
};

enum ServerMethods
{
    None = 0,
    Get = 1 << 0,
    Post = 1 << 1,
    Delete = 1 << 2
};

#define STATUS_OK 200
#define STATUS_CREATED 201

#define STATUS_BAD_REQUEST 400
#define STATUS_UNAUTHORIZED 401
#define STATUS_FORBIDDEN 403
#define STATUS_NOT_FOUND 404
#define STATUS_METHOD_NOT_ALLOWED 405
#define STATUS_CONFLICT 409
#define STATUS_TOO_MANY_REQUESTS 429

#define STATUS_INTERNAL_SERVER_ERROR 500
#define STATUS_NOT_IMPLEMENTED 501
#define STATUS_BAD_GATEWAY 502
#define STATUS_SERVICE_UNAVAILABLE 503

#define MAX_EVENTS 100
# define SERVER_DEFAULT_EPOLL_WAIT 500
# define TIMEOUT_CHECK_INTERVAL 5
#define REQUEST_FLAGS EPOLLIN | EPOLLRDHUP | EPOLLERR
#define INACTIVITY_TIMEOUT 30
#define RESPONSE_FLAGS EPOLLIN | EPOLLRDHUP | EPOLLERR | EPOLLOUT

#endif