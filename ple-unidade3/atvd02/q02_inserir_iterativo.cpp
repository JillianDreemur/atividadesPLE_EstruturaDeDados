// Questao 2 - Metodo de inserir em uma BST de forma iterativa (sem recursao).
#include <iostream>
using namespace std;

struct No {
    int valor;
    No* esq;
    No* dir;
    No(int v) : valor(v), esq(nullptr), dir(nullptr) {}
};

void inserirIterativo(No*& raiz, int valor) {
    No* novo = new No(valor);

    if (raiz == nullptr) {  // arvore vazia: novo no vira a raiz
        raiz = novo;
        return;
    }

    No* atual = raiz;
    No* pai = nullptr;

    // Desce pela arvore ate achar uma posicao vazia
    while (atual != nullptr) {
        pai = atual;
        if (valor < atual->valor) {
            atual = atual->esq;
        } else if (valor > atual->valor) {
            atual = atual->dir;
        } else {
            // valor repetido: nao insere
            delete novo;
            return;
        }
    }

    // Liga o novo no ao pai encontrado
    if (valor < pai->valor)
        pai->esq = novo;
    else
        pai->dir = novo;
}

void emOrdem(No* no) {
    if (no == nullptr) return;
    emOrdem(no->esq);
    cout << no->valor << " ";
    emOrdem(no->dir);
}

void destruir(No* no) {
    if (no == nullptr) return;
    destruir(no->esq);
    destruir(no->dir);
    delete no;
}

int main() {
    No* raiz = nullptr;
    int valores[] = {15, 10, 20, 5, 12, 25};

    for (int v : valores) {
        inserirIterativo(raiz, v);
        cout << "Inserido " << v << endl;
    }

    cout << "\nEm ordem: ";
    emOrdem(raiz);
    cout << endl;

    destruir(raiz);
    return 0;
}
