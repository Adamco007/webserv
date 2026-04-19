#include "virtualserver.hpp"
#include "locationblock.hpp"
#include "staticlocationblock.hpp"
#include "nonstaticlocationblock.hpp"

VirtualServer::VirtualServer() :
        _canLaunch(true),
        _listenPort(0),
        _max_body_size(0), 
        _autoIndex(false), 
        _clientTimeout(0) 
{}
    

  VirtualServer::VirtualServer(const VirtualServer& other) {
        _serverName = other._serverName;
        _listenPort = other._listenPort;
        _root = other._root;
        _max_body_size = other._max_body_size;
        _autoIndex = other._autoIndex;
        _clientTimeout = other._clientTimeout;
        _indexFiles = other._indexFiles;
        _errorPages = other._errorPages;
        
        for (size_t i = 0; i < other._locations.size(); i++) {
            _locations.push_back(other._locations[i]->clone());
        }
    }

  VirtualServer& VirtualServer::operator=(const VirtualServer& other) {
        if (this != &other) {
            for (size_t i = 0; i < _locations.size(); i++) {
                delete _locations[i];
            }
            _locations.clear();
            
            _serverName = other._serverName;
            _listenPort = other._listenPort;
            _root = other._root;
            _max_body_size = other._max_body_size;
            _autoIndex = other._autoIndex;
            _clientTimeout = other._clientTimeout;
            _indexFiles = other._indexFiles;
            _errorPages = other._errorPages;
            
            for (size_t i = 0; i < other._locations.size(); i++) {
                _locations.push_back(other._locations[i]->clone());
            }
        }
        return *this;
    }

VirtualServer::~VirtualServer()
{
    for (size_t i = 0; i < _locations.size(); i++)
        delete _locations[i];
}

void VirtualServer::addLocation(LocationBlock* loc)
{
    _locations.push_back(loc);
}

const std::vector<LocationBlock*>& VirtualServer::getLocations() const
{
    return _locations;
}


int VirtualServer::getListenPort() const 
{
    return _listenPort;
}

const std::string& VirtualServer::getServerName() const
{
    return _serverName;
}
   

std::string VirtualServer::getHost() const
{
    
    return _host;
}


void VirtualServer::debugPrint() const {
    std::cout << "==========================================" << std::endl;
    std::cout << "Virtual Server {" << std::endl;
    std::cout << "  listen_port: " << _listenPort << std::endl;
    std::cout << "  host: " << _host << std::endl;
    std::cout << "  root: " << _root << std::endl;
    std::cout << "  max_body_size: " << _max_body_size << std::endl;
    std::cout << "  autoindex: " << (_autoIndex ? "on" : "off") << std::endl;
    std::cout << "  client_timeout: " << _clientTimeout << std::endl;
    
    std::cout << "  index_files: ";
    for (size_t i = 0; i < _indexFiles.size(); i++) {
        std::cout << _indexFiles[i];
        if (i < _indexFiles.size() - 1) std::cout << ", ";
    }
    std::cout << std::endl;
    
    std::cout << "  error_pages: " << std::endl;
    for (size_t i = 0; i < _errorPages.size(); i++) {
        _errorPages[i].debugPrint();
    }
    
    std::cout << "  locations: " << std::endl;
    for (size_t i = 0; i < _locations.size(); i++) {
        _locations[i]->debugPrint();
    }
    
    std::cout << "}" << std::endl;
    std::cout << "==========================================" << std::endl;
    std::cout << "  server_name: " << _serverName << std::endl;
}
    


