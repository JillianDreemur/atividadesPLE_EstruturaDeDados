# Árvore de Produtos — BST em C++ (Questão 1)

Sistema de uma loja que organiza produtos pelo **código de identificação** usando uma
**Árvore Binária de Busca (BST)**. Toda a estrutura de dados está em C++; a interface
visual roda no navegador e só desenha o que o programa C++ responde.

## Como rodar

1. Dê dois cliques em **`executar.bat`**.
   (Se o `.exe` ainda não existir, ele compila antes.)
2. O navegador abre sozinho em `http://localhost:8080`.
3. Para encerrar, feche a janela preta do servidor.

Para recompilar depois de mexer no código: **`compilar.bat`**.
Compilação manual:

```
g++ -std=c++17 -O2 -static -o build\ArvoreProdutos.exe src\main.cpp src\ArvoreBST.cpp src\ServidorHttp.cpp -lws2_32 -lshell32
```

## Versão de teste no terminal

Antes da interface, a árvore foi testada por um menu no console (`src/terminal.cpp`),
que usa a mesma classe `ArvoreBST`. Para rodar: dois cliques em **`terminal.bat`**.

```
g++ -std=c++17 -o build\ArvoreTerminal.exe src\terminal.cpp src\ArvoreBST.cpp
```

Menu: inserir, buscar, remover (mostra qual dos 3 casos ocorreu), listar Inorder,
desenhar a árvore, carregar exemplo e limpar.

## Estrutura

| Arquivo | O que faz |
|---|---|
| `src/ArvoreBST.h` / `.cpp` | **A BST**: inserir, buscar, remover (3 casos), percurso Inorder, altura, limpar |
| `src/terminal.cpp` | Versão de teste no terminal (menu no console) |
| `src/main.cpp` | Rotas da API (`/api/inserir`, `/api/buscar`, `/api/remover`, ...) e geração do JSON |
| `src/ServidorHttp.h` / `.cpp` | Servidor HTTP mínimo com Winsock, só em `127.0.0.1` |
| `web/` | Interface (HTML, CSS e JavaScript) |

## Requisitos da questão → onde estão

| Requisito | Implementação |
|---|---|
| Cada nó guarda um código inteiro único | `struct No` / `Produto`; código repetido é recusado em `ArvoreBST::inserir` |
| Inserir produtos | `ArvoreBST::inserir` (recursiva: menor → esquerda, maior → direita) |
| Buscar pelo código | `ArvoreBST::buscar` (iterativa, guarda o caminho percorrido) |
| Remover — nó folha | `ArvoreBST::remover`, **caso 1**: apaga o nó |
| Remover — nó com um filho | **caso 2**: o único filho sobe para o lugar do nó |
| Remover — nó com dois filhos | **caso 3**: copia o **sucessor in-order** (menor da subárvore direita) e remove o sucessor |
| Exibir em ordem crescente | `ArvoreBST::inorder` (esquerda → raiz → direita) |
| Busca por valor inexistente | a busca chega a um ponteiro nulo; a tela mostra o `null` onde parou |
| Árvore vazia | buscar/remover/inorder com `raiz == nullptr` são tratados com mensagem |

## Roteiro para a apresentação

Use os botões do card **"Roteiro da apresentação"**, na ordem:

1. **Carregar árvore de exemplo**: 11 produtos (50, 30, 70, 20, 40, 60, 80, 35, 45, 65, 90)
2. **Remover nó folha**: caso 1
3. **Remover nó com um filho**: caso 2 (o filho sobe, destacado em roxo)
4. **Remover nó com dois filhos**: caso 3 (mostra o caminho até o sucessor)
5. **Buscar código inexistente**: mostra o caminho e o `null` onde a busca parou
6. **Tratar árvore vazia**: esvazia a árvore e tenta buscar e remover
7. **Animar percurso Inorder**: visita os nós em ordem crescente

Também dá para clicar em qualquer nó para selecionar o código e usar os botões
**Buscar** / **Remover**, e ajustar a velocidade das animações no topo.
