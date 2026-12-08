// ============================================================================
//  ServidorHttp.cpp - Implementacao do servidor HTTP com Winsock
// ============================================================================
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>

#include "ServidorHttp.h"

#include <cctype>
#include <fstream>
#include <sstream>
#include <thread>

namespace {

int valorHex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

// Decodifica texto de URL: "%C3%A1" -> "a com acento", "+" -> espaco
std::string decodificarUrl(const std::string& s) {
    std::string out;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') {
            out += ' ';
        } else if (s[i] == '%' && i + 2 < s.size() && valorHex(s[i + 1]) >= 0 && valorHex(s[i + 2]) >= 0) {
            out += static_cast<char>(valorHex(s[i + 1]) * 16 + valorHex(s[i + 2]));
            i += 2;
        } else {
            out += s[i];
        }
    }
    return out;
}

std::map<std::string, std::string> lerParametros(const std::string& query) {
    std::map<std::string, std::string> params;
    std::stringstream ss(query);
    std::string par;
    while (std::getline(ss, par, '&')) {
        if (par.empty()) continue;
        size_t eq = par.find('=');
        std::string chave = decodificarUrl(par.substr(0, eq));
        std::string valor = eq == std::string::npos ? "" : decodificarUrl(par.substr(eq + 1));
        params[chave] = valor;
    }
    return params;
}

const char* textoStatus(int status) {
    switch (status) {
        case 200: return "OK";
        case 400: return "Bad Request";
        case 404: return "Not Found";
        case 405: return "Method Not Allowed";
        default:  return "Internal Server Error";
    }
}

std::string tipoPorExtensao(const std::filesystem::path& p) {
    std::string ext = p.extension().string();
    for (auto& c : ext) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (ext == ".html") return "text/html; charset=utf-8";
    if (ext == ".css")  return "text/css; charset=utf-8";
    if (ext == ".js")   return "application/javascript; charset=utf-8";
    if (ext == ".svg")  return "image/svg+xml";
    if (ext == ".png")  return "image/png";
    if (ext == ".ico")  return "image/x-icon";
    return "application/octet-stream";
}

void enviarTudo(SOCKET s, const std::string& dados) {
    size_t enviado = 0;
    while (enviado < dados.size()) {
        int n = send(s, dados.data() + enviado, static_cast<int>(dados.size() - enviado), 0);
        if (n <= 0) return;
        enviado += static_cast<size_t>(n);
    }
}

}  // namespace

ServidorHttp::ServidorHttp(std::filesystem::path pastaWeb)
    : pastaWeb_(std::move(pastaWeb)), socket_(INVALID_SOCKET) {
    WSADATA dados;
    WSAStartup(MAKEWORD(2, 2), &dados);
}

ServidorHttp::~ServidorHttp() {
    if (socket_ != INVALID_SOCKET) closesocket(static_cast<SOCKET>(socket_));
    WSACleanup();
}

void ServidorHttp::rota(const std::string& caminho, Tratador tratador) {
    rotas_[caminho] = std::move(tratador);
}

bool ServidorHttp::iniciar(int porta) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return false;

    sockaddr_in endereco{};
    endereco.sin_family = AF_INET;
    endereco.sin_port = htons(static_cast<u_short>(porta));
    endereco.sin_addr.s_addr = htonl(INADDR_LOOPBACK);   // so 127.0.0.1

    if (bind(s, reinterpret_cast<sockaddr*>(&endereco), sizeof(endereco)) == SOCKET_ERROR ||
        listen(s, SOMAXCONN) == SOCKET_ERROR) {
        closesocket(s);
        return false;
    }
    socket_ = s;
    return true;
}

void ServidorHttp::executar() {
    for (;;) {
        SOCKET cliente = accept(static_cast<SOCKET>(socket_), nullptr, nullptr);
        if (cliente == INVALID_SOCKET) continue;
        // cada conexao em uma thread (o navegador abre varias ao mesmo tempo)
        std::thread([this, cliente] { atender(cliente); }).detach();
    }
}

void ServidorHttp::atender(std::uintptr_t clienteBruto) {
    SOCKET cliente = static_cast<SOCKET>(clienteBruto);
    DWORD limite = 3000;
    setsockopt(cliente, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&limite), sizeof(limite));

    std::string pedido;
    char buffer[4096];
    while (pedido.find("\r\n\r\n") == std::string::npos && pedido.size() < 65536) {
        int n = recv(cliente, buffer, sizeof(buffer), 0);
        if (n <= 0) break;
        pedido.append(buffer, static_cast<size_t>(n));
    }
    if (pedido.empty()) {
        closesocket(cliente);
        return;
    }

    // Primeira linha: "GET /api/inserir?codigo=10 HTTP/1.1"
    Requisicao req;
    std::istringstream linha(pedido.substr(0, pedido.find("\r\n")));
    std::string alvo;
    linha >> req.metodo >> alvo;
    size_t q = alvo.find('?');
    req.caminho = decodificarUrl(alvo.substr(0, q));
    if (q != std::string::npos) req.parametros = lerParametros(alvo.substr(q + 1));

    Resposta resp;
    if (req.metodo != "GET") {
        resp.status = 405;
        resp.corpo = "{\"ok\":false,\"mensagem\":\"Metodo nao suportado\"}";
    } else if (auto it = rotas_.find(req.caminho); it != rotas_.end()) {
        std::lock_guard<std::mutex> trava(mutex_);
        try {
            resp = it->second(req);
        } catch (const std::exception& e) {
            resp.status = 500;
            resp.corpo = std::string("{\"ok\":false,\"mensagem\":\"Erro interno: ") + e.what() + "\"}";
        }
    } else {
        resp = arquivoEstatico(req.caminho);
    }

    std::ostringstream cab;
    cab << "HTTP/1.1 " << resp.status << ' ' << textoStatus(resp.status) << "\r\n"
        << "Content-Type: " << resp.tipo << "\r\n"
        << "Content-Length: " << resp.corpo.size() << "\r\n"
        << "Cache-Control: no-store\r\n"
        << "Connection: close\r\n\r\n";

    enviarTudo(cliente, cab.str() + resp.corpo);
    shutdown(cliente, SD_SEND);
    closesocket(cliente);
}

Resposta ServidorHttp::arquivoEstatico(const std::string& caminho) const {
    Resposta r;
    std::string relativo = (caminho == "/" || caminho.empty()) ? "index.html" : caminho.substr(1);

    // impede sair da pasta web (ex.: "/../segredo.txt")
    if (relativo.find("..") != std::string::npos || relativo.find(':') != std::string::npos ||
        relativo.find('\\') != std::string::npos) {
        r.status = 400;
        r.tipo = "text/plain; charset=utf-8";
        r.corpo = "Caminho invalido";
        return r;
    }

    std::filesystem::path arquivo = pastaWeb_ / std::filesystem::u8path(relativo);
    std::ifstream in(arquivo, std::ios::binary);
    if (!in) {
        r.status = 404;
        r.tipo = "text/plain; charset=utf-8";
        r.corpo = "Arquivo nao encontrado";
        return r;
    }
    std::ostringstream conteudo;
    conteudo << in.rdbuf();
    r.tipo = tipoPorExtensao(arquivo);
    r.corpo = conteudo.str();
    return r;
}
