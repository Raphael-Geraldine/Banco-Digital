#include <iostream>
#include <cstdio>
#include <memory>
#include <array>
using namespace std;

#include "../include/servidor.h"
#include "../include/banco.h"

short int Servidor::Servidor::porta(8080);

Servidor::Servidor(): banco("../assets/banco.json")
{

    rotas();

    ip = obterIPLocal();

    cout<<" "<<endl;
    cout<<"IP local: "<<ip<<":"<<porta<<endl;
    cout<<" "<<endl;

    app.port(porta).multithreaded().run();
}

Servidor::~Servidor()
{

}

void Servidor::rotas()
{
    // Rota de Login
    CROW_ROUTE(app, "/login").methods(crow::HTTPMethod::GET)([this](const crow::request& req){
        return crow::mustache::load("login.html").render();
    });

    CROW_ROUTE(app, "/login").methods(crow::HTTPMethod::POST)([this](const crow::request& req){
        auto x = crow::json::load(req.body);
        if (!x) return crow::response(400, "Dados invalidos");

        std::string conta = x["conta"].s();
        std::string senha = x["senha"].s();

        Usuario* user = banco.autenticar(conta, senha);
        if (user == nullptr) {
            return crow::response(401, "Conta ou senha incorretos!");
        }

        // Retorna sucesso
        crow::json::wvalue resp;
        resp["status"] = "ok";
        resp["conta"] = user->getNumeroConta();
        return crow::response(resp);
    });

    // Página Inicial / Painel do Usuário
    CROW_ROUTE(app, "/painel")([this](const crow::request& req, crow::response& res){
        char* contaParam = req.url_params.get("conta");
        if (!contaParam) {
            res.redirect("/login");
            res.end();
            return;
        }

        Usuario* user = banco.buscarPorConta(std::string(contaParam));
        if (!user) {
            res.code = 401;
            res.body = "Usuario nao encontrado";
            res.end();
            return;
        }

        auto page = crow::mustache::load("index.html");
        crow::json::wvalue ctx;
        ctx["nome"] = user->getNome();
        ctx["conta"] = user->getNumeroConta();
        ctx["saldo"] = user->getSaldo();

        std::vector<crow::json::wvalue> listaInv;
        for (const auto& inv : user->getInvestimentos()) {
            crow::json::wvalue jInv;
            jInv["nome"] = inv.nome;
            jInv["valor"] = inv.valorAplicado;
            listaInv.push_back(std::move(jInv));
        }
        ctx["investimentos"] = std::move(listaInv);

        res.body = page.render(ctx).dump();
        res.end();
    });

    // Rota para renderizar a página de transferência (com botão de voltar)
    CROW_ROUTE(app, "/transferencia")([this](const crow::request& req, crow::response& res){
        char* contaParam = req.url_params.get("conta");
        if (!contaParam) {
            res.redirect("/login");
            res.end();
            return;
        }

        auto page = crow::mustache::load("transferencia.html");
        crow::json::wvalue ctx;
        ctx["conta"] = std::string(contaParam);
        
        res.body = page.render(ctx).dump();
        res.end();
    });

    // API para buscar o nome do destinatário por JS ao digitar a conta
    CROW_ROUTE(app, "/api/usuario/<string>")([this](const crow::request& req, const std::string& numeroConta){
        Usuario* user = banco.buscarPorConta(numeroConta);
        
        crow::json::wvalue resp;
        if (user) {
            resp["encontrado"] = true;
            resp["nome"] = user->getNome();
        } else {
            resp["encontrado"] = false;
        }
        return crow::response(resp);
    });

    // Rota de Transferência
    CROW_ROUTE(app, "/api/transferir").methods(crow::HTTPMethod::POST)([this](const crow::request& req){
        auto x = crow::json::load(req.body);
        if (!x) return crow::response(400, "JSON invalido");

        std::string contaOrigem = x["origem"].s();
        std::string contaDestino = x["destino"].s();
        double valor = x["valor"].d();

        Usuario* remetente = banco.buscarPorConta(contaOrigem);
        Usuario* destinatario = banco.buscarPorConta(contaDestino);

        if (!remetente || !destinatario) {
            return crow::response(404, "Conta de origem ou destino nao encontrada.");
        }

        if (remetente->transferir(valor, *destinatario)) {
            banco.salvarNoArquivo(); // Salva as alterações no banco.json
            return crow::response(200, "Transferencia realizada com sucesso!");
        } else {
            return crow::response(400, "Saldo insuficiente ou valor invalido.");
        }
    });

    // Rota para cadastrar novo usuário
    CROW_ROUTE(app, "/api/cadastrar").methods(crow::HTTPMethod::POST)([this](const crow::request& req){
        auto x = crow::json::load(req.body);
        if (!x) return crow::response(400, "JSON invalido");

        std::string nome = x["nome"].s();
        std::string senha = x["senha"].s();
        
        // Gera o ID e a Conta sem repetir
        int novoId = banco.gerarProximoId();
        std::string novaConta = banco.gerarProximaConta();
        double saldoInicial = 0.0; // Começa zerado 

        if (banco.cadastrarUsuario(novoId, nome, novaConta, senha, saldoInicial)) {
            crow::json::wvalue resp;
            resp["status"] = "ok";
            resp["conta"] = novaConta;
            return crow::response(resp);
        } else {
            return crow::response(400, "Erro ao criar conta.");
        }
    });

    // Rota para investimento
    CROW_ROUTE(app, "/api/investir").methods(crow::HTTPMethod::POST)([this](const crow::request& req){
        auto x = crow::json::load(req.body);
        if (!x) return crow::response(400, "JSON invalido");

        std::string conta = x["conta"].s();
        std::string nomeInvestimento = x["nome"].s();
        double valor = x["valor"].d();

        if (valor <= 0) {
            return crow::response(400, "Valor de investimento invalido.");
        }

        Usuario* usuario = banco.buscarPorConta(conta);

        if (!usuario) {
            return crow::response(404, "Usuario nao encontrado.");
        }

        // Tenta aplicar o investimento (desconta do saldo e adiciona na lista de investimentos do usuário)
        if (usuario->investir(nomeInvestimento, valor)) {
            banco.salvarNoArquivo(); // Salva as alterações no JSON
            return crow::response(200, "Investimento realizado com sucesso!");
        } else {
            return crow::response(400, "Saldo insuficiente para realizar este investimento.");
        }
    });

    // Rota para renderizar a página de investimentos
    CROW_ROUTE(app, "/investimentos")([this](const crow::request& req, crow::response& res){
        char* contaParam = req.url_params.get("conta");
        if (!contaParam) {
            res.redirect("/login");
            res.end();
            return;
        }

        Usuario* user = banco.buscarPorConta(std::string(contaParam));
        if (!user) {
            res.code = 401;
            res.body = "Usuario nao encontrado";
            res.end();
            return;
        }

        auto page = crow::mustache::load("investimentos.html");
        crow::json::wvalue ctx;
        ctx["conta"] = user->getNumeroConta();
        ctx["saldo"] = user->getSaldo();

        std::vector<crow::json::wvalue> listaInv;
        for (const auto& inv : user->getInvestimentos()) {
            crow::json::wvalue jInv;
            jInv["nome"] = inv.nome;
            jInv["valor"] = inv.valorAplicado;
            listaInv.push_back(std::move(jInv));
        }
        ctx["investimentos"] = std::move(listaInv);

        res.body = page.render(ctx).dump();
        res.end();
    });

    // Rota para resgatar um investimento (volta para o saldo)
    CROW_ROUTE(app, "/api/resgatar").methods(crow::HTTPMethod::POST)([this](const crow::request& req){
        auto x = crow::json::load(req.body);
        if (!x) return crow::response(400, "JSON invalido");

        std::string conta = x["conta"].s();
        std::string nomeInvestimento = x["nome"].s();

        Usuario* usuario = banco.buscarPorConta(conta);

        if (!usuario) {
            return crow::response(404, "Usuario nao encontrado.");
        }

        if (usuario->resgatar(nomeInvestimento)) {
            banco.salvarNoArquivo(); // Salva as alterações no JSON
            return crow::response(200, "Resgate realizado com sucesso!");
        } else {
            return crow::response(400, "Investimento nao encontrado.");
        }
    });

    // API para ler os dados em investimentos
    CROW_ROUTE(app, "/api/dados-investimentos")([this](const crow::request& req){
        char* contaParam = req.url_params.get("conta");
        if (!contaParam) return crow::response(400, "Conta nao informada");

        Usuario* user = banco.buscarPorConta(std::string(contaParam));
        if (!user) return crow::response(404, "Usuario nao encontrado");

        crow::json::wvalue resp;
        resp["saldo"] = user->getSaldo();
        
        std::vector<crow::json::wvalue> listaInv;
        for (const auto& inv : user->getInvestimentos()) {
            crow::json::wvalue jInv;
            jInv["nome"] = inv.nome;
            jInv["valor"] = inv.valorAplicado;
            listaInv.push_back(std::move(jInv));
        }
        resp["investimentos"] = std::move(listaInv);

        return crow::response(resp);
    });

    // API para ler os dados no index (Painel principal)
    CROW_ROUTE(app, "/api/dados-painel")([this](const crow::request& req){
        char* contaParam = req.url_params.get("conta");
        if (!contaParam) return crow::response(400, "Conta nao informada");

        Usuario* user = banco.buscarPorConta(std::string(contaParam));
        if (!user) return crow::response(404, "Usuario nao encontrado");

        crow::json::wvalue resp;
        resp["nome"] = user->getNome();
        resp["saldo"] = user->getSaldo();
        
        std::vector<crow::json::wvalue> listaInv;
        for (const auto& inv : user->getInvestimentos()) {
            crow::json::wvalue jInv;
            jInv["nome"] = inv.nome;
            jInv["valor"] = inv.valorAplicado;
            listaInv.push_back(std::move(jInv));
        }
        resp["investimentos"] = std::move(listaInv);

        return crow::response(resp);
    });

    // Rota Raiz vai direto para o login
    CROW_ROUTE(app, "/")([this](const crow::request& req, crow::response& res){
        res.redirect("/login");
        res.end();
    });
}

string Servidor::obterIPLocal()
{
    std::string comando = "";

#if defined(__APPLE__)
    // Comando para macOS
    comando = "ipconfig getifaddr en0";
#elif defined(__linux__)
    // Comando para Linux 
    comando = "hostname -I | awk '{print $1}'";
#else
    return "OS nao suportado";
#endif

    std::array<char, 128> buffer;
    std::string resultado = "";
    
    std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(comando.c_str(), "r"), pclose);
    if (!pipe) return "";
    
    while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
        resultado += buffer.data();
    }
    
    if (!resultado.empty() && resultado.back() == '\n') {
        resultado.pop_back();
    }
    
    return resultado;
}