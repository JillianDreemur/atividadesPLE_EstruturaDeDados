// Questao 3 - Funcao que inverte uma string.
#include <iostream>
#include <string>
using namespace std;

// inverter("abc") = inverter("bc") + 'a' = ("c" + 'b') + 'a' = "cba"
string inverter(const string& s) {
    if (s.size() <= 1)                  // caso base: vazia ou 1 caractere
        return s;
    return inverter(s.substr(1)) + s[0]; // passo recursivo
}

int main() {
    string texto;
    cout << "Digite uma string: ";
    getline(cin, texto);

    cout << "Invertida: " << inverter(texto) << endl;
    return 0;
}
