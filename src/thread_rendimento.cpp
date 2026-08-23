#include "../include/thread_rendimento.h"
#include "../include/banco.h"
#include <chrono>
#include <thread>

ThreadRendimento::ThreadRendimento(Banco* b) : banco(b), executando(true) {}

ThreadRendimento::~ThreadRendimento() {}

void* ThreadRendimento::run() {
    while (executando) {
        // Dorme em fatias de 1 segundo, totalizando 1 minuto, 
        // mas permite sair se o servidor for fechado
        for (int i = 0; i < 60; ++i) {
            if (!executando) break;
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        
        if (!executando) break;

        lock();
        banco->atualizarRendimentos();
        unlock();
    }
    return nullptr;
}

void ThreadRendimento::parar() {
    executando = false;
}