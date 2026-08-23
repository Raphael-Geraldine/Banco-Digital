#pragma once

#include <string>
#include <vector>
#include "crow.h" // Necessário para usar o json do Crow

struct Investimento {
    std::string nome;
    double valorAplicado;
};

class Usuario {
private:
    friend class Banco;

    int id;
    std::string nome;
    std::string numeroConta;
    std::string senha;
    double saldo;
    std::vector<Investimento> investimentos;

public:
    // Construtor
    Usuario(int id, std::string nome, std::string numeroConta, std::string senha, double saldoInicial);

    // Getters
    int getId() const;
    std::string getNome() const;
    std::string getNumeroConta() const;
    std::string getSenha() const;
    double getSaldo() const;
    std::vector<Investimento> getInvestimentos() const;

    // Autenticação e Operações
    bool validarSenha(const std::string& senhaTentativa) const;
    bool depositar(double valor);
    bool sacar(double valor);
    bool transferir(double valor, Usuario& destino);
    void adicionarInvestimento(std::string nomeInvestimento, double valor);

    // --- Persistência com JSON (Crow) ---
    // Transforma o objeto Usuario em um JSON do Crow para salvar no arquivo
    crow::json::wvalue paraJson() const;

    bool investir(const std::string& nomeInvestimento, double valor);
    bool resgatar(const std::string& nomeInvestimento);

    // Cria um Usuario a partir de um JSON lido do arquivo
    static Usuario deJson(const crow::json::rvalue& json);
};