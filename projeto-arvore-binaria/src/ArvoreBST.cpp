// ============================================================================
//  ArvoreBST.cpp - Implementacao da Arvore Binaria de Busca de produtos
// ============================================================================
#include "ArvoreBST.h"

#include <algorithm>

ArvoreBST::ArvoreBST() : raiz_(nullptr), tamanho_(0) {}

ArvoreBST::~ArvoreBST() { destruir(raiz_); }

// ----------------------------------------------------------------------------
//  INSERCAO
// ----------------------------------------------------------------------------
bool ArvoreBST::inserir(const Produto& p, std::vector<int>& caminho) {
    caminho.clear();
    bool inserido = false;
    raiz_ = inserir(raiz_, p, caminho, inserido);
    if (inserido) tamanho_++;
    return inserido;
}

No* ArvoreBST::inserir(No* no, const Produto& p, std::vector<int>& caminho, bool& inserido) {
    if (no == nullptr) {          // achou a posicao vazia: cria o no aqui
        inserido = true;
        return new No(p);
    }
    caminho.push_back(no->produto.codigo);

    if (p.codigo < no->produto.codigo)
        no->esq = inserir(no->esq, p, caminho, inserido);   // menor -> esquerda
    else if (p.codigo > no->produto.codigo)
        no->dir = inserir(no->dir, p, caminho, inserido);   // maior -> direita
    // codigo igual: ja existe, nao insere (codigos sao unicos)

    return no;
}

// ----------------------------------------------------------------------------
//  BUSCA (iterativa)
// ----------------------------------------------------------------------------
const No* ArvoreBST::buscar(int codigo, std::vector<int>& caminho) const {
    caminho.clear();
    const No* atual = raiz_;

    while (atual != nullptr) {
        caminho.push_back(atual->produto.codigo);
        if (codigo == atual->produto.codigo)
            return atual;                                   // encontrado
        atual = (codigo < atual->produto.codigo) ? atual->esq : atual->dir;
    }
    return nullptr;                                         // chegou em nulo: nao existe
}

// ----------------------------------------------------------------------------
//  REMOCAO (os tres casos)
// ----------------------------------------------------------------------------
ResultadoRemocao ArvoreBST::remover(int codigo) {
    ResultadoRemocao r;
    raiz_ = remover(raiz_, codigo, r);
    if (r.caso != CasoRemocao::NaoEncontrado) tamanho_--;
    return r;
}

No* ArvoreBST::remover(No* no, int codigo, ResultadoRemocao& r) {
    if (no == nullptr)              // arvore vazia ou codigo inexistente
        return nullptr;

    r.caminho.push_back(no->produto.codigo);

    if (codigo < no->produto.codigo) {
        no->esq = remover(no->esq, codigo, r);
        return no;
    }
    if (codigo > no->produto.codigo) {
        no->dir = remover(no->dir, codigo, r);
        return no;
    }

    // Encontrou o no a ser removido
    r.removido = no->produto;

    // CASO 1: no folha -> basta apagar
    if (no->esq == nullptr && no->dir == nullptr) {
        r.caso = CasoRemocao::Folha;
        delete no;
        return nullptr;
    }

    // CASO 2: um filho -> o filho sobe para o lugar do no
    if (no->esq == nullptr || no->dir == nullptr) {
        r.caso = CasoRemocao::UmFilho;
        No* filho = (no->esq != nullptr) ? no->esq : no->dir;
        r.filho = filho->produto.codigo;
        delete no;
        return filho;
    }

    // CASO 3: dois filhos -> substitui pelo SUCESSOR in-order
    // (o menor codigo da subarvore direita) e remove o sucessor do lugar antigo
    r.caso = CasoRemocao::DoisFilhos;
    No* paiSucessor = no;
    No* sucessor = no->dir;
    while (sucessor->esq != nullptr) {
        paiSucessor = sucessor;
        sucessor = sucessor->esq;
    }
    r.sucessor = sucessor->produto.codigo;

    no->produto = sucessor->produto;          // copia o sucessor para este no

    // o sucessor nunca tem filho esquerdo; seu filho direito (se houver) sobe
    if (paiSucessor == no)
        paiSucessor->dir = sucessor->dir;
    else
        paiSucessor->esq = sucessor->dir;
    delete sucessor;

    return no;
}

// ----------------------------------------------------------------------------
//  PERCURSO INORDER: esquerda -> raiz -> direita (ordem crescente)
// ----------------------------------------------------------------------------
void ArvoreBST::inorder(std::vector<Produto>& saida) const {
    saida.clear();
    inorder(raiz_, saida);
}

void ArvoreBST::inorder(const No* no, std::vector<Produto>& saida) {
    if (no == nullptr) return;
    inorder(no->esq, saida);
    saida.push_back(no->produto);
    inorder(no->dir, saida);
}

// ----------------------------------------------------------------------------
//  Utilitarios
// ----------------------------------------------------------------------------
int ArvoreBST::altura() const { return altura(raiz_); }

int ArvoreBST::altura(const No* no) {
    if (no == nullptr) return 0;
    return 1 + std::max(altura(no->esq), altura(no->dir));
}

void ArvoreBST::limpar() {
    destruir(raiz_);
    raiz_ = nullptr;
    tamanho_ = 0;
}

void ArvoreBST::destruir(No* no) {
    if (no == nullptr) return;
    destruir(no->esq);
    destruir(no->dir);
    delete no;
}
