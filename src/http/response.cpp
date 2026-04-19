#include "response.hpp"
#include "cgimanager.hpp"


Response::Response(Client* client) : _request(client->getRequest()), _state(Response::INIT), _fileFd(-1)
{
}

Response::~Response()
{
    if (_fileFd != -1)
        close(_fileFd);
}

bool Response::isRedirect()
{
    Logger::log(Logger::INFO, "is redirect");
    std::string path = _request->getPath();
    std::string root;
    bool isLoc;

    isLoc = this->_request->getLocation() == NULL ? false : true;

    StaticLocationBlock* current = dynamic_cast<StaticLocationBlock*>(this->_request->getLocation());
    if(isLoc && !current->getRoot().empty())
        root = current->getRoot();
    else
        root = this->_request->getServer()->getRoot();

    if (path[path.size() - 1] == '/' || path == "/")
    {
        return false;
    }
    if (directoryExist((root + path).c_str()) || (isLoc && directoryExist((current->getAlias() + path.substr(this->_request->getLocation()->getPath().size())).c_str())))
    {
        std::string host = _request->getHeaders()["Host"];
        _response = "HTTP/1.1 301 Moved Permanently\r\n";
        _response += "Location: http://" + host + path + "/\r\n";
        _response += "Content-Length: 0\r\n";
        _response += "\r\n";

        Logger::log(Logger::DEBUG, "REDIRECT");
        return true;
    }
    Logger::log(Logger::DEBUG, "NO REDIRECT");

    return false;
}

std::vector<std::string> Response::getAllPathsLocation()
{
    Logger::log(Logger::TRACE, "========== START Response::getAllPathsLocation() ==========");
    
    if (this->_request->getLocation() == NULL)
    {
        Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] No location");
        Logger::log(Logger::TRACE, "========== END Response::getAllPathsLocation() ==========");
        return std::vector<std::string>();
    }
    
    std::string path = _request->getPath();
    if (path.find("..") != std::string::npos)
    {
        Logger::log(Logger::ERROR, "[Response::getAllPathsLocation] Path traversal attempt detected: %s", path.c_str());
        return std::vector<std::string>();
    }
    
    Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Request path: %s", _request->getPath().c_str());
    
    StaticLocationBlock* current = dynamic_cast<StaticLocationBlock*>(this->_request->getLocation());
    if (current == NULL)
    {
        Logger::log(Logger::ERROR, "[Response::getAllPathsLocation] Failed to cast to StaticLocationBlock");
        Logger::log(Logger::TRACE, "========== END Response::getAllPathsLocation() ==========");
        return std::vector<std::string>();
    }
    
    std::string root = current->getRoot();
    std::string alias = current->getAlias();
    std::vector<std::string> indexes = current->getIndex();
    bool isAlias = false;

    Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Location config:");
    Logger::log(Logger::TRACE, "  root: %s", root.c_str());
    Logger::log(Logger::TRACE, "  alias: %s", alias.empty() ? "(empty)" : alias.c_str());
    Logger::log(Logger::TRACE, "  server root: %s", _request->getServer()->getRoot().c_str());
    
    if (root.empty())
    {
        root = this->_request->getServer()->getRoot();
        Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Using server root: %s", root.c_str());
    }

    if (!alias.empty())
    {
        root = alias;
        isAlias = true;
        Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Using alias as root: %s", root.c_str());
    }
    
    std::vector<std::string> allPathsLocations;
    bool isDirectoryRequest = (path[path.size() - 1] == '/');
    
    Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Is directory request: %s", 
               isDirectoryRequest ? "YES" : "NO");
    if (!isDirectoryRequest)
    {
        std::string fullPath;
        if (isAlias)
        {
            std::string shortPath = path.substr(_request->getLocation()->getPath().size());
            fullPath = root + shortPath;
            Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Alias full path: %s", fullPath.c_str());
        }
        else
        {
            fullPath = root + path;
            Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Regular full path: %s", fullPath.c_str());
        }
        allPathsLocations.push_back(fullPath);
    }
    Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Checking index files for directory");
    std::string dirPath;
    if (isAlias)
    {
        std::string shortPath = path.substr(_request->getLocation()->getPath().size());
        dirPath = root + shortPath;
        if (!dirPath.empty() && dirPath[dirPath.size() - 1] != '/')
            dirPath += "/";
            
        Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Alias dir path: %s", dirPath.c_str());
    }
    else
    {
        dirPath = root + path;
        if (!dirPath.empty() && dirPath[dirPath.size() - 1] != '/')
            dirPath += "/";
            
        Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Regular dir path: %s", dirPath.c_str());
    }
    for (size_t i = 0; i < indexes.size(); i++)
    {
        std::string index = indexes[i];
        std::string fullPath = dirPath + index;
        
        allPathsLocations.push_back(fullPath);
        Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Index path %zu: %s", i, fullPath.c_str());
    }
    
    Logger::log(Logger::TRACE, "[Response::getAllPathsLocation] Generated %zu possible paths:", allPathsLocations.size());
    for (size_t i = 0; i < allPathsLocations.size(); i++) {
        Logger::log(Logger::TRACE, "  [%zu] %s", i, allPathsLocations[i].c_str());
    }
    
    Logger::log(Logger::TRACE, "========== END Response::getAllPathsLocation() ==========");
    return allPathsLocations;
}


