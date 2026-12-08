// Questao 1 - Funcao recursiva que retorna a soma dos numeros de 1 ate n.
#include <iostream>
using namespace std;

// soma(n) = n + soma(n - 1), com soma(0) = 0
long long soma(int n) {
    if (n <= 0)              // caso base
        return 0;
    return n + soma(n - 1);  // passo recursivo
}

int main() {
    int n;
    cout << "Digite n: ";
    cin >> n;

    cout << "Soma de 1 ate " << n << " = " << soma(n) << endl;
    return 0;
}
