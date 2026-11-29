#include <iostream>
#include <unistd.h>
#include <string>
#include <cstring>
#include <fcntl.h>

//非阻塞等待的简单使用和理解
//通过系统调用fcntl()使用

void Print()
{
    std::cout<<"这里模拟的任务..."<<std::endl;
    sleep(1);
}

void SetBlock(int fd)
{
    int fl = fcntl(fd,F_GETFL);
    if(fl < 0)
    {
        std::cerr<<"fail to get flag..."<<std::endl;
    }
    fcntl(fd,F_SETFL,fl|O_NONBLOCK);//通过这个系统调用让对这个文件的操作行为变得非阻塞
}

int main()
{
    while (true)
    {

        SetBlock(0);
        sleep(1);
        char inbuff[1024];
        int n = read(0, inbuff, sizeof(inbuff) - 1);
        if (n > 0)
        {
            inbuff[n-1] = '\0';
            std::cout << "Echo inbuff: " << inbuff << std::endl;
        }
        else if(n == 0)
        {
            std::cout<<"end of file..."<<std::endl;
            break;
        }
        else//因为到这里已经是系统调用功能上没有成功(但是不一定是错误 所以在内部进行细化分)
        {
            if(errno == EWOULDBLOCK || errno == EAGAIN)
            {
                std::cout<<"data is not ready..."<<std::endl;
                // sleep(5);
                Print();//模拟非阻塞时候 继续其他任务
            }
            else
            {
                std::cout << "erro:" << errno << " " << strerror(errno) << std::endl;
            }
        }
    }
    return 0;
}