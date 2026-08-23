#pragma once
#include "../include/thread.h"
#include <chrono>
#include <thread>

class Banco; 

class ThreadRendimento : public Thread {
private:
    Banco* banco;
    bool executando;

public:
    ThreadRendimento(Banco* b);
    ~ThreadRendimento();
    void* run() override;
    void parar();
};