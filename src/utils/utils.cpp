#include "utils.hpp"

std::string getExtension(const std::string &path, bool includeDot)
{
	std::string ext;
	std::string::size_type idx = path.rfind('.');
	if (idx != std::string::npos)
	{
		if (includeDot)
			ext = path.substr(idx);
		else
			ext = path.substr(idx + 1);
	}
	if ((includeDot && ext.size() <= 1) || (!includeDot && ext.empty()))
		return "";
	if (ext.find('/') != std::string::npos)
		return "";
	return ext;
}

int logIfError(int ret, std::string msg, bool isFatal)
{
    if (ret < 0)
    {
        if (isFatal)
            Logger::log(Logger::FATAL, msg.c_str());
        else
            Logger::log(Logger::ERROR, msg.c_str());
    }
    return ret;
}


bool fileExist(const std::string& path) {
    struct stat buffer;
    bool exists = (stat(path.c_str(), &buffer) == 0 && S_ISREG(buffer.st_mode));
    
    if (!exists) {
        Logger::log(Logger::TRACE, "[fileExist] File does NOT exist: %s", path.c_str());
        if (errno != 0) {
            Logger::log(Logger::TRACE, "[fileExist] Error: %s", strerror(errno));
        }
    } else {
        Logger::log(Logger::TRACE, "[fileExist] File exists: %s", path.c_str());
    }
    
    return exists;
}


int createFileRandomSuffix(std::string &path, int &fd)
{
	std::vector<char> tmpPath(path.begin(), path.end());
	tmpPath.push_back('\0');

	fd = mkstemp(&tmpPath[0]);
	if (fd == -1)
	{
		Logger::log(Logger::ERROR, "[Utils::createTmpFile] Failed to create temporary file");
		return (-1);
	}
	path.assign(tmpPath.begin(), tmpPath.end() - 1);
	return (0);
}

int	createTmpFile(std::string &path, int &fd)
{
	path = "/tmp/webserv_XXXXXX";
	std::vector<char> tmpPath(path.begin(), path.end());
	tmpPath.push_back('\0');

	fd = mkstemp(&tmpPath[0]);
	if (fd == -1)
	{
		Logger::log(Logger::ERROR, "[Utils::createTmpFile] Failed to create temporary file");
		return (-1);
	}
	path.assign(tmpPath.begin(), tmpPath.end() - 1);
	return (0);
}

bool directoryExist(const char *path)
{
	struct stat info;
	if (stat(path, &info) != 0)
	{
		return false;
	}
	return (info.st_mode & S_IFDIR) != 0;
}


void cleanPath(std::string& path)
{
	 if (path[0] != '/')
        path.insert(0, "/");

    if (path[path.size() - 1] != '/')
        path += "/";

    size_t pos;
    while ((pos = path.find("/./")) != std::string::npos) {
        path.erase(pos, 2); 
    }

		while ((pos = path.find("/../")) != std::string::npos){
			if (pos == 0){
				path.erase(0, 3);
				continue;
			}
			size_t prev = path.rfind('/', pos - 1);
			if (prev != std::string::npos){
				path.erase(prev, pos - prev + 3);
			}else{
				path.erase(0, pos + 3);
			}
		}
}

bool is_path_within_root(const std::string& root, std::string& path) {
		size_t i = 0;
		while (i < root.size() && i < path.size())
		{
			if (root[i] != path[i])
				break;
			i++;
		}
		return (i == root.size());
}



