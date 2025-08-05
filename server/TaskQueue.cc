#include "TaskQueue.hpp"
#include "MutexLock.hpp"


namespace wd
{

TaskQueue::TaskQueue(int queSize)
    :_que()
     ,_queSize(queSize)
     ,_mutex()
     ,_notFull(_mutex)
     ,_notEmpty(_mutex)
     ,_flag(true)
    {}

bool TaskQueue::empty() const
{
    return _que.size() == 0;
}

bool TaskQueue::full() const
{
    return _que.size() == _queSize;
}

void TaskQueue::push(ElemType e)
{
    MutexLockGuard autolock(_mutex);
    while(full()){
        _notFull.wait();
    }

    _que.push(e);

    _notEmpty.notifyOne();
}

ElemType TaskQueue::pop()
{
    ElemType tmp;
    MutexLockGuard autolock(_mutex);
    while(_flag && empty()){
        _notEmpty.wait();
    }
    if(_flag){
        tmp = _que.front();
        _que.pop();
        _notFull.notifyOne();
    }
    else{
        tmp = nullptr;
    }

    return tmp;
}


void TaskQueue::wakeup()
{
    _flag = false;
    _notEmpty.notifyAll();
}



}
