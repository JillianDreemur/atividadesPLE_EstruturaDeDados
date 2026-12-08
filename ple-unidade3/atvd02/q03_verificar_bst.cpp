// Questao 3 - Metodo para verificar se uma arvore binaria e uma BST ou nao.
//
// Ideia: cada no precisa estar dentro de um intervalo (min, max).
//  - Ao descer para a esquerda, o valor do no atual vira o novo maximo.
//  - Ao descer para a direita, o valor do no atual vira o novo minimo.
// So comparar o no com os filhos diretos NAO basta (ver arvore 3 do exemplo).
#include <iostream>
#include <climits>
using namespace std;

struct No {
    int valor;
    No* esq;
    No* dir;
    No(int v) : valor(v), esq(nullptr), dir(nullptr) {}
};

bool ehBST(No* no, long long minimo, long long maximo) {
    if (no == nullptr)
        return true;
    if (no->valor <= minimo || no->valor >= maximo)
        return false;
    return ehBST(no->esq, minimo, no->valor) &&
           ehBST(no->dir, no->valor, maximo);
}

bool ehBST(No* raiz) {
    return ehBST(raiz, LLONG_MIN, LLONG_MAX);
}

void destruir(No* no) {
    if (no == nullptr) return;
    destruir(no->esq);
    destruir(no->dir);
    delete no;
}

int main() {
    /*
     Arvore 1 (da figura):        15
                                /    \
                              10      20
                             /  \       \
                            5   12       25
    */
    No* a1 = new No(15);
    a1->esq = new No(10);
    a1->dir = new No(20);
    a1->esq->esq = new No(5);
    a1->esq->dir = new No(12);
    a1->dir->dir = new No(25);

    /*
     Arvore 2 (da figura):        15
                                /    \
                              12      20
                             /          \
                            5            25
                             \
                              10
    */
    No* a2 = new No(15);
    a2->esq = new No(12);
    a2->dir = new No(20);
    a2->esq->esq = new No(5);
    a2->esq->esq->dir = new No(10);
    a2->dir->dir = new No(25);

    /*
     Arvore 3 (NAO e BST):        15
                                /    \
                              10      20
                                \
                                 18   <- 18 > 15, mas esta na esquerda do 15
    */
    No* a3 = new No(15);
    a3->esq = new No(10);
    a3->dir = new No(20);
    a3->esq->dir = new No(18);

    cout << "Arvore 1: " << (ehBST(a1) ? "e BST" : "NAO e BST") << endl;
    cout << "Arvore 2: " << (ehBST(a2) ? "e BST" : "NAO e BST") << endl;
    cout << "Arvore 3: " << (ehBST(a3) ? "e BST" : "NAO e BST") << endl;

    destruir(a1);
    destruir(a2);
    destruir(a3);
    return 0;
}
