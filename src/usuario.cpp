#include "../include/usuario.h"

Usuario::Usuario(int id, std::string nome, std::string numeroConta, std::string senha, double saldoInicial) {
    this->id = id;
    this->nome = nome;
    this->numeroConta = numeroConta;
    this->senha = senha;
    this->saldo = saldoInicial;
}

int Usuario::getId() const { return id; }
std::string Usuario::getNome() const { return nome; }
std::string Usuario::getNumeroConta() const { return numeroConta; }
std::string Usuario::getSenha() const { return senha; }
double Usuario::getSaldo() const { return saldo; }
std::vector<Investimento> Usuario::getInvestimentos() const { return investimentos; }

bool Usuario::validarSenha(const std::string& senhaTentativa) const {
    return this->senha == senhaTentativa;
}

bool Usuario::depositar(double valor) {
    if (valor <= 0) return false;
    saldo += valor;
    return true;
}

bool Usuario::sacar(double valor) {
    if (valor <= 0 || valor > saldo) return false;
    saldo -= valor;
    return true;
}

bool Usuario::transferir(double valor, Usuario& destino) {
    if (valor <= 0 || valor > saldo) return false;
    saldo -= valor;
    destino.saldo += valor;
    return true;
}

void Usuario::adicionarInvestimento(std::string nomeInvestimento, double valor) {
    if (valor <= 0 || valor > saldo) return;
    saldo -= valor;
    investimentos.push_back({nomeInvestimento, valor});
}

// Conversão para JSON (c/ Crow)
crow::json::wvalue Usuario::paraJson() const {
    crow::json::wvalue jsonUser;
    jsonUser["id"] = id;
    jsonUser["nome"] = nome;
    jsonUser["numeroConta"] = numeroConta;
    jsonUser["senha"] = senha;
    jsonUser["saldo"] = saldo;

    // Converte a lista de investimentos também
    std::vector<crow::json::wvalue> listaInv;
    for (const auto& inv : investimentos) {
        crow::json::wvalue jInv;
        jInv["nome"] = inv.nome;
        jInv["valorAplicado"] = inv.valorAplicado;
        listaInv.push_back(std::move(jInv));
    }
    jsonUser["investimentos"] = std::move(listaInv);

    return jsonUser;
}

bool Usuario::investir(const std::string& nomeInvestimento, double valor) {
    if (this->saldo < valor) {
        return false; // Saldo insuficiente
    }

    // Desconta do saldo
    this->saldo -= valor;

    // Procura se já tem esse investimento para somar, ou adiciona um novo
    bool encontrado = false;
    for (auto& inv : this->investimentos) {
        if (inv.nome == nomeInvestimento) {
            inv.valorAplicado += valor;
            encontrado = true;
            break;
        }
    }

    // Se não encontrou, cria um novo item na lista de investimentos
    if (!encontrado) {
        this->investimentos.push_back({nomeInvestimento, valor});
    }

    return true;
}

bool Usuario::resgatar(const std::string& nomeInvestimento) {
    for (auto it = investimentos.begin(); it != investimentos.end(); ++it) {
        if (it->nome == nomeInvestimento) {
            // Devolve o valor para o saldo
            saldo += it->valorAplicado;
            
            // Remove o investimento da lista
            investimentos.erase(it);
            
            return true; // Resgate feito com sucesso
        }
    }
    return false; // Não encontrou o investimento
}

// --- Leitura do JSON ---
Usuario Usuario::deJson(const crow::json::rvalue& json) {
    int id = json["id"].i();
    std::string nome = json["nome"].s();
    std::string numeroConta = json["numeroConta"].s();
    std::string senha = json["senha"].s();
    double saldo = json["saldo"].d();

    // Cria o usuário com os dados básicos
    Usuario usuario(id, nome, numeroConta, senha, saldo);

    // Se houver investimentos salvos, recupera eles
    if (json.has("investimentos") && json["investimentos"].t() == crow::json::type::List) {
        for (const auto& jInv : json["investimentos"]) {
            std::string nomeInv = jInv["nome"].s();
            double valorInv = jInv["valorAplicado"].d();
            usuario.investimentos.push_back({nomeInv, valorInv});
        }
    }

    return usuario;
}