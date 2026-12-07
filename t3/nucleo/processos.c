// processos.c -- a tabela de processos (T2, Parte I).
//
// Cada processo é uma struct processo (ver so.h) numa tabela de
// MAX_PROCESSOS posições. O pid é um número de série que nunca se repete;
// a posição na tabela (o "índice") é reaproveitada quando o processo morre.
//
// Estados:  LIVRE -> PRONTO -> EXECUTANDO -> BLOQUEADO -> PRONTO ...
//                              EXECUTANDO -> PRONTO (preempção)
//           qualquer um -> LIVRE (morte)

#include "so.h"

struct processo tabela_processos[MAX_PROCESSOS];
int atual;              // índice do processo na CPU; -1 = nenhum
int proximo_pid;
int fim_do_sistema;     // o processo 1 morreu?

void processos_inicia(void)
{
    int i;

    for (i = 0; i < MAX_PROCESSOS; i++) {
        tabela_processos[i].estado = LIVRE;
    }
    atual = -1;
    proximo_pid = 1;
    fim_do_sistema = 0;
}

struct processo *processo_no_indice(int i)
{
    return &tabela_processos[i];
}

int indice_atual(void)
{
    return atual;
}

void define_indice_atual(int i)
{
    atual = i;
}

int sistema_terminou(void)
{
    return fim_do_sistema;
}

// índice do processo com esse pid, ou -1 se não existe
int busca_pid(int pid)
{
    int i;

    for (i = 0; i < MAX_PROCESSOS; i++) {
        if (tabela_processos[i].estado != LIVRE && tabela_processos[i].pid == pid) {
            return i;
        }
    }
    return -1;
}

int indice_livre(void)
{
    int i;

    for (i = 0; i < MAX_PROCESSOS; i++) {
        if (tabela_processos[i].estado == LIVRE) {
            return i;
        }
    }
    return -1;
}

void muda_estado(int i, int novo)
{
    tabela_processos[i].estado = novo;
}

// imprime "pid P (programa)"
void escreve_pid(struct processo *p)
{
    k_puts("pid ");
    k_int(p->pid);
    k_puts(" (");
    k_puts(nome_do_programa(p->programa));
    k_puts(")");
}

// SO_CRIA_PROC: cria um processo do programa e o deixa pronto.
// Devolve o pid, ou -1 (programa não existe, tabela cheia, sem memória).
int cria_processo(int programa)
{
    struct processo *p;
    int i;
    int k;

    if (!programa_existe(programa)) {
        return -1;
    }
    i = indice_livre();
    if (i < 0) {
        return -1;
    }
    p = &tabela_processos[i];
    p->programa = programa;
    if (cria_memoria_do_processo(i) < 0) {
        return -1;
    }

    // registradores iniciais: começa no endereço virtual 0, com a pilha no
    // topo, em modo usuário (S=0), sem E/S (I=0) e com paginação (P=1)
    for (k = 0; k < 16; k++) {
        p->quadro[k] = 0;
    }
    p->quadro[Q_IP] = 0;
    p->quadro[Q_SP] = 0xFFFE;
    p->quadro[Q_SR] = SR_P;
    p->quadro[Q_PT] = (int) endereco_do_quadro(p->tabela_paginas);

    p->pid = proximo_pid;
    proximo_pid = proximo_pid + 1;
    p->espera = ESPERA_NADA;
    p->espera_arg = 0;
    p->prio = 500;
    p->proximo = -1;

    k_puts("\n[SO] cria ");
    escreve_pid(p);
    k_puts("\n");
    torna_pronto(i);
    return p->pid;
}

// O processo i morre: sai da CPU ou da fila, devolve a memória e acorda
// quem estava esperando por ele.
void mata_processo(int i)
{
    struct processo *p;
    int pid;
    int k;

    p = &tabela_processos[i];
    pid = p->pid;
    if (p->estado == PRONTO) {
        sai_da_fila(i);
    }
    if (i == atual) {
        atual = -1;
    }
    muda_estado(i, LIVRE);
    libera_memoria_do_processo(i);

    k_puts("\n[SO] fim ");
    escreve_pid(p);
    k_puts(", ");
    k_int(0);
    k_puts(" faltas de pagina\n");

    for (k = 0; k < MAX_PROCESSOS; k++) {
        if (tabela_processos[k].estado == BLOQUEADO
            && tabela_processos[k].espera == ESPERA_PROCESSO
            && tabela_processos[k].espera_arg == pid) {
            desbloqueia(k, 0);
        }
    }
    if (pid == 1) {
        fim_do_sistema = 1;
    }
}

// O processo na CPU para de rodar até "desbloqueia" ser chamada.
void bloqueia_atual(int motivo, int arg)
{
    struct processo *p;

    p = &tabela_processos[atual];
    processo_perdeu_cpu(atual);
    p->espera = motivo;
    p->espera_arg = arg;
    muda_estado(atual, BLOQUEADO);
    atual = -1;
}

// O que o processo esperava aconteceu: "resultado" vira o r0 dele (o valor
// de retorno da chamada de sistema) e ele volta para a fila.
void desbloqueia(int i, int resultado)
{
    tabela_processos[i].quadro[Q_R0] = resultado;
    tabela_processos[i].espera = ESPERA_NADA;
    torna_pronto(i);
}
