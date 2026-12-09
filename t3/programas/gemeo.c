// gemeo: conta de 1 a 5 numa variavel global. O init cria dois processos
// com este mesmo binario: cada um conta na sua copia e os dois mostram
// 1 a 5. Demonstra o T3: varios processos simultaneos, isolados.

#include "biblioteca_usuario.c"

#define GEMEO_PASSOS  5
#define GEMEO_CONTA   3000

int contador;

int main(void)
{
    int passo;
    int i;
    int x;

    x = 0;
    for (passo = 1; passo <= GEMEO_PASSOS; passo++) {
        for (i = 0; i < GEMEO_CONTA; i++) {
            x = x + i;
        }
        contador = contador + 1;
        u_escreve_int("gemeo: contador=", contador, "\n");
    }
    return 0;
}
