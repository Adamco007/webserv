#include "request.hpp"
#include "webserver.hpp"

std::string	Request::getParseStateStr(e_parse_state state)
{
	switch (state)
	{
		case INIT:
			return "INIT";
		case REQUEST_LINE_METHOD:
			return "REQUEST_LINE_METHOD";
		case REQUEST_LINE_URI:
			return "REQUEST_LINE_URI";
		case REQUEST_LINE_HTTP_VERSION:
			return "REQUEST_LINE_HTTP_VERSION";
		case REQUEST_LINE_END:
			return "REQUEST_LINE_END";
		case HEADERS_INIT:
			return "HEADERS_INIT";
		case HEADERS_PARSE_KEY:
			return "HEADERS_PARSE_KEY";
		case HEADERS_PARSE_VALUE:
			return "HEADERS_PARSE_VALUE";
		case HEADERS_PARSE_END:
			return "HEADERS_PARSE_END";
		case HEADERS_END:
			return "HEADERS_END";
		case BODY_INIT:
			return "BODY_INIT";
		case BODY_PROCESS:
			return "BODY_PROCESS";
		case BODY_END:
			return "BODY_END";
		case CGI_INIT:
			return "CGI_INIT";
		case CGI_PROCESS:
			return "CGI_PROCESS";
		case CGI_END:
			return "CGI_END";
		case FINISH:
			return "FINISH";
		default:
			return "UNKNOWN";
	}
}

Request::Request(Client *client) : 
	_client(client), _server(NULL), _location(NULL), 
	_rawRequest(""), _method(""), _uri(""), _path(""), _httpVersion(""), 
	_bodyPath(""), _bodyFd(-1), _bodyIsTmp(false), _bodySize(0),
	_isChunked(false), _cgiManager(NULL), _contentLength(0), 
	_chunkSize(-1), _timeout(0), _state(Request::INIT), 
	_stateCode(REQUEST_DEFAULT_STATE_CODE)
{
	this->_initServer();
}

Request::Request(const Request &src) : 
	_client(src._client), _server(src._server), _location(src._location),
	_rawRequest(src._rawRequest), _method(src._method), _uri(src._uri),
	_path(src._path), _query(src._query), _httpVersion(src._httpVersion),
	_bodyPath(src._bodyPath), _bodyFd(src._bodyFd), _bodyIsTmp(src._bodyIsTmp),
	_bodySize(src._bodySize), _headers(src._headers), 
	_tmpHeaderKey(src._tmpHeaderKey), _tmpHeaderValue(src._tmpHeaderValue),
	_isChunked(src._isChunked), _cgiManager(src._cgiManager),
	_contentLength(src._contentLength), _chunkSize(src._chunkSize),
	_timeout(src._timeout), _state(src._state), _stateCode(src._stateCode)
{
}

Request::~Request(void)
{
	if (_cgiManager)
	{
		delete _cgiManager;
		_cgiManager = NULL;
	}
	if (_bodyFd != -1)
	{
		close(_bodyFd);
		_bodyFd = -1;
	}
	if (!_bodyPath.empty() && _bodyIsTmp)
	{
		remove(_bodyPath.c_str());
	}
}

Request &Request::operator=(const Request &rhs)
{
	if (this != &rhs)
	{
		this->_client = rhs._client;
		this->_server = rhs._server;
		this->_location = rhs._location;
		this->_rawRequest = rhs._rawRequest;
		this->_method = rhs._method;
		this->_uri = rhs._uri;
		this->_path = rhs._path;
		this->_query = rhs._query;
		this->_httpVersion = rhs._httpVersion;
		
		if (this->_bodyFd != -1)
		{
			close(this->_bodyFd);
			this->_bodyFd = -1;
		}
		if (!this->_bodyPath.empty() && this->_bodyIsTmp)
		{
			remove(this->_bodyPath.c_str());
		}
		
		this->_bodyPath = rhs._bodyPath;
		this->_bodyFd = rhs._bodyFd;
		this->_bodyIsTmp = rhs._bodyIsTmp;
		this->_bodySize = rhs._bodySize;
		
		this->_headers = rhs._headers;
		this->_tmpHeaderKey = rhs._tmpHeaderKey;
		this->_tmpHeaderValue = rhs._tmpHeaderValue;
		this->_isChunked = rhs._isChunked;
		this->_cgiManager = rhs._cgiManager;
		this->_contentLength = rhs._contentLength;
		this->_chunkSize = rhs._chunkSize;
		this->_state = rhs._state;
		this->_stateCode = rhs._stateCode;
		this->_timeout = rhs._timeout;
	}
	return *this;
}


void	Request::parse(const std::string &rawRequest)
{
	if (this->_state == Request::FINISH)
		return ;
	if (this->_state == Request::INIT)
	{
		Logger::log(Logger::INFO, "the request parse function should be working");
		Logger::log(Logger::INFO, "%.*s", 25, rawRequest.substr(0, rawRequest.find("\n")).c_str());
		this->_initTimeout();
	}
	

	if (rawRequest.empty())
	{
		Logger::log(Logger::WARNING, "Empty request");
		return ;
	}
	this->_rawRequest += rawRequest;

	Logger::log(Logger::INFO, "Parsing request: %s", this->_rawRequest.c_str());

	this->_parseRequestLine();
	this->_parseHeaders();
	this->_parseBody();
}


void	Request::_parseRequestLine(void)
{
	if (this->_state > Request::REQUEST_LINE_END)
		return (Logger::log(Logger::TRACE, "Request line already parsed"));
	if (this->_state == Request::INIT)
		this->_setState(Request::REQUEST_LINE_METHOD);

	if (this->_state == Request::REQUEST_LINE_METHOD)
		this->_parseMethod();
	if (this->_state == Request::REQUEST_LINE_URI)
		this->_parseUri();
	if (this->_state == Request::REQUEST_LINE_HTTP_VERSION)
		this->_parseHttpVersion();
	if (this->_state == Request::REQUEST_LINE_END)
	{
		this->_rawRequest.erase(0, this->_rawRequest.find_first_not_of(" \t"));
		if (this->_rawRequest.empty())
			return ;
		if (this->_rawRequest[0] == '\n')
		{
			this->_rawRequest.erase(0, 1);
			return (this->_setState(Request::HEADERS_INIT));
		}
		if (this->_rawRequest[0] == '\r')
		{
			if (this->_rawRequest.size() < 2)
				return ;
			if (this->_rawRequest[1] == '\n')
			{
				this->_rawRequest.erase(0, 2);
				return (this->_setState(Request::HEADERS_INIT));
			}
			return (this->setError(400));
		}
		return (this->setError(400));
	}	
}

void	Request::_parseMethod(void)
{
	size_t	i = 0;
	size_t	rawSize = this->_rawRequest.size();
	bool	found = false;
	while (i < rawSize)
	{
		if (this->_rawRequest[i] == ' ')
		{
			found = true;
			break;
		}
		if (!std::isalpha(this->_rawRequest[i]))
			return (this->setError(400));
		this->_method += this->_rawRequest[i];
		i++;
	}
	this->_rawRequest.erase(0, found ? i + 1 : i);
	if (found)
	{
		if (this->_method.empty())
			return (this->setError(400));
		
		if(this->_method != "GET" && this->_method != "POST" && this->_method != "DELETE")
			return (this->setError(405));
		Logger::log(Logger::TRACE, "Method: %s", this->_method.c_str());
		this->_setState(Request::REQUEST_LINE_URI);
	}
}

