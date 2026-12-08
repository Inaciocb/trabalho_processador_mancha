// varios: primeiro processo do cenário de carga (make varios). Cria cópias
// do mesmo binário (gemeo) até o SO recusar, por falta de entrada na
// tabela de processos ou de quadros livres, e depois espera todas.
// Mostra que um só programa no disco vira vários processos isolados e que
// SO_CRIA_PROC devolve -1, sem travar, quando não há mais recurso.

#include "biblioteca_usuario.c"

#define VARIOS_MAX 10

int main(void)
{
    int pids[VARIOS_MAX];
    int n;
    int i;
    int pid;

    n = 0;
    pid = 0;
    while (n < VARIOS_MAX && pid >= 0) {
        pid = so_cria_proc(PROG_GEMEO);
        u_escreve_int("varios: cria(gemeo) = ", pid, "\n");
        if (pid >= 0) {
            pids[n] = pid;
            n = n + 1;
        }
    }
    u_escreve_int("varios: ", n, " copias do mesmo binario rodando\n");
    for (i = 0; i < n; i++) {
        so_espera_proc(pids[i]);
    }
    u_escreve("varios: todas terminaram\n");
    return 0;
}
