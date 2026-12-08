// Questao 4 - Funcao que retorna o n-esimo termo da sequencia de Fibonacci.
// Sequencia: 0, 1, 1, 2, 3, 5, 8, 13, 21, ...
// fib(0) = 0, fib(1) = 1, fib(n) = fib(n - 1) + fib(n - 2)
#include <iostream>
using namespace std;

long long fibonacci(int n) {
    if (n <= 0) return 0;  // caso base
    if (n == 1) return 1;  // caso base
    return fibonacci(n - 1) + fibonacci(n - 2);  // passo recursivo
}

int main() {
    int n;
    cout << "Digite n: ";
    cin >> n;

    cout << "O termo " << n << " de Fibonacci e " << fibonacci(n) << endl;
    return 0;
}