std::vector<std::string> Response::getAllPathsServer(void)
{
    std::string path = _request->getPath();
    std::string root = this->_request->getServer()->getRoot();
    
    std::vector<std::string> indexes = this->_request->getServer()->getIndexFiles();
    std::vector<std::string> allPaths;
    if (path[path.size() - 1] != '/')
        allPaths.push_back(root + path);
    for (size_t i = 0; i < indexes.size(); i++)
    {
        std::string index = indexes[i];
        std::string bkpPath = path;
        if (path == "/")
        {
            path = root + "/" + index;
        }
        else
        {
            path = root + path + index;
        }
        allPaths.push_back(path);
        path = bkpPath;
    }

    return allPaths;
}

bool Response::isLargeFile(const std::string &path)
{
    struct stat fileStat;
    if (stat(path.c_str(), &fileStat) != 0)
    {
        Logger::log(Logger::ERROR, "Failed to stat file: %s", path.c_str());
        return false;
    }
    return fileStat.st_size > THRESHOLD_LARGE_FILE;
}

void Response::manageNotFound(std::string directoryToCheck)
{
    std::string page;
    std::vector<ErrorPage> pages = this->_request->getServer()->getErrorPages();
    if (directoryExist(directoryToCheck.c_str()))
    {
        page = ErrorPage::getPage(403, pages);
    }
    else
    {

        Logger::log(Logger::INFO, "manage not found i guess i must be returning here when i do not find a thing");
         page = ErrorPage::getPage(404, pages);
    }

    _response = page;
    setState(Response::FINISH);
}


std::string Response::findGoodPath(std::vector<std::string> allPaths)
{
    Logger::log(Logger::TRACE, "[Response::findGoodPath] Checking %zu paths:", allPaths.size());
    
    for (size_t i = 0; i < allPaths.size(); i++)
    {
        Logger::log(Logger::TRACE, "[Response::findGoodPath] [%zu] Checking: %s", i, allPaths[i].c_str());
        
        bool exists = fileExist(allPaths[i]);
        Logger::log(Logger::TRACE, "[Response::findGoodPath] [%zu] File exists: %s", i, exists ? "YES" : "NO");
        
        if (!exists) {
            struct stat buffer;
            if (stat(allPaths[i].c_str(), &buffer) != 0) {
                Logger::log(Logger::TRACE, "[Response::findGoodPath] [%zu] stat() error: %s", i, strerror(errno));
            }
        }
        
        if (exists) {
            Logger::log(Logger::TRACE, "[Response::findGoodPath] Found existing file: %s", allPaths[i].c_str());
            return allPaths[i];
        }
    }
    
    Logger::log(Logger::TRACE, "[Response::findGoodPath] No existing file found");
    return "";
}


void Response::setHeaderChunked(const std::string &path)
{
    _response = "HTTP/1.1 200 OK\r\n";
    _response += "Content-Type: " + getMimeType(path) + "\r\n";
    _response += "Transfer-Encoding: chunked\r\n";
    _response += "\r\n";

    _fileFd = open(path.c_str(), O_RDONLY);
    if (_fileFd == -1)
    {
        Logger::log(Logger::ERROR, "Failed to open file: %s", path.c_str());
        return manageNotFound(path);
    }
}

