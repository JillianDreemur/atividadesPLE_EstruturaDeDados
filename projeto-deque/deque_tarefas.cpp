/*
 * Questão 2 – Fila dupla (Deque)
 * Autora: Mariana de Freitas Albuquerque
 *
 * Sistema de gerenciamento de tarefas de uma equipe usando uma fila dupla
 * (Deque) implementada com lista duplamente encadeada.
 *
 * Regras da implementação:
 *   - cada nó possui os ponteiros "anterior" e "proximo";
 *   - o primeiro nó sempre tem anterior = NULL;
 *   - o último nó sempre tem proximo = NULL;
 *   - a estrutura NÃO é circular;
 *   - remoções tratam o deque vazio e o deque com apenas um elemento.
 */

#include <iostream>
#include <sstream>
#include <string>
#include <cstddef>   // NULL

#ifdef _WIN32
#include <windows.h> // acentos no console do Windows
#endif

using namespace std;

// ---------------------------------------------------------------------------
// Estruturas
// ---------------------------------------------------------------------------

struct Tarefa {
    int codigo;      // código de identificação
    string nome;     // nome/descrição da tarefa
};

struct No {
    Tarefa dado;
    No* anterior;    // nó anterior (NULL no primeiro)
    No* proximo;     // próximo nó  (NULL no último)
};

struct Deque {
    No* inicio;      // primeiro nó (NULL se vazio)
    No* fim;         // último nó   (NULL se vazio)
    int tamanho;     // quantidade de tarefas
};

// ---------------------------------------------------------------------------
// Operações do Deque
// ---------------------------------------------------------------------------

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

// Insere no início: O(1)
void inserirInicio(Deque& d, const Tarefa& t) {
    No* novo = criarNo(t);
    novo->proximo = d.inicio;          // novo aponta para o antigo primeiro

    if (vazio(d)) {
        d.fim = novo;                  // único nó: é início e fim ao mesmo tempo
    } else {
        d.inicio->anterior = novo;     // antigo primeiro aponta de volta
    }

    d.inicio = novo;                   // novo->anterior continua NULL
    d.tamanho++;
}

// Insere no fim: O(1)
void inserirFim(Deque& d, const Tarefa& t) {
    No* novo = criarNo(t);
    novo->anterior = d.fim;            // novo aponta para o antigo último

    if (vazio(d)) {
        d.inicio = novo;               // único nó: é início e fim ao mesmo tempo
    } else {
        d.fim->proximo = novo;         // antigo último aponta para o novo
    }

    d.fim = novo;                      // novo->proximo continua NULL
    d.tamanho++;
}

// Remove do início: O(1). Retorna false se o deque estiver vazio.
bool removerInicio(Deque& d, Tarefa& removida) {
    if (vazio(d)) {
        return false;                  // caso 1: estrutura vazia
    }

    No* aux = d.inicio;
    removida = aux->dado;
    d.inicio = aux->proximo;

    if (d.inicio == NULL) {
        d.fim = NULL;                  // caso 2: havia apenas um elemento
    } else {
        d.inicio->anterior = NULL;     // caso 3: novo primeiro não tem anterior
    }

    delete aux;
    d.tamanho--;
    return true;
}

// Remove do fim: O(1). Retorna false se o deque estiver vazio.
bool removerFim(Deque& d, Tarefa& removida) {
    if (vazio(d)) {
        return false;                  // caso 1: estrutura vazia
    }

    No* aux = d.fim;
    removida = aux->dado;
    d.fim = aux->anterior;

    if (d.fim == NULL) {
        d.inicio = NULL;               // caso 2: havia apenas um elemento
    } else {
        d.fim->proximo = NULL;         // caso 3: novo último não tem próximo
    }

    delete aux;
    d.tamanho--;
    return true;
}

// Procura um código (evita tarefas com código repetido): O(n)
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

// Percorre do início ao fim seguindo "proximo": O(n)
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

// Percorre do fim ao início seguindo "anterior": O(n)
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

// Libera todos os nós ao encerrar o programa
void liberar(Deque& d) {
    Tarefa lixo;
    while (removerInicio(d, lixo)) {
    }
}

// ---------------------------------------------------------------------------
// Entrada de dados
// ---------------------------------------------------------------------------

string aparar(const string& s) {
    size_t a = s.find_first_not_of(" \t\r\n");
    if (a == string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n");
    return s.substr(a, b - a + 1);
}

// Lê um número inteiro, repetindo até ser válido. Retorna false no fim da entrada.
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

// Lê um texto não vazio. Retorna false no fim da entrada.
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

// ---------------------------------------------------------------------------
// Programa principal
// ---------------------------------------------------------------------------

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
