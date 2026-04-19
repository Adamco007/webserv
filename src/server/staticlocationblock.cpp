#include "staticlocationblock.hpp"

StaticLocationBlock::StaticLocationBlock(const std::string &path)
    {
        _isValid = true;
        _path = path;
        _type = LOC_STATIC;
        _autoIndex = false;
        _maxBodySize = 1048576;
    }

LocationBlock* StaticLocationBlock::clone() const {
        StaticLocationBlock* newLoc = new StaticLocationBlock(_path);
        newLoc->_root = _root;
        newLoc->_alias = _alias;
        newLoc->_index = _index;
        newLoc->_autoIndex = _autoIndex;
        newLoc->_maxBodySize = _maxBodySize;
        newLoc->_allowedMethods = _allowedMethods;
        newLoc->_uploadPath = _uploadPath;
        return newLoc;
    }

const std::string& StaticLocationBlock::getRoot() const
{
    return _root;
}

const std::string& StaticLocationBlock::getAlias() const
{
    return _alias;
}

const std::vector<std::string>& StaticLocationBlock::getIndex() const
{
    return _index;
}

bool StaticLocationBlock::getAutoIndex() const
{
    return _autoIndex;
}

const std::string& StaticLocationBlock::getUploadPath() const
{
    return _uploadPath;
}

void StaticLocationBlock::debugPrint() const
{
        printCommonInfo();
        std::cout << "    isValid: " << (_isValid ? "true" : "false") << std::endl;
        std::cout << "    root: " << _root << std::endl;
        std::cout << "    alias: " << _alias << std::endl;
        std::cout << "    autoindex: " << (_autoIndex ? "on" : "off") << std::endl;
        std::cout << "    max_body_size: " << _maxBodySize << std::endl;
        std::cout << "    upload_path: " << _uploadPath << std::endl;
        
        std::cout << "    index_files: ";
        for (size_t i = 0; i < _index.size(); i++) {
            std::cout << _index[i];
            if (i < _index.size() - 1) std::cout << ", ";
        }
        std::cout << std::endl;
        
        std::cout << "    allowed_methods: ";
        for (size_t i = 0; i < _allowedMethods.size(); i++) {
            std::cout << _allowedMethods[i];
            if (i < _allowedMethods.size() - 1) std::cout << ", ";
        }
        std::cout << std::endl;

        std::cout << std::endl;
        
        std::cout << "  }" << std::endl;
    }


