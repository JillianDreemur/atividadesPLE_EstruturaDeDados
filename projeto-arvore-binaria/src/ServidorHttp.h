// ============================================================================
//  ServidorHttp.h - Servidor HTTP minimo (Winsock) que serve a interface
//  web e responde as chamadas da API da arvore.
//  Escuta somente em 127.0.0.1 (o proprio computador).
// ============================================================================
#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <mutex>
#include <string>

struct Requisicao {
    std::string metodo;
    std::string caminho;
    std::map<std::string, std::string> parametros;

    std::string parametro(const std::string& nome) const {
        auto it = parametros.find(nome);
        return it == parametros.end() ? "" : it->second;
    }
};

struct Resposta {
    int status = 200;
    std::string tipo = "application/json; charset=utf-8";
    std::string corpo;
};

class ServidorHttp {
public:
    using Tratador = std::function<Resposta(const Requisicao&)>;

    explicit ServidorHttp(std::filesystem::path pastaWeb);
    ~ServidorHttp();

    void rota(const std::string& caminho, Tratador tratador);
    bool iniciar(int porta);
    void executar();   // laco principal (bloqueia)

private:
    void atender(std::uintptr_t cliente);
    Resposta arquivoEstatico(const std::string& caminho) const;

    std::filesystem::path pastaWeb_;
    std::map<std::string, Tratador> rotas_;
    std::uintptr_t socket_;
    std::mutex mutex_;   // uma operacao na arvore por vez
};
