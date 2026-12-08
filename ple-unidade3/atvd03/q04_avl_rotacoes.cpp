/*
 ==========================================================================
  Questao 4 - Arvores AVL: casos de desbalanceamento (LL, LR, RL e RR)
 ==========================================================================

  Conceitos:
   - Fator de balanceamento (FB) de um no = altura(esquerda) - altura(direita)
   - Uma arvore AVL exige FB entre -1 e +1 em TODOS os nos.
   - Quando, apos inserir ou remover, algum no fica com FB = +2 ou -2,
     ele esta desbalanceado e e preciso aplicar rotacoes.

 --------------------------------------------------------------------------
  a) Em quais situacoes ocorre cada caso?
 --------------------------------------------------------------------------
  LL (esquerda-esquerda):
     O no desbalanceado tem FB = +2 (pesado para a esquerda) e o seu filho
     esquerdo tem FB >= 0. Acontece quando se insere na subarvore ESQUERDA
     do filho ESQUERDO.

  RR (direita-direita):
     O no desbalanceado tem FB = -2 (pesado para a direita) e o seu filho
     direito tem FB <= 0. Acontece quando se insere na subarvore DIREITA
     do filho DIREITO.

  LR (esquerda-direita):
     O no desbalanceado tem FB = +2 e o seu filho esquerdo tem FB = -1.
     Acontece quando se insere na subarvore DIREITA do filho ESQUERDO
     (forma um "zigue-zague").

  RL (direita-esquerda):
     O no desbalanceado tem FB = -2 e o seu filho direito tem FB = +1.
     Acontece quando se insere na subarvore ESQUERDA do filho DIREITO
     (tambem forma um "zigue-zague").

  Obs.: na remocao os mesmos casos aparecem; o FB = 0 no filho e tratado
  com rotacao simples (LL ou RR).

 --------------------------------------------------------------------------
  b) Quais rotacoes corrigem cada caso?
 --------------------------------------------------------------------------
  LL -> rotacao SIMPLES a DIREITA no no desbalanceado.
  RR -> rotacao SIMPLES a ESQUERDA no no desbalanceado.
  LR -> rotacao DUPLA: primeiro rotacao a ESQUERDA no filho esquerdo,
        depois rotacao a DIREITA no no desbalanceado.
  RL -> rotacao DUPLA: primeiro rotacao a DIREITA no filho direito,
        depois rotacao a ESQUERDA no no desbalanceado.

 --------------------------------------------------------------------------
  c) Desenhos: arvore desbalanceada -> resultado apos o balanceamento
 --------------------------------------------------------------------------

  CASO LL (inserindo 30, 20, 10):

          30  (FB=+2)                        20
         /                                  /  \
        20  (FB=+1)    rotacao direita    10    30
       /               em 30  ======>
      10

  CASO RR (inserindo 10, 20, 30):

      10  (FB=-2)                            20
        \                                   /  \
         20  (FB=-1)   rotacao esquerda   10    30
           \           em 10  ======>
            30

  CASO LR (inserindo 30, 10, 20):

        30  (FB=+2)              30                    20
       /                        /                     /  \
      10  (FB=-1)    ====>     20        ====>      10    30
        \                     /
         20                  10
               rot. esquerda       rot. direita
               em 10               em 30

  CASO RL (inserindo 10, 30, 20):

      10  (FB=-2)              10                      20
        \                        \                    /  \
         30  (FB=+1)  ====>       20     ====>      10    30
        /                           \
      20                             30
               rot. direita        rot. esquerda
               em 30               em 10

  Exemplo maior de LL (inserindo 50, 30, 70, 20, 40 e depois 10):

              50 (FB=+2)                           30
             /  \                                /    \
           30    70                            20      50
          /  \             rotacao direita    /       /  \
        20    40           em 50  ======>    10      40    70
       /
     10

 ==========================================================================
  O programa abaixo implementa a AVL e demonstra os 4 casos, mostrando a
  arvore ANTES (insercao comum, sem balancear) e DEPOIS (insercao AVL).
 ==========================================================================
*/
#include <iostream>
#include <string>
#include <algorithm>
using namespace std;

struct No {
    int valor;
    int altura;
    No* esq;
    No* dir;
    No(int v) : valor(v), altura(1), esq(nullptr), dir(nullptr) {}
};

int altura(No* n) { return n ? n->altura : 0; }

void atualizarAltura(No* n) {
    n->altura = 1 + max(altura(n->esq), altura(n->dir));
}

int fatorBalanceamento(No* n) {
    return n ? altura(n->esq) - altura(n->dir) : 0;
}

