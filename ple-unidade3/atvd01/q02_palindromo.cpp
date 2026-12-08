// Questao 2 - Funcao que verifica se uma palavra e palindromo.
#include <iostream>
#include <string>
#include <cctype>
using namespace std;

// Compara o primeiro com o ultimo caractere e vai fechando para o meio.
// Ignora diferenca entre maiusculas e minusculas.
bool ehPalindromo(const string& s, int inicio, int fim) {
    if (inicio >= fim)  // chegou no meio: todos os pares bateram
        return true;
    if (tolower((unsigned char)s[inicio]) != tolower((unsigned char)s[fim]))
        return false;
    return ehPalindromo(s, inicio + 1, fim - 1);
}

bool ehPalindromo(const string& s) {
    return ehPalindromo(s, 0, (int)s.size() - 1);
}

int main() {
    string palavra;
    cout << "Digite uma palavra: ";
    cin >> palavra;

    if (ehPalindromo(palavra))
        cout << "\"" << palavra << "\" e palindromo." << endl;
    else
        cout << "\"" << palavra << "\" nao e palindromo." << endl;

    return 0;
}