int VirtualServer::validateConfiguration()
{
    int result = VALID;
    
    Logger::log(Logger::INFO, "Validating VirtualServer configuration");
    
    if ((_listenPort <= 0 || _listenPort > 65535) || (_listenPort >= 0 && _listenPort < 1024))
    {
        Logger::log(Logger::ERROR, "Invalid listen port %d for server '%s'. Port must be between 1024 and 65535.", 
                    _listenPort, _serverName.c_str());
        result = SERVER_STOP;
        _canLaunch = false;
        return result;
    }
    
    if (_serverName.empty())
    {
        Logger::log(Logger::ERROR, "Missing server_name for server on port %d.", _listenPort);
        result = SERVER_STOP;
        _canLaunch = false;
        return result;
    }
    
    if (_max_body_size == 0)
    {
        Logger::log(Logger::WARNING, "No client_max_body_size specified for server '%s'. Using default 1MB.", 
                    _serverName.c_str());
        _max_body_size = 1048576; // 1MB default
        if (result == VALID) result = WARNING;
    } 
    
    if (_clientTimeout == 0) 
    {
        Logger::log(Logger::WARNING, "No client_timeout specified for server '%s'. Using default 30 seconds.", 
                    _serverName.c_str());
        _clientTimeout = 30; // 30 seconds default
        if (result == VALID) result = WARNING;
    } 
    else if (_clientTimeout < 0) 
    {
        Logger::log(Logger::ERROR, "Invalid client_timeout %d for server '%s'. Must be non-negative.", 
                    _clientTimeout, _serverName.c_str());
        _canLaunch = false;
        result = SERVER_STOP;
        return result;
    }
    
    if (_root.empty()) 
    {
        Logger::log(Logger::WARNING, "No root directory specified for server '%s'. Using default /var/www/html.", 
                    _serverName.c_str());
        _root = "./www";
        if (result == VALID) result = WARNING;
    }
    
    if (_indexFiles.empty()) 
    {
        Logger::log(Logger::WARNING, "No index files specified for server '%s'. Using default index.html.", 
                    _serverName.c_str());
        _indexFiles.push_back("index.html");
        if (result == VALID) result = WARNING;
    }
    
    if (_host.empty()) 
    {
        Logger::log(Logger::WARNING, "No host specified for server '%s'. Using default 0.0.0.0.", 
                    _serverName.c_str());
        _host = "0.0.0.0";
        if(result == VALID)
            result = WARNING;
    } 
    else 
    {
        Logger::log(Logger::DEBUG, "Checking IP address: %s", _host.c_str());
        
        if(_host == "localhost")
            _host = "127.0.0.1";
        
        struct sockaddr_in sa;
        if (inet_pton(AF_INET, _host.c_str(), &(sa.sin_addr)) != 1) 
        {
            Logger::log(Logger::ERROR, "'%s' is not a valid IP address.", _host.c_str());
            _canLaunch = false;
            result = SERVER_STOP;
            return result;
        }
        else
        {
            Logger::log(Logger::INFO, "Valid IP address: %s", _host.c_str());
        }
    }
    
    if (_locations.empty()) 
    {
        Logger::log(Logger::WARNING, "No locations defined for server '%s'", _serverName.c_str());
        if (result == VALID)
            result = WARNING;
    } 
    else 
    {
        for (size_t i = 0; i < _locations.size(); i++) 
        {
            int locResult = _locations[i]->validateConfiguration();
            Logger::log(Logger::INFO, "Validating location: %s", _locations[i]->getPath().c_str());
            
            if (locResult == SERVER_STOP)
            {
                Logger::log(Logger::ERROR, "Location '%s' has configuration errors in server '%s'", 
                           _locations[i]->getPath().c_str(), _serverName.c_str());
                result = SERVER_STOP;
            } 
            else if (locResult == WARNING && result == VALID) 
            {
                result = WARNING;
            }
            Logger::log(Logger::INFO, "Validating location: %s", _locations[i]->getPath().c_str());
            Logger::log(Logger::TRACE, "result of the exact locationblock is  %d", _locations[i]->isValid());


        }
    }
    
    for (size_t i = 0; i < _errorPages.size(); i++)
    {
        if (_errorPages[i].getStatusCode() < 400 || _errorPages[i].getStatusCode() >= 600) 
        {
            Logger::log(Logger::WARNING, "Unusual error page status code %d for server '%s'", 
                       _errorPages[i].getStatusCode(), _serverName.c_str());
            if (result == VALID) result = WARNING;
        }
    }
    
    if (result == VALID) 
    {
        Logger::log(Logger::INFO, "✓ VirtualServer '%s' configuration is valid", _serverName.c_str());
    } 
    else if (result == WARNING) 
    {
        Logger::log(Logger::WARNING, "⚠ VirtualServer '%s' configuration has warnings but can run", 
                   _serverName.c_str());
    } 
    else 
    {
        Logger::log(Logger::ERROR, "✗ VirtualServer '%s' configuration has critical errors", 
                   _serverName.c_str());
    }
    
    return result;
}


