// ============================================================================
//  main.cpp - Sistema de produtos com Arvore Binaria de Busca (BST)
//
//  O programa C++ guarda a arvore e expoe as operacoes por uma API local:
//      /api/estado     arvore atual + percurso inorder
//      /api/inserir    ?codigo=..&nome=..
//      /api/buscar     ?codigo=..
//      /api/remover    ?codigo=..
//      /api/limpar     esvazia a arvore
//      /api/exemplo    carrega uma arvore de exemplo
//  A interface (pasta web/) roda no navegador e so desenha o que o C++ responde.
// ============================================================================
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

#include <cctype>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "ArvoreBST.h"
#include "ServidorHttp.h"

namespace fs = std::filesystem;

static ArvoreBST arvore;

// ----------------------------------------------------------------------------
//  Montagem de JSON
// ----------------------------------------------------------------------------
static std::string texto(const std::string& s) {
    std::string out = "\"";
    for (unsigned char c : s) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out + "\"";
}

static std::string produtoJson(const Produto& p) {
    return "{\"codigo\":" + std::to_string(p.codigo) + ",\"nome\":" + texto(p.nome) + "}";
}

static std::string noJson(const No* no) {
    if (no == nullptr) return "null";
    return "{\"codigo\":" + std::to_string(no->produto.codigo) +
           ",\"nome\":" + texto(no->produto.nome) +
           ",\"esq\":" + noJson(no->esq) +
           ",\"dir\":" + noJson(no->dir) + "}";
}

static std::string listaJson(const std::vector<int>& v) {
    std::string out = "[";
    for (size_t i = 0; i < v.size(); i++) out += (i ? "," : "") + std::to_string(v[i]);
    return out + "]";
}

static std::string estadoJson() {
    std::vector<Produto> ordem;
    arvore.inorder(ordem);
    std::string lista = "[";
    for (size_t i = 0; i < ordem.size(); i++) lista += (i ? "," : "") + produtoJson(ordem[i]);
    lista += "]";
    return "{\"arvore\":" + noJson(arvore.raiz()) +
           ",\"inorder\":" + lista +
           ",\"tamanho\":" + std::to_string(arvore.tamanho()) +
           ",\"altura\":" + std::to_string(arvore.altura()) + "}";
}

// Resposta padrao: {"ok":..,"motivo":..,"mensagem":..,<extras>,"estado":{..}}
static Resposta responder(bool ok, const std::string& motivo, const std::string& mensagem,
                          const std::string& extras = "") {
    Resposta r;
    r.corpo = "{\"ok\":" + std::string(ok ? "true" : "false") +
              ",\"motivo\":" + texto(motivo) +
              ",\"mensagem\":" + texto(mensagem) +
              (extras.empty() ? "" : "," + extras) +
              ",\"estado\":" + estadoJson() + "}";
    return r;
}

// ----------------------------------------------------------------------------
//  Validacao de entrada
// ----------------------------------------------------------------------------
static std::string aparar(const std::string& s) {
    size_t i = 0, f = s.size();
    while (i < f && std::isspace(static_cast<unsigned char>(s[i]))) i++;
    while (f > i && std::isspace(static_cast<unsigned char>(s[f - 1]))) f--;
    return s.substr(i, f - i);
}

static bool lerCodigo(const Requisicao& req, int& codigo) {
    std::string s = aparar(req.parametro("codigo"));
    if (s.empty() || s.size() > 6) return false;
    for (char c : s)
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    codigo = std::stoi(s);
    return codigo >= 1;
}

static std::string limparNome(std::string nome) {
    std::string out;
    for (unsigned char c : aparar(nome))
        if (c >= 0x20) out += static_cast<char>(c);
    if (out.size() > 40) {                       // corta sem quebrar acentos (UTF-8)
        size_t n = 40;
        while (n > 0 && (static_cast<unsigned char>(out[n]) & 0xC0) == 0x80) n--;
        out.resize(n);
    }
    return out;
}

static const std::string MSG_CODIGO_INVALIDO =
    "Informe um código inteiro positivo de até 6 dígitos (ex.: 42).";