void	Request::_parseUri(void)
{
	size_t	i = 0;
	size_t	rawSize = this->_rawRequest.size();
	bool	found = false;
	while (i < rawSize)
	{
		if (this->_uri.empty() && (this->_rawRequest[i] == ' ' || this->_rawRequest[i] == '\t'))
		{
			i++;
			continue;
		}
		if (this->_rawRequest[i] == ' ')
		{
			found = true;
			break;
		}
		if (!std::isprint(this->_rawRequest[i]))
			return (this->setError(400));
		this->_uri += this->_rawRequest[i];
		i++;
	}
	this->_rawRequest.erase(0, found ? i + 1 : i);
	if (found)
	{
		if (this->_uri.empty())
			return (this->setError(400));
		if (this->_processUri() == -1)
			return ;
		Logger::log(Logger::TRACE, "URI: %s", this->_uri.c_str());
		return (this->_setState(Request::REQUEST_LINE_HTTP_VERSION));
	}
}

void	Request::_parseHttpVersion(void)
{
	size_t	i = 0;
	size_t	rawSize = this->_rawRequest.size();
	bool	found = false;
	while (i < rawSize)
	{
		if (this->_httpVersion.empty() && (this->_rawRequest[i] == ' ' || this->_rawRequest[i] == '\t'))
		{
			i++;
			continue;
		}
		if (this->_rawRequest[i] != 'H' && this->_rawRequest[i] != 'T' && this->_rawRequest[i] != 'P' && this->_rawRequest[i] != '/' && this->_rawRequest[i] != '.' && !std::isdigit(this->_rawRequest[i]))
		{
			found = true;
			break;
		}
		this->_httpVersion += this->_rawRequest[i];
		i++;
	}
	this->_rawRequest.erase(0, i);
	if (found)
	{
		if (this->_httpVersion.empty())
			return (this->setError(400));
		
		if(this->_httpVersion != "HTTP/1.1" && this->_httpVersion != "HTTP/1.0")
		    return (this->setError(505));
		this->_setState(Request::REQUEST_LINE_END);
	}
}


void	Request::_parseHeaders(void)
{
	if (this->_state < Request::HEADERS_INIT)
		return (Logger::log(Logger::TRACE, "Request line not parsed yet"));
	if (this->_state > Request::HEADERS_END)
		return (Logger::log(Logger::TRACE, "Headers already parsed"));

	if (this->_state == Request::HEADERS_INIT)
		this->_setState(Request::HEADERS_PARSE_KEY);
	
	if (this->_state == Request::HEADERS_PARSE_KEY)
		this->_parseHeadersKey();
	if (this->_state == Request::HEADERS_PARSE_VALUE)
		this->_parseHeadersValue();
	if (this->_state == Request::HEADERS_PARSE_END)
	{
		this->_rawRequest.erase(0, this->_rawRequest.find_first_not_of(" \t"));
		if (this->_rawRequest.empty())
			return ;
		if (this->_rawRequest[0] == '\n')
		{
			this->_rawRequest.erase(0, 1);
			this->_setState(Request::HEADERS_PARSE_KEY);
			return (this->_parseHeaders());
		}
		if (this->_rawRequest[0] == '\r')
		{
			if (this->_rawRequest.size() < 2)
				return ;
			if (this->_rawRequest[1] == '\n')
			{
				this->_rawRequest.erase(0, 2);
				this->_setState(Request::HEADERS_PARSE_KEY);
				return (this->_parseHeaders());
			}
			return (this->setError(400));
		}
		return (this->setError(400));
	}
}

void	Request::_parseHeadersKey(void)
{
	if (!this->_rawRequest.empty() && (this->_rawRequest[0] == '\r' || this->_rawRequest[0] == '\n'))
	{
		if (this->_rawRequest[0] == '\n')
		{
			this->_rawRequest.erase(0, 1);
			if (!this->_tmpHeaderKey.empty())
				return (this->setError(400));
			return (this->_setState(Request::BODY_INIT));
		}
		if (this->_rawRequest.size() < 2)
			return ;
		if (this->_rawRequest[1] == '\n')
		{
			this->_rawRequest.erase(0, 2);
			if (!this->_tmpHeaderKey.empty())
				return (this->setError(400));
			return (this->_setState(Request::BODY_INIT));
		}
		return (this->setError(400));
	}
	size_t	i = 0;
	size_t	rawSize = this->_rawRequest.size();
	bool	found = false;
	while (i < rawSize)
	{
		if (this->_rawRequest[i] == ' ' || this->_rawRequest[i] == '\t')
			return (this->setError(400));
		if (this->_rawRequest[i] == ':')
		{
			found = true;
			break;
		}
		if (!std::isalnum(this->_rawRequest[i]) && this->_rawRequest[i] != '-' && this->_rawRequest[i] != '_')
			return (this->setError(400));
		this->_tmpHeaderKey += this->_rawRequest[i];
		i++;
	}
	this->_rawRequest.erase(0, found ? i + 1 : i);
	if (found)
	{
		if (this->_tmpHeaderKey.empty())
			return (this->setError(400));
		this->_tmpHeaderKey.erase(std::remove_if(this->_tmpHeaderKey.begin(), this->_tmpHeaderKey.end(), ::isspace), this->_tmpHeaderKey.end());
		Logger::log(Logger::TRACE, "Header key: %s", this->_tmpHeaderKey.c_str());
		this->_setState(Request::HEADERS_PARSE_VALUE);
	}

}

void	Request::_parseHeadersValue(void)
{
	size_t	i = 0;
	size_t	rawSize = this->_rawRequest.size();
	bool	found = false;
	while (i < rawSize)
	{
		if (this->_tmpHeaderValue.empty() && (this->_rawRequest[i] == ' ' || this->_rawRequest[i] == '\t'))
		{
			i++;
			continue;
		}
		if (!std::isprint(this->_rawRequest[i]))
		{
			found = true;
			break;
		}
		this->_tmpHeaderValue += this->_rawRequest[i];
		i++;
	}
	this->_rawRequest.erase(0, i);
	if (found)
	{
		if (this->_tmpHeaderValue.empty())
			return (this->setError(400));
		if (this->_headers.find(this->_tmpHeaderKey) != this->_headers.end())
			return (this->setError(400));
		Logger::log(Logger::TRACE, "Header value: %s", this->_tmpHeaderValue.c_str());
		this->_headers[this->_tmpHeaderKey] = this->_tmpHeaderValue;
		this->_tmpHeaderKey.clear();
		this->_tmpHeaderValue.clear();
		this->_setState(Request::HEADERS_PARSE_END);
	}
}