LocationBlock* createLocation(LocationType type, const std::string &line)
{
    switch (type)
    {
        case LOC_STATIC:   return new StaticLocationBlock(line);
        case LOC_NONSTATIC:      return new NonStaticLocationBlock(line);

        default:
            throw std::runtime_error("Unknown location type");
    }
}

bool VirtualServer::isAlreadyParsed(const std::string& directive) const {
    std::map<std::string, bool>::const_iterator it = _parsedDirectives.find(directive);
    return (it != _parsedDirectives.end() && it->second);
}

void VirtualServer::markAsParsed(const std::string& directive) {
    _parsedDirectives[directive] = true;
}

void VirtualServer::resetParsingTracker() {
    _parsedDirectives.clear();
}


LocationType VirtualServer::defineType(const std::string &path) {
    if (path.find("cgi-bin") != std::string::npos) {
        Logger::log(Logger::TRACE, "Location %s is non-static (CGI)", path.c_str());
        return LOC_NONSTATIC;
    }
    if (path == "/cgi" || path.find(".cgi") != std::string::npos) {
        Logger::log(Logger::TRACE, "Location %s is non-static (CGI)", path.c_str());
        return LOC_NONSTATIC;
    }
    if(path == "/redirection")
        return LOC_NONSTATIC;
    return LOC_STATIC;
}

