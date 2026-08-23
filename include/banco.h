#pragma once

#include <vector>
#include <string>
#include "../include/usuario.h"
#include "../include/thread_rendimento.h" 
#include "crow.h"

class Banco {
private:
    std::vector<Usuario> usuarios;
    std::string caminhoArquivo;
    
    ThreadRendimento* threadRendimento;

public:
    Banco(std::string arquivo = "banco.json");
    ~Banco(); // Destrutor para destruir a thread com segurança

    void carregarDoArquivo();
    void salvarNoArquivo() const;

    bool cadastrarUsuario(int id, std::string nome, std::string numeroConta, std::string senha, double saldoInicial);
    Usuario* autenticar(std::string numeroConta, std::string senha);
    Usuario* buscarPorConta(std::string numeroConta);
    
    std::vector<Usuario>& getUsuarios();
    std::string gerarProximaConta() const;
    int gerarProximoId() const;

    void atualizarRendimentos();
};