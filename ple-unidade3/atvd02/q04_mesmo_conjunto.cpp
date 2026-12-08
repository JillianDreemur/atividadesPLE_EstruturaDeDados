// Questao 4 - Metodo para verificar se duas BST tem o mesmo conjunto de elementos.
//
// Ideia: o percurso em-ordem de uma BST sempre gera os elementos ORDENADOS.
// Entao basta gerar a lista em-ordem das duas arvores e comparar as listas.
// Mesmo com formatos diferentes (como as duas arvores da figura),
// se o conjunto for o mesmo, as listas serao iguais.
#include <iostream>
#include <vector>
using namespace std;

struct No {
    int valor;
    No* esq;
    No* dir;
    No(int v) : valor(v), esq(nullptr), dir(nullptr) {}
};

void emOrdem(No* no, vector<int>& lista) {
    if (no == nullptr) return;
    emOrdem(no->esq, lista);
    lista.push_back(no->valor);
    emOrdem(no->dir, lista);
}

bool mesmoConjunto(No* a, No* b) {
    vector<int> la, lb;
    emOrdem(a, la);
    emOrdem(b, lb);
    return la == lb;
}

void imprimir(No* raiz) {
    vector<int> l;
    emOrdem(raiz, l);
    cout << "{ ";
    for (int v : l) cout << v << " ";
    cout << "}";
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

    // Arvore 3: conjunto diferente (30 no lugar do 25)
    No* a3 = new No(15);
    a3->esq = new No(10);
    a3->dir = new No(20);
    a3->esq->esq = new No(5);
    a3->esq->dir = new No(12);
    a3->dir->dir = new No(30);

    cout << "Arvore 1: "; imprimir(a1); cout << endl;
    cout << "Arvore 2: "; imprimir(a2); cout << endl;
    cout << "Arvore 3: "; imprimir(a3); cout << endl << endl;

    cout << "Arvore 1 x Arvore 2: "
         << (mesmoConjunto(a1, a2) ? "mesmo conjunto" : "conjuntos diferentes") << endl;
    cout << "Arvore 1 x Arvore 3: "
         << (mesmoConjunto(a1, a3) ? "mesmo conjunto" : "conjuntos diferentes") << endl;

    destruir(a1);
    destruir(a2);
    destruir(a3);
    return 0;
}
