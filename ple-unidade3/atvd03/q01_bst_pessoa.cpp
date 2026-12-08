// Questao 1 - Insercao em uma BST de pessoa (nome e idade).
// Ao final de cada insercao, mostra o nome da pessoa e se ela e
// maior ou menor de idade.
// A chave da arvore e o nome (ordem alfabetica).
#include <iostream>
#include <string>
using namespace std;

struct Pessoa {
    string nome;
    int idade;
};

struct No {
    Pessoa pessoa;
    No* esq;
    No* dir;
    No(const Pessoa& p) : pessoa(p), esq(nullptr), dir(nullptr) {}
};

// Retorna a informacao de maioridade
string classificarIdade(const Pessoa& p) {
    return (p.idade >= 18) ? "maior de idade" : "menor de idade";
}

No* inserir(No* no, const Pessoa& p) {
    if (no == nullptr)
        return new No(p);
    if (p.nome < no->pessoa.nome)
        no->esq = inserir(no->esq, p);
    else
        no->dir = inserir(no->dir, p);  // nomes iguais vao para a direita
    return no;
}

// Insere e, no final da insercao, mostra o resultado em tela
void inserirPessoa(No*& raiz, const Pessoa& p) {
    raiz = inserir(raiz, p);
    cout << "Inserido: " << p.nome << " (" << p.idade << " anos) -> "
         << classificarIdade(p) << endl;
}

void emOrdem(No* no) {
    if (no == nullptr) return;
    emOrdem(no->esq);
    cout << "  " << no->pessoa.nome << " - " << no->pessoa.idade << " anos" << endl;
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
    int qtd;

    cout << "Quantas pessoas deseja inserir? ";
    cin >> qtd;

    for (int i = 0; i < qtd; i++) {
        Pessoa p;
        cout << "\nNome: ";
        cin >> ws;
        getline(cin, p.nome);
        cout << "Idade: ";
        cin >> p.idade;
        inserirPessoa(raiz, p);
    }

    cout << "\nPessoas na arvore (ordem alfabetica):" << endl;
    emOrdem(raiz);

    destruir(raiz);
    return 0;
}