void StaticLocationBlock::parse(std::ifstream &file, std::string startLine, int &braceCount) {
    std::string line;
    int startBraceCount = braceCount;
    bool locationBlockStarted = false;
    resetParsingTracker();

    // std::cout << "  START parsing StaticLocation: " << _path 
    //           << " (braceCount at start: " << braceCount << ")" << std::endl;

    if (!startLine.empty()) {
        if (startLine.find('{') != std::string::npos) 
        {
            startBraceCount = braceCount - 1;
            locationBlockStarted = true;
        }
    }

    while (std::getline(file, line)) 
    {
        trim(line);

        if (line.empty() || line[0] == '#')
            continue;

        int openCount = 0;
        int closeCount = 0;
        for (size_t i = 0; i < line.length(); i++) {
            if (line[i] == '{') openCount++;
            if (line[i] == '}') closeCount++;
        }

        braceCount += openCount;
        braceCount -= closeCount;

        if (!locationBlockStarted) {
            if (braceCount > startBraceCount) {
                locationBlockStarted = true;
            }
            continue;
        }


        if (braceCount == startBraceCount) {
            break;
        }
        if (braceCount < startBraceCount) {
            throw std::runtime_error("Mismatched braces in location '" + _path + "'");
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

        std::vector<std::string> tokens = split_string(cleanLine, " ");
        if (tokens.empty()) continue;

        if (tokens[0] == "root") {
            if (isAlreadyParsed("root")) {
                throw std::runtime_error("Duplicate 'root' directive in location '" + _path + "'");
            }
            if (tokens.size() < 2) throw std::runtime_error("Missing value for root");
            _root = tokens[1];
            if (!_root.empty() && _root[_root.length()-1] == ';') {
                _root = _root.substr(0, _root.length()-1);
            }
            markAsParsed("root");
            // std::cout << "    Set root: " << _root << std::endl;
        }
        else if(tokens[0] == "alias"){
            if (isAlreadyParsed("alias")) {
                throw std::runtime_error("Duplicate 'alias' directive in location '" + _path + "'");
            }
            if (tokens.size() < 2) throw std::runtime_error("Missing value for alias");
            _alias = tokens[1];
            if (!_alias.empty() && _alias[_alias.length()-1] == ';') {
                _alias = _alias.substr(0, _alias.length()-1);
            }
            markAsParsed("alias");
            // std::cout << "    Set alias: " << _alias << std::endl;
        }
        else if (tokens[0] == "autoindex") {
            if (isAlreadyParsed("autoindex")) {
                throw std::runtime_error("Duplicate 'autoindex' directive in location '" + _path + "'");
            }
            if (tokens.size() < 2) throw std::runtime_error("Missing value for autoindex");
            std::string value = tokens[1];
            if (!value.empty() && value[value.length()-1] == ';') {
                value = value.substr(0, value.length()-1);
            }
            _autoIndex = (value == "on");
            markAsParsed("autoindex");
            // std::cout << "    Set autoindex: " << (_autoIndex ? "on" : "off") << std::endl;
        }
        else if (tokens[0] == "index") {
            if (isAlreadyParsed("index")) {
                throw std::runtime_error("Duplicate 'index' directive in location '" + _path + "'");
            }
            _index.clear();
            for (size_t i = 1; i < tokens.size(); i++) {
                std::string indexFile = tokens[i];
                if (!indexFile.empty() && indexFile[indexFile.length()-1] == ';') {
                    indexFile = indexFile.substr(0, indexFile.length()-1);
                }
                _index.push_back(indexFile);
            }
            markAsParsed("index");
            // std::cout << "    Set index files: ";
            // for (size_t i = 0; i < _index.size(); i++) {
            //     std::cout << _index[i] << " ";
            // }
            // std::cout << std::endl;
        }
        else if (tokens[0] == "max_body") {
            if (isAlreadyParsed("max_body")) {
                throw std::runtime_error("Duplicate 'max_body' directive in location '" + _path + "'");
            }
            if (tokens.size() < 2) throw std::runtime_error("Missing value for max_body");
            std::string value = tokens[1];
            if (!value.empty() && value[value.length()-1] == ';') {
                value = value.substr(0, value.length()-1);
            }
            _maxBodySize = std::atoi(value.c_str());
            markAsParsed("max_body");
            // std::cout << "    Set max_body_size: " << _maxBodySize << std::endl;
        }
        else if (tokens[0] == "upload_path") {
            if (isAlreadyParsed("upload_path")) {
                throw std::runtime_error("Duplicate 'upload_path' directive in location '" + _path + "'");
            }
            if (tokens.size() < 2) throw std::runtime_error("Missing value for upload_path");
            _uploadPath = tokens[1];
            if (!_uploadPath.empty() && _uploadPath[_uploadPath.length()-1] == ';') {
                _uploadPath = _uploadPath.substr(0, _uploadPath.length()-1);
            }
            markAsParsed("upload_path");
            // std::cout << "    Set upload_path: " << _uploadPath << std::endl;
        }
        else if (tokens[0] == "allow_methods") {
            if (isAlreadyParsed("allow_methods")) {
                throw std::runtime_error("Duplicate 'allow_methods' directive in location '" + _path + "'");
            }
            _allowedMethods.clear();
            for (size_t i = 1; i < tokens.size(); i++) {
                std::string method = tokens[i];
                if (!method.empty() && method[method.length()-1] == ';') {
                    method = method.substr(0, method.length()-1);
                }
                _allowedMethods.push_back(method);
            }
            markAsParsed("allow_methods");
            // std::cout << "    Set allowed_methods: ";
            // for (size_t i = 0; i < _allowedMethods.size(); i++) {
            //     std::cout << _allowedMethods[i] << " ";
            // }
            // std::cout << std::endl;
        }
        else if (tokens[0] == "server_name") {
            throw std::runtime_error("'server_name' directive is not allowed inside location block '" + _path + "'");
        }
        else if (tokens[0] == "cgi_ext") {
            // std::cout << "    WARNING: Found CGI extension in static location (will be ignored): " << cleanLine << std::endl;
        }
        else {
            // std::cout << "    Unknown directive in static location: " << tokens[0] << std::endl;
        }
    }

    if (braceCount != startBraceCount) {
        throw std::runtime_error("Mismatched braces in location '" + _path + "' (expected " + 
                                intToString(startBraceCount) + ", got " + intToString(braceCount) + ")");
    }

    // std::cout << "  FINISHED StaticLocation: " << _path 
    //           << " (braceCount at end: " << braceCount << ")" << std::endl;
}


int StaticLocationBlock::validateConfiguration()
{
    int result = VALID;

    if(isAlreadyParsed("root") && isAlreadyParsed("alias"))
    {
        // std::cerr << " ERROR: Static location '" << _path << "' can not have root and alias in the same location block" << std::endl;
        _isValid = false;
        result  = ERROR_VAL;
    }
    if (_root.empty() && _uploadPath.empty()) {
        // std::cout << "    WARNING: Static location '" << _path 
                //   << "' has no root or upload_path. Using default root." << std::endl;
        _root = "./www"; // Default root
        result = WARNING;
    }
    
    if (_maxBodySize == 0) {
        // std::cout << "    INFO: No max_body_size for location '" << _path 
        //           << "'. Using default 1MB." << std::endl;
        _maxBodySize = 1048576; // 1MB default
        if (result == VALID) result = WARNING;
    }
    
    if (_index.empty()) {
        // std::cout << "    INFO: No index files for location '" << _path 
        //           << "'. Using default index.html." << std::endl;
        _index.push_back("index.html");
        if (result == VALID) result = WARNING;
    }
    
    if (_allowedMethods.empty()) {
        // std::cout << "    INFO: No allowed_methods for location '" << _path 
        //           << "'. Using default GET, POST." << std::endl;
        _allowedMethods.push_back("GET");
        _allowedMethods.push_back("POST");
        if (result == VALID) result = WARNING;
    }
    else
    {
        for(size_t i = 0; i < _allowedMethods.size(); i++)
        {
            if(_allowedMethods[i] != "GET" && _allowedMethods[i] != "POST" && _allowedMethods[i] != "DELETE")
            {
                std::cout << "unkown method found"  << std::endl;
                _isValid = false;
            }
        }
    }
    
    if (_autoIndex && _index.empty()) {
        // std::cout << "    INFO: Autoindex enabled without index files for location '" << _path << "'" << std::endl;
        // This is actually valid - autoindex shows directory listing
        if (result == VALID) result = WARNING;
    }
    
    return result;
}