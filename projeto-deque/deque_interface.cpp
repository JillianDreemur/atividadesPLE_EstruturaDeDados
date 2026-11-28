#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>

#include <cstddef>
#include <fstream>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")

using namespace std;

struct Tarefa {
    int codigo;
    string nome;
};

struct No {
    Tarefa dado;
    No* anterior;
    No* proximo;
};

struct Deque {
    No* inicio;
    No* fim;
    int tamanho;
};

void inicializar(Deque& d) {
    d.inicio = NULL;
    d.fim = NULL;
    d.tamanho = 0;
}

bool vazio(const Deque& d) {
    return d.inicio == NULL;
}

No* criarNo(const Tarefa& t) {
    No* novo = new No;
    novo->dado = t;
    novo->anterior = NULL;
    novo->proximo = NULL;
    return novo;
}

void inserirInicio(Deque& d, const Tarefa& t) {
    No* novo = criarNo(t);
    novo->proximo = d.inicio;
    if (vazio(d)) {
        d.fim = novo;
    } else {
        d.inicio->anterior = novo;
    }
    d.inicio = novo;
    d.tamanho++;
}

void inserirFim(Deque& d, const Tarefa& t) {
    No* novo = criarNo(t);
    novo->anterior = d.fim;
    if (vazio(d)) {
        d.inicio = novo;
    } else {
        d.fim->proximo = novo;
    }
    d.fim = novo;
    d.tamanho++;
}

bool removerInicio(Deque& d, Tarefa& removida) {
    if (vazio(d)) {
        return false;
    }
    No* aux = d.inicio;
    removida = aux->dado;
    d.inicio = aux->proximo;
    if (d.inicio == NULL) {
        d.fim = NULL;
    } else {
        d.inicio->anterior = NULL;
    }
    delete aux;
    d.tamanho--;
    return true;
}

bool removerFim(Deque& d, Tarefa& removida) {
    if (vazio(d)) {
        return false;
    }
    No* aux = d.fim;
    removida = aux->dado;
    d.fim = aux->anterior;
    if (d.fim == NULL) {
        d.inicio = NULL;
    } else {
        d.fim->proximo = NULL;
    }
    delete aux;
    d.tamanho--;
    return true;
}

No* buscarCodigo(const Deque& d, int codigo) {
    for (No* p = d.inicio; p != NULL; p = p->proximo) {
        if (p->dado.codigo == codigo) {
            return p;
        }
    }
    return NULL;
}

void liberar(Deque& d) {
    Tarefa lixo;
    while (removerInicio(d, lixo)) {
    }
}

Deque tarefas;
mutex trava;
SOCKET servidor = INVALID_SOCKET;
const string ASSINATURA = "deque-tarefas-ok";

string aparar(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

bool converterInteiro(const string& texto, int& valor) {
    istringstream ss(aparar(texto));
    int numero;
    char sobra;
    if (ss >> numero && !(ss >> sobra)) {
        valor = numero;
        return true;
    }
    return false;
}

bool somenteDigitos(const string& s) {
    size_t i = (!s.empty() && (s[0] == '-' || s[0] == '+')) ? 1 : 0;
    if (i >= s.size()) return false;
    for (; i < s.size(); i++) {
        if (s[i] < '0' || s[i] > '9') return false;
    }
    return true;
}

string resumir(const string& s, size_t limite) {
    if (s.size() <= limite) return s;
    string r = s.substr(0, limite);
    while (!r.empty() && (static_cast<unsigned char>(r.back()) & 0xC0) == 0x80) r.pop_back();
    if (!r.empty() && static_cast<unsigned char>(r.back()) >= 0xC0) r.pop_back();
    return r + "...";
}

string escaparJson(const string& s) {
    string r;
    for (unsigned char c : s) {
        switch (c) {
            case '"': r += "\\\""; break;
            case '\\': r += "\\\\"; break;
            case '\n': r += "\\n"; break;
            case '\r': r += "\\r"; break;
            case '\t': r += "\\t"; break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", c);
                    r += buf;
                } else {
                    r += static_cast<char>(c);
                }
        }
    }
    return r;
}

string tarefaJson(const Tarefa& t) {
    return "{\"codigo\":" + to_string(t.codigo) + ",\"nome\":\"" + escaparJson(t.nome) + "\"}";
}