void Request::_parseBody(void)
{
    if (this->_state < Request::BODY_INIT)
        return (Logger::log(Logger::TRACE, "[_parseBody] Headers not parsed yet"));
    if (this->_state > Request::BODY_INIT)
        return (Logger::log(Logger::TRACE, "[_parseBody] Body already parsed"));

    Logger::log(Logger::TRACE, "[_parseBody] Starting body parsing. Content-Length: %llu, Raw size: %zu", 
                _contentLength, _rawRequest.size());

    if (this->isChunked())
        return (this->_parseChunkedBody());

    if (_contentLength > 0) {
        size_t dataToWrite = _rawRequest.size();
        unsigned long long projectedSize = _bodySize + dataToWrite;
        
        Logger::log(Logger::TRACE, "[_parseBody] Current body: %llu, Adding: %zu, Projected: %llu, Content-Length: %llu",
                    _bodySize, dataToWrite, projectedSize, _contentLength);
        
        if (projectedSize > _contentLength) {
            Logger::log(Logger::ERROR, 
                       "[_parseBody] Would exceed Content-Length! Current: %llu, Adding: %zu, Max: %llu",
                       _bodySize, dataToWrite, _contentLength);
            this->setError(413);
            return;
        }
    }

    if (this->_writeBody(_rawRequest) == -1) {
        Logger::log(Logger::ERROR, "[_parseBody] Failed to write body to file");
        return (this->setError(500));
    }
    
    _rawRequest.clear();
    
    if (_bodySize > _server->getMaxBodySize()) {
        Logger::log(Logger::ERROR, 
                   "[_parseBody] Body size %llu exceeds server limit %zu",
                   _bodySize, _server->getMaxBodySize());
        return (this->setError(413));
    }
    
    if (_contentLength > 0) {
        if (_bodySize == _contentLength) {
            Logger::log(Logger::INFO, "[_parseBody] Body complete: %llu bytes", _bodySize);
            return (this->_setState(Request::BODY_END));
        } else if (_bodySize > _contentLength) {
            Logger::log(Logger::ERROR, "[_parseBody] Body size %llu exceeds Content-Length %llu", 
                       _bodySize, _contentLength);
            return (this->setError(413));
        }
        Logger::log(Logger::TRACE, "[_parseBody] Body partially received: %llu/%llu bytes", 
                   _bodySize, _contentLength);
    } else {
        if (_rawRequest.empty()) {
            Logger::log(Logger::TRACE, "[_parseBody] No Content-Length, assuming body complete");
            return (this->_setState(Request::BODY_END));
        }
    }
}


void Request::_parseChunkedBody(void)
{
    Logger::log(Logger::TRACE, "[_parseChunkedBody] Starting chunked body parsing");
    
    while (!_rawRequest.empty())
    {
        if (this->_chunkSize == -1)
        {
            size_t pos = _rawRequest.find("\r\n");
            if (pos == std::string::npos) {
                Logger::log(Logger::TRACE, "[_parseChunkedBody] Waiting for chunk size line");
                return;
            }
            
            std::string line = _rawRequest.substr(0, pos);
            std::istringstream iss(line);
            
            iss >> std::hex >> _chunkSize;
            if (iss.fail()) {
                Logger::log(Logger::ERROR, "[_parseChunkedBody] Invalid chunk size: %s", line.c_str());
                this->setError(400);
                return;
            }
            
            _rawRequest.erase(0, pos + 2);
            
            Logger::log(Logger::TRACE, "[_parseChunkedBody] Next chunk size: %d (0x%s)", 
                       _chunkSize, line.c_str());
            
            if (_chunkSize == 0) {
                Logger::log(Logger::INFO, "[_parseChunkedBody] Final chunk received (0)");
                return (this->_setState(Request::BODY_END));
            }
        }
        
        if (_rawRequest.size() < (size_t)_chunkSize + 2) {
            Logger::log(Logger::TRACE, "[_parseChunkedBody] Waiting for chunk data: have %zu, need %d", 
                       _rawRequest.size(), _chunkSize + 2);
            return;
        }
        
        if (_rawRequest[_chunkSize] != '\r' || _rawRequest[_chunkSize + 1] != '\n') {
            Logger::log(Logger::ERROR, "[_parseChunkedBody] Invalid chunk terminator");
            this->setError(400);
            return;
        }
        
        std::string chunkData = _rawRequest.substr(0, _chunkSize);
        if (this->_writeBody(chunkData) == -1) {
            Logger::log(Logger::ERROR, "[_parseChunkedBody] Failed to write chunk");
            return (this->setError(500));
        }
        
        _rawRequest.erase(0, _chunkSize + 2);
        _chunkSize = -1;
        
        if (_bodySize > _server->getMaxBodySize()) {
            Logger::log(Logger::ERROR, 
                       "[_parseChunkedBody] Body size %llu exceeds server limit %zu",
                       _bodySize, _server->getMaxBodySize());
            return (this->setError(413));
        }
    }
}

int Request::_validateFinalBodySize()
{
    Logger::log(Logger::TRACE, "[_validateFinalBodySize] Validating final body size");
    
    if (_isChunked) {
        Logger::log(Logger::TRACE, "[_validateFinalBodySize] Chunked encoding - skipping Content-Length validation");
        return 0;
    }
    
    if (_contentLength == 0) {
        Logger::log(Logger::TRACE, "[_validateFinalBodySize] No Content-Length header - skipping validation");
        return 0;
    }
    
    if (_bodySize != _contentLength) {
        Logger::log(Logger::ERROR, 
                   "[_validateFinalBodySize] Body size mismatch! Content-Length: %llu, Actual: %llu",
                   _contentLength, _bodySize);
        
        if (_bodySize < _contentLength) {
            Logger::log(Logger::ERROR, "[_validateFinalBodySize] Incomplete body: missing %llu bytes",
                       _contentLength - _bodySize);
            return -1;
        } else {
            Logger::log(Logger::ERROR, "[_validateFinalBodySize] Body larger than Content-Length");
            return -1;
        }
    }
    
    Logger::log(Logger::INFO, "[_validateFinalBodySize] Body validation passed: %llu bytes", _bodySize);
    return 0;
}


int	Request::_writeBody(const std::string &data)
{
	if (this->_bodyFd == -1)
	{
		Logger::log(Logger::ERROR, "[_writeBody] File descriptor not set");
		return -1;
	}
	ssize_t written = ::write(this->_bodyFd, data.c_str(), data.size());
	if (written == -1)
	{
		Logger::log(Logger::ERROR, "[_writeBody] Error writing to file: %s", strerror(errno));
		return -1;
	}
	this->_bodySize += written;
	return 0;
}

