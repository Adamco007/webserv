#include "nonstaticlocationblock.hpp"


  NonStaticLocationBlock::NonStaticLocationBlock(const std::string &path)
    {
        _isValid = true;
        _path = path;
        _type = LOC_NONSTATIC;
        _redirect.first = 0;
    }


LocationBlock* NonStaticLocationBlock::clone() const {
        NonStaticLocationBlock* newLoc = new NonStaticLocationBlock(_path);
        newLoc->_cgiExtensions = _cgiExtensions;
        newLoc->_redirect = _redirect;
        newLoc->_allowedMethods = _allowedMethods;
        return newLoc;
    }


const std::map<std::string, std::string>& NonStaticLocationBlock::getCgiExtensions() const
{
    return _cgiExtensions;
}

const std::pair<int, std::string>& NonStaticLocationBlock::getRedirect() const
{
    return _redirect;
}

void NonStaticLocationBlock::debugPrint() const {
        printCommonInfo();
        
        std::cout << "    cgi_extensions: ";
        for (std::map<std::string, std::string>::const_iterator it = _cgiExtensions.begin(); it != _cgiExtensions.end(); ++it) {
            std::cout << it->first << "->" << it->second;
            if (++it != _cgiExtensions.end()) {
                --it;
                std::cout << ", ";
            } else {
                --it;
            }
        }
        std::cout << std::endl;
        
        std::cout << "    redirect: " << _redirect.first << " -> " << _redirect.second << std::endl;
        
        std::cout << "    allowed_methods: ";
        for (size_t i = 0; i < _allowedMethods.size(); i++) {
            std::cout << _allowedMethods[i];
            if (i < _allowedMethods.size() - 1) std::cout << ", ";
        }
        std::cout << std::endl;
        
        std::cout << "  }" << std::endl;
    }


void NonStaticLocationBlock::parse(std::ifstream &file, std::string startLine, int &braceCount) {
    std::string line;
    int startBraceCount = braceCount;
    bool locationBlockStarted = false;
    resetParsingTracker();

    // std::cout << "  START parsing NonStaticLocation: " << _path 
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

        if (tokens[0] == "cgi_extension" || tokens[0] == "cgi_ext") {
            if (isAlreadyParsed("cgi_extension")) {
                throw std::runtime_error("Duplicate 'cgi_extension' directive in location '" + _path + "'");
            }
            for (size_t i = 1; i < tokens.size(); i += 2) {
                if (i + 1 < tokens.size()) {
                    std::string ext = tokens[i];
                    std::string executor = tokens[i + 1];
                    
                    if (!ext.empty() && ext[ext.length()-1] == ';') {
                        ext = ext.substr(0, ext.length()-1);
                    }
                    if (!executor.empty() && executor[executor.length()-1] == ';') {
                        executor = executor.substr(0, executor.length()-1);
                    }
                    
                    if (ext == ".py") _cgiExtensions[ext] = "/usr/bin/python3";
                    else if (ext == ".php") _cgiExtensions[ext] = "/usr/bin/php";
                    else if (ext == ".pl") _cgiExtensions[ext] = "/usr/bin/perl";
                    else _cgiExtensions[ext] = executor;
                    
                    // std::cout << "    Set CGI extension: " << ext << " -> " << _cgiExtensions[ext] << std::endl;
                }
            }
            markAsParsed("cgi_extension");
        }
        else if (tokens[0] == "return") {
            if (isAlreadyParsed("return")) {
                throw std::runtime_error("Duplicate 'return' directive in location '" + _path + "'");
            }
            if (tokens.size() < 3) throw std::runtime_error("Missing values for return");
            std::string codeStr = tokens[1];
            std::string url = tokens[2];
            
            if (!codeStr.empty() && codeStr[codeStr.length()-1] == ';') {
                codeStr = codeStr.substr(0, codeStr.length()-1);
            }
            if (!url.empty() && url[url.length()-1] == ';') {
                url = url.substr(0, url.length()-1);
            }
            
            _redirect.first = std::atoi(codeStr.c_str());
            _redirect.second = url;
            markAsParsed("return");
            // std::cout << "    Set redirect: " << _redirect.first << " -> " << _redirect.second << std::endl;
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
        else if (tokens[0] == "root") {
            // std::cout << "    WARNING: Found 'root' in non-static location (typically not used): " << cleanLine << std::endl;
        }
        else if (tokens[0] == "autoindex") {
            // std::cout << "    WARNING: Found 'autoindex' in non-static location (typically not used): " << cleanLine << std::endl;
        }
        else {
            // std::cout << "    Unknown directive in non-static location: " << tokens[0] << std::endl;
        }
    }

    if (braceCount != startBraceCount) {
        throw std::runtime_error("Mismatched braces in location '" + _path + "' (expected " + 
                                intToString(startBraceCount) + ", got " + intToString(braceCount) + ")");
    }

    // std::cout << "  FINISHED NonStaticLocation: " << _path 
    //           << " (braceCount at end: " << braceCount << ")" << std::endl;
}


int NonStaticLocationBlock::validateConfiguration()
{
    Logger::log(Logger::TRACE, "[NonStaticLocationBlock::validateConfiguration] Validating: %s", _path.c_str());
    Logger::log(Logger::TRACE, "[NonStaticLocationBlock::validateConfiguration] CGI extensions count: %zu", _cgiExtensions.size());
    
    int result = VALID;
    
    int cgiCount = _cgiExtensions.size();
    bool hasRedirect = (_redirect.first != 0);

    Logger::log(Logger::TRACE, "[NonStaticLocationBlock::validateConfiguration] cgiCount=%d, hasRedirect=%d", cgiCount, hasRedirect);
    if (cgiCount > 0 && hasRedirect) {
        // std::cout << "    ERROR: Location '" << _path 
        //           << "' cannot have both CGI extensions and redirect" << std::endl;
        _isValid = false;
        result = ERROR_VAL;
    }

    // Non-static location needs at least one function (CGI or redirect)
    if (cgiCount == 0 && !hasRedirect) {
        // std::cout << "    ERROR: Non-static location '" << _path 
        //           << "' needs at least CGI extensions or redirect" << std::endl;
        _isValid = false;
        result = ERROR_VAL;
    }

    // Apply default allowed methods if none specified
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
                // std::cout << "unkown method found"  << std::endl;
                _isValid = false;
                result = ERROR_VAL;
            }
        }
        
    }
    
    for (std::map<std::string, std::string>::const_iterator it = _cgiExtensions.begin(); 
         it != _cgiExtensions.end(); ++it) {
        if (it->first.empty() || it->second.empty()) {
            // std::cout << "    WARNING: Invalid CGI extension mapping in location '" << _path << "'" << std::endl;
            if (result == VALID) result = WARNING;
        }
    }
    
    if (hasRedirect && (_redirect.first < 300 || _redirect.first >= 400)) {
        // std::cout << "    WARNING: Unusual redirect status code " << _redirect.first 
        //           << " in location '" << _path << "'" << std::endl;
        if (result == VALID)
            result = WARNING;
    }
    Logger::log(Logger::INFO, "returning result %d", result);
    return result;
}
