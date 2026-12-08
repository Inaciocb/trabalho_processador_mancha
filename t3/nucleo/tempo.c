// tempo.c -- o tempo do sistema, medido em instruções executadas (T2).
//
// O relógio do Mancha conta instruções. Ele zera ao chegar em INTERVALO e,
// nesse momento, gera a interrupção 10. Então:
//
//     agora = (instruções dos períodos que já terminaram) + contador atual
//
// Os tempos passam de 32767 (o maior int do mcc), por isso usam struct t32:
// valor = a * 10000 + b, com 0 <= b < 10000.

#include "so.h"

// ============================================================ CONTAS COM t32

// t = t + v
void t32_soma_int(struct t32 *t, int v)
{
    while (v >= 10000) {
        t->a = t->a + 1;
        v = v - 10000;
    }
    t->b = t->b + v;
    if (t->b >= 10000) {
        t->b = t->b - 10000;
        t->a = t->a + 1;
    }
}

// t = t + u
void t32_soma(struct t32 *t, struct t32 *u)
{
    t->a = t->a + u->a;
    t32_soma_int(t, u->b);
}

// r = x - y (x precisa ser >= y)
void t32_sub(struct t32 *r, struct t32 *x, struct t32 *y)
{
    r->a = x->a - y->a;
    r->b = x->b - y->b;
    if (r->b < 0) {
        r->b = r->b + 10000;
        r->a = r->a - 1;
    }
}

// r = t / n, como a divisão feita à mão: dígito por dígito
void t32_div(struct t32 *r, struct t32 *t, int n)
{
    int resto;
    int potencia;
    int digito;

    r->a = t->a / n;
    resto = t->a % n;
    r->b = 0;
    potencia = 1000;
    while (potencia > 0) {
        digito = (t->b / potencia) % 10;
        resto = resto * 10 + digito;
        r->b = r->b * 10 + resto / n;
        resto = resto % n;
        potencia = potencia / 10;
    }
}

// ============================================================ RELÓGIO

struct t32 periodos_completos;   // instruções até o início do período atual
int ultima_leitura;              // último valor lido do contador
int ja_adiantado;                // o período já foi somado antes da hora?

// Chamada a cada interrupção de relógio: mais um período completo.
void tempo_tique(void)
{
    if (ja_adiantado) {
        ja_adiantado = 0;        // tempo_agora já tinha somado este período
    } else {
        t32_soma_int(&periodos_completos, INTERVALO);
    }
    ultima_leitura = 0;
}

// Devolve o instante atual em "destino".
//
// Caso especial: o núcleo roda com as interrupções desligadas. Se o
// contador zerar enquanto o núcleo roda, a interrupção 10 só chega depois.
// Percebemos isso porque a leitura ficou MENOR que a anterior: somamos o
// período agora e marcamos "ja_adiantado" para não somar de novo depois.
void tempo_agora(struct t32 *destino)
{
    int contador;

    contador = le_relogio();
    if (contador < ultima_leitura && !ja_adiantado) {
        t32_soma_int(&periodos_completos, INTERVALO);
        ja_adiantado = 1;
    }
    ultima_leitura = contador;
    *destino = periodos_completos;
    t32_soma_int(destino, contador);
}
