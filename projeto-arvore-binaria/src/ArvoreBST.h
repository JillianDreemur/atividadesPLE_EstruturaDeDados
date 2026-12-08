// ============================================================================
//  ArvoreBST.h - Arvore Binaria de Busca (BST) de produtos
//
//  Cada no guarda um produto identificado por um codigo inteiro UNICO.
//  Regra da BST: para todo no,
//      - codigos MENORES ficam na subarvore ESQUERDA
//      - codigos MAIORES ficam na subarvore DIREITA
// ============================================================================
#pragma once

#include <string>
#include <vector>

struct Produto {
    int codigo = 0;
    std::string nome;
};

struct No {
    Produto produto;
    No* esq;
    No* dir;
    explicit No(const Produto& p) : produto(p), esq(nullptr), dir(nullptr) {}
};

// Os tres casos de remocao em uma BST
enum class CasoRemocao {
    NaoEncontrado = 0,
    Folha = 1,       // caso 1: no sem filhos
    UmFilho = 2,     // caso 2: no com apenas um filho
    DoisFilhos = 3   // caso 3: no com dois filhos
};

struct ResultadoRemocao {
    CasoRemocao caso = CasoRemocao::NaoEncontrado;
    Produto removido;           // produto que saiu da arvore
    int filho = 0;              // caso 2: codigo do filho que subiu
    int sucessor = 0;           // caso 3: codigo do sucessor in-order usado
    std::vector<int> caminho;   // nos visitados ate achar o alvo
};

class ArvoreBST {
public:
    ArvoreBST();
    ~ArvoreBST();
    ArvoreBST(const ArvoreBST&) = delete;
    ArvoreBST& operator=(const ArvoreBST&) = delete;

    // Insere o produto. Retorna false se o codigo ja existir (codigos sao unicos).
    // 'caminho' recebe os codigos visitados ate o ponto de insercao.
    bool inserir(const Produto& p, std::vector<int>& caminho);

    // Busca pelo codigo. Retorna nullptr se nao existir.
    // 'caminho' recebe os codigos visitados durante a busca.
    const No* buscar(int codigo, std::vector<int>& caminho) const;

    // Remove pelo codigo tratando os tres casos (folha, um filho, dois filhos).
    ResultadoRemocao remover(int codigo);

    // Percurso Inorder (esquerda -> raiz -> direita): codigos em ordem crescente.
    void inorder(std::vector<Produto>& saida) const;

    void limpar();
    bool vazia() const { return raiz_ == nullptr; }
    int tamanho() const { return tamanho_; }
    int altura() const;
    const No* raiz() const { return raiz_; }

private:
    No* raiz_;
    int tamanho_;

    static No* inserir(No* no, const Produto& p, std::vector<int>& caminho, bool& inserido);
    static No* remover(No* no, int codigo, ResultadoRemocao& r);
    static void inorder(const No* no, std::vector<Produto>& saida);
    static int altura(const No* no);
    static void destruir(No* no);
};
