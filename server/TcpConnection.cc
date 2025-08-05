#include "EventLoop.hpp"
#include "TcpConnection.hpp"
#include <sstream>


namespace wd
{
TcpConnection::TcpConnection(int fd, EventLoop *loop)
    :_sock(fd)
     ,_sockIO(fd)
     ,_localAddr(getLocalAddress())
     ,_peerAddr(getPeerAddress())
     ,_loop(loop)
{
    // 添加连接初始化打印
    printf("[TcpConnection] 初始化连接: %s\n", toString().c_str());
}

TcpConnection::~TcpConnection()
{
    // 添加连接销毁打印
    printf("[TcpConnection] 销毁连接: %s\n", toString().c_str());
}

string TcpConnection::receive()
{
    char buff[65536] = {0};
    int ret = _sockIO.readline(buff, sizeof(buff));
    // 添加接收详情打印
    printf("[TcpConnection] 从%s读取: %d字节\n", toString().c_str(), ret);
    return string(buff, ret);
}

void TcpConnection::send(const string &msg)
{
    if(msg.size() > 0){
        _sockIO.sendn(msg.c_str(), msg.size());
        // 添加发送详情打印
        printf("[TcpConnection] 向%s发送: %d字节\n", toString().c_str(), (int)msg.size());
    }
}

void TcpConnection::sendInloop(const string &msg){
    if(_loop){
        _loop->runInLoop(std::bind(&TcpConnection::send, this, msg));
    }
}

bool TcpConnection::isClosed() const
{
    char buff[20] = {0};
    return _sockIO.recvPeek(buff, sizeof(buff)) == 0;
}

void TcpConnection::shutdown()
{
    _sock.shutdownWrite();
}

string TcpConnection::toString() const
{
    std::ostringstream oss;
    oss << "tcp" << _localAddr.ip() << ":" << _localAddr.port()
        << " -> " << _peerAddr.ip() << ":" << _peerAddr.port();
    return oss.str();
}

void TcpConnection::handleNewConnectionCallback()
{
    if(_onConnection){
        _onConnection(shared_from_this());
    }
}

void TcpConnection::handleMessageCallback()
{
    if(_onMessage)
    {
        _onMessage(shared_from_this());
    }
}

void TcpConnection::handleCloseCallback()
{
    if(_onClose){
        _onClose(shared_from_this());
    }
}

InetAddress TcpConnection::getLocalAddress()
{
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    socklen_t len = sizeof(addr);
    int ret = getsockname(_sock.fd(), (struct sockaddr*)&addr, &len);
    if(ret < 0) {
        perror("getsockname");
    }
    return InetAddress(addr);
}

InetAddress TcpConnection::getPeerAddress()
{
    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    socklen_t len = sizeof(addr);
    int ret = getpeername(_sock.fd(), (struct sockaddr*)&addr, &len);
    if(ret < 0) {
        perror("getpeername");
    }
    return InetAddress(addr);
}


}