// ----------------------------------------------------------------------------
//  Rotas da API
// ----------------------------------------------------------------------------
static Resposta apiEstado(const Requisicao&) {
    return responder(true, "", "");
}

static Resposta apiInserir(const Requisicao& req) {
    int codigo;
    if (!lerCodigo(req, codigo)) return responder(false, "invalido", MSG_CODIGO_INVALIDO);

    Produto p;
    p.codigo = codigo;
    p.nome = limparNome(req.parametro("nome"));
    if (p.nome.empty()) p.nome = "Produto " + std::to_string(codigo);

    std::vector<int> caminho;
    std::string extras = "\"codigo\":" + std::to_string(codigo);

    if (!arvore.inserir(p, caminho)) {
        return responder(false, "duplicado",
                         "O código " + std::to_string(codigo) +
                             " já está cadastrado. Cada produto precisa de um código único.",
                         extras + ",\"caminho\":" + listaJson(caminho));
    }

    std::string onde;
    if (caminho.empty()) {
        onde = "como RAIZ da árvore";
    } else {
        int pai = caminho.back();
        onde = std::string("como filho ") + (codigo < pai ? "ESQUERDO" : "DIREITO") +
               " do nó " + std::to_string(pai) + " (" + std::to_string(codigo) +
               (codigo < pai ? " < " : " > ") + std::to_string(pai) + ")";
    }
    return responder(true, "inserido",
                     "Produto " + std::to_string(codigo) + " (" + p.nome + ") inserido " + onde + ".",
                     extras + ",\"caminho\":" + listaJson(caminho) + ",\"produto\":" + produtoJson(p));
}

static Resposta apiBuscar(const Requisicao& req) {
    int codigo;
    if (!lerCodigo(req, codigo)) return responder(false, "invalido", MSG_CODIGO_INVALIDO);
    std::string extras = "\"codigo\":" + std::to_string(codigo);

    if (arvore.vazia())
        return responder(false, "vazia",
                         "A árvore está vazia: não há produtos para buscar. A busca termina "
                         "imediatamente porque a raiz é nula.",
                         extras + ",\"caminho\":[]");

    std::vector<int> caminho;
    const No* no = arvore.buscar(codigo, caminho);
    extras += ",\"caminho\":" + listaJson(caminho);

    if (no != nullptr) {
        return responder(true, "encontrado",
                         "Produto encontrado: " + std::to_string(codigo) + " – " + no->produto.nome +
                             " (" + std::to_string(caminho.size()) + " comparação(ões)).",
                         extras + ",\"produto\":" + produtoJson(no->produto));
    }

    int ultimo = caminho.back();
    std::string lado = codigo < ultimo ? "esq" : "dir";
    return responder(false, "inexistente",
                     "Código " + std::to_string(codigo) + " não encontrado. A busca chegou a um "
                     "ponteiro nulo à " + (lado == "esq" ? "esquerda" : "direita") + " do nó " +
                         std::to_string(ultimo) + " após " + std::to_string(caminho.size()) +
                         " comparação(ões).",
                     extras + ",\"lado\":" + texto(lado));
}