void Request::_setState(e_parse_state state)
{
    if (this->_state == Request::FINISH) {
        Logger::log(Logger::TRACE, "[_setState] Request already finished");
        return;
    }
    
    if (this->_state == state) {
        Logger::log(Logger::TRACE, "[_setState] Request already in state: %s", 
                    getParseStateStr(state).c_str());
        return;
    }

    Logger::log(Logger::TRACE, "[_setState] Transition: %s -> %s", 
                getParseStateStr(this->_state).c_str(), 
                getParseStateStr(state).c_str());

    this->_state = state;

    switch (this->_state) {
        case Request::BODY_INIT: {
            this->_setHeaderState();
            if (this->_state == Request::FINISH) {
                Logger::log(Logger::TRACE, "[_setState] Request finished during header state setup");
                return;
            }
            
            if (this->_method != "POST" && this->_method != "DELETE") {
                if (this->_cgiManager) {
                    this->_setState(Request::CGI_INIT);
                } else {
                    this->_setState(Request::FINISH);
                }
                return;
            }
            
            this->setTimeout(REQUEST_DEFAULT_BODY_TIMEOUT);
            
            this->_defineBodyDestination();
            
            Logger::log(Logger::TRACE, "[_setState] Body will be stored at: %s", 
                        this->_bodyPath.c_str());
            break;
        }
        case Request::BODY_END: {
    Logger::log(Logger::TRACE, "[_setState] Body parsing complete, validating...");
    
    if (!_isChunked && _contentLength > 0) {
        if (_bodySize != _contentLength) {
            Logger::log(Logger::ERROR, 
                       "[_setState] Body size mismatch! Content-Length: %llu, Actual: %llu", 
                       _contentLength, _bodySize);
            
            if (_bodySize < _contentLength) {
                Logger::log(Logger::ERROR, "[_setState] Incomplete body: missing %llu bytes", 
                           _contentLength - _bodySize);
                this->setError(400);
            } else {
                Logger::log(Logger::ERROR, "[_setState] Body larger than Content-Length");
                this->setError(413);
            }
            return;
        }
        
        Logger::log(Logger::INFO, "[_setState] Body validation passed: %llu bytes", _bodySize);
    } else if (_isChunked) {
        Logger::log(Logger::TRACE, "[_setState] Chunked body completed: %llu bytes", _bodySize);
    }
    
    if (_bodySize > _server->getMaxBodySize()) {
        Logger::log(Logger::ERROR, 
                   "[_setState] Body size %llu exceeds server limit %zu", 
                   _bodySize, _server->getMaxBodySize());
        this->setError(413);
        return;
    }
    
    if (this->_cgiManager) {
        Logger::log(Logger::TRACE, "[_setState] Moving to CGI_INIT");
        this->_setState(Request::CGI_INIT);
    } else {
        Logger::log(Logger::TRACE, "[_setState] Moving to FINISH");
        this->_setState(Request::FINISH);
    }
    break;
}
        case Request::CGI_INIT: {
            Logger::log(Logger::TRACE, "[_setState] Initializing CGI...");
            
            epoll_event ev;
            ev.events = RESPONSE_FLAGS;
            ev.data.fd = this->_client->getFd();
            
            int ret = epoll_ctl(this->_client->getEpollFd(), EPOLL_CTL_MOD, 
                               this->_client->getFd(), &ev);
            if (ret < 0) {
                Logger::log(Logger::ERROR, 
                           "[_setState] Failed to modify epoll for CGI: %s", 
                           strerror(errno));
                this->setError(500);
                return;
            }
            
            this->setTimeout(REQUEST_DEFAULT_CGI_TIMEOUT);
            
            if (this->_cgiManager) {
                try {
                    this->_cgiManager->execute();
                    Logger::log(Logger::TRACE, "[_setState] CGI execution started");
                } catch (const std::exception& e) {
                    Logger::log(Logger::ERROR, 
                               "[_setState] CGI execution failed: %s", 
                               e.what());
                    this->setError(500);
                }
            } else {
                Logger::log(Logger::ERROR, "[_setState] No CGI manager available");
                this->setError(500);
            }
            break;
        }
        
        case Request::CGI_END: {
            Logger::log(Logger::TRACE, "[_setState] CGI processing complete");
            
            this->_setState(Request::FINISH);
            break;
        }
        
        case Request::FINISH: {
            Logger::log(Logger::INFO, "[_setState] Request processing complete");
            
            this->_timeout = 0;
            
            if (this->_client) {
                epoll_event ev;
                ev.events = RESPONSE_FLAGS;
                ev.data.fd = this->_client->getFd();
                
                int ret = epoll_ctl(this->_client->getEpollFd(), EPOLL_CTL_MOD, 
                                   this->_client->getFd(), &ev);
                if (ret < 0) {
                    Logger::log(Logger::ERROR, 
                               "[_setState] Failed to set epoll for response: %s", 
                               strerror(errno));
                } else {
                    Logger::log(Logger::TRACE, 
                               "[_setState] Client %d set to response mode", 
                               this->_client->getFd());
                }
            }
            
            Logger::log(Logger::DEBUG, 
                       "[_setState] Request summary - Method: %s, Path: %s, Size: %llu, StateCode: %d",
                       this->_method.c_str(), this->_path.c_str(), 
                       this->_bodySize, this->_stateCode);
            break;
        }
        
        default:
            Logger::log(Logger::TRACE, "[_setState] Entered state: %s", 
                        getParseStateStr(this->_state).c_str());
            break;
    }
}

int	Request::_validatePath(void)
{
	Logger::log(Logger::TRACE, "========== START _validatePath() ==========");
	
	if (_path.empty() || _path[0] != '/')
	{
		Logger::log(Logger::ERROR, "[_validatePath] Invalid path: %s", _path.c_str());
		this->setError(400);
		return (-1);
	}
	std::string cleanPath = _path;
	size_t pos;
	while ((pos = cleanPath.find("/../")) != std::string::npos)
	{
		if (pos == 0)
		{
			Logger::log(Logger::ERROR, "[_validatePath] Path traversal detected: %s", _path.c_str());
			this->setError(403);
			return (-1);
		}
		
		size_t prevSlash = cleanPath.rfind('/', pos - 1);
		if (prevSlash != std::string::npos)
		{
			cleanPath.erase(prevSlash, pos - prevSlash + 3);
		}
		else
		{
			Logger::log(Logger::ERROR, "[_validatePath] Path traversal detected: %s", _path.c_str());
			this->setError(403);
			return (-1);
		}
	}
	
	if (cleanPath.find("//") != std::string::npos ||
		cleanPath.find("/./") != std::string::npos ||
		cleanPath.find("\\") != std::string::npos ||
		cleanPath.find("~") != std::string::npos)
	{
		Logger::log(Logger::ERROR, "[_validatePath] Suspicious path pattern: %s", _path.c_str());
		this->setError(400);
		return (-1);
	}
	
	if (_path.length() > 4096)
	{
		Logger::log(Logger::ERROR, "[_validatePath] Path too long: %zu characters", _path.length());
		this->setError(414);
		return (-1);
	}
	
	Logger::log(Logger::TRACE, "[_validatePath] Path validated successfully: %s", _path.c_str());
	Logger::log(Logger::TRACE, "========== END _validatePath() ==========");
	return (0);
}

