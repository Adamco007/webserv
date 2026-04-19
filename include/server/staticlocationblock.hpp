#ifndef STATICLOCATIONBLOCK_HPP
#define STATICLOCATIONBLOCK_HPP

#include "locationblock.hpp"

class StaticLocationBlock : public LocationBlock
{
private:
    std::string _root;
    std::string _alias;
    std::vector<std::string> _index;
    bool _autoIndex;
    size_t _maxBodySize;
    std::vector<std::string> _allowedMethods;
    std::string _uploadPath;

public:
    StaticLocationBlock(const std::string &path);
 virtual LocationBlock* clone() const;
    void parse(std::ifstream &file, std::string startLine, int &braceCount);
    int validateConfiguration();

    void debugPrint() const ;

    const std::string& getRoot() const;
    const std::string& getAlias() const;
    const std::vector<std::string>& getIndex() const;
    bool getAutoIndex() const;
    const std::string& getUploadPath() const;
    const std::vector<std::string>& getAllowedMethods() const { return _allowedMethods; }
};

     

#endif