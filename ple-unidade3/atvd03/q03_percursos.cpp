// Questao 3 - Metodos de percurso pre-order, in-order e pos-order.
//
//  Pre-order (pre-ordem): RAIZ -> esquerda -> direita
//  In-order  (em ordem) : esquerda -> RAIZ -> direita  (numa BST sai ordenado)
//  Pos-order (pos-ordem): esquerda -> direita -> RAIZ
#include <iostream>
using namespace std;

struct No {
    int valor;
    No* esq;
    No* dir;
    No(int v) : valor(v), esq(nullptr), dir(nullptr) {}
};

No* inserir(No* no, int valor) {
    if (no == nullptr) return new No(valor);
    if (valor < no->valor)      no->esq = inserir(no->esq, valor);
    else if (valor > no->valor) no->dir = inserir(no->dir, valor);
    return no;
}

void preOrdem(No* no) {
    if (no == nullptr) return;
    cout << no->valor << " ";
    preOrdem(no->esq);
    preOrdem(no->dir);
}

void emOrdem(No* no) {
    if (no == nullptr) return;
    emOrdem(no->esq);
    cout << no->valor << " ";
    emOrdem(no->dir);
}

void posOrdem(No* no) {
    if (no == nullptr) return;
    posOrdem(no->esq);
    posOrdem(no->dir);
    cout << no->valor << " ";
}

void destruir(No* no) {
    if (no == nullptr) return;
    destruir(no->esq);
    destruir(no->dir);
    delete no;
}

int main() {
    /*
     Arvore usada:          15
                          /    \
                        10      20
                       /  \       \
                      5   12       25
    */
    No* raiz = nullptr;
    int valores[] = {15, 10, 20, 5, 12, 25};
    for (int v : valores)
        raiz = inserir(raiz, v);

    cout << "Pre-order: "; preOrdem(raiz); cout << endl;  // 15 10 5 12 20 25
    cout << "In-order : "; emOrdem(raiz);  cout << endl;  // 5 10 12 15 20 25
    cout << "Pos-order: "; posOrdem(raiz); cout << endl;  // 5 12 10 25 20 15

    destruir(raiz);
    return 0;
}
