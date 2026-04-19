#pragma once
#ifndef CGIMANAGER_HPP
#define CGIMANAGER_HPP

#include <iostream>
#include <map>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>
#include <ctime>

#include "request.hpp"
#include "utils.hpp"
#include "logger.hpp"

class Request;
class Response;

class CgiManager
{
public:
    enum e_cgi_state
    {
        CGI_NOT_STARTED,
        CGI_EXECUTING,
        CGI_PARSING_HEADERS,
        CGI_PARSING_BODY,
        CGI_FINISHED,
        CGI_ERROR
    };

    enum e_parse_state
    {
        PARSE_INIT,
        HEADERS_PARSE_KEY,
        HEADERS_PARSE_VALUE,
        HEADERS_PARSE_END,
        HEADERS_END,
        BODY,
        PARSE_FINISH
    };

private:
    Request*                            _request;
    std::string                         _path;
    std::string                         _execPath;
    std::map<std::string, std::string>  _env;
    char**                              _envp;
    char**                              _argv;
    pid_t                               _pid;
    int                                 _stdinBackup;
    int                                 _stdoutBackup;
    std::string                         _cgiOutput;
    e_cgi_state                         _state;
    time_t                              _lastActivity;

    int _stdoutPipe[2];
    bool _pipeCreated;
    int _childStatus;
    
    char**      _envToChar();
    char**      _buildArgv();
    void        _setupRedirections();
    void        _cleanupRedirections();
    
    void        _parseHeadersKey();
    void        _parseHeadersValue();
    int         _validateHeaders();
    void        _setParseState(e_parse_state state);
    void _parseCompleteOutput();

    
public:
    CgiManager(Request* request, const std::string& path, const std::string& execPath);
    CgiManager(const CgiManager& src);
    ~CgiManager();
    
    CgiManager& operator=(const CgiManager& src);
    
    void        execute();
    void        parseOutput();
    void        checkProcess();
    void        terminate();
    
    bool        isFinished() const { return _state == CGI_FINISHED; }
    bool        isError() const { return _state == CGI_ERROR; }
    bool        isExecuting() const { return _state == CGI_EXECUTING; }
    
    e_cgi_state getState() const { return _state; }
    pid_t       getPid() const { return _pid; }
    
    std::string buildHttpResponse();
    
    static std::string getStateStr(e_cgi_state state);
    static std::string getParseStateStr(e_parse_state state);
};

#endif