void Response::prepareChunkedResponse(const std::string &path)
{
    if (_state != Response::CHUNK || _fileFd == -1){
        setHeaderChunked(path);
    }

    char buffer[RESPONSE_READ_BUFFER_SIZE];
    ssize_t bytesRead = read(_fileFd, buffer, RESPONSE_READ_BUFFER_SIZE);
    if (bytesRead == -1)
    {
        Logger::log(Logger::ERROR, "Failed to read file: %s", path.c_str());
        manageNotFound(path);
    }
    else if (bytesRead == 0)
    {
        close(_fileFd);
        _fileFd = -1;
        _response += "0\r\n\r\n";
        setState(Response::FINISH);
    }
    else
    {
        Logger::log(Logger::DEBUG, "[ChunkFUNC] Read %ld bytes from file %s", bytesRead, path.c_str());
        std::string chunkSize = intToHexa(bytesRead) + "\r\n";
        std::string chunkData(buffer, bytesRead);
        _response += chunkSize + chunkData + "\r\n";
    }
}

void Response::prepareStandardResponse(const std::string &path)
{
    Logger::log(Logger::DEBUG, "[prepareStandardResponse] Opening file %s", path.c_str());
    std::ifstream file(path.c_str());
    if (file.is_open())
    {
        std::stringstream content;
        content << file.rdbuf();
        std::string body = content.str();

        _response = "HTTP/1.1 200 OK\r\n";
        _response += "Content-Type: " + getMimeType(path) + "\r\n";
        _response += "Content-Length: " + intToString(body.size()) + "\r\n";
        _response += "\r\n";
        _response += body;

        file.close();
    }else{
        Logger::log(Logger::ERROR, "Failed to open file: %s", path.c_str());
        manageNotFound(path);
    }
}


void Response::manageLocation()
{
    Logger::log(Logger::TRACE, "========== START Response::manageLocation() ==========");
    
    std::string root;
    StaticLocationBlock* current = dynamic_cast<StaticLocationBlock*>(this->_request->getLocation());
    if (current == NULL)
    {
        Logger::log(Logger::ERROR, "[Response::manageLocation] Failed to cast to StaticLocationBlock");
        return;
    }
    
    Logger::log(Logger::TRACE, "[Response::manageLocation] Location path: %s", current->getPath().c_str());
    
    current->getRoot().empty() ? root = this->_request->getServer()->getRoot() : root = current->getRoot();
    
    Logger::log(Logger::TRACE, "[Response::manageLocation] Using root: %s", root.c_str());
    Logger::log(Logger::TRACE, "[Response::manageLocation] Server root: %s", this->_request->getServer()->getRoot().c_str());
    
    std::vector<std::string> allPathsLocation = getAllPathsLocation();
    std::string path = findGoodPath(allPathsLocation);

    Logger::log(Logger::TRACE, "[Response::manageLocation] Found good path: %s", path.empty() ? "(empty)" : path.c_str());
    
    if (path.empty())
    {
        if (current->getAutoIndex() == true){
            Logger::log(Logger::TRACE, "[Response::manageLocation] Autoindex enabled, trying to list directory");
            
            std::string alias = current->getAlias();
            std::string requestUri = _request->getPath(); 
            std::string fsPath;      
            std::string fsRoot;     
            
            if (!alias.empty())
            {
                std::string shortPath = _request->getPath().substr(_request->getLocation()->getPath().size());
                fsPath = alias + shortPath;
                fsRoot = alias;  
                
                Logger::log(Logger::TRACE, "[Response::manageLocation] Alias mode:");
                Logger::log(Logger::TRACE, "  Request URI: %s", requestUri.c_str());
                Logger::log(Logger::TRACE, "  Location path: %s", _request->getLocation()->getPath().c_str());
                Logger::log(Logger::TRACE, "  Alias: %s", alias.c_str());
                Logger::log(Logger::TRACE, "  Short path: %s", shortPath.c_str());
                Logger::log(Logger::TRACE, "  FS path: %s", fsPath.c_str());
                Logger::log(Logger::TRACE, "  FS root: %s", fsRoot.c_str());
            }
            else
            {
                fsPath = root + _request->getPath();
                fsRoot = root;
                
                Logger::log(Logger::TRACE, "[Response::manageLocation] Normal mode:");
                Logger::log(Logger::TRACE, "  Request URI: %s", requestUri.c_str());
                Logger::log(Logger::TRACE, "  FS path: %s", fsPath.c_str());
                Logger::log(Logger::TRACE, "  FS root: %s", fsRoot.c_str());
            }
            
            _response = listDirectory(fsPath, fsRoot, requestUri);
            setState(Response::FINISH);
            Logger::log(Logger::TRACE, "========== END Response::manageLocation() ==========");
            return;
        }
        
        Logger::log(Logger::INFO, "[Response::manageLocation] No file found, returning 404");
        // std::cout<< "error pages count :"<<_request->getServer()->getErrorPages().size() << std::endl;
        return manageNotFound(root + _request->getPath());
    }
    else
    {
        if (access(path.c_str(), R_OK) != 0) {
            Logger::log(Logger::WARNING, "[manageLocation] Unauthorized read access to: %s", path.c_str());
            this->setError(401, true);
            return;
        }

        Logger::log(Logger::TRACE, "[Response::manageLocation] File found, preparing response for: %s", path.c_str());
    
        if (isLargeFile(path)){
            Logger::log(Logger::TRACE, "[Response::manageLocation] Large file, using chunked response");
            prepareChunkedResponse(path);
            setState(Response::CHUNK);
        }
        else{
            Logger::log(Logger::TRACE, "[Response::manageLocation] Small file, using standard response");
            prepareStandardResponse(path);
            setState(Response::FINISH);
        }
    }
    Logger::log(Logger::TRACE, "========== END Response::manageLocation() ==========");
}

