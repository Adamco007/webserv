#pragma once
#ifndef REQUEST_HPP
# define REQUEST_HPP

# include <string>
# include <map>
# include <sstream>
# include <algorithm>
# include <unistd.h>
# include <cstdio>

# include "logger.hpp"
# include "client.hpp"
# include "mainserver.hpp"
# include "cgimanager.hpp"
# include "utils.hpp"
#include "virtualserver.hpp"
#include "locationblock.hpp"
#include "staticlocationblock.hpp"
#include "nonstaticlocationblock.hpp"
#include "socket.hpp"

# define REQUEST_DEFAULT_STATE_CODE 200
# define REQUEST_DEFAULT_HEADER_TIMEOUT 10
# define REQUEST_DEFAULT_BODY_TIMEOUT 3
# define REQUEST_DEFAULT_CGI_TIMEOUT 3

class NonStaticLocationBlock;
class StaticLocationBlock;
class Socket;
class VirtualServer;
class LocationBlock;
class Client;
class CgiManager;
class Logger;

class Request
{	
	public:
		enum	e_parse_state
		{
			INIT,
			REQUEST_LINE_METHOD,
			REQUEST_LINE_URI,
			REQUEST_LINE_HTTP_VERSION,
			REQUEST_LINE_END,
			HEADERS_INIT,
			HEADERS_PARSE_KEY,
			HEADERS_PARSE_VALUE,
			HEADERS_PARSE_END,
			HEADERS_END,
			BODY_INIT,
			BODY_PROCESS,
			BODY_END,
			CGI_INIT,
			CGI_PROCESS,
			CGI_END,
			FINISH
		};
		
		static std::string	getParseStateStr(e_parse_state state);
		
	private:
		Client*								_client;
		 VirtualServer*      _server;
        LocationBlock*      _location;
		std::string 						_rawRequest;
		std::string 						_method;
		std::string 						_uri;
		std::string 						_path;
		std::string							_query;
		std::string							_httpVersion;
		
		std::string							_bodyPath;
		int									_bodyFd;
		bool								_bodyIsTmp;
		unsigned long long					_bodySize;
		
		std::map<std::string, std::string>	_headers;
		std::string							_tmpHeaderKey;
		std::string							_tmpHeaderValue;
		bool								_isChunked;
		
		CgiManager*							_cgiManager;
		
		unsigned long long					_contentLength;
		int									_chunkSize;
		time_t								_timeout;
		e_parse_state						_state;
		int									_stateCode;

		void	_parseRequestLine(void);
		void	_parseMethod(void);
		void	_parseUri(void);
		void	_parseHttpVersion(void);
		
		void	_parseHeaders(void);
		void	_parseHeadersKey(void);
		void	_parseHeadersValue(void);
		
		void	_parseBody(void);
		void	_parseChunkedBody(void);
		int		_validateFinalBodySize();


		void	_setState(e_parse_state state);
		void	_setHeaderState(void);

		int		_processUri(void);
		int	_validatePath(void);
		int		_findServer(void);
		int		_findLocation(void);

		int		_checkTransferEncoding(void);
		int 	_checkClientMaxBodySize(void);

		int		_checkCgi(void);
		int		_checkPathsMatch(const std::string &path, const std::string &parentPath);

		void	_defineBodyDestination(void);
		int		_writeBody(const std::string &data);

		void	_initTimeout(void);

		void	_initServer(void);

		std::vector<std::string> _getAllPathsLocation(void);
		
	public:
		Request(Client *client);
		Request(const Request &src);
		~Request(void);

		Request &operator=(const Request &rhs);

		void	parse(const std::string &rawRequest);

		Client*			getClient(void) const { return _client; }
		VirtualServer*		getServer(void) const { return _server; }
		LocationBlock*	getLocation(void) const { return _location; }
		std::string		getRawRequest(void) const { return _rawRequest; }
		std::string 	getMethod(void) const { return _method; }
		std::string 	getUri(void) const { return _uri; }
		std::string 	getPath(void) const { return _path; }
		std::string 	getQuery(void) const { return _query; }
		std::string 	getHttpVersion(void) const { return _httpVersion; }
		
		int		_checkMethod(void);

		int					getBodyFd(void) const { return _bodyFd; }
		const std::string&	getBodyPath(void) const { return _bodyPath; }
		unsigned long long	getBodySize(void) const { return _bodySize; }
		bool				isBodyTmp(void) const { return _bodyIsTmp; }
		
		CgiManager*			getCgiManager(void) { return _cgiManager; }
		bool				isCgi(void) const { return _cgiManager != NULL; }
		
		int 				getStateCode(void) const { return _stateCode; }
		std::map<std::string, std::string> getHeaders(void) const { return _headers; }
		bool 				isChunked(void) const { return _isChunked; }
		e_parse_state		getState(void) const { return _state; }
		unsigned long long	getContentLength(void) const { return _contentLength; }
		int 				getChunkSize(void) const { return _chunkSize; }
		time_t				getTimeout(void) const { return _timeout; }
		
		void	setError(int code);
		void 	setStateCode(int code) { _stateCode = code; }
		void	setTimeout(time_t timeout) { _timeout = timeout; }
		void	setTimeout(int timeout) { _timeout = time(NULL) + timeout; }
		
		void	setCgi(bool isCgi, const std::string &path, const std::string &execPath);

		void	checkTimeout(void);
		
		void	cleanupBody(void);
};

#endif
















