#ifndef __Threadpool_H__
#define _Threadpool_H__

#include "Task.hpp"
#include "TaskQueue.hpp"
#include "Thread.hpp"

#include <vector>
#include <memory>

using std::vector;
using std::unique_ptr;

namespace wd
{

class Threadpool
{
public:
    Threadpool(int, int);

    void start();
    void stop();

    void addTask(Task &&cb);

private:
    void doTask();

private:
    vector<unique_ptr<Thread>>  _threads;
    int                         _threadNum;
    int                         _queSize;
    TaskQueue                   _taskque;
    bool                        _isExit;
};


}




#endif