void	Request::_setHeaderState(void)
{
	Logger::log(Logger::INFO, "setting the header state");
	
	int serverResult = this->_findServer();
	if (serverResult == -1)
	{
		Logger::log(Logger::TRACE, "[_setHeaderState] _findServer() returned error");
		this->_setState(Request::FINISH);
		return ;
	}
	
	if (this->_server == NULL)
	{
		Logger::log(Logger::ERROR, "[_setHeaderState] _server is NULL!");
		this->setError(500);
		this->_setState(Request::FINISH);
		return ;
	}
	
	if (this->_findLocation() == -1)
	{
		Logger::log(Logger::TRACE, "[_setHeaderState] Location not found");
	}
	if (this->_validatePath() == -1 || 
		this->_checkMethod() == -1 || 
		this->_checkTransferEncoding() == -1 || 
		this->_checkClientMaxBodySize() == -1 || 
		this->_checkCgi() == -1)
	{
		Logger::log(Logger::TRACE, "[_setHeaderState] One of the checks failed");
		return ;
	}
	
	Logger::log(Logger::TRACE, "[_setHeaderState] All checks passed");
}

void	Request::setError(int code)
{
	this->_stateCode = code;
	this->_setState(Request::FINISH);
}

int	Request::_processUri(void)
{
	if (urlDecode(this->_uri) == -1)
		return (this->setError(400), -1);
	
	if (_uri.find("..") != std::string::npos ||
		_uri.find("//") != std::string::npos ||
		_uri.find("~") != std::string::npos)
	{
		Logger::log(Logger::ERROR, "[_processUri] Potential path traversal attack detected: %s", _uri.c_str());
		this->setError(403);
		return (-1);
	}
	if (_uri.find('\0') != std::string::npos)
	{
		Logger::log(Logger::ERROR, "[_processUri] Null byte detected in URI: %s", _uri.c_str());
		this->setError(400);
		return (-1);
	}
	
	size_t pos = this->_uri.find('?');
	if (pos != std::string::npos)
	{
		this->_path = this->_uri.substr(0, pos);
		this->_query = this->_uri.substr(pos + 1);
	}
	else
		this->_path = this->_uri;
	
	if (_path.find("../") != std::string::npos || 
		_path.find("/..") != std::string::npos ||
		_path.find("/./") != std::string::npos)
	{
		Logger::log(Logger::ERROR, "[_processUri] Path traversal detected in path: %s", _path.c_str());
		this->setError(403);
		return (-1);
	}
	
	return (0);
}


int	Request::_findServer(void)
{
	Logger::log(Logger::TRACE, "========== START _findServer() ==========");
	
	if (this->_client == NULL)
	{
		Logger::log(Logger::ERROR, "[_findServer] Client is NULL");
		this->setError(500);
		Logger::log(Logger::TRACE, "========== END _findServer() ==========");
		return (-1);
	}
	
	std::string host = this->_headers["Host"];
	
	Socket* socket = this->_client->getSocket();
	if (socket == NULL)
	{
		Logger::log(Logger::ERROR, "[_findServer] Socket is NULL");
		this->setError(500);
		Logger::log(Logger::TRACE, "========== END _findServer() ==========");
		return (-1);
	}

	std::vector<VirtualServer*> servers = socket->getVirtualServers();
	Logger::log(Logger::TRACE, "[_findServer] Found %zu virtual servers on this socket", servers.size());
	
	if (servers.empty())
	{
		Logger::log(Logger::ERROR, "[_findServer] No virtual servers on this socket");
		this->setError(500);
		Logger::log(Logger::TRACE, "========== END _findServer() ==========");
		return (-1);
	}
	
	if (host.empty())
	{
		Logger::log(Logger::WARNING, "[_findServer] No Host header provided");
		this->_server = servers[0];
		Logger::log(Logger::TRACE, "[_findServer] Using default server (no Host): %s", 
				   this->_server->getServerName().c_str());
		Logger::log(Logger::TRACE, "========== END _findServer() ==========");
		return (1);
	}
	
	Logger::log(Logger::TRACE, "[_findServer] Host header: %s", host.c_str());
	
	std::string hostWithoutPort = host;
	size_t colonPos = host.find(":");
	if (colonPos != std::string::npos) {
		hostWithoutPort = host.substr(0, colonPos);
	}
	
	Logger::log(Logger::TRACE, "[_findServer] Looking for server matching: %s", hostWithoutPort.c_str());
	
	for (size_t i = 0; i < servers.size(); i++)
	{
		Logger::log(Logger::TRACE, "[_findServer] Server %zu: name='%s'", 
				   i, servers[i]->getServerName().c_str());
	}
	
	bool found = false;
	for (std::vector<VirtualServer*>::iterator it = servers.begin(); it != servers.end(); ++it)
	{
		std::string serverName = (*it)->getServerName();
		
		Logger::log(Logger::TRACE, "[_findServer] Comparing: host='%s' vs server='%s'", 
				   hostWithoutPort.c_str(), serverName.c_str());
		
		if (serverName == hostWithoutPort)
		{
			this->_server = *it;
			found = true;
			Logger::log(Logger::TRACE, "[_findServer] MATCH! Selected server: %s", serverName.c_str());
			break;
		}
	}
	
	if (!found)
	{
		Logger::log(Logger::WARNING, "[_findServer] No server found for host: %s", hostWithoutPort.c_str());
		this->_server = servers[0];
		Logger::log(Logger::TRACE, "[_findServer] Using first server as default: %s", 
				   this->_server->getServerName().c_str());
	}
	
	Logger::log(Logger::TRACE, "[_findServer] Successfully found server: %s", 
			   this->_server ? this->_server->getServerName().c_str() : "NULL");
	Logger::log(Logger::TRACE, "========== END _findServer() ==========");
	
	if (this->_server == NULL)
	{
		Logger::log(Logger::ERROR, "[_findServer] _server is NULL after search!");
		this->setError(500);
		return (-1);
	}
	
	return (1);
}

int	Request::_findLocation(void)
{
    Logger::log(Logger::TRACE, "========== START _findLocation() ==========");
    
    if (this->_server == NULL)
    {
        Logger::log(Logger::ERROR, "[_findLocation] Server is NULL");
        this->setError(500);
        Logger::log(Logger::TRACE, "========== END _findLocation() ==========");
        return (-1);
    }
    
    Logger::log(Logger::TRACE, "[_findLocation] Looking for location for path: %s", this->_path.c_str());
    Logger::log(Logger::TRACE, "[_findLocation] Server: %s", this->_server->getServerName().c_str());
    
    LocationBlock* locationFound = NULL;
    std::vector<LocationBlock*> locations = this->_server->getLocations();
    
    Logger::log(Logger::TRACE, "[_findLocation] Server has %zu locations", locations.size());
    
    for (size_t i = 0; i < locations.size(); i++)
    {
        std::string locPath = locations[i]->getPath();
        Logger::log(Logger::TRACE, "[_findLocation] Location %zu: path='%s', type=%s", 
                   i, locPath.c_str(), 
                   locations[i]->type() == LOC_STATIC ? "STATIC" : "NON_STATIC");
    }
    
    int lastClosestMatch = -1;
    
    for (std::vector<LocationBlock*>::iterator it = locations.begin(); it != locations.end(); ++it)
    {
        std::string path = (*it)->getPath();
        if (this->_checkPathsMatch(this->_path, path))
        {
            Logger::log(Logger::TRACE, "[_findLocation] Path matches location: %s", path.c_str());
            if ((int)path.size() > lastClosestMatch)
            {
                lastClosestMatch = path.size();
                locationFound = *it;
                Logger::log(Logger::TRACE, "[_findLocation] New best match: %s (length: %zu)", 
                           path.c_str(), path.size());
            }
        }
        else
        {
            Logger::log(Logger::TRACE, "[_findLocation] Path does NOT match location: %s", path.c_str());
        }
    }
    
    this->_location = locationFound;
    
    if (this->_location == NULL)
    {
        Logger::log(Logger::TRACE, "[_findLocation] No location found for path: %s", this->_path.c_str());
    }
    else
    {
        Logger::log(Logger::TRACE, "[_findLocation] Selected location: %s (type: %s)", 
                   this->_location->getPath().c_str(),
                   this->_location->type() == LOC_STATIC ? "STATIC" : "NON_STATIC");
    }
    
    Logger::log(Logger::TRACE, "========== END _findLocation() ==========");
    return (0);
}



