#ifndef __EventLoop_H__
#define __EventLoop_H__

#include "TcpConnection.hpp"
#include <sys/epoll.h>
#include "MutexLock.hpp"

#include <vector>
#include <map>
#include <memory>
using std::vector;
using std::map;
using std::shared_ptr;

namespace wd
{

class TcpConnection;
using TcpConnectionPtr = shared_ptr<TcpConnection>;
using TcpConnectionCallback = function<void(TcpConnectionPtr)>;
using Functor = function<void()>;

class Acceptor;

class EventLoop
{
public:
    EventLoop(Acceptor&);
    ~EventLoop();
    void loop();
    void unloop();
    void runInLoop(Functor &&cb);
    void setAllCallbacks(TcpConnectionCallback && cb1, 
                         TcpConnectionCallback && cb2,
                         TcpConnectionCallback && cb3)
    {
        _onConnection = std::move(cb1);
        _onMessage = std::move(cb2);
        _onClose = std::move(cb3);
    }

private:
    void waitEpollFd();
    void handleNewConnection();
    void handleMessage(int);

    int createEpollFd();
    void addEpollReadEvent(int);
    void delEpollReadEvent(int);

    int createEventfd();
    void handleReadEvent();
    void wakeup();
    void doPendingFunctors();

private:
    int                         _epfd;
    int                         _eventfd;
    bool                        _isLooping;
    Acceptor&                   _acceptor;
    vector<struct epoll_event>  _evtArr;
    map<int, TcpConnectionPtr>  _conns;
    TcpConnectionCallback       _onConnection;
    TcpConnectionCallback       _onMessage;
    TcpConnectionCallback       _onClose;

    vector<Functor>             _pendingFunctors;
    MutexLock                   _mutex;
};



}



#endif

