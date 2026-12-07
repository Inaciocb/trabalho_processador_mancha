// console.c -- tudo sobre a console (T2).
//
// 1. O núcleo escrevendo: números, tempos e colunas alinhadas, para as
//    mensagens "[SO] ..." e as métricas. (k_putc e k_puts estão na ponte.)
// 2. A entrada dos processos: os caracteres que chegam na console ficam
//    num buffer até algum processo pedir SO_LE.

#include "so.h"

// portas da console (simulador_completo/src/dispositivos.h)
#define CONSOLE_DADOS   1
#define CONSOLE_ESTADO  2
#define TEM_CARACTERE   2      // bit do estado: chegou caractere
#define PODE_ESCREVER   1      // bit do estado: saída livre

#define TAM_BUFFER 32

// ============================================================ O NÚCLEO ESCREVE

// escreve um inteiro em decimal
void k_int(int v)
{
    char digitos[8];
    int n;

    n = 0;
    if (v < 0) {
        k_putc('-');
        v = -v;
    }
    if (v == 0) {
        digitos[0] = '0';
        n = 1;
    }
    while (v > 0) {
        digitos[n] = (v % 10) + '0';
        n = n + 1;
        v = v / 10;
    }
    while (n > 0) {          // os dígitos saíram ao contrário
        n = n - 1;
        k_putc(digitos[n]);
    }
}

// escreve um inteiro com 4 dígitos hexadecimais
void k_hex(int v)
{
    char *digitos;
    int deslocamento;

    digitos = "0123456789ABCDEF";
    deslocamento = 12;
    while (deslocamento >= 0) {
        k_putc(digitos[(v >> deslocamento) & 15]);
        deslocamento = deslocamento - 4;
    }
}

// escreve um tempo (a * 10000 + b)
void k_t32(struct t32 *t)
{
    int potencia;

    if (t->a == 0) {
        k_int(t->b);
        return;
    }
    k_int(t->a);
    potencia = 1000;         // b sempre com 4 dígitos, com zeros à esquerda
    while (potencia > 0) {
        k_putc('0' + (t->b / potencia) % 10);
        potencia = potencia / 10;
    }
}

// quantos caracteres k_int usa para escrever v
int k_tamanho_int(int v)
{
    int n;

    n = 1;
    if (v < 0) {
        n = 2;
        v = -v;
    }
    while (v >= 10) {
        v = v / 10;
        n = n + 1;
    }
    return n;
}

void k_espacos(int n)
{
    while (n > 0) {
        k_putc(' ');
        n = n - 1;
    }
}

// as três abaixo escrevem alinhado à direita (números) ou à esquerda
// (texto) numa coluna de "largura" caracteres, para as tabelas de métricas
void k_int_col(int v, int largura)
{
    k_espacos(largura - k_tamanho_int(v));
    k_int(v);
}

void k_t32_col(struct t32 *t, int largura)
{
    if (t->a == 0) {
        k_espacos(largura - k_tamanho_int(t->b));
    } else {
        k_espacos(largura - k_tamanho_int(t->a) - 4);
    }
    k_t32(t);
}

void k_str_col(char *s, int largura)
{
    while (*s != 0) {
        k_putc(*s);
        s = s + 1;
        largura = largura - 1;
    }
    k_espacos(largura);
}

// ============================================================ ENTRADA DOS PROCESSOS
// Buffer circular: os caracteres entram no fim e saem do início.

char buffer_console[TAM_BUFFER];
int buffer_inicio;
int buffer_quantos;

// traz para o buffer os caracteres que já chegaram na console
void console_recebe(void)
{
    int c;

    while (buffer_quantos < TAM_BUFFER && (porta_le(CONSOLE_ESTADO) & TEM_CARACTERE) != 0) {
        c = porta_le(CONSOLE_DADOS) & 255;
        buffer_console[(buffer_inicio + buffer_quantos) % TAM_BUFFER] = c;
        buffer_quantos = buffer_quantos + 1;
    }
}

int console_tem_caractere(void)
{
    console_recebe();
    return buffer_quantos > 0;
}

// tira o primeiro caractere do buffer (só chame se console_tem_caractere)
int console_pega_caractere(void)
{
    int c;

    c = buffer_console[buffer_inicio];
    buffer_inicio = (buffer_inicio + 1) % TAM_BUFFER;
    buffer_quantos = buffer_quantos - 1;
    return c;
}

int console_pode_escrever(void)
{
    return (porta_le(CONSOLE_ESTADO) & PODE_ESCREVER) != 0;
}

void console_escreve(int c)
{
    porta_escreve(CONSOLE_DADOS, c);
}
