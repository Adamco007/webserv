#include <string>
#include <iostream>

#include "socket.hpp"
#include "utils.hpp"
#include "errorpage.hpp"
#include "locationblock.hpp"
#include "staticlocationblock.hpp"
#include "nonstaticlocationblock.hpp"
#include "virtualserver.hpp"
#include "mainserver.hpp"



//i need to check if two servers with the same port and the same name work or not(should not work)
int main(int ac, char **av)
{
    Logger::log(Logger::INFO, "startin the main function and checking the logger");
    if(ac != 2) {
        Logger::log(Logger::ERROR, "usage: ./webserv <config file>");
        std::cout << "usage: ./webserv <config file>" << std::endl;
        return 1;
    }
    try {
        MainServer server;
        server.parse(av[1]);
        server.init();
        // server.debugPrint();
        // server.printSummary();
        
        server.run();
        server.stop();
    }
    catch(const std::exception& e)
    {
        std::cerr << "Error: " << e.what() << '\n';
    }
    return 0;
}