/* Rotacao simples a direita (corrige LL)
           y              x
          / \            / \
         x   T3   ->   T1   y
        / \                / \
       T1  T2             T2  T3
*/
No* rotacaoDireita(No* y) {
    No* x = y->esq;
    No* T2 = x->dir;
    x->dir = y;
    y->esq = T2;
    atualizarAltura(y);
    atualizarAltura(x);
    return x;
}

/* Rotacao simples a esquerda (corrige RR)
         x                  y
        / \                / \
       T1  y      ->      x   T3
          / \            / \
         T2  T3         T1  T2
*/
No* rotacaoEsquerda(No* x) {
    No* y = x->dir;
    No* T2 = y->esq;
    y->esq = x;
    x->dir = T2;
    atualizarAltura(x);
    atualizarAltura(y);
    return y;
}

No* balancear(No* n) {
    atualizarAltura(n);
    int fb = fatorBalanceamento(n);

    if (fb > 1) {  // pesado para a esquerda
        if (fatorBalanceamento(n->esq) >= 0) {
            cout << "  -> Caso LL no " << n->valor
                 << ": rotacao simples a direita" << endl;
            return rotacaoDireita(n);
        }
        cout << "  -> Caso LR no " << n->valor
             << ": rotacao a esquerda em " << n->esq->valor
             << " + rotacao a direita em " << n->valor << endl;
        n->esq = rotacaoEsquerda(n->esq);
        return rotacaoDireita(n);
    }

    if (fb < -1) {  // pesado para a direita
        if (fatorBalanceamento(n->dir) <= 0) {
            cout << "  -> Caso RR no " << n->valor
                 << ": rotacao simples a esquerda" << endl;
            return rotacaoEsquerda(n);
        }
        cout << "  -> Caso RL no " << n->valor
             << ": rotacao a direita em " << n->dir->valor
             << " + rotacao a esquerda em " << n->valor << endl;
        n->dir = rotacaoDireita(n->dir);
        return rotacaoEsquerda(n);
    }

    return n;  // ja esta balanceado
}

// Insercao AVL (balanceia na volta da recursao)
No* inserirAVL(No* n, int valor) {
    if (n == nullptr) return new No(valor);
    if (valor < n->valor)      n->esq = inserirAVL(n->esq, valor);
    else if (valor > n->valor) n->dir = inserirAVL(n->dir, valor);
    else return n;
    return balancear(n);
}

// Insercao BST comum (sem balancear) - so para mostrar o "antes"
No* inserirBST(No* n, int valor) {
    if (n == nullptr) return new No(valor);
    if (valor < n->valor)      n->esq = inserirBST(n->esq, valor);
    else if (valor > n->valor) n->dir = inserirBST(n->dir, valor);
    atualizarAltura(n);
    return n;
}

// Imprime a arvore "deitada": raiz na esquerda,
// filho direito para cima e filho esquerdo para baixo.
void imprimir(No* n, int nivel = 0) {
    if (n == nullptr) return;
    imprimir(n->dir, nivel + 1);
    cout << "      " << string(nivel * 8, ' ') << n->valor
         << " (FB=" << fatorBalanceamento(n) << ")" << endl;
    imprimir(n->esq, nivel + 1);
}

void destruir(No* n) {
    if (n == nullptr) return;
    destruir(n->esq);
    destruir(n->dir);
    delete n;
}

void demonstrar(const string& nomeCaso, const int valores[], int qtd) {
    cout << "==================== CASO " << nomeCaso << " ====================" << endl;
    cout << "Insercoes: ";
    for (int i = 0; i < qtd; i++) cout << valores[i] << " ";
    cout << endl;

    No* antes = nullptr;
    for (int i = 0; i < qtd; i++) antes = inserirBST(antes, valores[i]);
    cout << "\nANTES (BST comum, desbalanceada):" << endl;
    imprimir(antes);

    cout << "\nBalanceando:" << endl;
    No* depois = nullptr;
    for (int i = 0; i < qtd; i++) depois = inserirAVL(depois, valores[i]);

    cout << "\nDEPOIS (AVL balanceada):" << endl;
    imprimir(depois);
    cout << endl;

    destruir(antes);
    destruir(depois);
}

int main() {
    cout << "(As arvores sao exibidas deitadas: raiz a esquerda,\n"
            " filho direito acima e filho esquerdo abaixo.)\n" << endl;

    int ll[] = {30, 20, 10};
    int rr[] = {10, 20, 30};
    int lr[] = {30, 10, 20};
    int rl[] = {10, 30, 20};
    int llMaior[] = {50, 30, 70, 20, 40, 10};

    demonstrar("LL", ll, 3);
    demonstrar("RR", rr, 3);
    demonstrar("LR", lr, 3);
    demonstrar("RL", rl, 3);
    demonstrar("LL (exemplo maior)", llMaior, 6);

    return 0;
}