int	Request::_checkTransferEncoding(void)
{
	if (this->_headers.find("Transfer-Encoding") != this->_headers.end())
	{
		if (this->_headers["Transfer-Encoding"] == "chunked")
			this->_isChunked = true;
		else if (this->_headers["Transfer-Encoding"] != "identity")
		{
			Logger::log(Logger::ERROR, "[_checkTransferEncoding] Transfer-Encoding not supported: %s", 
						this->_headers["Transfer-Encoding"].c_str());
			this->setError(501);
			return (-1);
		}
	}
	return (0);
}




int Request::_checkClientMaxBodySize(void)
{
    if (_headers.find("Content-Length") != _headers.end())
    {
        std::string clStr = _headers["Content-Length"];
        for (size_t i = 0; i < clStr.size(); i++) {
            if (!isdigit(clStr[i])) {
                Logger::log(Logger::ERROR, 
                           "[_checkClientMaxBodySize] Invalid Content-Length (non-digit): %s", 
                           clStr.c_str());
                this->setError(400);
                return -1;
            }
        }
        _contentLength = std::strtoull(clStr.c_str(), NULL, 10);
        if (errno == ERANGE) {
            Logger::log(Logger::ERROR, 
                       "[_checkClientMaxBodySize] Content-Length too large: %s", 
                       clStr.c_str());
            this->setError(413);
            return -1;
        }
        
        Logger::log(Logger::TRACE, "[_checkClientMaxBodySize] Content-Length: %llu", _contentLength);
    }
    
    if (_contentLength > _server->getMaxBodySize())
    {
        Logger::log(Logger::ERROR, 
                   "[_checkClientMaxBodySize] Content-Length %llu exceeds server limit %zu", 
                   _contentLength, _server->getMaxBodySize());
        this->setError(413);
        return -1;
    }
    
    return 0;
}
int	Request::_checkMethod(void)
{
	if (this->_location == NULL)
		return (0);
	
	const std::vector<std::string>& allowedMethods = _location->getAllowedMethods();
	
	if (allowedMethods.empty())
	{
		Logger::log(Logger::TRACE, "[_checkMethod] No methods explicitly allowed in location, denying all");
		this->setError(405);
		return (-1);
	}
	
	bool methodAllowed = false;
	for (size_t i = 0; i < allowedMethods.size(); i++)
	{
		if (allowedMethods[i] == _method)
		{
			methodAllowed = true;
			break;
		}
	}
	
	if (!methodAllowed)
	{
		Logger::log(Logger::ERROR, "[_checkMethod] Method %s not allowed in location %s", 
					_method.c_str(), _location->getPath().c_str());
		this->setError(403);
		return (-1);
	}
	
	Logger::log(Logger::TRACE, "[_checkMethod] Method %s is allowed in location %s", 
				_method.c_str(), _location->getPath().c_str());
	return (0);
}


int	Request::_checkPathsMatch(const std::string &path, const std::string &parentPath)
{
    Logger::log(Logger::TRACE, "[_checkPathsMatch] Checking if path '%s' matches parent '%s'", 
                path.c_str(), parentPath.c_str());
    
    size_t pathSize = path.size();
    size_t parentPathSize = parentPath.size();
    
    if (path.compare(0, parentPathSize, parentPath) == 0)
    {
        if (pathSize == parentPathSize)
        {
            Logger::log(Logger::TRACE, "[_checkPathsMatch] Exact match");
            return 1;
        }
        if (parentPathSize > 0 && parentPath[parentPathSize - 1] == '/')
        {
            Logger::log(Logger::TRACE, "[_checkPathsMatch] Parent ends with '/', match");
            return 1;
        }
        
        if (path[parentPathSize] == '/')
        {
            Logger::log(Logger::TRACE, "[_checkPathsMatch] Next char is '/', match");
            return 1;
        }
        if (parentPath == "/")
        {
            Logger::log(Logger::TRACE, "[_checkPathsMatch] Parent is root '/', match");
            return 1;
        }
    }
    
    Logger::log(Logger::TRACE, "[_checkPathsMatch] No match");
    return 0;
}

int	Request::_checkCgi(void)
{
    Logger::log(Logger::TRACE, "=== _checkCgi() START ===");
    Logger::log(Logger::TRACE, "Request path: %s", this->_path.c_str());
    
    if (this->_location == NULL)
    {
        Logger::log(Logger::TRACE, "[_checkCgi] No location, returning 0");
        return (0);
    }
    
    Logger::log(Logger::TRACE, "[_checkCgi] Location path: %s, type: %s", 
               this->_location->getPath().c_str(),
               this->_location->type() == LOC_STATIC ? "STATIC" : "NON_STATIC");
    
    if (this->_location->type() != LOC_NONSTATIC)
    {
        Logger::log(Logger::TRACE, "[_checkCgi] Location is not NON_STATIC, returning 0");
        return (0);
    }
    
    Logger::log(Logger::TRACE, "[_checkCgi] Casting to NonStaticLocationBlock");
    NonStaticLocationBlock* nonStaticLoc = dynamic_cast<NonStaticLocationBlock*>(this->_location);
    if (!nonStaticLoc)
    {
        Logger::log(Logger::ERROR, "[_checkCgi] Failed to cast to NonStaticLocationBlock");
        return (0);
    }
    
    std::vector<std::string> allPathsLocations = this->_getAllPathsLocation();
    Logger::log(Logger::TRACE, "[_checkCgi] Generated %zu possible paths", allPathsLocations.size());
    
    const std::map<std::string, std::string>& cgiExtensions = nonStaticLoc->getCgiExtensions();
    Logger::log(Logger::TRACE, "[_checkCgi] CGI extensions count: %zu", cgiExtensions.size());
    
    for (std::map<std::string, std::string>::const_iterator it = cgiExtensions.begin(); 
         it != cgiExtensions.end(); ++it)
    {
        Logger::log(Logger::TRACE, "[_checkCgi] Extension mapping: %s -> %s", 
                   it->first.c_str(), it->second.c_str());
    }
    
    if (cgiExtensions.empty())
    {
        Logger::log(Logger::TRACE, "[_checkCgi] No CGI extensions configured");
        return (0);
    }
    
    for (size_t i = 0; i < allPathsLocations.size(); i++)
    {
        const std::string& path = allPathsLocations[i];
        Logger::log(Logger::TRACE, "[_checkCgi] Checking path [%zu]: %s", i, path.c_str());
        
        std::string extWithDot = getExtension(path, true);
        Logger::log(Logger::TRACE, "[_checkCgi] Extension found: %s", extWithDot.c_str());
        
        std::map<std::string, std::string>::const_iterator it = cgiExtensions.find(extWithDot);
        if (it != cgiExtensions.end())
        {
            Logger::log(Logger::TRACE, "[_checkCgi] Extension %s is in CGI extensions!", extWithDot.c_str());
            
            if (fileExist(path))
            {
                Logger::log(Logger::TRACE, "[_checkCgi] File exists: %s", path.c_str());
                Logger::log(Logger::TRACE, "[_checkCgi] CGI script found: %s (executor: %s)", 
                           path.c_str(), it->second.c_str());
                
                this->setCgi(true, path, it->second);
                Logger::log(Logger::TRACE, "=== _checkCgi() END (CGI found) ===");
                return (0);
            }
            else
            {
                this->setStateCode(STATUS_NOT_FOUND);
                Logger::log(Logger::TRACE, "[_checkCgi] File does NOT exist: %s", path.c_str());
            }
        }
        else
        {
            this->setStateCode(STATUS_FORBIDDEN);
            Logger::log(Logger::TRACE, "[_checkCgi] Extension %s NOT in CGI extensions", extWithDot.c_str());
        }
    }
    
    Logger::log(Logger::TRACE, "[_checkCgi] No CGI script found for this request");
    Logger::log(Logger::TRACE, "=== _checkCgi() END (no CGI) ===");
    return (0);
}

