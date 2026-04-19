#ifndef UTILS_HPP
#define UTILS_HPP

#include "webserver.hpp"
#include "errorpage.hpp"
#include <sstream>

#define READ_SUCCESSFULLY 0
#define READ_FAILED 1

std::string intToString(int value);
std::string sizeToString(size_t value);
std::string longToString(long value);

int		ft_atoi(std::string s);

void	trim(std::string &str);

bool	isWhitespace(char c);

std::string ReadFile(std::string _fileName, int &status);

std::string getLinesBlock(std::string str, char open, char close);

std::vector<std::string> split_string(const std::string& str, const std::string& delimiters);

std::string serverMethodsToString(int methods);

template<typename Map>
void printMap(const Map& m, const std::string& name);

int logIfError(int ret, std::string msg, bool isFatal);

bool fileExist(const std::string& path);

int createFileRandomSuffix(std::string &path, int &fd);

int	createTmpFile(std::string &path, int &fd);

bool directoryExist(const char *path);

std::string intToHexa(ssize_t num);
std::string listDirectory(std::string path, std::string root, std::string requestUri);
std::string getMimeType(const std::string &path);
std::string getErrorMessage(int code);
int	urlDecode(std::string &str);
char	hexToChar(char c);
std::string getExtension(const std::string &path, bool includeDot);
std::string ullToStr(unsigned long long ull);
std::string convertToLowercase(const std::string& str);
class ChildProcessException : public std::exception {};




#endif