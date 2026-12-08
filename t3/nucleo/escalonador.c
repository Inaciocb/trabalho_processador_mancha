// escalonador.c -- quem usa a CPU, e por quanto tempo (T2, Parte III).
//
// Os processos prontos ficam numa fila (lista ligada pelo campo
// "proximo"). Há três escalonadores, escolhidos por ESCALONADOR:
//   1 = simples:     o primeiro pronto na ordem da tabela, sem preempção
//   2 = round-robin: o primeiro da fila; quem gasta o quantum vai para o fim
//   3 = prioridade:  o de menor "prio" na fila (quem usou menos do quantum)

#include "so.h"

int fila_inicio;        // índice do primeiro da fila; -1 = fila vazia
int fila_fim;
int quantum_restante;   // interrupções de relógio que o atual ainda tem

void escalonador_inicia(void)
{
    fila_inicio = -1;
    fila_fim = -1;
    quantum_restante = 0;
}

// põe o processo i no fim da fila
void entra_na_fila(int i)
{
    processo_no_indice(i)->proximo = -1;
    if (fila_fim < 0) {
        fila_inicio = i;
    } else {
        processo_no_indice(fila_fim)->proximo = i;
    }
    fila_fim = i;
}

// tira o processo i da fila, esteja onde estiver
void sai_da_fila(int i)
{
    int anterior;
    int k;

    anterior = -1;
    k = fila_inicio;
    while (k >= 0 && k != i) {
        anterior = k;
        k = processo_no_indice(k)->proximo;
    }
    if (k < 0) {
        return;                      // não estava na fila
    }
    if (anterior < 0) {
        fila_inicio = processo_no_indice(i)->proximo;
    } else {
        processo_no_indice(anterior)->proximo = processo_no_indice(i)->proximo;
    }
    if (fila_fim == i) {
        fila_fim = anterior;
    }
    processo_no_indice(i)->proximo = -1;
}

void torna_pronto(int i)
{
    muda_estado(i, PRONTO);
    entra_na_fila(i);
}

// O processo i saiu da CPU (bloqueou ou acabou o quantum). No escalonador
// por prioridade, recalcula: prio = (prio + t_exec / t_quantum) / 2,
// em milésimos (500 = 0,5). Quem usa pouco do quantum fica com prio baixa
// e é escolhido antes.
void processo_perdeu_cpu(int i)
{
#if ESCALONADOR == 3
    struct processo *p;
    int t_exec;

    p = processo_no_indice(i);
    t_exec = QUANTUM - quantum_restante;
    if (t_exec < 0) {
        t_exec = 0;
    }
    if (t_exec > QUANTUM) {
        t_exec = QUANTUM;
    }
    p->prio = (p->prio + (t_exec * 1000) / QUANTUM) / 2;
#endif
}

#if ESCALONADOR == 1
int escolhe(void)
{
    int i;

    for (i = 0; i < MAX_PROCESSOS; i++) {
        if (processo_no_indice(i)->estado == PRONTO) {
            return i;
        }
    }
    return -1;
}
#endif

#if ESCALONADOR == 2
int escolhe(void)
{
    return fila_inicio;
}
#endif

#if ESCALONADOR == 3
// o de menor prio; no empate, o que está há mais tempo na fila
int escolhe(void)
{
    int melhor;
    int k;

    melhor = fila_inicio;
    k = fila_inicio;
    while (k >= 0) {
        if (processo_no_indice(k)->prio < processo_no_indice(melhor)->prio) {
            melhor = k;
        }
        k = processo_no_indice(k)->proximo;
    }
    return melhor;
}
#endif

// Se a CPU está livre, escolhe o próximo processo e lhe dá um quantum novo.
// Se algum processo ainda está na CPU, ele simplesmente continua.
void escalona(void)
{
    int i;

    if (indice_atual() >= 0) {
        return;
    }
    i = escolhe();
    if (i < 0) {
        return;                      // ninguém pronto: a CPU fica ociosa
    }
    sai_da_fila(i);
    define_indice_atual(i);
    quantum_restante = QUANTUM;
    muda_estado(i, EXECUTANDO);
}

// A cada interrupção de relógio: gasta um pedaço do quantum. Quando ele
// acaba e há alguém esperando, o processo atual volta para o fim da fila
// (preempção).
void escalonador_relogio(void)
{
#if ESCALONADOR != 1
    int i;

    i = indice_atual();
    if (i < 0) {
        return;
    }
    quantum_restante = quantum_restante - 1;
    if (quantum_restante > 0) {
        return;
    }
    if (fila_inicio < 0) {
        quantum_restante = QUANTUM;  // ninguém esperando: continua com outro quantum
        return;
    }
    metricas_preempcao(processo_no_indice(i)->metricas);
    processo_perdeu_cpu(i);
    define_indice_atual(-1);
    torna_pronto(i);
#endif
}

char *nome_escalonador(void)
{
#if ESCALONADOR == 1
    return "simples";
#endif
#if ESCALONADOR == 2
    return "round-robin";
#endif
#if ESCALONADOR == 3
    return "prioridade";
#endif
}