std::string buildPage(std::vector<std::string> files, std::string path, std::string root, std::string requestUri){
	std::string page;
	std::string header = "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"UTF-8\"><meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\"><title>Listing Directory</title><style>@import url('https://fonts.googleapis.com/css2?family=Inter:ital,opsz,wght@0,14..32,100..900;1,14..32,100..900&display=swap');body{padding: 0;margin: 0;box-sizing: border-box;font-family: 'Inter', sans-serif;background-color: #f9f9f9;}.container{--max-width: 1215px;--padding: 1rem;width: min(var(--max-width), 100% - (var(--padding) * 1.2));margin-inline: auto;}a{list-style-type: none;padding: 0;color: black;}.bigLine{width: 100%;height: 1px;background-color: #e0e0e0;margin: 1rem 0;}ul li{list-style-type: '▪️';padding: .2rem 1rem;margin: 0;}a:visited{color: #9e0999;}</style></head>";
	(void) root;
	std::string body = "<body><div class=\"container\"><h1>Index of " + requestUri + "</h1><div class=\"bigLine\"></div><ul>";
	std::string baseUri = requestUri;
	if (baseUri.empty() || baseUri[baseUri.size() - 1] != '/')
		baseUri += "/";
	if (requestUri != "/") {
		body += "<li><a href=\"../\">../</a></li>";
	}
	std::vector<std::string> directories;
	std::vector<std::string> regularFiles;
	
	for (std::vector<std::string>::iterator it = files.begin(); it != files.end(); ++it)
	{
		if (*it == "." || *it == "..")
			continue;
		std::string fullPath = path;
		if (fullPath[fullPath.size() - 1] != '/')
			fullPath += "/";
		fullPath += *it;
		
		if (directoryExist(fullPath.c_str()))
			directories.push_back(*it);
		else
			regularFiles.push_back(*it);
	}
	
	std::sort(directories.begin(), directories.end());
	std::sort(regularFiles.begin(), regularFiles.end());
	
	for (std::vector<std::string>::iterator it = directories.begin(); it != directories.end(); ++it)
	{
		body += "<li><a href=\"";
		body += baseUri + *it + "/";  
		body += "\">";
		body += *it;
		body += "/</a></li>";
	}
	
	for (std::vector<std::string>::iterator it = regularFiles.begin(); it != regularFiles.end(); ++it)
	{
		body += "<li><a href=\"";
		body += baseUri + *it;  
		body += "\">";
		body += *it;
		body += "</a></li>";
	}
	
	body += "</ul><div class=\"bigLine\"></div></div></body></html>";
	
	return header + body;
}

char	hexToChar(char c)
{
	if (c >= '0' && c <= '9')
		return (c - '0');
	if (c >= 'A' && c <= 'F')
		return (c - 'A' + 10);
	if (c >= 'a' && c <= 'f')
		return (c - 'a' + 10);
	return (0);
}

int	urlDecode(std::string &str)
{
	size_t i = 0;
	while (i < str.size())
	{
		if (str[i] == '%')
		{
			if (i + 2 >= str.size())
				return (-1);
			char c = hexToChar(str[i + 1]) * 16 + hexToChar(str[i + 2]);
			str[i] = c;
			str.erase(i + 1, 2);
		}
		i++;
	}
	return (0);
}

std::string listDirectory(std::string path, std::string root, std::string requestUri)
{
	cleanPath(path);
	if (path[0] != '.')
		path.insert(0, ".");
	Logger::log(Logger::DEBUG, "Root: %s", root.c_str());
	Logger::log(Logger::DEBUG, "Path: %s", path.c_str());
	Logger::log(Logger::DEBUG, "Request URI: %s", requestUri.c_str());

	if (!is_path_within_root(root, path))
	{
		Logger::log(Logger::ERROR, "Path asked is not within root");
		std::vector<ErrorPage> emptyErrorPages;
		return ErrorPage::getPage(403, emptyErrorPages);
	}

	std::vector<std::string> files;
	DIR *dir = opendir(path.c_str());
	if (dir == NULL){
		Logger::log(Logger::ERROR, "Failed to open directory: %s", path.c_str());
		std::vector<ErrorPage> emptyErrorPages;
		Logger::log(Logger::INFO, " list directory could it be i guess i must be returning here when i do not find a thing");
		return ErrorPage::getPage(404, emptyErrorPages);
	}
	struct dirent *ent;
	while ((ent = readdir(dir)) != NULL)
	{
		files.push_back(ent->d_name);
	}
	closedir(dir);

	std::string body = buildPage(files, path, root, requestUri);
	std::string header = "HTTP/1.1 200 OK\r\n";
	header += "Content-Type: text/html\r\n";
	header += "Content-Length: " + intToString(body.size()) + "\r\n";
	header += "\r\n";
	return header + body;
}