void VirtualServer::parse(std::ifstream &file, std::string startLine, int &braceCount) 
{
    std::string line;
    bool serverBlockStarted = false;
    int startBraceCount = braceCount;
    resetParsingTracker();

    // std::cout << "START parsing VirtualServer (braceCount at start: " << braceCount << ")" << std::endl;

   if (!startLine.empty()) {
        if (startLine.find('{') != std::string::npos) 
        {
            braceCount ++;
            serverBlockStarted = true;
        }
    }

    while (std::getline(file, line))
    {
        trim(line);
        
        if (line.empty() || line[0] == '#') {
            continue;
        }

        int openCount = 0;
        int closeCount = 0;
        for (size_t i = 0; i < line.length(); i++) {
            if (line[i] == '{') openCount++;
            if (line[i] == '}') closeCount++;
        }

        if (!serverBlockStarted) {
            if (openCount > 0) {
                serverBlockStarted = true;
                braceCount += openCount;
                braceCount -= closeCount;
                continue;
            }
            continue;
        }

        braceCount += openCount;
        braceCount -= closeCount;

        if (braceCount == startBraceCount) {
            break;
        }

        if (braceCount < startBraceCount) {
            throw std::runtime_error("Mismatched braces: too many closing braces in server block");
        }

        std::string cleanLine = line;
        size_t bracePos = cleanLine.find('{');
        if (bracePos != std::string::npos) {
            cleanLine = cleanLine.substr(0, bracePos);
            trim(cleanLine);
        }
        bracePos = cleanLine.find('}');
        if (bracePos != std::string::npos) {
            cleanLine = cleanLine.substr(0, bracePos);
            trim(cleanLine);
        }

        if (cleanLine.empty()) {
            continue;
        }

        if (cleanLine.find("listen") == 0) {
            if (isAlreadyParsed("listen")) {
                throw std::runtime_error("Duplicate 'listen' directive found");
            }
            std::string value = cleanLine.substr(6);
            trim(value);
            if (!value.empty() && value[value.length()-1] == ';') {
                value = value.substr(0, value.length()-1);
            }
            trim(value);
            setListenPort(ft_atoi(value));
            markAsParsed("listen");
        }
        else if (cleanLine.find("server_name") == 0) {
            if (isAlreadyParsed("server_name")) {
                throw std::runtime_error("Duplicate 'server_name' directive found");
            }
            std::string value = cleanLine.substr(11);
            trim(value);
            if (!value.empty() && value[value.length()-1] == ';') {
                value = value.substr(0, value.length()-1);
            }
            trim(value);
            setServerName(value);
            markAsParsed("server_name");
        }
        else if(cleanLine.find("host") == 0)
        {
            if(isAlreadyParsed("host"))
            {
                throw std::runtime_error("Duplicate 'host' directive found");
            }
            std::string value = cleanLine.substr(4);
            trim(value);
            if(!value.empty() && value[value.length() -1] == ';')
            {
                value = value.substr(0, value.length() -1);
            }
            trim(value);
            setHost(value);
            markAsParsed("host");
        }
        else if (cleanLine.find("root") == 0) {
            if (isAlreadyParsed("root")) {
                throw std::runtime_error("Duplicate 'root' directive found");
            }
            std::string value = cleanLine.substr(4);
            trim(value);
            if (!value.empty() && value[value.length()-1] == ';') {
                value = value.substr(0, value.length()-1);
            }
            trim(value);
            setRoot(value);
            markAsParsed("root");
        }
        else if (cleanLine.find("client_max_body_size") == 0) {
            if (isAlreadyParsed("client_max_body_size")) {
                throw std::runtime_error("Duplicate 'client_max_body_size' directive found");
            }
            std::string value = cleanLine.substr(20);
            trim(value);
            size_t commentPos = value.find('#');
            if (commentPos != std::string::npos) {
                value = value.substr(0, commentPos);
                trim(value);
            }
            if (!value.empty() && value[value.length()-1] == ';') {
                value = value.substr(0, value.length()-1);
            }
            trim(value);
            setMaxBodySize(ft_atoi(value));
            markAsParsed("client_max_body_size");
        }
        else if (cleanLine.find("index") == 0) {
            if (isAlreadyParsed("index")) {
                throw std::runtime_error("Duplicate 'index' directive found");
            }
            std::string value = cleanLine.substr(5);
            trim(value);
            if (!value.empty() && value[value.length()-1] == ';') {
                value = value.substr(0, value.length()-1);
            }
            trim(value);
            setIndexFiles(value);
            markAsParsed("index");
        }
        else if (cleanLine.find("location") == 0)
        {
            std::string path = cleanLine.substr(8);
            trim(path);

            size_t openBrace = path.find('{');
            if (openBrace != std::string::npos) {
                path = path.substr(0, openBrace);
                trim(path);
            }

            if (!path.empty() && path[path.length()-1] == ';') {
                path = path.substr(0, path.length()-1);
                trim(path);
            }

            std::string locationKey = "location_" + path;
            if (isAlreadyParsed(locationKey)) {
                throw std::runtime_error("Duplicate location path '" + path + "' found");
            }

            LocationType type = defineType(path);
            LocationBlock* loc = createLocation(type, path);

            try {
                loc->parse(file, line, braceCount);
                _locations.push_back(loc);
                markAsParsed(locationKey);
                //std::cout << "✓ Added location: " << path << std::endl;
            } catch (const std::exception& e) {
                std::cerr << "ERROR in location '" << path << "' parsing: " << e.what() << std::endl;
                delete loc;
                throw;
            }
        }
        else if (cleanLine.find("autoindex") == 0) {
            if (isAlreadyParsed("autoindex")) {
                throw std::runtime_error("Duplicate 'autoindex' directive found");
            }
            std::string value = cleanLine.substr(9);
            trim(value);
            if (!value.empty() && value[value.length()-1] == ';') {
                value = value.substr(0, value.length()-1);
            }
            trim(value);
            setAutoIndex(value);
            markAsParsed("autoindex");
        }
        else if (cleanLine.find("client_timeout") == 0) {
            if (isAlreadyParsed("client_timeout")) {
                throw std::runtime_error("Duplicate 'client_timeout' directive found");
            }
            std::string value = cleanLine.substr(14);
            trim(value);
            if (!value.empty() && value[value.length()-1] == ';') {
                value = value.substr(0, value.length()-1);
            }
            trim(value);
            setClientTimeout(ft_atoi(value));
            markAsParsed("client_timeout");
        }
        else if (cleanLine.find("error_page") == 0) {
            addErrorPage(cleanLine);
        }
        else {
            // std::cout << "WARNING: Unknown directive in server block: " << cleanLine << std::endl;
            _canLaunch = false;
        }
    }

    if (braceCount != startBraceCount) {
        throw std::runtime_error("Mismatched braces in server block (expected " + 
                                intToString(startBraceCount) + ", got " + intToString(braceCount) + ")");
    }

    if(this->getServerName().empty() || this->getListenPort() == 0)
    {
        this->_canLaunch = false;
        return;
    }

    // std::cout << "✓ VirtualServer parsed successfully (braceCount at end: " << braceCount << ")" << std::endl;
}

