// chamadas.c -- as 5 chamadas de sistema (T2, Partes I e II).
//
// Um processo faz uma chamada assim: número em r0, argumento em r1,
// "trap 7". O núcleo lê esses valores do quadro salvo do processo e
// escreve a resposta no r0 do mesmo quadro.
//
// Leitura e escrita podem não ser possíveis na hora (nada digitado,
// console ocupada): o processo bloqueia, e trata_pendencias termina a
// operação depois, quando o dispositivo estiver pronto.

#include "so.h"

// o processo que fez a chamada (o que está na CPU)
struct processo *chamador(void)
{
    return processo_no_indice(indice_atual());
}

// SO_LE: devolve um caractere da console
void chamada_le(void)
{
    if (console_tem_caractere()) {
        chamador()->quadro[Q_R0] = console_pega_caractere();
        return;
    }
    bloqueia_atual(ESPERA_LEITURA, 0);
}

// SO_ESCREVE: escreve o caractere r1 na console
void chamada_escreve(void)
{
    int c;

    c = chamador()->quadro[Q_R1] & 255;
    if (console_pode_escrever()) {
        console_escreve(c);
        chamador()->quadro[Q_R0] = 0;
        return;
    }
    bloqueia_atual(ESPERA_ESCRITA, c);
}

// SO_CRIA_PROC: cria um processo do programa r1; devolve o pid ou -1
void chamada_cria(void)
{
    struct processo *p;

    p = chamador();
    p->quadro[Q_R0] = cria_processo(p->quadro[Q_R1]);
}

// SO_MATA_PROC: mata o processo de pid r1 (0 = o próprio); devolve 0 ou -1
void chamada_mata(void)
{
    struct processo *p;
    int pid;
    int i;

    p = chamador();
    pid = p->quadro[Q_R1];
    if (pid == 0) {
        pid = p->pid;
    }
    i = busca_pid(pid);
    if (i < 0) {
        p->quadro[Q_R0] = -1;
        return;
    }
    p->quadro[Q_R0] = 0;
    mata_processo(i);
}

// SO_ESPERA_PROC: bloqueia até o processo de pid r1 morrer. Se ele não
// existe, ou é o próprio chamador, devolve -1 na hora (esperar seria para
// sempre).
void chamada_espera(void)
{
    struct processo *p;
    int pid;
    int i;

    p = chamador();
    pid = p->quadro[Q_R1];
    i = busca_pid(pid);
    if (i < 0 || i == indice_atual()) {
        p->quadro[Q_R0] = -1;
        return;
    }
    bloqueia_atual(ESPERA_PROCESSO, pid);
}

void trata_chamada(void)
{
    int numero;

    numero = chamador()->quadro[Q_R0];
    if (numero == SO_LE) {
        chamada_le();
    } else if (numero == SO_ESCREVE) {
        chamada_escreve();
    } else if (numero == SO_CRIA_PROC) {
        chamada_cria();
    } else if (numero == SO_MATA_PROC) {
        chamada_mata();
    } else if (numero == SO_ESPERA_PROC) {
        chamada_espera();
    } else {
        chamador()->quadro[Q_R0] = -1;       // chamada que não existe
    }
}

// Termina as leituras e escritas que estavam esperando o dispositivo e
// desbloqueia os processos que puderem continuar.
void trata_pendencias(void)
{
    struct processo *p;
    int i;

    for (i = 0; i < MAX_PROCESSOS; i++) {
        p = processo_no_indice(i);
        if (p->estado != BLOQUEADO) {
            continue;
        }
        if (p->espera == ESPERA_LEITURA && console_tem_caractere()) {
            desbloqueia(i, console_pega_caractere());
        } else if (p->espera == ESPERA_ESCRITA && console_pode_escrever()) {
            console_escreve(p->espera_arg);
            desbloqueia(i, 0);
        }
    }
}