std::string getErrorMessage(int code)
{
	switch (code)
	{
		case 200:
			return "OK";
		case 201:
			return "Created";
		case 202:
			return "Accepted";
		case 204:
			return "No Content";

		case 301:
			return "Moved Permanently";
		case 302:
			return "Found";
		case 303:
			return "See Other";
		case 304:
			return "Not Modified";
		case 307:
			return "Temporary Redirect";
		case 308:
			return "Permanent Redirect";
		
		case 400:
			return "Bad Request";
		case 401:
			return "Unauthorized";
		case 403:
			return "Forbidden";
		case 404:
			return "Not Found";
		case 405:
			return "Not Allowed";
		case 408:
			return "Request Timeout";
		case 409:
			return "Conflict";
		case 410:
			return "Gone";
		case 413:
			return "Payload Too Large";
		case 414:
			return "URI Too Long";
		case 415:
			return "Unsupported Media Type";
		case 429:
			return "Too Many Requests";

		case 500:
			return "Internal Server Error";
		case 501:
			return "Not Implemented";
		case 502:
			return "Bad Gateway";
		case 503:
			return "Service Unavailable";
		case 504:
			return "Gateway Timeout";
		case 505:
			return "HTTP Version Not Supported";
		
		default:
			return "Unknown Error";
	}
}

std::string convertToLowercase(const std::string& str)
{
    std::string lowercaseStr = str;
    std::transform(lowercaseStr.begin(), lowercaseStr.end(), lowercaseStr.begin(), ::tolower);
    return lowercaseStr;
}


std::string ullToStr(unsigned long long ull)
{
	std::ostringstream oss;
	oss << ull;
	return (oss.str());
}

std::string intToHexa(ssize_t num) {
    std::stringstream stream;
    stream << std::hex << num;
    return stream.str();
}

