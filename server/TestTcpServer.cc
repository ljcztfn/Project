#include "TcpConnection.hpp"
#include "TcpServer.hpp"
#include "Threadpool.hpp"

#include <iostream>

using std::cout;
using std::endl;

wd::Threadpool threadpool(4, 10);


class Mytask
{

public:
    Mytask(const string &msg, wd::TcpConnectionPtr conn)
        :_msg(msg)
         ,_conn(conn)
    {}

    void process()
    {
        cout << "MyTask::process is running" << endl;
        //decode
        //compute
        //encode
        string response = _msg;
        //send
        _conn->sendInloop(response);
    }

private:
    string _msg;
    wd::TcpConnectionPtr _conn;
};

class EchoServer
{
public:
    EchoServer(unsigned short port, const string ip, 
               int threadNum, int queSize)
        :_threadpool(threadNum, queSize)
         ,_server(port, ip)
    {
        printf("EchoServer()\n");
        using namespace std::placeholders;
        _server.setAllCallbacks(
                std::bind(&EchoServer::onConnection, this, _1),
                std::bind(&EchoServer::onMessage, this, _1),
                std::bind(&EchoServer::onClose, this, _1));
    }

    void start() 
    {
        _threadpool.start();
        _server.start();
    }

private:
     void onConnection(const wd::TcpConnectionPtr &conn)
    {
        // 添加连接信息打印
        printf("[EchoServer] 新连接建立: %s\n", conn->toString().c_str());
    }

     void onMessage(const wd::TcpConnectionPtr &conn)
    {
        string msg = conn->receive();
        // 添加接收数据打印
        printf("[EchoServer] 接收数据: %s (长度: %d字节)\n", msg.c_str(), (int)msg.size());

        Mytask task(msg, conn);
        _threadpool.addTask(std::bind(&Mytask::process, task));
    }

    void onClose(const wd::TcpConnectionPtr &conn)
    {
        // 添加连接关闭打印
        printf("[EchoServer] 连接关闭: %s\n", conn->toString().c_str());
    }

private:
    wd::Threadpool _threadpool;
    wd::TcpServer  _server;
};



int main()
{
    EchoServer server(8000, "0.0.0.0", 4, 10);
    server.start();
    return 0;
}