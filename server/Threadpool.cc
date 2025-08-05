#include "Threadpool.hpp"

#include <unistd.h>
#include <stdio.h>

namespace wd
{
Threadpool::Threadpool(int threadNum, int queSize)
    :_threads()
     ,_threadNum(threadNum)
     ,_queSize(queSize)
     ,_taskque(_queSize)
     ,_isExit(false)
    {
        _threads.reserve(_threadNum);
    }

void Threadpool::start()
{
    for(int i = 0; i < _threadNum; ++i){

        unique_ptr<Thread> up(new Thread(std::bind(&Threadpool::doTask, this)));
        _threads.push_back(std::move(up));
    }
    // 添加线程池启动打印
    printf("[Threadpool] 线程池启动，线程数: %d\n", _threadNum);

    for(auto & pthread : _threads){
        pthread->start();
    }
}

void Threadpool::addTask(Task &&task)
{
    if(task){
        _taskque.push(std::move(task));
    }
}

void Threadpool::stop()
{
    while(!_taskque.empty()){
        sleep(1);
    }

    _isExit = true;

    _taskque.wakeup();
    // 添加线程池停止打印
    printf("[Threadpool] 线程池停止\n");
    
    for(auto &pthread: _threads){
        pthread->join();
    }
    // 添加线程池停止打印
    printf("[Threadpool] 线程池已停止\n");
}

void Threadpool::doTask()
{
    while(!_isExit){
        Task task = _taskque.pop();
        if(task){
            // 添加线程池任务执行打印
            printf("[Threadpool] 线程池执行任务\n");
            task();
            // 添加线程池任务执行完成打印
            printf("[Threadpool] 线程池任务执行完成\n");
        }
    }
}



}//end of namespace wd