void Response::manageServer()
{
    std::vector<std::string> allPathsServer = getAllPathsServer();
    std::string path = findGoodPath(allPathsServer);

    // std::cout << "path in manage server is" << path << std::endl;
    if (path.empty())
        return manageNotFound(this->_request->getServer()->getRoot() + _request->getPath());
    
    if (access(path.c_str(), R_OK) != 0) {
        Logger::log(Logger::WARNING, "[manageServer] Unauthorized read access to: %s", path.c_str());
        this->setError(401, true);
        return;
    }

    if (isLargeFile(path)){
        prepareChunkedResponse(path);
        setState(Response::CHUNK);
    }
    else{
        prepareStandardResponse(path);
        setState(Response::FINISH);
    }
}

void Response::handleGetRequest(void)
{
    if (this->_request->getLocation() != NULL)
        manageLocation();
    else
        manageServer();
}

void Response::handlePostRequest(void)
{
    if(!this->_request->_checkMethod())
        this->setError(403,true);
    Logger::log(Logger::TRACE, "[handlePostRequest] Processing POST request");
    
    std::string filePath = _request->getBodyPath();
    unsigned long long bodySize = _request->getBodySize();
    
    std::string fileName = filePath;
    size_t lastSlash = filePath.find_last_of('/');
    if (lastSlash != std::string::npos && lastSlash + 1 < filePath.length()) {
        fileName = filePath.substr(lastSlash + 1);
    }
    
    std::string responseBody;
    responseBody += "POST Request Processed Successfully\n";
    responseBody += "====================================\n";
    responseBody += "Status: 201 Created\n";
    responseBody += "Filename: " + fileName + "\n";
    responseBody += "Full Path: " + filePath + "\n";
    responseBody += "Size: " + ullToStr(bodySize) + " bytes\n";
    
    std::map<std::string, std::string> headers = _request->getHeaders();
    if (headers.find("Content-Type") != headers.end()) {
        responseBody += "Content-Type: " + headers["Content-Type"] + "\n";
    }
    
    responseBody += "\n";
    
    _response = "HTTP/1.1 201 Created\r\n";
    _response += "Content-Type: text/plain\r\n";
    _response += "Content-Length: " + intToString(responseBody.size()) + "\r\n";
    _response += "\r\n";
    _response += responseBody;
    
    Logger::log(Logger::INFO, "POST request handled: %s (%llu bytes)", 
                filePath.c_str(), bodySize);
    
    this->setState(Response::FINISH);
}


