// ============================================================================
//  terminal.cpp - Versao de TESTE no terminal
//
//  Feita antes da interface grafica, so para testar a ArvoreBST pelo console.
//  Usa exatamente a mesma classe (ArvoreBST.h / ArvoreBST.cpp).
//
//  Compilar:
//    g++ -std=c++17 -o build\ArvoreTerminal.exe src\terminal.cpp src\ArvoreBST.cpp
// ============================================================================
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

#include "ArvoreBST.h"

using namespace std;

// ---------------------------------------------------------------------------
//  Leitura segura do teclado
// ---------------------------------------------------------------------------
int lerInteiro(const string& pergunta) {
    int valor;
    while (true) {
        cout << pergunta;
        if (cin >> valor) {
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return valor;
        }
        if (cin.eof()) exit(0);
        cout << "  Entrada invalida, digite um numero inteiro.\n";
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

int lerCodigo() {
    while (true) {
        int codigo = lerInteiro("Codigo do produto: ");
        if (codigo > 0) return codigo;
        cout << "  O codigo precisa ser um inteiro positivo.\n";
    }
}

void imprimirCaminho(const vector<int>& caminho) {
    cout << "  Caminho percorrido: ";
    if (caminho.empty()) cout << "(nenhum no visitado)";
    for (size_t i = 0; i < caminho.size(); i++)
        cout << (i ? " -> " : "") << caminho[i];
    cout << "\n";
}

// ---------------------------------------------------------------------------
//  Desenho da arvore "deitada" (raiz na esquerda, direita para cima)
//
//          /-- 90
//      /-- 80
//  --- 50
//      \-- 30
// ---------------------------------------------------------------------------
void desenhar(const No* no, const string& prefixo, bool ehDireita, bool ehRaiz) {
    if (no == nullptr) return;

    desenhar(no->dir, prefixo + (ehRaiz ? "    " : (ehDireita ? "    " : "|   ")), true, false);

    cout << prefixo;
    if (ehRaiz) cout << "--- ";
    else cout << (ehDireita ? "/-- " : "\\-- ");
    cout << no->produto.codigo << " (" << no->produto.nome << ")\n";

    desenhar(no->esq, prefixo + (ehRaiz ? "    " : (ehDireita ? "|   " : "    ")), false, false);
}

// ---------------------------------------------------------------------------
//  Operacoes do menu
// ---------------------------------------------------------------------------
void opInserir(ArvoreBST& arvore) {
    Produto p;
    p.codigo = lerCodigo();
    cout << "Nome do produto: ";
    getline(cin, p.nome);
    if (p.nome.empty()) p.nome = "Produto " + to_string(p.codigo);

    vector<int> caminho;
    if (arvore.inserir(p, caminho)) {
        cout << "\n  [OK] Produto " << p.codigo << " inserido";
        if (caminho.empty())
            cout << " como RAIZ da arvore.\n";
        else
            cout << " como filho " << (p.codigo < caminho.back() ? "ESQUERDO" : "DIREITO")
                 << " do no " << caminho.back() << ".\n";
    } else {
        cout << "\n  [ERRO] O codigo " << p.codigo << " ja existe. Codigos sao unicos.\n";
    }
    imprimirCaminho(caminho);
}

void opBuscar(const ArvoreBST& arvore) {
    int codigo = lerCodigo();
    if (arvore.vazia()) {
        cout << "\n  [AVISO] A arvore esta vazia (raiz == nullptr). Nada para buscar.\n";
        return;
    }
    vector<int> caminho;
    const No* no = arvore.buscar(codigo, caminho);
    if (no != nullptr)
        cout << "\n  [OK] Encontrado: " << no->produto.codigo << " - " << no->produto.nome << "\n";
    else
        cout << "\n  [NAO ENCONTRADO] O codigo " << codigo << " nao existe na arvore.\n";
    imprimirCaminho(caminho);
    cout << "  Comparacoes: " << caminho.size() << "\n";
}

void opRemover(ArvoreBST& arvore) {
    int codigo = lerCodigo();
    if (arvore.vazia()) {
        cout << "\n  [AVISO] A arvore esta vazia (raiz == nullptr). Nada para remover.\n";
        return;
    }
    ResultadoRemocao r = arvore.remover(codigo);
    switch (r.caso) {
        case CasoRemocao::NaoEncontrado:
            cout << "\n  [NAO ENCONTRADO] O codigo " << codigo << " nao existe, nada foi removido.\n";
            break;
        case CasoRemocao::Folha:
            cout << "\n  [OK] CASO 1 - no folha: " << codigo << " (" << r.removido.nome
                 << ") nao tinha filhos e foi apagado.\n";
            break;
        case CasoRemocao::UmFilho:
            cout << "\n  [OK] CASO 2 - um filho: " << codigo << " (" << r.removido.nome
                 << ") foi removido e o filho " << r.filho << " subiu para o lugar dele.\n";
            break;
        case CasoRemocao::DoisFilhos:
            cout << "\n  [OK] CASO 3 - dois filhos: " << codigo << " (" << r.removido.nome
                 << ") foi substituido pelo sucessor in-order " << r.sucessor << ".\n";
            break;
    }
    imprimirCaminho(r.caminho);
}

void opInorder(const ArvoreBST& arvore) {
    vector<Produto> lista;
    arvore.inorder(lista);
    if (lista.empty()) {
        cout << "\n  [AVISO] A arvore esta vazia: o percurso inorder nao visita nenhum no.\n";
        return;
    }
    cout << "\n  Inorder (ordem crescente):\n  ";
    for (size_t i = 0; i < lista.size(); i++)
        cout << (i ? " -> " : "") << lista[i].codigo;
    cout << "\n\n";
    for (const Produto& p : lista)
        cout << "    " << p.codigo << "\t" << p.nome << "\n";
}

void opDesenhar(const ArvoreBST& arvore) {
    if (arvore.vazia()) {
        cout << "\n  (arvore vazia)\n";
        return;
    }
    cout << "\n";
    desenhar(arvore.raiz(), "  ", false, true);
    cout << "\n  Produtos: " << arvore.tamanho() << "   Altura: " << arvore.altura() << "\n";
}

void opExemplo(ArvoreBST& arvore) {
    arvore.limpar();
    const Produto exemplo[] = {
        {50, "Monitor"},   {30, "Teclado"}, {70, "Notebook"}, {20, "Mouse"},
        {40, "Headset"},   {60, "Webcam"},  {80, "Impressora"}, {35, "Mousepad"},
        {45, "Microfone"}, {65, "Hub USB"}, {90, "Roteador"},
    };
    vector<int> caminho;
    for (const Produto& p : exemplo) arvore.inserir(p, caminho);
    cout << "\n  [OK] Exemplo carregado com " << arvore.tamanho() << " produtos.\n";
    opDesenhar(arvore);
}

// ---------------------------------------------------------------------------
int main() {
    ArvoreBST arvore;

    while (true) {
        cout << "\n========================================\n"
             << "   ARVORE DE PRODUTOS (BST) - TESTE\n"
             << "========================================\n"
             << "  1 - Inserir produto\n"
             << "  2 - Buscar produto\n"
             << "  3 - Remover produto\n"
             << "  4 - Listar em ordem (Inorder)\n"
             << "  5 - Desenhar arvore\n"
             << "  6 - Carregar exemplo\n"
             << "  7 - Limpar arvore\n"
             << "  0 - Sair\n"
             << "----------------------------------------\n";

        int opcao = lerInteiro("Opcao: ");
        switch (opcao) {
            case 1: opInserir(arvore); break;
            case 2: opBuscar(arvore); break;
            case 3: opRemover(arvore); break;
            case 4: opInorder(arvore); break;
            case 5: opDesenhar(arvore); break;
            case 6: opExemplo(arvore); break;
            case 7:
                arvore.limpar();
                cout << "\n  [OK] Arvore esvaziada.\n";
                break;
            case 0:
                cout << "Saindo...\n";
                return 0;
            default:
                cout << "\n  Opcao invalida.\n";
        }
    }
}
