#include "cgimanager.hpp"


#include "response.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <algorithm>
#include <cstring>
#include <sstream>

std::string CgiManager::getStateStr(e_cgi_state state)
{
    switch (state)
    {
        case CGI_NOT_STARTED: return "NOT_STARTED";
        case CGI_EXECUTING: return "EXECUTING";
        case CGI_PARSING_HEADERS: return "PARSING_HEADERS";
        case CGI_PARSING_BODY: return "PARSING_BODY";
        case CGI_FINISHED: return "FINISHED";
        case CGI_ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

std::string CgiManager::getParseStateStr(e_parse_state state)
{
    switch (state)
    {
        case PARSE_INIT: return "PARSE_INIT";
        case HEADERS_PARSE_KEY: return "HEADERS_PARSE_KEY";
        case HEADERS_PARSE_VALUE: return "HEADERS_PARSE_VALUE";
        case HEADERS_PARSE_END: return "HEADERS_PARSE_END";
        case HEADERS_END: return "HEADERS_END";
        case BODY: return "BODY";
        case PARSE_FINISH: return "PARSE_FINISH";
        default: return "UNKNOWN";
    }
}


CgiManager::CgiManager(Request* request, const std::string& path, const std::string& execPath)
    : _request(request), _path(path), _execPath(execPath),
      _envp(NULL), _argv(NULL), _pid(-1), _stdinBackup(-1), _stdoutBackup(-1),
        _state(CGI_NOT_STARTED), 
      _lastActivity(0), _pipeCreated(false), _childStatus(-1)
{
    _stdoutPipe[0] = -1;
    _stdoutPipe[1] = -1;
    Logger::log(Logger::TRACE, "[CgiManager] Created for path: %s, exec: %s", 
                path.c_str(), execPath.c_str());
}

CgiManager::~CgiManager()
{
    if (_envp)
    {
        for (int i = 0; _envp[i]; i++)
            delete[] _envp[i];
        delete[] _envp;
    }
    
    if (_argv)
    {
        for (int i = 0; _argv[i]; i++)
            delete[] _argv[i];
        delete[] _argv;
    }
    
    if (_pipeCreated)
    {
        if (_stdoutPipe[0] != -1) close(_stdoutPipe[0]);
        if (_stdoutPipe[1] != -1) close(_stdoutPipe[1]);
    }
    
    if (_pid > 0 && _state == CGI_EXECUTING)
    {
        kill(_pid, SIGTERM);
        waitpid(_pid, NULL, 0);
    }
}

CgiManager& CgiManager::operator=(const CgiManager& src)
{
    if (this != &src)
    {
        _request = src._request;
        _path = src._path;
        _execPath = src._execPath;
        _env = src._env;
        _cgiOutput = src._cgiOutput;
        _state = src._state;
        _lastActivity = src._lastActivity;
        
    }
    return *this;
}


void CgiManager::_setupRedirections()
{
    
    _stdinBackup = dup(STDIN_FILENO);
    _stdoutBackup = dup(STDOUT_FILENO);
    
    if (_stdinBackup == -1 || _stdoutBackup == -1)
        throw std::runtime_error("Failed to backup stdio descriptors");
}

void CgiManager::_cleanupRedirections()
{
    if (_stdinBackup != -1)
    {
        dup2(_stdinBackup, STDIN_FILENO);
        close(_stdinBackup);
        _stdinBackup = -1;
    }
    
    if (_stdoutBackup != -1)
    {
        dup2(_stdoutBackup, STDOUT_FILENO);
        close(_stdoutBackup);
        _stdoutBackup = -1;
    }
}
void CgiManager::execute()
{
    Logger::log(Logger::TRACE, "[CgiManager::execute] START - Path: %s, Exec: %s", 
                _path.c_str(), _execPath.c_str());
    
    if (_state != CGI_NOT_STARTED)
    {
        Logger::log(Logger::WARNING, "[CgiManager::execute] Already started or executing");
        return;
    }
    
    Logger::log(Logger::TRACE, "[CgiManager::execute] Creating pipe for CGI communication");
    if (pipe(_stdoutPipe) == -1)
    {
        Logger::log(Logger::ERROR, "[CgiManager::execute] Failed to create pipe: %s", strerror(errno));
        _state = CGI_ERROR;
        return;
    }
    _pipeCreated = true;
    Logger::log(Logger::TRACE, "[CgiManager::execute] Pipe created: read_fd=%d, write_fd=%d", 
                _stdoutPipe[0], _stdoutPipe[1]);
    
    Logger::log(Logger::TRACE, "[CgiManager::execute] Forking process...");
    _pid = fork();
    
    if (_pid == -1)
    {
        Logger::log(Logger::ERROR, "[CgiManager::execute] fork() failed: %s", strerror(errno));
        close(_stdoutPipe[0]);
        close(_stdoutPipe[1]);
        _pipeCreated = false;
        _state = CGI_ERROR;
        return;
    }
    
    if (_pid == 0)
    {
        Logger::log(Logger::TRACE, "[CgiManager::execute] CHILD PROCESS starting");
        close(_stdoutPipe[0]);
        
        Logger::log(Logger::TRACE, "[CgiManager::execute] Redirecting stdout to pipe");
        dup2(_stdoutPipe[1], STDOUT_FILENO);
        close(_stdoutPipe[1]);
        
        // Logger::log(Logger::TRACE, "[CgiManager::execute] Executing: /usr/bin/python3 %s", _path.c_str());
        char* args[] = {
            const_cast<char*>("/usr/bin/python3"),
            const_cast<char*>(_path.c_str()),
            NULL
        };
        
        execve("/usr/bin/python3", args, NULL);
        
        Logger::log(Logger::ERROR, "[CgiManager::execute] execve() failed: %s", strerror(errno));
        exit(1);
    }
    else
    {
        Logger::log(Logger::TRACE, "[CgiManager::execute] PARENT PROCESS - Child PID: %d", _pid);
        close(_stdoutPipe[1]);
        _stdoutPipe[1] = -1;
        
        Logger::log(Logger::TRACE, "[CgiManager::execute] Setting pipe to non-blocking");
        fcntl(_stdoutPipe[0], F_SETFL, O_NONBLOCK);
        
        _state = CGI_EXECUTING;
        _lastActivity = time(NULL);
        _cgiOutput.clear();
        
        Logger::log(Logger::DEBUG, "[CgiManager::execute] CGI process started successfully");
        Logger::log(Logger::DEBUG, "  PID: %d", _pid);
        Logger::log(Logger::DEBUG, "  Script: %s", _path.c_str());
        Logger::log(Logger::DEBUG, "  Executor: %s", _execPath.c_str());
        Logger::log(Logger::DEBUG, "  State: %s", getStateStr(_state).c_str());
    }
}


void CgiManager::parseOutput()
{
    Logger::log(Logger::TRACE, "[CgiManager::parseOutput] START - State: %s", getStateStr(_state).c_str());
    
    if (_state != CGI_EXECUTING)
    {
        Logger::log(Logger::WARNING, "[CgiManager::parseOutput] Not in EXECUTING state");
        return;
    }
    
    char buffer[8192];
    ssize_t bytesRead;
    size_t totalRead = 0;
    
    while ((bytesRead = read(_stdoutPipe[0], buffer, sizeof(buffer) - 1)) > 0)
    {
        buffer[bytesRead] = '\0';
        _cgiOutput.append(buffer, bytesRead);
        _lastActivity = time(NULL);
        totalRead += bytesRead;
        
        Logger::log(Logger::TRACE, "[CgiManager::parseOutput] Read %ld bytes from CGI output", bytesRead);
        Logger::log(Logger::TRACE, "[CgiManager::parseOutput] Buffer content (first 100 chars): %.*s", 
                    (int)(bytesRead > 100 ? 100 : bytesRead), buffer);
    }
    
    if (bytesRead == 0)
    {
        Logger::log(Logger::DEBUG, "[CgiManager::parseOutput] CGI finished - Total output: %zu bytes", 
                   _cgiOutput.size());
        close(_stdoutPipe[0]);
        _stdoutPipe[0] = -1;
        _state = CGI_FINISHED;
        
        Logger::log(Logger::DEBUG, "[CgiManager::parseOutput] Final CGI output:");
        Logger::log(Logger::DEBUG, "  Size: %zu bytes", _cgiOutput.size());
        if (!_cgiOutput.empty())
        {
            Logger::log(Logger::DEBUG, "  First line: %.*s", 
                       (int)(_cgiOutput.find('\n') != std::string::npos ? _cgiOutput.find('\n') : 50),
                       _cgiOutput.c_str());
        }
    }
    else if (bytesRead < 0 && errno != EAGAIN && errno != EWOULDBLOCK)
    {
        Logger::log(Logger::ERROR, "[CgiManager::parseOutput] Read error: %s", strerror(errno));
        _state = CGI_ERROR;
    }
    else if (bytesRead == -1 && (errno == EAGAIN || errno == EWOULDBLOCK))
    {
        Logger::log(Logger::TRACE, "[CgiManager::parseOutput] No data available (non-blocking)");
        Logger::log(Logger::TRACE, "[CgiManager::parseOutput] Current buffer size: %zu bytes", 
                   _cgiOutput.size());
    }
    
    Logger::log(Logger::TRACE, "[CgiManager::parseOutput] END - State: %s, Output size: %zu", 
               getStateStr(_state).c_str(), _cgiOutput.size());
}


void CgiManager::terminate()
{
    if (_pid > 0 && _state == CGI_EXECUTING)
    {
        kill(_pid, SIGTERM);
        waitpid(_pid, NULL, 0);
        _pid = -1;
        _state = CGI_ERROR;
        Logger::log(Logger::WARNING, "[CgiManager::terminate] CGI process terminated");
    }
}

std::string CgiManager::buildHttpResponse()
{
    Logger::log(Logger::TRACE, "[CgiManager::buildHttpResponse] START - State: %s", getStateStr(_state).c_str());
    
    if (_state != CGI_FINISHED)
    {
        Logger::log(Logger::ERROR, "[CgiManager::buildHttpResponse] Cannot build response: CGI not finished (state: %s)", 
                   getStateStr(_state).c_str());
        return "";
    }
    
    std::string response;
    
    size_t headerEnd = _cgiOutput.find("\r\n\r\n");
    
    if (headerEnd != std::string::npos)
    {
        Logger::log(Logger::DEBUG, "[CgiManager::buildHttpResponse] CGI output contains headers");
        response = _cgiOutput;
    }
    else
    {
        Logger::log(Logger::DEBUG, "[CgiManager::buildHttpResponse] Adding headers to CGI output");
        response = "HTTP/1.1 200 OK\r\n";
        response += "Content-Type: text/html\r\n";
        response += "Content-Length: " + intToString(_cgiOutput.size()) + "\r\n";
        response += "\r\n";
        response += _cgiOutput;
    }
    
    Logger::log(Logger::DEBUG, "[CgiManager::buildHttpResponse] Response built:");
    Logger::log(Logger::DEBUG, "  Total size: %zu bytes", response.size());
    Logger::log(Logger::DEBUG, "  Header size: %zu bytes", response.find("\r\n\r\n") + 4);
    Logger::log(Logger::DEBUG, "  Body size: %zu bytes", response.size() - (response.find("\r\n\r\n") + 4));
    
    size_t firstNewline = response.find('\n');
    if (firstNewline != std::string::npos)
    {
        Logger::log(Logger::TRACE, "[CgiManager::buildHttpResponse] First line: %s", 
                   response.substr(0, firstNewline).c_str());
    }
    
    _cgiOutput.clear();
    
    Logger::log(Logger::TRACE, "[CgiManager::buildHttpResponse] END");
    
    return response;
}


void CgiManager::checkProcess()
{
    Logger::log(Logger::TRACE, "[CgiManager::checkProcess] START - PID: %d, State: %s", 
                _pid, getStateStr(_state).c_str());
    
    if (_pid <= 0 || _state == CGI_FINISHED || _state == CGI_ERROR)
    {
        Logger::log(Logger::TRACE, "[CgiManager::checkProcess] No active process to check");
        return;
    }
    
    int status;
    pid_t result = waitpid(_pid, &status, WNOHANG);
    
    if (result == -1)
    {
        Logger::log(Logger::ERROR, "[CgiManager::checkProcess] waitpid failed: %s", strerror(errno));
        _state = CGI_ERROR;
        if (_request)
            _request->setError(500);
    }
    else if (result > 0)
    {
        _childStatus = status;
        Logger::log(Logger::DEBUG, "[CgiManager::checkProcess] Process %d terminated", _pid);
        
        if (WIFEXITED(status))
        {
            int exit_code = WEXITSTATUS(status);
            Logger::log(Logger::DEBUG, "[CgiManager::checkProcess] Exit code: %d", exit_code);
            
            if (exit_code != 0)
            {
                Logger::log(Logger::ERROR, "[CgiManager::checkProcess] CGI script failed with exit code %d", exit_code);
                _state = CGI_ERROR;
                if (_request)
                    _request->setError(502);
            }
            else if (_state != CGI_FINISHED)
            {
                Logger::log(Logger::DEBUG, "[CgiManager::checkProcess] Process exited normally");
                _state = CGI_FINISHED;
            }
        }
        else if (WIFSIGNALED(status))
        {
            int signal_num = WTERMSIG(status);
            Logger::log(Logger::ERROR, "[CgiManager::checkProcess] Killed by signal %d", signal_num);
            _state = CGI_ERROR;
            if (_request)
                _request->setError(502);
        }
    }
    else
    {
        Logger::log(Logger::TRACE, "[CgiManager::checkProcess] Process %d still running", _pid);
        
        time_t now = time(NULL);
        time_t elapsed = now - _lastActivity;
        Logger::log(Logger::TRACE, "[CgiManager::checkProcess] Time since last activity: %ld seconds", elapsed);
        
        if (elapsed > REQUEST_DEFAULT_CGI_TIMEOUT)
        {
            Logger::log(Logger::WARNING, "[CgiManager::checkProcess] CGI process timeout after %ld seconds", elapsed);
            terminate();
            _state = CGI_ERROR;
            if (_request)
                _request->setError(504);
        }
    }
    
    Logger::log(Logger::TRACE, "[CgiManager::checkProcess] END - New State: %s", getStateStr(_state).c_str());
}