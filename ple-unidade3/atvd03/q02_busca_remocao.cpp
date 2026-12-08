// Questao 2 - Busca e remocao em uma BST de numeros inteiros positivos.
#include <iostream>
using namespace std;

struct No {
    int valor;
    No* esq;
    No* dir;
    No(int v) : valor(v), esq(nullptr), dir(nullptr) {}
};

No* inserir(No* no, int valor) {
    if (valor <= 0) {
        cout << "Valor " << valor << " ignorado (apenas inteiros positivos)." << endl;
        return no;
    }
    if (no == nullptr) return new No(valor);
    if (valor < no->valor)      no->esq = inserir(no->esq, valor);
    else if (valor > no->valor) no->dir = inserir(no->dir, valor);
    return no;
}

// ---------- BUSCA ----------
No* buscar(No* no, int valor) {
    if (no == nullptr || no->valor == valor)
        return no;
    if (valor < no->valor)
        return buscar(no->esq, valor);
    return buscar(no->dir, valor);
}

No* menor(No* no) {
    while (no->esq != nullptr)
        no = no->esq;
    return no;
}

// ---------- REMOCAO ----------
No* remover(No* no, int valor) {
    if (no == nullptr) {
        cout << "Valor " << valor << " nao encontrado para remocao." << endl;
        return nullptr;
    }

    if (valor < no->valor) {
        no->esq = remover(no->esq, valor);
    } else if (valor > no->valor) {
        no->dir = remover(no->dir, valor);
    } else {
        // Caso 1: no folha  /  Caso 2: apenas um filho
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
        // Caso 3: dois filhos -> copia o sucessor (menor da subarvore direita)
        No* sucessor = menor(no->dir);
        no->valor = sucessor->valor;
        no->dir = remover(no->dir, sucessor->valor);
    }
    return no;
}

void emOrdem(No* no) {
    if (no == nullptr) return;
    emOrdem(no->esq);
    cout << no->valor << " ";
    emOrdem(no->dir);
}

void mostrar(No* raiz) {
    cout << "Arvore (em ordem): ";
    emOrdem(raiz);
    cout << endl;
}

void destruir(No* no) {
    if (no == nullptr) return;
    destruir(no->esq);
    destruir(no->dir);
    delete no;
}

int main() {
    No* raiz = nullptr;
    int valores[] = {50, 30, 70, 20, 40, 60, 80};
    for (int v : valores)
        raiz = inserir(raiz, v);

    mostrar(raiz);

    // Busca
    int procurados[] = {40, 65};
    for (int v : procurados) {
        if (buscar(raiz, v)) cout << "Busca " << v << ": encontrado" << endl;
        else                 cout << "Busca " << v << ": nao encontrado" << endl;
    }

    // Remocao
    cout << "\nRemovendo 20 (folha)" << endl;
    raiz = remover(raiz, 20);
    mostrar(raiz);

    cout << "\nRemovendo 30 (um filho)" << endl;
    raiz = remover(raiz, 30);
    mostrar(raiz);

    cout << "\nRemovendo 50 (raiz, dois filhos)" << endl;
    raiz = remover(raiz, 50);
    mostrar(raiz);

    cout << "\nRemovendo 99 (nao existe)" << endl;
    raiz = remover(raiz, 99);
    mostrar(raiz);

    destruir(raiz);
    return 0;
}