string estadoJson(const Deque& d) {
    string inicioFim = "[";
    for (No* p = d.inicio; p != NULL; p = p->proximo) {
        if (inicioFim.size() > 1) inicioFim += ",";
        inicioFim += tarefaJson(p->dado);
    }
    inicioFim += "]";

    string fimInicio = "[";
    for (No* p = d.fim; p != NULL; p = p->anterior) {
        if (fimInicio.size() > 1) fimInicio += ",";
        fimInicio += tarefaJson(p->dado);
    }
    fimInicio += "]";

    return "{\"tamanho\":" + to_string(d.tamanho) +
           ",\"inicioFim\":" + inicioFim +
           ",\"fimInicio\":" + fimInicio + "}";
}

string respostaJson(bool ok, const string& tipo, const string& mensagem,
                    const string& titulo = "", const string& campo = "") {
    return "{\"ok\":" + string(ok ? "true" : "false") +
           ",\"tipo\":\"" + tipo + "\"" +
           ",\"titulo\":\"" + escaparJson(titulo) + "\"" +
           ",\"campo\":\"" + campo + "\"" +
           ",\"mensagem\":\"" + escaparJson(mensagem) + "\"" +
           ",\"estado\":" + estadoJson(tarefas) + "}";
}

int valorHex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

string decodificarUrl(const string& s) {
    string r;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '+') {
            r += ' ';
        } else if (s[i] == '%' && i + 2 < s.size() && valorHex(s[i + 1]) >= 0 && valorHex(s[i + 2]) >= 0) {
            r += static_cast<char>(valorHex(s[i + 1]) * 16 + valorHex(s[i + 2]));
            i += 2;
        } else {
            r += s[i];
        }
    }
    return r;
}

string obterParametro(const string& corpo, const string& chave) {
    istringstream ss(corpo);
    string par;
    while (getline(ss, par, '&')) {
        size_t igual = par.find('=');
        string k = decodificarUrl(par.substr(0, igual));
        if (k == chave) {
            return igual == string::npos ? "" : decodificarUrl(par.substr(igual + 1));
        }
    }
    return "";
}

string lerInterface() {
    wchar_t caminho[MAX_PATH];
    DWORD n = GetModuleFileNameW(NULL, caminho, MAX_PATH);
    wstring w(caminho, n);
    size_t barra = w.find_last_of(L"\\/");
    w = (barra == wstring::npos ? L"" : w.substr(0, barra + 1)) + L"interface.html";
    ifstream arq(w.c_str(), ios::binary);
    if (!arq) return "";
    ostringstream conteudo;
    conteudo << arq.rdbuf();
    return conteudo.str();
}

string rotaInserir(const string& corpo) {
    string lado = obterParametro(corpo, "lado");
    string textoCodigo = aparar(obterParametro(corpo, "codigo"));
    string nome = aparar(obterParametro(corpo, "nome"));
    int codigo;

    lock_guard<mutex> guarda(trava);
    if (lado != "inicio" && lado != "fim") {
        return respostaJson(false, "erro", "Uma tarefa só pode ser inserida no início ou no fim do deque.",
                            "Operação inválida");
    }
    if (textoCodigo.empty()) {
        return respostaJson(false, "erro", "Digite o código de identificação da tarefa antes de inserir.",
                            "Código não informado", "codigo");
    }
    if (!converterInteiro(textoCodigo, codigo)) {
        if (somenteDigitos(textoCodigo)) {
            return respostaJson(false, "erro", "O código \"" + resumir(textoCodigo, 20) +
                                "\" é grande demais. Use um número entre -2147483648 e 2147483647.",
                                "Código muito grande", "codigo");
        }
        return respostaJson(false, "erro", "O código precisa ser um número inteiro (ex.: 101). Você digitou \"" +
                            resumir(textoCodigo, 20) + "\".", "Código inválido", "codigo");
    }
    No* existente = buscarCodigo(tarefas, codigo);
    if (existente != NULL) {
        return respostaJson(false, "erro", "O código " + to_string(codigo) + " já pertence à tarefa \"" +
                            existente->dado.nome + "\". Cada tarefa precisa de um código diferente.",
                            "Código repetido", "codigo");
    }
    if (nome.empty()) {
        return respostaJson(false, "erro", "Digite o nome da tarefa antes de inserir.",
                            "Nome não informado", "nome");
    }

    Tarefa t;
    t.codigo = codigo;
    t.nome = nome;
    if (lado == "inicio") {
        inserirInicio(tarefas, t);
        return respostaJson(true, "inserido", "Tarefa [" + to_string(codigo) + "] " + nome + " inserida no INÍCIO.");
    }
    if (lado == "fim") {
        inserirFim(tarefas, t);
        return respostaJson(true, "inserido", "Tarefa [" + to_string(codigo) + "] " + nome + " inserida no FIM.");
    }
    return respostaJson(false, "erro", "Uma tarefa só pode ser inserida no início ou no fim do deque.",
                        "Operação inválida");
}

