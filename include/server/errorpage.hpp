#ifndef ERRORPAGE_HPP
#define ERRORPAGE_HPP

#include "webserver.hpp"
class ErrorPage
{
private:
    int _statusCode;
    std::string _filePath;
    bool _isSet;

public:
    ErrorPage();
    ErrorPage(int code, const std::string &path);
    ~ErrorPage();

    int getStatusCode() const;
    std::string getFilePath() const;
    bool isSet() const;
    void setStatusCode(int code);
    void setFilePath(const std::string &path);
    void setConfigured(bool set);
    void debugPrint() const;
    static std::string getErrorPagesCustom(int statusCode, const std::vector<ErrorPage>& errorPagesCustom);
    static std::string getPage(int statusCode, const std::vector<ErrorPage>& errorPagesCustom);
        static std::string getErrorPagesCustom(int statusCode, std::vector<ErrorPage>& errorPagesCustom);
    static std::string getPage(int statusCode, std::vector<ErrorPage>& errorPagesCustom);
};

#endif

