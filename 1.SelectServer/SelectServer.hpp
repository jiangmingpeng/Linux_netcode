#pragma once
#include "Socket.hpp"
#include "Logger.hpp"
#include <string>
#include <memory>
#include <unistd.h>
#include <sys/select.h>

const int gfdnum = sizeof(fd_set)*8;
const int gdefaultfd = -1;//默认文件描述符

using namespace LoggerMould;
using namespace SOCKETMOULD;


class SelectServer
{
public:
    SelectServer(uint16_t port = 8080):_port(port),_listensock(std::make_unique<TcpSocket>()),_quit(false)
    {
        // select 依赖辅助数组保存所有合法 fd，先统一初始化为无效值
        for(int i = 0; i < gfdnum; i++)
        {
            _rfdset[i] = gdefaultfd;
        }
        // 依次完成创建/绑定/监听，保证监听套接字存在
        _listensock->BuildTcpSocketMethod(_port);
        // 监听 fd 放在首位，select 检测到它可读即表示有新连接
        _rfdset[0] = _listensock->Sockfd();
    }

    void HandlerEvent(fd_set& rfds)
    {
        for(int i = 0;i<gfdnum;i++)
        {
            if(_rfdset[i] == gdefaultfd)//检查是否合法
                continue;
            else
            {
                if(FD_ISSET(_rfdset[i], &rfds))//在_rfdset中进行检索在fdset中设置的检查事件就绪
                {
                    if(_rfdset[i] == _listensock->Sockfd())
                    {
                        LOG(LogLevel::INFO)<<"listensockfd  is ready..";
                        InetAddr clientaddr;
                        int sockfd = _listensock->Accepter(clientaddr);//此时不会阻塞等待接收连接--第一个fd是监听fd
                        LOG(LogLevel::WARNING) << "get a new link, sockfd is :" << sockfd << clientaddr.ToString();
                        int pos = 0;
                        for(;pos < gfdnum;pos++)
                        {
                            if(_rfdset[pos] == gdefaultfd)
                            {
                                break;
                            }
                        }
                        //正常跑出循环说明总数fd下标来到了最后一个  如果是break掉的说明需要进行新的fd填充到辅助数组里面
                        if(pos == gfdnum)
                        {
                            LOG(LogLevel::WARNING) << "server is full!";
                            close(sockfd);
                        }
                        else
                        {
                            _rfdset[pos] = sockfd;
                        }
                    }
                    else
                    {
                        char buffer[1024];
                        ssize_t n = read(_rfdset[i],buffer,sizeof(buffer));
                        if(n>0)
                        {
                            buffer[n] = 0;
                            LOG(LogLevel::DEBUG)<<"buffer :"<<buffer;
                            std::string echo_string = "echo #";
                            echo_string += buffer;
                            send(_rfdset[i],echo_string.c_str(),echo_string.size(),0);
                        }   
                        else if(n == 0)// TCP 的一个语义约定：read 返回 0 表示"对端已经正常关闭了连接的写方向"，也就是收到了 FIN
                        {
                            LOG(LogLevel::INFO)<<"cilent quit: "<<_rfdset[i];
                            close(_rfdset[i]);
                            _rfdset[i] = gdefaultfd;
                            continue; // 继续检查其余 fd，不能直接跳出循环
                        }   
                        else
                        {
                            LOG(LogLevel::WARNING)<<"recv error: "<<_rfdset[i];
                            close(_rfdset[i]);
                            _rfdset[i] = gdefaultfd;
                            continue; // 继续检查其余 fd，不能直接跳出循环
                        }           
                    }
                }
            }
        }
    }

    void PrintFd()
    {
        std::cout<<"select fd list: ";
        for(int i = 0;i<gfdnum;i++)
        {
            if(_rfdset[i] == gdefaultfd)
                break;
            std::cout<<_rfdset[i]<<" ";
        }
        std::cout<<std::endl;
    }

    void Loop()
    {
        while(!_quit)//没有主动设置关闭多路转接就继续进行工作
        {
            fd_set rfds;// read fd set ---- 这里我们只关系读事件是否就绪
            FD_ZERO(&rfds);
            int maxfd = gdefaultfd;
            for(int i = 0;i<gfdnum;i++)
            {
                if(_rfdset[i] == gdefaultfd)
                    continue;
                FD_SET(_rfdset[i],&rfds);//左边是要被处理的文件描述符 右边是需要被检查的文件描述符集
                if(_rfdset[i] > maxfd)
                    maxfd = _rfdset[i];
            }
            //第一个大循环 这个小循环里的后半部分只会执行一次 对应_rfdset[0]为监听套接字
            PrintFd();
            //这里只关心读事件 知道其他参数代表什么 是什么样的功能即可
            int n = select(maxfd+1,&rfds,nullptr,nullptr,nullptr);//返回的是读事件就绪的文件描述符
            switch (n)
            {
            case 0:
                LOG(LogLevel::WARNING)<<"There is not things..";
                break;
            case -1:
                LOG(LogLevel::WARNING)<<"Select is erro..";
                break;
            default:
                LOG(LogLevel::WARNING)<<"The event is ready.. n = "<<n;//不仅仅处理新链接，还要处理普通的IO事件！！
                HandlerEvent(rfds);
                break;
            }
        }
    }

    ~SelectServer()
    {
        // 关闭仍在连接中的客户端 fd，监听 fd 由 _listensock 析构时负责关闭
        for(int i = 0; i < gfdnum; i++)
        {
            if(_rfdset[i] != gdefaultfd)
            {
                close(_rfdset[i]);
                _rfdset[i] = gdefaultfd;//析构时 关闭套接字并且设置fd为无效值
            }
        }
    }
private:
    uint16_t _port;
    std::unique_ptr<Socket> _listensock;
    bool _quit;
    
    //select服务可以 通过建立一个辅助数组来进行
    int _rfdset[gfdnum];//保存所有合法的fd
};