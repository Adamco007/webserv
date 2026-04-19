#ifndef NONSTATICLOCATIONBLOCK_HPP
#define NONSTATICLOCATIONBLOCK_HPP

#include "locationblock.hpp"

class NonStaticLocationBlock : public LocationBlock
{
private:
    std::map<std::string, std::string> _cgiExtensions;
    std::pair<int, std::string> _redirect;
    std::vector<std::string> _allowedMethods;

public:
    NonStaticLocationBlock(const std::string &path);
    virtual LocationBlock* clone() const;
    void parse(std::ifstream &file, std::string startLine, int &braceCount) ;
    int validateConfiguration() ;
    void debugPrint() const ;

    const std::map<std::string, std::string>& getCgiExtensions() const;
    const std::pair<int, std::string>& getRedirect() const;
    const std::vector<std::string>& getAllowedMethods() const { return _allowedMethods; }

};


#endif