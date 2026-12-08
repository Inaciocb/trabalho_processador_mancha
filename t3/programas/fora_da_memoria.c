// fora_da_memoria: salta para um endereco que nao esta no mapa do processo.
// A CPU gera a interrupcao 5 (pagina ausente) e o SO mata so este processo.
// Demonstra o T3: protecao (acesso fora do mapa = int 5).

#include "biblioteca_usuario.c"

int main(void)
{
    void (*f)(void);

    u_escreve("fora_da_memoria: saltando para 0x7000\n");
    f = 0x7000;
    f();
    u_escreve("fora_da_memoria: isto nao deveria aparecer\n");
    return 0;
}
