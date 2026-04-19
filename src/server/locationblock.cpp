#include "locationblock.hpp"
#include "staticlocationblock.hpp"
#include "nonstaticlocationblock.hpp"

std::string LocationBlock::getPath() const { return _path; }
LocationType LocationBlock::type() const { return _type; }
bool LocationBlock::isValid() const { return _isValid; }

bool LocationBlock::isAlreadyParsed(const std::string& directive) const {
    std::map<std::string, bool>::const_iterator it = _parsedDirectives.find(directive);
    return (it != _parsedDirectives.end() && it->second);
}

void LocationBlock::markAsParsed(const std::string& directive) {
    _parsedDirectives[directive] = true;
}

void LocationBlock::resetParsingTracker() {
    _parsedDirectives.clear();
}

void LocationBlock::printCommonInfo() const
{
    std::cout << "  Location {" << std::endl;
    std::cout << "    path: " << _path << std::endl;
    std::cout << "    type: " << (_type == LOC_STATIC ? "STATIC" : "NON_STATIC") << std::endl;
}

LocationBlock* LocationBlock::createLocation(const std::string& path)
{
    if (path.find(".php") != std::string::npos ||
        path.find(".py") != std::string::npos ||
        path.find(".cgi") != std::string::npos ||
        path.find("cgi-bin") != std::string::npos) {
        return new NonStaticLocationBlock(path);
    }
    else {
        return new StaticLocationBlock(path);
    }
}
