#ifndef __Condition_H__
#define __Condition_H__

#include "Noncopyable.hpp"
#include <pthread.h>

namespace wd
{
class MutexLock;

class Condition : Noncopyable
    {
    public:
        Condition(MutexLock &);
        ~Condition();

        void wait();
        void notifyOne();
        void notifyAll();

    private:
        pthread_cond_t _cond;
        MutexLock &_mutex;
    };



}



#endif

