#pragma once
#include "Socket.hpp"
#include "Logger.hpp"
#include <string>
#include <memory>
#include <unistd.h>
#include <poll.h>

const int gfdnum = sizeof(fd_set) * 8;
const int gdefaultfd = -1; // 默认文件描述符

using namespace LoggerMould;
using namespace SOCKETMOULD;

class PollServer
{
public:
    PollServer(uint16_t port = 8080) : _port(port), _listensock(std::make_unique<TcpSocket>()), _quit(false)
    {
        // Poll 依赖辅助数组保存所有合法 fd，先统一初始化为无效值
        for (int i = 0; i < gfdnum; i++)
        {
            _fds[i].fd = gdefaultfd;
            _fds[i].events= _fds[i].revents = 0;
            // 我需要检查的事件      内核给我检查的事件
        }
        // 依次完成创建/绑定/监听，保证监听套接字存在
        _listensock->BuildTcpSocketMethod(_port);
        // 监听 fd 放在首位，Poll 检测到它可读即表示有新连接
        _fds[0].fd = _listensock->Sockfd();
        _fds[0].events = POLLIN;
    }

    void Accepter()
    {
        LOG(LogLevel::INFO) << "listensockfd  is ready..";
        InetAddr clientaddr;
        int sockfd = _listensock->Accepter(clientaddr); // 此时不会阻塞等待接收连接--第一个fd是监听fd
        LOG(LogLevel::WARNING) << "get a new link, sockfd is :" << sockfd << clientaddr.ToString();
        int pos = 0;
        for (; pos < gfdnum; pos++)
        {
            if (_fds[pos].fd == gdefaultfd)
            {
                break;
            }
        }
        // 正常跑出循环说明总数fd下标来到了最后一个  如果是break掉的说明需要进行新的fd填充到辅助数组里面
        if (pos == gfdnum)
        {
            LOG(LogLevel::WARNING) << "server is full!";
            close(sockfd);
        }
        else
        {
            _fds[pos].fd = sockfd;
            _fds[pos].events = POLLIN;
            _fds[pos].revents = 0;
        }
    }

    void Recver(int i)
    {
        char buffer[1024];
        ssize_t n = read(_fds[i].fd, buffer, sizeof(buffer));
        if (n > 0)
        {
            buffer[n] = 0;
            LOG(LogLevel::DEBUG) << "buffer :" << buffer;
            std::string echo_string = "echo #";
            echo_string += buffer;
            send(_fds[i].fd, echo_string.c_str(), echo_string.size(), 0);
        }
        else if (n == 0) // TCP 的一个语义约定：read 返回 0 表示"对端已经正常关闭了连接的写方向"，也就是收到了 FIN
        {
            LOG(LogLevel::INFO) << "cilent quit: " << _fds[i].fd ;
            close(_fds[i].fd);
            _fds[i].fd = gdefaultfd;
        }
        else
        {
            LOG(LogLevel::WARNING) << "recv error: " << _fds[i].fd;
            close(_fds[i].fd);
            _fds[i].fd = gdefaultfd;
        }
    }

    void Dispatcher()
    {
        for (int i = 0; i < gfdnum; i++)
        {
            if (_fds[i].fd == gdefaultfd) // 检查是否合法
                continue;
            else
            {
                if (_fds[i].revents & POLLIN ) // 在_fds中进行检索在fdset中设置的检查事件就绪
                {
                    if (_fds[i].fd == _listensock->Sockfd())
                    {
                        Accepter();//链接管理器
                    }
                    else
                    {
                        Recver(i);//I/O处理器
                    }
                }
            }
        }
    }

    void PrintFd()
    {
        std::cout << "Poll fd list: ";
        for (int i = 0; i < gfdnum; i++)
        {
            if (_fds[i].fd == gdefaultfd)
                break;
            std::cout << _fds[i].fd << " ";
        }
        std::cout << std::endl;
    }

    void Loop()
    {
        int timeout = 2000;
        while (!_quit) // 没有主动设置关闭多路转接就继续进行工作
        {
            // 第一个大循环 这个小循环里的后半部分只会执行一次 对应_fds[0]为监听套接字
            PrintFd();
            // 这里只关心读事件 知道其他参数代表什么 是什么样的功能即可
            int n = poll(_fds, sizeof(_fds)/sizeof(_fds[0]),timeout); // 返回的是读事件就绪的文件描述符
            switch (n)
            {
            case 0:
                LOG(LogLevel::WARNING) << "There is not things..";
                break;
            case -1:
                LOG(LogLevel::WARNING) << "Poll is erro..";
                break;
            default:
                LOG(LogLevel::WARNING) << "The event is ready.. n = " << n; // 不仅仅处理新链接，还要处理普通的IO事件！！
                Dispatcher();
                break;
            }
        }
    }

    ~PollServer()
    {
        // 关闭仍在连接中的客户端 fd，监听 fd 由 _listensock 析构时负责关闭
        for (int i = 0; i < gfdnum; i++)
        {
            if (_fds[i].fd != gdefaultfd)
            {
                close(_fds[i].fd);
                _fds[i].fd = gdefaultfd; // 析构时 关闭套接字并且设置fd为无效值
            }
        }
    }

private:
    uint16_t _port;
    std::unique_ptr<Socket> _listensock;
    bool _quit;

    // Poll服务可以 通过建立一个辅助数组来进行
    struct pollfd _fds[gfdnum]; // 保存所有合法的fd
};