#pragma once
#include <string>
using namespace std;

#include "../include/banco.h"

#include "crow.h"

class Servidor
{
    private:
        static short int porta;

        crow::SimpleApp app;
        Banco banco;

        string ip;

    private:
        void rotas();
        string obterIPLocal();

    public:
        Servidor();
        ~Servidor();
};