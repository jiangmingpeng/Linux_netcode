#include "Logger.hpp"
#include "InetAddr.hpp"
#include "Socket.hpp"
#include "SelectServer.hpp"
#include <iostream>
#include <memory>
#include <string>

//目标是写一个单进程处理多事件


using namespace LoggerMould;
using namespace SOCKETMOULD;


int main(int argc,char* argv[])
{

    if(argc != 2)
    {
        std::cout  << "Usage: "<< argv[0] << " port" << std::endl;
        return 1;
    }

    int16_t port = std::stoi(argv[1]);
    ENABLE_CONSOLE_LOG_STRATEGY();  

    // std::unique_ptr<SelectServer> svr = std::make_unique<SeletServer>();
    std::unique_ptr<SelectServer> svr(new SelectServer(port));

    svr->Loop();

    return 0;
}

