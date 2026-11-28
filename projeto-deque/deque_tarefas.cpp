#include <iostream>
#include <sstream>
#include <string>
#include <cstddef>

#ifdef _WIN32
#include <windows.h>
#endif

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

bool existeCodigo(const Deque& d, int codigo) {
    for (No* p = d.inicio; p != NULL; p = p->proximo) {
        if (p->dado.codigo == codigo) {
            return true;
        }
    }
    return false;
}

void imprimirTarefa(int posicao, const Tarefa& t) {
    cout << "  " << posicao << ") [" << t.codigo << "] " << t.nome << "\n";
}

void exibirInicioFim(const Deque& d) {
    if (vazio(d)) {
        cout << "O deque está vazio. Nenhuma tarefa para exibir.\n";
        return;
    }
    cout << "--- Tarefas do INÍCIO ao FIM (" << d.tamanho << ") ---\n";
    int pos = 1;
    for (No* p = d.inicio; p != NULL; p = p->proximo) {
        imprimirTarefa(pos++, p->dado);
    }
}

void exibirFimInicio(const Deque& d) {
    if (vazio(d)) {
        cout << "O deque está vazio. Nenhuma tarefa para exibir.\n";
        return;
    }
    cout << "--- Tarefas do FIM ao INÍCIO (" << d.tamanho << ") ---\n";
    int pos = 1;
    for (No* p = d.fim; p != NULL; p = p->anterior) {
        imprimirTarefa(pos++, p->dado);
    }
}

void liberar(Deque& d) {
    Tarefa lixo;
    while (removerInicio(d, lixo)) {
    }
}

string aparar(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

bool lerInteiro(const string& mensagem, int& valor) {
    string linha;
    while (true) {
        cout << mensagem;
        if (!getline(cin, linha)) return false;
        istringstream ss(aparar(linha));
        int numero;
        char sobra;
        if (ss >> numero && !(ss >> sobra)) {
            valor = numero;
            return true;
        }
        cout << "  Valor inválido. Digite um número inteiro.\n";
    }
}

bool lerTexto(const string& mensagem, string& texto) {
    string linha;
    while (true) {
        cout << mensagem;
        if (!getline(cin, linha)) return false;
        linha = aparar(linha);
        if (!linha.empty()) {
            texto = linha;
            return true;
        }
        cout << "  O nome não pode ficar vazio.\n";
    }
}

bool lerTarefa(const Deque& d, Tarefa& t) {
    while (true) {
        if (!lerInteiro("Código da tarefa: ", t.codigo)) return false;
        if (!existeCodigo(d, t.codigo)) break;
        cout << "  Já existe uma tarefa com o código " << t.codigo << ". Use outro.\n";
    }
    return lerTexto("Nome da tarefa: ", t.nome);
}

void mostrarMenu(const Deque& d) {
    cout << "\n===== GERENCIADOR DE TAREFAS (Deque) =====\n"
         << "Tarefas cadastradas: " << d.tamanho << "\n"
         << "1 - Inserir tarefa no início\n"
         << "2 - Inserir tarefa no fim\n"
         << "3 - Remover tarefa do início\n"
         << "4 - Remover tarefa do fim\n"
         << "5 - Exibir tarefas (início -> fim)\n"
         << "6 - Exibir tarefas (fim -> início)\n"
         << "0 - Sair\n";
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif

    Deque d;
    inicializar(d);

    int opcao = -1;
    do {
        mostrarMenu(d);
        if (!lerInteiro("Escolha uma opção: ", opcao)) break;
        cout << "\n";

        switch (opcao) {
            case 1:
            case 2: {
                Tarefa t;
                if (!lerTarefa(d, t)) { opcao = 0; break; }
                if (opcao == 1) {
                    inserirInicio(d, t);
                    cout << "Tarefa [" << t.codigo << "] inserida no INÍCIO.\n";
                } else {
                    inserirFim(d, t);
                    cout << "Tarefa [" << t.codigo << "] inserida no FIM.\n";
                }
                break;
            }
            case 3:
            case 4: {
                bool eraUnica = (d.tamanho == 1);
                Tarefa removida;
                bool ok = (opcao == 3) ? removerInicio(d, removida)
                                       : removerFim(d, removida);
                if (!ok) {
                    cout << "Não é possível remover: o deque está vazio.\n";
                } else {
                    cout << "Tarefa removida do " << (opcao == 3 ? "INÍCIO" : "FIM")
                         << ": [" << removida.codigo << "] " << removida.nome << "\n";
                    if (eraUnica) {
                        cout << "Era a única tarefa: o deque ficou vazio "
                                "(inicio = NULL e fim = NULL).\n";
                    }
                }
                break;
            }
            case 5:
                exibirInicioFim(d);
                break;
            case 6:
                exibirFimInicio(d);
                break;
            case 0:
                break;
            default:
                cout << "Opção inválida. Escolha um número de 0 a 6.\n";
        }
    } while (opcao != 0);

    liberar(d);
    cout << "\nPrograma encerrado. Memória liberada.\n";
    return 0;
}
