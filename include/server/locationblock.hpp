#ifndef LOCATIONBLOCK_HPP
#define LOCATIONBLOCK_HPP

#include "../libraries/webserver.hpp"
#include "utils.hpp"


class LocationBlock
{
protected:
    bool _isValid;
    std::string _path;
    LocationType _type;
    std::map<std::string, bool> _parsedDirectives;

public:
    virtual ~LocationBlock() {}
    virtual void parse(std::ifstream &file, std::string startLine, int &braceCount) = 0;
    virtual LocationBlock* clone() const = 0;
    virtual int validateConfiguration() = 0;
    virtual void debugPrint() const = 0;
    virtual const std::vector<std::string>& getAllowedMethods() const = 0;
    
    std::string getPath() const;
    LocationType type() const;
    bool isValid() const;
    void printCommonInfo() const;
    
    static LocationBlock* createLocation(const std::string& path);
    
    bool isAlreadyParsed(const std::string& directive) const;
    void markAsParsed(const std::string& directive);
    void resetParsingTracker();
};

#endif