void	Request::_defineBodyDestination(void)
{
	if (!this->_cgiManager && (this->_method == "POST"))
	{
		if (this->_headers.find("Content-Type") != this->_headers.end() && 
			this->_headers["Content-Type"] == "multipart/form-data")
			return (this->setError(415));
			
		bool isPathDir = this->_path.size() > 0 && this->_path[this->_path.size() - 1] == '/'; 
		
		if(this->_location->type() == LOC_STATIC)
		{
			Logger::log(Logger::TRACE, "dynamic casting the base pointer to dervied and then back to base");
			StaticLocationBlock* current = dynamic_cast<StaticLocationBlock*>(this->_location);

			this->_bodyPath = (current && !current->getRoot().empty()) ? current->getRoot() : this->_server->getRoot();

			this->_location = dynamic_cast<LocationBlock*>(current);
		}

		if (!isPathDir)
		{
			this->_bodyPath += this->_path;
			if (this->_method == "POST" && fileExist(this->_bodyPath))
				this->setError(STATUS_CONFLICT);
			this->_bodyFd = open(this->_bodyPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
			if (this->_bodyFd == -1)
				this->setError(STATUS_UNAUTHORIZED);
			this->_bodyIsTmp = false;
		}
		else
		{
			this->_bodyPath += this->_path;
			if (this->_headers.find("Filename") != this->_headers.end())
			{
				this->_bodyPath += "/" + this->_headers["Filename"];
				if (this->_method == "POST" && fileExist(this->_bodyPath))
					this->setError(STATUS_CONFLICT);
				this->_bodyFd = open(this->_bodyPath.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
				if (this->_bodyFd == -1)
					this->setError(STATUS_UNAUTHORIZED);
				this->_bodyIsTmp = false;
			}
			else
			{
				this->_bodyPath += "/upload_";
				if (createFileRandomSuffix(this->_bodyPath, this->_bodyFd) == -1)
					this->setError(STATUS_CONFLICT);
				this->_bodyIsTmp = false;
			}
		}
	}
	else
	{
		if (createTmpFile(this->_bodyPath, this->_bodyFd) == -1)
			this->setError(STATUS_INTERNAL_SERVER_ERROR);
		this->_bodyIsTmp = true;
	}
}


void	Request::_initTimeout(void)
{
	time_t currentTime = time(NULL);
	this->_timeout = currentTime + REQUEST_DEFAULT_HEADER_TIMEOUT;
}

void Request::checkTimeout(void)
{
    if (this->_timeout == 0 || this->_state == Request::FINISH)
        return ;
    time_t currentTime = time(NULL);
    if (currentTime > this->_timeout)
    {
        Logger::log(Logger::ERROR, "[checkTimeout] Client %d timeout", this->_client->getFd());
        
        if ((_state == Request::BODY_INIT || _state == Request::BODY_PROCESS) && 
            _contentLength > 0 && _bodySize < _contentLength) {
            Logger::log(Logger::INFO, "[checkTimeout] Incomplete body received: %llu/%llu bytes",
                       _bodySize, _contentLength);
            this->setError(400);
        } else if (this->_state >= Request::CGI_INIT && this->_cgiManager) {
            this->_cgiManager->terminate();
            delete this->_cgiManager;
            this->_cgiManager = NULL;
            this->setError(504);
        } else {
            this->setError(408);
        }
    }
}

void	Request::_initServer(void)
{
	if (this->_client == NULL)
	{
		Logger::log(Logger::ERROR, "[_initServer] Client is NULL");
		this->setError(500);
		return ;
	}
	Socket* socket = this->_client->getSocket();
	if (socket == NULL)
	{
		Logger::log(Logger::ERROR, "[_initServer] Socket is NULL");
		this->setError(500);
		return ;
	}
	std::vector<VirtualServer*> servers = socket->getVirtualServers();
	if (servers.empty())
	{
		Logger::log(Logger::ERROR, "[_initServer] No server found");
		this->setError(500);
		return ;
	}
	this->_server = servers.front();
}

std::vector<std::string> Request::_getAllPathsLocation(void)
{
    Logger::log(Logger::TRACE, "========== START _getAllPathsLocation() ==========");
    
    if (this->_location == NULL)
    {
        Logger::log(Logger::TRACE, "[_getAllPathsLocation] No location, returning empty vector");
        Logger::log(Logger::TRACE, "========== END _getAllPathsLocation() ==========");
        return std::vector<std::string>();
    }
    
    Logger::log(Logger::TRACE, "[_getAllPathsLocation] Location path: %s, type: %s", 
               this->_location->getPath().c_str(),
               this->_location->type() == LOC_STATIC ? "STATIC" : "NON_STATIC");
    
    std::vector<std::string> allPathsLocations;
    std::string path = this->_path;

    Logger::log(Logger::TRACE, "[_getAllPathsLocation] Request path: %s", path.c_str());
    
    char cwd[1024];
    if (getcwd(cwd, sizeof(cwd)) == NULL) {
        Logger::log(Logger::ERROR, "[_getAllPathsLocation] Failed to get current working directory");
        return std::vector<std::string>();
    }
    std::string currentDir = cwd;
    
    if(this->_location->type() == LOC_STATIC)
    {
        Logger::log(Logger::TRACE, "[_getAllPathsLocation] Casting to StaticLocationBlock");
        StaticLocationBlock *current = dynamic_cast<StaticLocationBlock*>(this->_location);
        
        if (current == NULL)
        {
            Logger::log(Logger::ERROR, "[_getAllPathsLocation] Failed to cast to StaticLocationBlock");
            Logger::log(Logger::TRACE, "========== END _getAllPathsLocation() ==========");
            return std::vector<std::string>();
        }
        
        std::string root = current->getRoot();
        std::string alias = current->getAlias();
        std::vector<std::string> indexes = current->getIndex();
        bool isAlias = false;

        Logger::log(Logger::TRACE, "[_getAllPathsLocation] Static location config:");
        Logger::log(Logger::TRACE, "  root: %s", root.c_str());
        Logger::log(Logger::TRACE, "  alias: %s", alias.empty() ? "(empty)" : alias.c_str());
        
        if (!root.empty() && root[0] != '/') {
            root = currentDir + "/" + root;
            Logger::log(Logger::TRACE, "[_getAllPathsLocation] Converted root to absolute: %s", root.c_str());
        }
        
        if (!alias.empty()) {
            if (alias[0] != '/') {
                alias = currentDir + "/" + alias;
            }
            root = alias;
            isAlias = true;
            Logger::log(Logger::TRACE, "[_getAllPathsLocation] Using alias as root: %s", root.c_str());
        }
        else if (root.empty())
        {
            std::string serverRoot = this->_server->getRoot();
            if (!serverRoot.empty() && serverRoot[0] != '/') {
                serverRoot = currentDir + "/" + serverRoot;
            }
            root = serverRoot;
            Logger::log(Logger::TRACE, "[_getAllPathsLocation] Using server root: %s", root.c_str());
        }

        bool isDirectoryRequest = (path[path.size() - 1] == '/');
        
        Logger::log(Logger::TRACE, "[_getAllPathsLocation] Is directory request: %s", 
                   isDirectoryRequest ? "YES" : "NO");

        if (!isDirectoryRequest)
        {
            std::string fullPath;
            if (isAlias)
            {
                fullPath = root + path.substr(this->_location->getPath().size());
            }
            else
            {
                fullPath = root + path;
            }
            
            if (fullPath.find("//") != std::string::npos) {
                size_t pos;
                while ((pos = fullPath.find("//")) != std::string::npos) {
                    fullPath.replace(pos, 2, "/");
                }
            }
            
            allPathsLocations.push_back(fullPath);
            Logger::log(Logger::TRACE, "[_getAllPathsLocation] File path: %s", fullPath.c_str());
        }
        else
        {
            Logger::log(Logger::TRACE, "[_getAllPathsLocation] Checking index files for directory");
            
            std::string dirPath;
            if (isAlias)
            {
                dirPath = root + path.substr(this->_location->getPath().size());
            }
            else
            {
                dirPath = root + path;
            }
            if (dirPath.find("//") != std::string::npos) {
                size_t pos;
                while ((pos = dirPath.find("//")) != std::string::npos) {
                    dirPath.replace(pos, 2, "/");
                }
            }
            
            Logger::log(Logger::TRACE, "[_getAllPathsLocation] Directory path: %s", dirPath.c_str());
            
            for (size_t i = 0; i < indexes.size(); i++)
            {
                std::string index = indexes[i];
                std::string fullPath = dirPath + index;
                if (fullPath.find("//") != std::string::npos) {
                    size_t pos;
                    while ((pos = fullPath.find("//")) != std::string::npos) {
                        fullPath.replace(pos, 2, "/");
                    }
                }
                
                allPathsLocations.push_back(fullPath);
                Logger::log(Logger::TRACE, "[_getAllPathsLocation] Index path %zu: %s", i, fullPath.c_str());
            }
        }
    }
    else if (this->_location->type() == LOC_NONSTATIC)
    {
        Logger::log(Logger::TRACE, "[_getAllPathsLocation] Non-static location, checking for CGI files");
        NonStaticLocationBlock *current = dynamic_cast<NonStaticLocationBlock*>(this->_location);
        
        if (current == NULL)
        {
            Logger::log(Logger::ERROR, "[_getAllPathsLocation] Failed to cast to NonStaticLocationBlock");
            Logger::log(Logger::TRACE, "========== END _getAllPathsLocation() ==========");
            return std::vector<std::string>();
        }
        std::string root = this->_server->getRoot();
        if (!root.empty() && root[0] != '/') {
            root = currentDir + "/" + root;
        }
        
        Logger::log(Logger::TRACE, "[_getAllPathsLocation] Using server root for non-static: %s", root.c_str());
        std::string fullPath = root + path;
        if (fullPath.find("//") != std::string::npos) {
            size_t pos;
            while ((pos = fullPath.find("//")) != std::string::npos) {
                fullPath.replace(pos, 2, "/");
            }
        }
        
        allPathsLocations.push_back(fullPath);
        Logger::log(Logger::TRACE, "[_getAllPathsLocation] CGI path: %s", fullPath.c_str());
    }
    
    Logger::log(Logger::TRACE, "[_getAllPathsLocation] Generated %zu possible paths:", allPathsLocations.size());
    for (size_t i = 0; i < allPathsLocations.size(); i++) {
        Logger::log(Logger::TRACE, "  [%zu] %s", i, allPathsLocations[i].c_str());
    }
    
    Logger::log(Logger::TRACE, "========== END _getAllPathsLocation() ==========");
    return allPathsLocations;
}


void Request::setCgi(bool isCgi, const std::string &path, const std::string &execPath)
{
    Logger::log(Logger::TRACE, "[Request::setCgi] START");
    Logger::log(Logger::INFO, "[Request::setCgi] isCgi: %d, path: %s, execPath: %s", 
               isCgi, path.c_str(), execPath.c_str());
    
    if (isCgi)
    {
        Logger::log(Logger::DEBUG, "[Request::setCgi] Setting up CGI for path: %s", path.c_str());
        Logger::log(Logger::DEBUG, "[Request::setCgi] Executor: %s", execPath.c_str());
        
        _cgiManager = new CgiManager(this, path, execPath);
        if (_cgiManager == NULL)
        {
            Logger::log(Logger::ERROR, "[Request::setCgi] Failed to allocate CgiManager!");
            throw std::bad_alloc();
        }
        Logger::log(Logger::TRACE, "[Request::setCgi] CgiManager created at address: %p", _cgiManager);
    }
    else
    {
        Logger::log(Logger::TRACE, "[Request::setCgi] Removing CGI manager");
        if (_cgiManager)
        {
            delete _cgiManager;
            _cgiManager = NULL;
            Logger::log(Logger::DEBUG, "[Request::setCgi] CGI manager removed");
        }
    }
    Logger::log(Logger::TRACE, "[Request::setCgi] END");
}

void	Request::cleanupBody(void)
{
	if (_bodyFd != -1)
	{
		close(_bodyFd);
		_bodyFd = -1;
	}
	if (!_bodyPath.empty() && _bodyIsTmp)
	{
		remove(_bodyPath.c_str());
		_bodyPath.clear();
	}
}
