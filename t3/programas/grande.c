// grande: programa com muitas paginas de codigo. Demonstra o T3: substituicao
// de paginas FIFO x LRU, faltas e tempo conforme os quadros diminuem, e o
// minimo de quadros.
//
// parte1 ... parte8 têm cerca de uma página de código cada. O main chama
// parte1 entre cada uma das outras (1, 2, 1, 3, 1, 4 ...): parte1 é a
// página "quente", usada o tempo todo. Com poucos quadros as páginas se
// revezam; o LRU percebe que parte1 é muito usada e a mantém, o FIFO a
// joga fora só porque ela é antiga.
//
// Cada parte repete o seu corpo VOLTAS vezes, para durar mais que um tique
// do relógio: o LRU só atualiza a idade das páginas a cada tique, então
// precisa de alguns tiques para ver qual página é usada e qual não é.

#include "biblioteca_usuario.c"

int conta;            // passa de 32767 e dá a volta; o valor não importa
int voltas_feitas;    // no fim tem de ser 3 rodadas x 14 chamadas x 80

#define VOLTAS 80
#define RODADAS 3

// 8 contas seguidas; o corpo de cada parte são 3 linhas disto
#define OITO(n) conta = conta + n; conta = conta + n; conta = conta + n; \
                conta = conta + n; conta = conta + n; conta = conta + n; \
                conta = conta + n; conta = conta + n;

void parte1(void)
{
    int volta;

    for (volta = 0; volta < VOLTAS; volta = volta + 1) {
        OITO(1)
        OITO(1)
        OITO(1)
        voltas_feitas = voltas_feitas + 1;
    }
}

void parte2(void)
{
    int volta;

    for (volta = 0; volta < VOLTAS; volta = volta + 1) {
        OITO(2)
        OITO(2)
        OITO(2)
        voltas_feitas = voltas_feitas + 1;
    }
}

void parte3(void)
{
    int volta;

    for (volta = 0; volta < VOLTAS; volta = volta + 1) {
        OITO(3)
        OITO(3)
        OITO(3)
        voltas_feitas = voltas_feitas + 1;
    }
}

void parte4(void)
{
    int volta;

    for (volta = 0; volta < VOLTAS; volta = volta + 1) {
        OITO(4)
        OITO(4)
        OITO(4)
        voltas_feitas = voltas_feitas + 1;
    }
}

void parte5(void)
{
    int volta;

    for (volta = 0; volta < VOLTAS; volta = volta + 1) {
        OITO(5)
        OITO(5)
        OITO(5)
        voltas_feitas = voltas_feitas + 1;
    }
}

void parte6(void)
{
    int volta;

    for (volta = 0; volta < VOLTAS; volta = volta + 1) {
        OITO(6)
        OITO(6)
        OITO(6)
        voltas_feitas = voltas_feitas + 1;
    }
}

void parte7(void)
{
    int volta;

    for (volta = 0; volta < VOLTAS; volta = volta + 1) {
        OITO(7)
        OITO(7)
        OITO(7)
        voltas_feitas = voltas_feitas + 1;
    }
}

void parte8(void)
{
    int volta;

    for (volta = 0; volta < VOLTAS; volta = volta + 1) {
        OITO(8)
        OITO(8)
        OITO(8)
        voltas_feitas = voltas_feitas + 1;
    }
}

int main(void)
{
    int rodada;

    conta = 0;
    voltas_feitas = 0;
    for (rodada = 1; rodada <= RODADAS; rodada = rodada + 1) {
        parte1();
        parte2();
        parte1();
        parte3();
        parte1();
        parte4();
        parte1();
        parte5();
        parte1();
        parte6();
        parte1();
        parte7();
        parte1();
        parte8();
        u_escreve_int("grande: rodada ", rodada, "\n");
    }
    u_escreve_int("grande: ", voltas_feitas, " voltas\n");
    return 0;
}
