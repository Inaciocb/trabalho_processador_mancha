// biblioteca_usuario.c -- funções pequenas que vários programas usam.
//
// Não há ligador: cada programa é compilado sozinho, então quem usa estas
// funções faz #include "biblioteca_usuario.c".

#include <mancha.h>
#include "so.h"

// escreve um texto na console
void u_escreve(char *s)
{
    while (*s != 0) {
        putchar(*s);
        s = s + 1;
    }
}

// escreve: antes + número + depois
void u_escreve_int(char *antes, int v, char *depois)
{
    u_escreve(antes);
    print_int(v);
    u_escreve(depois);
}