string rotaRemover(const string& corpo) {
    string lado = obterParametro(corpo, "lado");

    lock_guard<mutex> guarda(trava);
    if (lado != "inicio" && lado != "fim") {
        return respostaJson(false, "erro", "Uma tarefa só pode ser removida do início ou do fim do deque.",
                            "Operação inválida");
    }

    bool eraUnica = (tarefas.tamanho == 1);
    Tarefa removida;
    bool ok = (lado == "inicio") ? removerInicio(tarefas, removida) : removerFim(tarefas, removida);
    if (!ok) {
        return respostaJson(false, "aviso", string("Não é possível remover do ") +
                            (lado == "inicio" ? "INÍCIO" : "FIM") +
                            ": o deque está vazio (inicio = NULL e fim = NULL). Insira uma tarefa primeiro.",
                            "Deque vazio");
    }

    string msg = "Tarefa [" + to_string(removida.codigo) + "] " + removida.nome +
                 " removida do " + (lado == "inicio" ? "INÍCIO" : "FIM") + ".";
    if (eraUnica) {
        msg += " Era a única tarefa: o deque ficou vazio (inicio = NULL e fim = NULL).";
    }
    return respostaJson(true, "removido", msg);
}

bool enviarTudo(SOCKET s, const string& dados) {
    size_t enviado = 0;
    while (enviado < dados.size()) {
        int n = send(s, dados.data() + enviado, static_cast<int>(dados.size() - enviado), 0);
        if (n <= 0) return false;
        enviado += static_cast<size_t>(n);
    }
    return true;
}

size_t tamanhoDoCorpo(const string& cabecalho) {
    string minusculo = cabecalho;
    for (char& c : minusculo) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    size_t pos = minusculo.find("content-length:");
    if (pos == string::npos) return 0;
    return static_cast<size_t>(strtoul(minusculo.c_str() + pos + 15, NULL, 10));
}

void atender(SOCKET cliente) {
    DWORD limite = 5000;
    setsockopt(cliente, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&limite), sizeof(limite));

    string pedido;
    char buf[4096];
    size_t fimCabecalho;
    while ((fimCabecalho = pedido.find("\r\n\r\n")) == string::npos) {
        int n = recv(cliente, buf, sizeof(buf), 0);
        if (n <= 0 || pedido.size() > 65536) {
            closesocket(cliente);
            return;
        }
        pedido.append(buf, static_cast<size_t>(n));
    }

    string cabecalho = pedido.substr(0, fimCabecalho);
    string corpo = pedido.substr(fimCabecalho + 4);
    size_t esperado = tamanhoDoCorpo(cabecalho);
    if (esperado > 65536) esperado = 65536;
    while (corpo.size() < esperado) {
        int n = recv(cliente, buf, sizeof(buf), 0);
        if (n <= 0) break;
        corpo.append(buf, static_cast<size_t>(n));
    }

    istringstream primeiraLinha(cabecalho);
    string metodo, caminho;
    primeiraLinha >> metodo >> caminho;
    size_t interrogacao = caminho.find('?');
    if (interrogacao != string::npos) caminho = caminho.substr(0, interrogacao);

    string status = "200 OK";
    string tipo = "application/json; charset=utf-8";
    string conteudo;
    bool encerrar = false;

    if (metodo == "GET" && (caminho == "/" || caminho == "/index.html")) {
        tipo = "text/html; charset=utf-8";
        conteudo = lerInterface();
        if (conteudo.empty()) {
            status = "500 Internal Server Error";
            conteudo = "<h1>Arquivo interface.html não encontrado</h1>"
                       "<p>Deixe o interface.html na mesma pasta do deque_interface.exe.</p>";
        }
    } else if (metodo == "GET" && caminho == "/api/ping") {
        tipo = "text/plain; charset=utf-8";
        conteudo = ASSINATURA;
    } else if (metodo == "GET" && caminho == "/api/estado") {
        lock_guard<mutex> guarda(trava);
        conteudo = respostaJson(true, "estado", "");
    } else if (metodo == "POST" && caminho == "/api/inserir") {
        conteudo = rotaInserir(corpo);
    } else if (metodo == "POST" && caminho == "/api/remover") {
        conteudo = rotaRemover(corpo);
    } else if (metodo == "POST" && caminho == "/api/encerrar") {
        lock_guard<mutex> guarda(trava);
        liberar(tarefas);
        conteudo = respostaJson(true, "encerrado", "Programa encerrado. Memória liberada.");
        encerrar = true;
    } else {
        status = "404 Not Found";
        conteudo = "{\"ok\":false,\"tipo\":\"erro\",\"titulo\":\"Operação inválida\","
                   "\"mensagem\":\"Essa operação não existe no programa.\"}";
    }

    string resposta = "HTTP/1.1 " + status + "\r\n"
                      "Content-Type: " + tipo + "\r\n"
                      "Content-Length: " + to_string(conteudo.size()) + "\r\n"
                      "Cache-Control: no-store\r\n"
                      "Connection: close\r\n\r\n" + conteudo;
    enviarTudo(cliente, resposta);
    shutdown(cliente, SD_SEND);
    closesocket(cliente);

    if (encerrar) {
        closesocket(servidor);
    }
}