static Resposta apiRemover(const Requisicao& req) {
    int codigo;
    if (!lerCodigo(req, codigo)) return responder(false, "invalido", MSG_CODIGO_INVALIDO);
    std::string extras = "\"codigo\":" + std::to_string(codigo);

    if (arvore.vazia())
        return responder(false, "vazia",
                         "A árvore está vazia: não há nada para remover.",
                         extras + ",\"caminho\":[],\"caso\":0");

    ResultadoRemocao r = arvore.remover(codigo);
    extras += ",\"caminho\":" + listaJson(r.caminho) +
              ",\"caso\":" + std::to_string(static_cast<int>(r.caso)) +
              ",\"filho\":" + std::to_string(r.filho) +
              ",\"sucessor\":" + std::to_string(r.sucessor);

    std::string cod = std::to_string(codigo);
    switch (r.caso) {
        case CasoRemocao::NaoEncontrado: {
            int ultimo = r.caminho.back();
            std::string lado = codigo < ultimo ? "esq" : "dir";
            return responder(false, "inexistente",
                             "Código " + cod + " não existe na árvore, nada foi removido.",
                             extras + ",\"lado\":" + texto(lado));
        }
        case CasoRemocao::Folha:
            return responder(true, "removido",
                             "Caso 1 – nó folha: o produto " + cod + " (" + r.removido.nome +
                                 ") não tinha filhos e foi simplesmente desligado do pai.",
                             extras + ",\"produto\":" + produtoJson(r.removido));
        case CasoRemocao::UmFilho:
            return responder(true, "removido",
                             "Caso 2 – nó com um filho: o produto " + cod + " (" + r.removido.nome +
                                 ") foi removido e seu único filho (" + std::to_string(r.filho) +
                                 ") subiu para o lugar dele.",
                             extras + ",\"produto\":" + produtoJson(r.removido));
        case CasoRemocao::DoisFilhos:
            return responder(true, "removido",
                             "Caso 3 – nó com dois filhos: o produto " + cod + " (" + r.removido.nome +
                                 ") foi substituído pelo sucessor in-order " +
                                 std::to_string(r.sucessor) +
                                 " (menor código da subárvore direita), que saiu da posição antiga.",
                             extras + ",\"produto\":" + produtoJson(r.removido));
    }
    return responder(false, "erro", "Erro inesperado.");
}

static Resposta apiLimpar(const Requisicao&) {
    arvore.limpar();
    return responder(true, "limpa", "Árvore esvaziada: a raiz agora é nula.");
}

static Resposta apiExemplo(const Requisicao&) {
    arvore.limpar();
    const Produto exemplo[] = {
        {50, "Monitor"},  {30, "Teclado"},   {70, "Notebook"}, {20, "Mouse"},
        {40, "Headset"},  {60, "Webcam"},    {80, "Impressora"}, {35, "Mousepad"},
        {45, "Microfone"}, {65, "Hub USB"},  {90, "Roteador"},
    };
    std::vector<int> caminho;
    for (const auto& p : exemplo) arvore.inserir(p, caminho);
    return responder(true, "exemplo",
                     "Árvore de exemplo carregada com " + std::to_string(arvore.tamanho()) +
                         " produtos.");
}

// ----------------------------------------------------------------------------
//  Inicializacao
// ----------------------------------------------------------------------------
static fs::path pastaDoExecutavel() {
    std::wstring buf(4096, L'\0');
    DWORD n = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
    buf.resize(n);
    return fs::path(buf).parent_path();
}

static fs::path encontrarPastaWeb() {
    fs::path exe = pastaDoExecutavel();
    for (const fs::path& p : {exe / "web", exe.parent_path() / "web", fs::current_path() / "web"}) {
        std::error_code ec;
        if (fs::exists(p / "index.html", ec)) return p;
    }
    return exe / "web";
}

int main(int argc, char* argv[]) {
    SetConsoleOutputCP(CP_UTF8);

    bool abrirNavegador = true;
    for (int i = 1; i < argc; i++)
        if (std::string(argv[i]) == "--sem-navegador") abrirNavegador = false;

    fs::path web = encontrarPastaWeb();
    ServidorHttp servidor(web);
    servidor.rota("/api/estado", apiEstado);
    servidor.rota("/api/inserir", apiInserir);
    servidor.rota("/api/buscar", apiBuscar);
    servidor.rota("/api/remover", apiRemover);
    servidor.rota("/api/limpar", apiLimpar);
    servidor.rota("/api/exemplo", apiExemplo);

    int porta = 0;
    for (int p = 8080; p < 8100; p++) {
        if (servidor.iniciar(p)) {
            porta = p;
            break;
        }
    }
    if (porta == 0) {
        std::cerr << "Não foi possível abrir uma porta entre 8080 e 8099.\n";
        std::cin.get();
        return 1;
    }

    std::string url = "http://localhost:" + std::to_string(porta) + "/";
    std::cout << "==============================================\n"
              << "  Árvore de Produtos (BST) - servidor C++\n"
              << "==============================================\n"
              << "  Interface: " << url << "\n"
              << "  Para encerrar, feche esta janela.\n\n";

    if (abrirNavegador)
        ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);

    servidor.executar();
    return 0;
}
