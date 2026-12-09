// escreve_no_codigo: tenta escrever por cima do proprio codigo. A pagina de
// codigo e so de leitura: a CPU gera a interrupcao 1 e o SO mata so este
// processo. Demonstra o T3: protecao (escrita no codigo = int 1).

#include "biblioteca_usuario.c"

int main(void)
{
    int (*f)(void);
    int *p;

    f = main;
    p = (int *) f;
    u_escreve_int("escreve_no_codigo: escrevendo no codigo, endereco ", (int) p, "\n");
    *p = 0;
    u_escreve("escreve_no_codigo: isto nao deveria aparecer\n");
    return 0;
}