void VirtualServer::addErrorPage(const std::string &line)
{
    std::vector<std::string> tokens = split_string(line, " \t");
    if (tokens.size() < 3)
    {
        std::cerr << "Invalid error_page directive: " << line << std::endl;
        return;
    }
    
    int code = ft_atoi(tokens[1].c_str());
    std::string path = tokens[2];
    
    if (!path.empty() && path[path.length()-1] == ';') {
        path = path.substr(0, path.length()-1);
    }
    
    std::string fullPath;
    if (_root.empty()) {
        std::cerr << "WARNING: Cannot validate error_page " << code 
                  << " - root not set yet. Path: " << path << std::endl;
        _errorPages.push_back(ErrorPage(code, path));
        return;
    }
    
    if (path[0] == '/') {
        fullPath = _root + path;
    } else {
        fullPath = _root + "/" + path;
    }
    
    std::ifstream testFile(fullPath.c_str());
    if (testFile.is_open()) {
        testFile.close();
        _errorPages.push_back(ErrorPage(code, fullPath));
        // std::cout << "  ✓ Added error_page " << code << " -> " << fullPath << std::endl;
    } else {
        // std::cerr << "  ✗ WARNING: error_page file not found: " << fullPath 
        //           << " (skipping error_page " << code << ")" << std::endl;
    }
}

void VirtualServer::removeInvalidLocations()
{
    std::vector<LocationBlock*> validLocations;
    
    for (size_t i = 0; i < _locations.size(); i++) {
        if (_locations[i]->isValid()) {
            validLocations.push_back(_locations[i]);
        } else {
            std::cout << "  Removing invalid location: " << _locations[i]->getPath() 
                      << " from server: " << _serverName << std::endl;
            delete _locations[i];
        }
    }
    
    _locations = validLocations;
}

bool VirtualServer::canLaunch() const
{
    return _canLaunch;
}

void VirtualServer::setListenPort(int port) {
    _listenPort = port;
}

void VirtualServer::setServerName(const std::string &name) {
    _serverName = name;
}

void VirtualServer::setHost(const std::string &str)
{
    _host = str;
}

void VirtualServer::setRoot(const std::string &root) {
    _root = root;
}

void VirtualServer::setMaxBodySize(int size) {
    _max_body_size = size;
}

void VirtualServer::setAutoIndex(const std::string &value) {
    if (value == "on" || value == "1")
        _autoIndex = 1;
    else
        _autoIndex = 0;
}

void VirtualServer::setIndexFiles(const std::string &files)
{
    _indexFiles.clear();
    std::vector<std::string> tokens = split_string(files, " \t\r");
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (!tokens[i].empty())
            _indexFiles.push_back(tokens[i]);
    }
}

void VirtualServer::setClientTimeout(int timeout)
{
    _clientTimeout = timeout;
}