std::string intToString(int value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

std::string sizeToString(size_t value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

std::string longToString(long value) {
    std::ostringstream oss;
    oss << value;
    return oss.str();
}

std::string getMimeType(const std::string &path)
{
	std::map<std::string, std::string> mimeTypes;

	mimeTypes[".html"] = "text/html";
	mimeTypes[".htm"] = "text/html";
	mimeTypes[".css"] = "text/css";
	mimeTypes[".js"] = "application/javascript";
	mimeTypes[".jpg"] = "image/jpeg";
	mimeTypes[".jpeg"] = "image/jpeg";
	mimeTypes[".png"] = "image/png";
	mimeTypes[".gif"] = "image/gif";
	mimeTypes[".svg"] = "image/svg+xml";
	mimeTypes[".json"] = "application/json";
	mimeTypes[".txt"] = "text/plain";
	mimeTypes[".pdf"] = "application/pdf";
	mimeTypes[".zip"] = "application/zip";
	mimeTypes[".tar"] = "application/x-tar";
	mimeTypes[".gz"] = "application/gzip";
	mimeTypes[".mp3"] = "audio/mpeg";
	mimeTypes[".mp4"] = "video/mp4";
	mimeTypes[".avi"] = "video/x-msvideo";
	mimeTypes[".mpeg"] = "video/mpeg";
	mimeTypes[".webm"] = "video/webm";
	mimeTypes[".ogg"] = "video/ogg";
	mimeTypes[".ico"] = "image/x-icon";
	mimeTypes[".webp"] = "image/webp";
	mimeTypes[".woff"] = "font/woff";
	mimeTypes[".woff2"] = "font/woff2";
	mimeTypes[".ttf"] = "font/ttf";
	mimeTypes[".otf"] = "font/otf";
	mimeTypes[".eot"] = "application/vnd.ms-fontobject";
	mimeTypes[".csv"] = "text/csv";
	mimeTypes[".xml"] = "application/xml";
	mimeTypes[".xhtml"] = "application/xhtml+xml";
	mimeTypes[".webmanifest"] = "application/manifest+json";
	mimeTypes[".ico"] = "image/x-icon";
	mimeTypes[".mkv"] = "video/x-matroska";

	std::string::size_type idx = path.rfind('.');
	if (idx != std::string::npos)
	{
		std::string ext = path.substr(idx);
		if (mimeTypes.find(ext) != mimeTypes.end())
		{
			return mimeTypes[ext];
		}
	}
	return "application/octet-stream";
}

template<typename Map>
void printMap(const Map& m, const std::string& name) {
    std::cout << "    " << name << ": ";
    for (typename Map::const_iterator it = m.begin(); it != m.end(); ++it) {
        std::cout << it->first << "->" << it->second;
        typename Map::const_iterator next = it;
        ++next;
        if (next != m.end()) std::cout << ", ";
    }
    std::cout << std::endl;
}

std::vector<std::string> split_string(const std::string& str, const std::string& delimiters)
{
    std::vector<std::string> result;
    size_t start = 0;
    size_t end = 0;
    
    while ((end = str.find_first_of(delimiters, start)) != std::string::npos)
    {
        result.push_back(str.substr(start, end - start));
        start = end + 1;
    }
    
    result.push_back(str.substr(start));
    return result;
}

int ft_atoi(std::string s)
{
    int i = 0;
    int sign = 1;
    int result = 0;

    while (isWhitespace(s[i])) i++;
    
    if(s[i] == '+' || s[i] == '-')
    {
        if(s[i] == '-')
            sign = -1;
    }
    
    while (isdigit(s[i]))
    {
        result = result * 10 + (s[i] - '0');
        i++;
    }
    
    return result * sign;
}

void trim(std::string& str) 
{
    std::string::iterator start = str.begin();
    while (start != str.end() && isWhitespace(*start)) {
        ++start;
    }
    str.erase(str.begin(), start);
    
    std::string::reverse_iterator end = str.rbegin();
    while (end != str.rend() && isWhitespace(*end)) {
        ++end;
    }
    str.erase(end.base(), str.end());
}





bool isWhitespace(char c) 
{
    return std::isspace(static_cast<unsigned char>(c));
}

std::string ReadFile(std::string _fileName, int &status)
{
	int		i;
	std::string line;
	std::string data;
	std::ifstream inputFile(_fileName.c_str());
	
	i = 0;
    status = READ_FAILED;
	if (!inputFile.is_open())
	{
		std::cerr << "Error While Opening the File" << std::endl;
		status = READ_FAILED;
		return ("");
	}
	while (std::getline(inputFile, line))
	{
		if (i != 0)
			data += '\n';
		data.append(line);
		i++;
	}
	inputFile.close();
	status = READ_SUCCESSFULLY;
	return (data);
}

std::string getLinesBlock(std::string str, char open, char close)
{
    int indent = 0;
    bool is_comment = false;
    int i = -1;
    std::string result;
    while (str[++i])
    {
        if(str[i] == '#')
            is_comment = true;
        else if(str[i] == '\n' && is_comment)
            is_comment = false;
        
        if(is_comment == true)
            continue;
            
        if(str[i] == open)
            indent++;
            
        if(indent != 0)
            result += str[i]; 

        if(str[i] == close)
            indent --;
        if(indent == 0 && result.empty() == false)
            return result;
    }
    if(indent != 0)
        std::cerr << "File Error" << std::endl;
    return result;
}

std::string serverMethodsToString(int methods) 
{
    if (methods == None) 
    {
        return "None";
    }
    
    std::stringstream ss;
    bool first = true;
    
    if (methods & Get) 
    {
        ss << "Get";
        first = false;
    }
    
    if (methods & Post) 
    {
        if (!first) ss << " | ";
        ss << "Post";
        first = false;
    }
    
    if (methods & Delete) 
    {
        if (!first) ss << " | ";
        ss << "Delete";
    }
    
    return ss.str();
}