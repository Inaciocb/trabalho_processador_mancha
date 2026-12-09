// init: o primeiro processo. Primeiro cria "escreve_no_codigo" (morre com
// int 1) e "fora_da_memoria" (morre com int 5), esperando cada um morrer;
// depois cria dois "gemeo" (mesmo binario, dois processos isolados) e espera.
// Demonstra o T3: protecao de memoria e varios processos ao mesmo tempo.

#include "biblioteca_usuario.c"

int main(void)
{
    int gemeo_a;
    int gemeo_b;

    u_escreve("init: um processo escreve no proprio codigo\n");
    so_espera_proc(so_cria_proc(PROG_ESCREVE_NO_CODIGO));
    u_escreve("init: um processo acessa fora da memoria\n");
    so_espera_proc(so_cria_proc(PROG_FORA_DA_MEMORIA));

    // dois processos do mesmo programa, ao mesmo tempo. Se faltar memoria,
    // so_cria_proc devolve -1, so_espera_proc(-1) tambem, e o init segue
    u_escreve("init: dois gemeos ao mesmo tempo\n");
    gemeo_a = so_cria_proc(PROG_GEMEO);
    gemeo_b = so_cria_proc(PROG_GEMEO);
    so_espera_proc(gemeo_a);
    so_espera_proc(gemeo_b);
    u_escreve("init: fim\n");
    return 0;
}
