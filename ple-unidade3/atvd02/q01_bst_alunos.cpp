// Questao 1 - BST de alunos com os 3 metodos: inserir, buscar e remover.
// A chave da arvore e a matricula do aluno.
#include <iostream>
#include <string>
using namespace std;

struct Aluno {
    int matricula;
    string nome;
    double nota;
};

struct No {
    Aluno aluno;
    No* esq;
    No* dir;
    No(const Aluno& a) : aluno(a), esq(nullptr), dir(nullptr) {}
};

class BSTAlunos {
private:
    No* raiz;

    // ---------- INSERIR ----------
    No* inserir(No* no, const Aluno& a) {
        if (no == nullptr)
            return new No(a);
        if (a.matricula < no->aluno.matricula)
            no->esq = inserir(no->esq, a);
        else if (a.matricula > no->aluno.matricula)
            no->dir = inserir(no->dir, a);
        else
            cout << "Matricula " << a.matricula << " ja existe!" << endl;
        return no;
    }

    // ---------- BUSCAR ----------
    No* buscar(No* no, int matricula) {
        if (no == nullptr || no->aluno.matricula == matricula)
            return no;
        if (matricula < no->aluno.matricula)
            return buscar(no->esq, matricula);
        return buscar(no->dir, matricula);
    }

    No* menor(No* no) {
        while (no->esq != nullptr)
            no = no->esq;
        return no;
    }

    // ---------- REMOVER ----------
    No* remover(No* no, int matricula) {
        if (no == nullptr)
            return nullptr;

        if (matricula < no->aluno.matricula) {
            no->esq = remover(no->esq, matricula);
        } else if (matricula > no->aluno.matricula) {
            no->dir = remover(no->dir, matricula);
        } else {
            // Caso 1 e 2: no folha ou com apenas um filho
            if (no->esq == nullptr) {
                No* filho = no->dir;
                delete no;
                return filho;
            }
            if (no->dir == nullptr) {
                No* filho = no->esq;
                delete no;
                return filho;
            }
            // Caso 3: dois filhos -> troca pelo sucessor (menor da direita)
            No* sucessor = menor(no->dir);
            no->aluno = sucessor->aluno;
            no->dir = remover(no->dir, sucessor->aluno.matricula);
        }
        return no;
    }

    void emOrdem(No* no) {
        if (no == nullptr) return;
        emOrdem(no->esq);
        cout << "  [" << no->aluno.matricula << "] " << no->aluno.nome
             << " - nota " << no->aluno.nota << endl;
        emOrdem(no->dir);
    }

    void destruir(No* no) {
        if (no == nullptr) return;
        destruir(no->esq);
        destruir(no->dir);
        delete no;
    }

public:
    BSTAlunos() : raiz(nullptr) {}
    ~BSTAlunos() { destruir(raiz); }

    void inserir(const Aluno& a) { raiz = inserir(raiz, a); }

    Aluno* buscar(int matricula) {
        No* no = buscar(raiz, matricula);
        return no ? &no->aluno : nullptr;
    }

    void remover(int matricula) { raiz = remover(raiz, matricula); }

    void listar() {
        if (raiz == nullptr) cout << "  (arvore vazia)" << endl;
        emOrdem(raiz);
    }
};

int main() {
    BSTAlunos arvore;

    arvore.inserir({15, "Ana", 8.5});
    arvore.inserir({10, "Bruno", 7.0});
    arvore.inserir({20, "Carla", 9.2});
    arvore.inserir({5, "Diego", 6.3});
    arvore.inserir({12, "Elisa", 10.0});
    arvore.inserir({25, "Felipe", 5.5});

    cout << "Alunos (em ordem de matricula):" << endl;
    arvore.listar();

    cout << "\nBuscando matricula 12..." << endl;
    Aluno* a = arvore.buscar(12);
    if (a) cout << "  Encontrado: " << a->nome << " - nota " << a->nota << endl;
    else   cout << "  Nao encontrado." << endl;

    cout << "\nBuscando matricula 99..." << endl;
    a = arvore.buscar(99);
    if (a) cout << "  Encontrado: " << a->nome << endl;
    else   cout << "  Nao encontrado." << endl;

    cout << "\nRemovendo matricula 10 (no com dois filhos)..." << endl;
    arvore.remover(10);
    arvore.listar();

    cout << "\nRemovendo matricula 25 (folha)..." << endl;
    arvore.remover(25);
    arvore.listar();

    return 0;
}
