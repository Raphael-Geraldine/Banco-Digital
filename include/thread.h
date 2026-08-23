#pragma once

#include <pthread.h>

class Thread
{
    private:
        pthread_t thread;
        static pthread_mutex_t mutex;
        bool mutexIniciado;

    private:
        static void* runThread(void* pThread);
        virtual void* run() = 0; //vitual pura

    public:
        Thread();
        virtual ~Thread();
        void start(); //Cria a thread
        void join(); //Espera a thread acabar
        void yield(); //Libera o processador
        void lock();
        void unlock();
};
