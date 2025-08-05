#include "EventLoop.hpp"
#include "Acceptor.hpp"
#include "TcpConnection.hpp"
#include <ljc.h>
#include <sys/epoll.h>
#include "MutexLock.hpp"
#include <sys/eventfd.h>



namespace wd
{
EventLoop::EventLoop(Acceptor& acceptor)
:_epfd(createEpollFd())
    ,_eventfd(createEventfd())
    ,_acceptor(acceptor)
    ,_isLooping(false)
    ,_evtArr(1000)
    {
        addEpollReadEvent(_acceptor.fd());
        addEpollReadEvent(_eventfd);
    }

EventLoop::~EventLoop()
{
    close(_epfd);
}

void EventLoop::loop()
{
    _isLooping = true;
    // 添加事件循环启动打印
    printf("[EventLoop] 事件循环开始运行...\n");
    while(_isLooping){
        waitEpollFd();
    }
}

void EventLoop::waitEpollFd()
{
    int nready = epoll_wait(_epfd, &*_evtArr.begin(), _evtArr.size(), 5000);
    if(nready == -1 && errno == EINTR){
        return;
    } else if(nready == -1){
        perror("epoll_wait");
        exit(EXIT_FAILURE);
    } else if(nready == 0){
        // 添加超时打印
        printf("[EventLoop] epoll_wait超时...\n");
    } else {
        // 添加就绪事件数量打印
        printf("[EventLoop] 收到%d个就绪事件\n", nready);
        if(nready == (int)_evtArr.size()){
            _evtArr.resize(2 * nready);
        }
        for(int i = 0; i < nready; ++i){
            if(_evtArr[i].data.fd == _acceptor.fd()){
                handleNewConnection();
            } else if(_evtArr[i].data.fd == _eventfd){
                handleReadEvent();
                doPendingFunctors();
            } else {
                handleMessage(_evtArr[i].data.fd);
            }
        }
    }
}

void EventLoop::unloop()
{
    _isLooping = false;
}

void EventLoop::runInLoop(Functor &&cb)
{
    {
        MutexLockGuard autolock(_mutex);
        _pendingFunctors.push_back(cb);
    }
    wakeup();
}

// void EventLoop::waitEpollFd()
// {
//     int nready = epoll_wait(_epfd, _evtArr.data(), _evtArr.size(), 5000);
//     if(nready == -1 && errno == EINTR){
//         return;
//     }
//     else if(nready == -1){
//         perror("epoll_wait");
//         exit(EXIT_FAILURE);
//     }
//     else if(nready == 0){
//         printf("epoll timeout\n");
//     }
//     else{
//         for(int i  = 0; i< nready; ++i){
//             int fd = _evtArr[i].data.fd;
//             if(fd == _acceptor.fd()){
//                 handleNewConnection();
//             }
//             else{
//                 handleMessage(fd);
//             }
//         }
//     }
// }


void EventLoop::handleNewConnection()
{
    int netfd = _acceptor.accept();

    addEpollReadEvent(netfd);

    TcpConnectionPtr conn(new TcpConnection(netfd, this));

    conn->setAllCallbacks(_onConnection,
                          _onMessage,
                          _onClose);
    _conns.insert(std::make_pair(netfd, conn));

    conn->handleNewConnectionCallback();
}


void EventLoop::handleMessage(int fd)
{
    auto iter = _conns.find(fd);
    if(iter != _conns.end()){
        bool isClosed = iter->second->isClosed();
        if(isClosed){
            iter->second->handleCloseCallback();  // 修正为关闭回调
            delEpollReadEvent(fd);
            _conns.erase(fd);
        }
        else{
            iter->second->handleMessageCallback();
        }
    }
}


int EventLoop::createEpollFd()
{
    int fd = epoll_create1(0);
    if(fd < 0){
        perror("epoll_create1");
    }
    return fd;
}

void EventLoop::addEpollReadEvent(int fd)
{
    struct epoll_event evt;
    evt.data.fd = fd;
    evt.events = EPOLLIN | EPOLLRDHUP;  // 添加EPOLLRDHUP事件
    int ret = epoll_ctl(_epfd, EPOLL_CTL_ADD, fd, &evt);
    if(ret < 0){
        perror("epoll_ctl");
    }
}

void EventLoop::delEpollReadEvent(int fd)
{
    struct epoll_event ev;
    memset(&ev, 0, sizeof(ev));
    ev.data.fd = fd;
    int ret = epoll_ctl(_epfd, EPOLL_CTL_DEL, fd, &ev);
    if(ret < 0){
        perror("epoll_ctl");
    }
}

int EventLoop::createEventfd()
{
    int fd = eventfd(0, 0);
    if(fd < 0){
        perror("eventfd");
    }
    return fd;
}

void EventLoop::handleReadEvent()
{
    uint64_t howmany = 0;
    int ret = read(_eventfd, &howmany, sizeof(howmany));
    printf("howmany: %ld\n", howmany);
    if(ret != sizeof(howmany)){
        perror("read");
    }
}

void EventLoop::wakeup()
{
    uint64_t one = 1;
    int ret = write(_eventfd, &one, sizeof(one));
    if(ret != sizeof(one)){
        perror("write");
    }
}

void EventLoop::doPendingFunctors()
{
    printf(">> doPendingFunctors\n");

    vector<Functor> tmp;
    {
        MutexLockGuard autolock(_mutex);
        tmp.swap(_pendingFunctors);
    }

    for(auto &f : tmp){
        f();
    }
}



}