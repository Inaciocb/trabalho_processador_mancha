// cruza: código em linha reta que atravessa várias páginas (T3 Parte II).
//
// Executado do começo ao fim, sem saltos, cada página nova chega pela falta
// de página. Nas páginas 3 e 8 a fronteira cai no meio de um
// "st r0, (_g_soma)" de 4 bytes: a falta acontece na 2ª metade e o SO tem
// de voltar o ip 2 bytes (passo 6 de trata_falta_de_pagina). Se não
// voltar, esse st é pulado e a soma sai menor que 256.

#include "biblioteca_usuario.c"

int soma;

// 8 somas por macro; 32 linhas = 256 somas, uma depois da outra
// (o pré-processador do mcc não expande uma linha muito longa)
#define OITO soma = soma + 1; soma = soma + 1; soma = soma + 1; soma = soma + 1; \
             soma = soma + 1; soma = soma + 1; soma = soma + 1; soma = soma + 1;

// não faz nada: só empurra o código de reta 10 bytes para a frente, para a
// fronteira das páginas cair no meio do "st" (confira com make disco: a
// linha do cruza mostra as páginas que começam no meio de uma instrução)
void ajuste(void)
{
}

void reta(void)
{
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
    OITO
}

int main(void)
{
    soma = 0;
    reta();
    u_escreve_int("cruza: soma = ", soma, " (o certo e 256)\n");
    return 0;
}