void Response::handleDeleteRequest(void)
{

    if(!this->_request->_checkMethod())
        this->setError(403,true);

    StaticLocationBlock* current = dynamic_cast<StaticLocationBlock*>(this->_request->getLocation());

    std::string path = current ? current->getRoot() + this->_request->getPath() :
                        this->_request->getServer()->getRoot() + this->_request->getPath();
            
    if(!fileExist(path.c_str()))
    {
        this->setError(STATUS_NOT_FOUND, true); 
        return;
    }

    if (access(path.c_str(), W_OK) != 0) {
        Logger::log(Logger::WARNING, "Unauthorized DELETE access to: %s", path.c_str());
        this->setError(401, true);  
        return;
    }
    // std::string path = this->_request->getLocation() ? 
    //                   this->_request->getLocation()->getRoot() + this->_request->getPath() : 
    //                   this->_request->getServer()->getRoot() + this->_request->getPath();
    
    if (!fileExist(path)){
        Logger::log(Logger::INFO, " i guess i must be returning here when i do not find a thing");
        return (this->setError(404));
    }
    if (directoryExist(path.c_str()) || remove(path.c_str()) != 0)
        return (this->setError(403));
    
    std::string jsonBody = "{\n";
    jsonBody += "\"message\": \"File deleted successfully.\",\n";
    jsonBody += "\"filename\": \"" + _request->getPath() + "\"\n";
    jsonBody += "}\n";

    _response = "HTTP/1.1 200 OK\r\n";
    _response += "Content-Type: application/json\r\n";
    _response += "Content-Length: " + intToString(jsonBody.size()) + "\r\n";
    _response += "\r\n";
    _response += jsonBody;
    this->setState(Response::FINISH);
}


bool Response::checkLocationRedirect() {
    Logger::log(Logger::INFO, "check location redirect");
    if (!_request || !_request->getLocation()) {
        return false;
    }
    
    if (_request->getLocation()->type() != LOC_NONSTATIC) {
        return false;
    }
    
    NonStaticLocationBlock* nonStaticLoc = 
        dynamic_cast<NonStaticLocationBlock*>(_request->getLocation());
    
    if (!nonStaticLoc) {
        return false;
    }
    const std::pair<int, std::string>& redirect = nonStaticLoc->getRedirect();
    
    if (redirect.first == 0 || redirect.second.empty()) {
        return false;
    }
    
    if (redirect.first < 300 || redirect.first >= 400) {
        Logger::log(Logger::WARNING, 
                   "Invalid redirect status code: %d (should be 3xx)", 
                   redirect.first);
        return false;
    }
    
    std::string statusMessage = getErrorMessage(redirect.first);
    
    _response = "HTTP/1.1 " + intToString(redirect.first) + " " + statusMessage + "\r\n";
    _response += "Location: " + redirect.second + "\r\n";
    _response += "Content-Length: 0\r\n";
    _response += "Connection: close\r\n";
    _response += "\r\n";
    
    Logger::log(Logger::INFO, 
               "Redirecting to: %s with status %d", 
               redirect.second.c_str(), redirect.first);
    
    return true;
}


int Response::generateResponse(int epollFD)
{

    Logger::log(Logger::INFO, "generating response");
    (void)epollFD;

    if (!_request)
    {
        Logger::log(Logger::INFO, "no request");
        Logger::log(Logger::ERROR, "[generateResponse] Request is NULL!");
        return (this->setError(500), 0);
    }

    if (!_response.empty())
    {
        Logger::log(Logger::INFO, "emptying request");
        _response.clear();
    }

    Logger::log(Logger::INFO, "further with the request");

    // Logger::log(Logger::ERROR, intToString(_request->getStateCode()).c_str());
    if (_request->getStateCode() != REQUEST_DEFAULT_STATE_CODE)
         return (this->setError(_request->getStateCode()), 0);
    if (checkLocationRedirect()) {
        return (this->setState(Response::FINISH), 0);
    }

     Logger::log(Logger::INFO, "i exit here");

    if (this->_request->isCgi())
    {
           // Logger::log(Logger::INFO, "ITS A CGI");
        return (this->_handleCgi());
    }
    Logger::log(Logger::TRACE, "ITS NOT A CGI");

    if (_state != Response::CHUNK)
        this->setState(Response::PROCESS);

    if (_request->getMethod() == "GET")
        handleGetRequest();
    else if (_request->getMethod() == "POST")
    {
        Logger::log(Logger::INFO, "posting something");
        handlePostRequest();
    }
    else if (_request->getMethod() == "DELETE")
        handleDeleteRequest();
    else
        return (this->setError(405), 0);
    return (0);
}