bool instanciaAberta(int porta) {
    SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s == INVALID_SOCKET) return false;
    DWORD limite = 1500;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&limite), sizeof(limite));

    sockaddr_in end = {};
    end.sin_family = AF_INET;
    end.sin_port = htons(static_cast<u_short>(porta));
    inet_pton(AF_INET, "127.0.0.1", &end.sin_addr);

    bool nossa = false;
    if (connect(s, reinterpret_cast<sockaddr*>(&end), sizeof(end)) == 0) {
        enviarTudo(s, "GET /api/ping HTTP/1.1\r\nHost: 127.0.0.1\r\nConnection: close\r\n\r\n");
        string r;
        char buf[1024];
        int n;
        while ((n = recv(s, buf, sizeof(buf), 0)) > 0) r.append(buf, static_cast<size_t>(n));
        nossa = r.find(ASSINATURA) != string::npos;
    }
    closesocket(s);
    return nossa;
}

void abrirNavegador(int porta) {
    wstring url = L"http://127.0.0.1:" + to_wstring(porta) + L"/";
    ShellExecuteW(NULL, L"open", url.c_str(), NULL, NULL, SW_SHOWNORMAL);
}

int main(int argc, char* argv[]) {
    bool abrir = true;
    for (int i = 1; i < argc; i++) {
        if (string(argv[i]) == "--sem-navegador") abrir = false;
    }

    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return 1;
    inicializar(tarefas);

    int porta = 0;
    for (int p = 8080; p <= 8099 && porta == 0; p++) {
        if (instanciaAberta(p)) {
            if (abrir) abrirNavegador(p);
            WSACleanup();
            return 0;
        }

        SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (s == INVALID_SOCKET) continue;
        BOOL exclusivo = TRUE;
        setsockopt(s, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&exclusivo), sizeof(exclusivo));

        sockaddr_in end = {};
        end.sin_family = AF_INET;
        end.sin_port = htons(static_cast<u_short>(p));
        inet_pton(AF_INET, "127.0.0.1", &end.sin_addr);

        if (bind(s, reinterpret_cast<sockaddr*>(&end), sizeof(end)) == 0 && listen(s, SOMAXCONN) == 0) {
            servidor = s;
            porta = p;
        } else {
            closesocket(s);
        }
    }

    if (porta == 0) {
        MessageBoxW(NULL, L"Não foi possível iniciar o servidor local (portas 8080 a 8099 ocupadas).",
                    L"Gerenciador de Tarefas", MB_ICONERROR);
        WSACleanup();
        return 1;
    }

    if (abrir) abrirNavegador(porta);

    while (true) {
        SOCKET cliente = accept(servidor, NULL, NULL);
        if (cliente == INVALID_SOCKET) break;
        thread(atender, cliente).detach();
    }

    {
        lock_guard<mutex> guarda(trava);
        liberar(tarefas);
    }
    Sleep(300);
    WSACleanup();
    return 0;
}
