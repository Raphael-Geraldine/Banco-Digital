#include "../include/banco.h"
#include <fstream>
#include <iostream>

Banco::Banco(std::string arquivo) {
    this->caminhoArquivo = arquivo;
    carregarDoArquivo(); 

    // Cria e inicia a a Thread
    threadRendimento = new ThreadRendimento(this);
    threadRendimento->start();
    std::cout << "[Servidor] Thread de rendimentos autônoma iniciada com sucesso!\n";
}

Banco::~Banco() {
    if (threadRendimento) {
        threadRendimento->parar();
        threadRendimento->join();
        delete threadRendimento;
    }
}
void Banco::carregarDoArquivo() {
    std::ifstream arquivo(caminhoArquivo);
    if (!arquivo.is_open()) {
        std::cout << "[Banco] Nenhum arquivo anterior encontrado. Iniciando com base vazia.\n";
        return;
    }

    // Lê todo o conteúdo do arquivo para uma string
    std::string conteudo((std::istreambuf_iterator<char>(arquivo)), std::istreambuf_iterator<char>());
    arquivo.close();

    if (conteudo.empty()) return;

    // Usa o parser do Crow para ler o JSON
    auto jsonVal = crow::json::load(conteudo);
    if (!jsonVal) {
        std::cout << "[Erro] O arquivo banco.json esta com formato invalido!\n";
        return;
    }

    usuarios.clear();
    if (jsonVal.t() == crow::json::type::List) {
        for (const auto& jUser : jsonVal) {
            usuarios.push_back(Usuario::deJson(jUser));
        }
    }
    std::cout << "[Banco] Dados carregados com sucesso! Total de usuarios: " << usuarios.size() << "\n";
}

void Banco::salvarNoArquivo() const {
    // Cria um vetor de JSON com todos os usuários
    std::vector<crow::json::wvalue> listaJsonUsers;
    for (const auto& user : usuarios) {
        listaJsonUsers.push_back(user.paraJson());
    }

    // Empacota em uma lista do Crow
    crow::json::wvalue jsonFinal(listaJsonUsers);

    // Salva no arquivo de texto formatado com 4 espaços de indentação
    std::ofstream arquivo(caminhoArquivo);
    if (arquivo.is_open()) {
        arquivo << jsonFinal.dump(4);
        arquivo.close();
    } else {
        std::cout << "[Erro] Nao foi possivel abrir o arquivo para salvar os dados!\n";
    }
}

bool Banco::cadastrarUsuario(int id, std::string nome, std::string numeroConta, std::string senha, double saldoInicial) {
    // Verifica se já existe uma conta com esse número
    if (buscarPorConta(numeroConta) != nullptr) {
        return false; // Conta já existe
    }

    usuarios.emplace_back(id, nome, numeroConta, senha, saldoInicial);
    salvarNoArquivo(); // Salva no arquivo automaticamente após cadastrar
    return true;
}

Usuario* Banco::autenticar(std::string numeroConta, std::string senha) {
    for (auto& user : usuarios) {
        if (user.getNumeroConta() == numeroConta && user.validarSenha(senha)) {
            return &user; // Retorna o ponteiro para o usuário logado
        }
    }
    return nullptr; // Falha no login
}

Usuario* Banco::buscarPorConta(std::string numeroConta) {
    for (auto& user : usuarios) {
        if (user.getNumeroConta() == numeroConta) {
            return &user;
        }
    }
    return nullptr;
}

std::vector<Usuario>& Banco::getUsuarios() {
    return usuarios;
}

std::string Banco::gerarProximaConta() const {
    if (usuarios.empty()) {
        return "1001";
    }
    // Procura o maior número de conta atual para evitar conflitos
    int maiorConta = 1000;
    for (const auto& user : usuarios) {
        int contaNum = std::stoi(user.getNumeroConta());
        if (contaNum > maiorConta) {
            maiorConta = contaNum;
        }
    }
    return std::to_string(maiorConta + 1);
}

// Retorna o próximo ID sequencial
int Banco::gerarProximoId() const {
    if (usuarios.empty()) {
        return 1;
    }
    int maiorId = 0;
    for (const auto& user : usuarios) {
        if (user.getId() > maiorId) {
            maiorId = user.getId();
        }
    }
    return maiorId + 1;
}

void Banco::atualizarRendimentos() {

    atualizarTaxas();

    for (auto& usuario : usuarios) {
        // apagar os itens que zerarem de forma segura
        for (auto it = usuario.investimentos.begin(); it != usuario.investimentos.end(); ) {
            double taxa = 0.0;

            if (it->nome == "Tesouro Direto") {
                taxa = taxas.tesouroDireto;
            } 
            else if (it->nome == "Renda Fixa") {
                taxa = taxas.rendaFixa;
            }
            else if (it->nome == "Ações da Bolsa") {
                taxa = taxas.acoesDaBolsa;
            } 
            else if (it->nome == "Criptomoedas") {
                taxa = taxas.criptomoedas;
            }
            else {
                taxa = taxas.outro;
            }

            it->valorAplicado += it->valorAplicado * taxa;
            
            // Arredonda para 2 casas decimais
            it->valorAplicado = std::round(it->valorAplicado * 100.0) / 100.0;

            // Se o investimento zerou, removemos ele
            if (it->valorAplicado <= 0.0) {
                it = usuario.investimentos.erase(it);
            } else {
                ++it;
            }
        }
    }
    salvarNoArquivo();
}

void Banco::atualizarTaxas() {
    // Baixo risco: entre 0,1% e 0,5%
    taxas.tesouroDireto = ((double)rand() / RAND_MAX) * 0.004 + 0.001; 
    taxas.rendaFixa = ((double)rand() / RAND_MAX) * 0.004 + 0.001; 

    // Médio/Alto risco: entre -1,5% de queda e +2,0% de alta
    taxas.acoesDaBolsa = ((double)rand() / RAND_MAX) * 0.035 - 0.015; 

    // Altíssimo risco: entre -4,0% de queda e +5,0% de alta
    taxas.criptomoedas = ((double)rand() / RAND_MAX) * 0.09 - 0.04; 

    // Equilibrada: entre -1,0% e +1,0%
    taxas.outro = ((double)rand() / RAND_MAX) * 0.02 - 0.01;
}