void Response::setState(e_response_state state)
{
    if (this->_state == Response::FINISH)
        return (Logger::log(Logger::DEBUG, "[setState (response)] Response already finished"));
    if (this->_state == state)
        return (Logger::log(Logger::DEBUG, "[setState (response)] Response already in this state"));

    this->_state = state;

    if (this->_state == Response::INIT)
        Logger::log(Logger::DEBUG, "[setState (response)] Response INIT");
    else if (this->_state == Response::PROCESS)
        Logger::log(Logger::DEBUG, "[setState (response)] Response PROCESS");
    else if (this->_state == Response::FINISH)
        Logger::log(Logger::DEBUG, "[setState (response)] Response FINISH");
}

void Response::setError(int code, bool generatePage)
{
    this->_request->setStateCode(code);
    if (generatePage)
    {
        std::vector<ErrorPage> pages = this->_request->getServer()->getErrorPages();
        this->_response = ErrorPage::getPage(code, pages);
        // this->_response = ErrorPage::getPage(code, this->_request->getServer()->getErrorPages());
    }
    this->setState(Response::FINISH);
}


int Response::_handleCgi(void)
{
    Logger::log(Logger::TRACE, "[Response::_handleCgi] START - Current state: %d", _state);
    
    if (this->_state == Response::FINISH)
    {
        Logger::log(Logger::TRACE, "[Response::_handleCgi] Response already finished");
        return (0);
    }
        
    CgiManager* cgiManager = _request->getCgiManager();
    if (!cgiManager)
    {
        Logger::log(Logger::ERROR, "[Response::_handleCgi] No CGI manager found");
        return (this->setError(500), 0);
    }
    
    Logger::log(Logger::TRACE, "[Response::_handleCgi] Checking CGI process state");
    cgiManager->checkProcess();
    
    Logger::log(Logger::TRACE, "[Response::_handleCgi] CGI State: %s", 
               cgiManager->getStateStr(cgiManager->getState()).c_str());
    
    if (cgiManager->isError())
    {
        Logger::log(Logger::ERROR, "[Response::_handleCgi] CGI error occurred");
        return (this->setError(500), 0);
    }
    
    if (cgiManager->isExecuting())
    {
        Logger::log(Logger::TRACE, "[Response::_handleCgi] CGI still executing");
        return (-1);
    }
    if (cgiManager->isFinished())
    {
        Logger::log(Logger::DEBUG, "[Response::_handleCgi] CGI finished, building response");
        std::string cgiResponse = cgiManager->buildHttpResponse();
        
        if (cgiResponse.empty())
        {
            Logger::log(Logger::ERROR, "[Response::_handleCgi] Empty CGI response");
            return (this->setError(500), 0);
        }
        
        Logger::log(Logger::DEBUG, "[Response::_handleCgi] CGI Response size: %zu bytes", cgiResponse.size());
        if (_response.empty())
        {
            _response = cgiResponse;
        }
        else
        {
            size_t headerEnd = _response.find("\r\n\r\n");
            if (headerEnd != std::string::npos)
            {
                size_t cgiHeaderEnd = cgiResponse.find("\r\n\r\n");
                if (cgiHeaderEnd != std::string::npos)
                {
                    std::string cgiBody = cgiResponse.substr(cgiHeaderEnd + 4);
                    _response.insert(headerEnd + 4, cgiBody);
                    size_t contentLengthPos = _response.find("Content-Length: ");
                    if (contentLengthPos != std::string::npos)
                    {
                        size_t endPos = _response.find("\r\n", contentLengthPos);
                        if (endPos != std::string::npos)
                        {
                            size_t totalLength = _response.length() - (headerEnd + 4);
                            std::string newLength = "Content-Length: " + intToString(totalLength);
                            _response.replace(contentLengthPos, endPos - contentLengthPos, newLength);
                        }
                    }
                }
            }
            else
            {
                _response += cgiResponse;
            }
        }
        
        this->setState(Response::FINISH);
        
        Logger::log(Logger::DEBUG, "[Response::_handleCgi] Response built successfully");
        Logger::log(Logger::TRACE, "[Response::_handleCgi] Final Response size: %zu bytes", _response.size());
        return (0);
    }
    
    Logger::log(Logger::TRACE, "[Response::_handleCgi] CGI not finished yet");
    return (-1);
}
