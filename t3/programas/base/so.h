// so.h -- o que um programa de usuário precisa para falar com o SO.
//
// As funções so_* estão em runtime_so.asm: cada uma põe o número da
// chamada em r0, o argumento em r1 e executa "trap 7".
// As funções de mancha.h (putchar, getchar, print_int...) também funcionam:
// runtime_so.asm as faz usar as chamadas de sistema.

#ifndef SO_H
#define SO_H

#include "programas.h"   // PROG_INIT, PROG_CALC... (gerado pelo Makefile)

// números das chamadas de sistema (os mesmos em runtime_so.asm)
#define SO_LE           1   // devolve o caractere lido
#define SO_ESCREVE      2   // escreve o caractere; devolve 0
#define SO_CRIA_PROC    3   // cria processo do programa; devolve o pid ou -1
#define SO_MATA_PROC    4   // mata o pid (0 = o próprio); devolve 0 ou -1
#define SO_ESPERA_PROC  5   // espera o pid morrer; devolve 0 ou -1

int so_le(void);
int so_escreve(int c);
int so_cria_proc(int programa);
int so_mata_proc(int pid);
int so_espera_proc(int pid);

// tenta escrever direto na porta da console (para testar a proteção):
// em modo usuário isso dá a interrupção 2 e o SO mata o processo
void tenta_es(void);

#endif
