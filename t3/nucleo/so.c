// so.c -- o coração do núcleo: o que acontece a cada interrupção (T2 e T3).
//
// Toda interrupção (chamada de sistema, relógio, console, erro de um
// processo, falta de página) chega a so_trata_interrupcao, que segue
// SEMPRE os mesmos 5 passos:
//
//   1. salva os registradores do processo que estava rodando
//   2. trata a interrupção
//   3. termina E/S pendentes e desbloqueia quem puder
//   4. se o processo 1 morreu, encerra o sistema
//   5. escolhe quem roda agora e põe os registradores dele de volta
//
// Quem chama so_trata_interrupcao é o ponte.asm, que depois faz "rete".

#include "so.h"

int quadro_ocioso[16];     // registradores do laço ocioso (so_ocioso)
int pilha_ocioso[8];

// passo 1: os registradores salvos pela CPU vão para a tabela de processos
void salva_contexto(int *quadro)
{
    int i;

    i = indice_atual();
    if (i >= 0) {
        copia_quadro(quadro, processo_no_indice(i)->quadro);
    }
}

// passo 5: os registradores de quem vai rodar vão para onde o "rete" lê.
// Sem processo pronto, a CPU roda o laço ocioso.
void restaura_contexto(int *quadro)
{
    int i;

    i = indice_atual();
    if (i >= 0) {
        copia_quadro(processo_no_indice(i)->quadro, quadro);
    } else {
        copia_quadro(quadro_ocioso, quadro);
    }
    metricas_cpu_ociosa(i < 0);
}

char *nome_interrupcao(int irq)
{
    if (irq == INT_ESCRITA_PROIBIDA) return "escrita proibida (int 1)";
    if (irq == INT_PRIVILEGIADA) return "instrucao privilegiada (int 2)";
    if (irq == INT_DIVISAO_ZERO) return "divisao por zero (int 3)";
    if (irq == INT_ILEGAL) return "instrucao ilegal (int 4)";
    if (irq == INT_PAGINA_AUSENTE) return "pagina ausente (int 5)";
    if (irq == INT_CHAMADA) return "chamada de sistema";
    if (irq == INT_CONSOLE) return "console";
    if (irq == INT_RELOGIO) return "relogio";
    return "outra";
}

// Um erro da CPU. Se foi um processo, ele morre e o resto continua. Se foi
// o próprio núcleo (ou o laço ocioso), não há como continuar.
void trata_excecao(int irq, int *quadro)
{
    struct processo *p;
    int i;

    i = indice_atual();
    if (i < 0 || (quadro[Q_SR] & SR_S) != 0) {
        k_puts("\n[SO] PANICO: ");
        k_puts(nome_interrupcao(irq));
        k_puts(" no nucleo em ip=");
        k_hex(quadro[Q_IP]);
        k_puts("\n");
        para();
    }
    if (irq == INT_PAGINA_AUSENTE && trata_falta_de_pagina(i)) {
        return;              // página carregada: o processo continua
    }
    p = processo_no_indice(i);
    k_puts("\n[SO] pid ");
    k_int(p->pid);
    k_puts(" (");
    k_puts(nome_do_programa(p->programa));
    k_puts(") morto: ");
    k_puts(nome_interrupcao(irq));
    k_puts(" em ip=");
    k_hex(p->quadro[Q_IP]);
    k_puts("\n");
    mata_processo(i);
}

void so_trata_interrupcao(int irq, int *quadro)
{
    // 1. salva o processo interrompido
    metricas_interrupcao(irq);
    salva_contexto(quadro);

    // 2. trata a interrupção
    if (irq == INT_RELOGIO) {
        tempo_tique();
        escalonador_relogio();
#if SUBSTITUICAO == SUBSTITUICAO_LRU
        envelhece_quadros();
#endif
    } else if (irq == INT_CHAMADA) {
        trata_chamada();
    } else if (irq == INT_CONSOLE) {
        console_recebe();
    } else {
        trata_excecao(irq, quadro);
    }

    // 3. E/S pendente
    trata_pendencias();

    // 4. fim do sistema
    if (sistema_terminou()) {
        k_puts("\n[SO] fim do sistema\n");
        imprime_metricas();
        para();
    }

    // 5. escolhe e retoma
    escalona();
    restaura_contexto(quadro);
}

// Chamada uma vez, pelo _kernel_inicio do ponte.asm.
void so_inicia(int *quadro)
{
    void (*laco)(void);
    int k;

    // o laço ocioso roda em supervisor (S=1, I=1) com interrupções ligadas
    for (k = 0; k < 16; k++) {
        quadro_ocioso[k] = 0;
    }
    laco = so_ocioso;
    quadro_ocioso[Q_IP] = (int) laco;
    quadro_ocioso[Q_SP] = (int) &pilha_ocioso[8];
    quadro_ocioso[Q_SR] = 0xA000;

    // relógio: interrupção 10 a cada INTERVALO instruções (portas
    // 0x22/0x23); o controlador (porta 0x30) libera console e relógio
    porta_escreve(0x22, (INTERVALO >> 8) & 255);
    porta_escreve(0x23, INTERVALO & 255);
    porta_escreve(0x30, 5);

    k_puts("[SO] iniciando: escalonador ");
    k_puts(nome_escalonador());
    k_puts(", quantum ");
    k_int(QUANTUM);
    k_puts(", relogio a cada ");
    k_int(INTERVALO);
    k_puts(" instr\n");

    processos_inicia();
    escalonador_inicia();
    metricas_inicia();
    quadros_inicia();

    if (cria_processo(PRIMEIRO_PROGRAMA) < 0) {
        k_puts("\n[SO] PANICO: nao foi possivel criar o primeiro processo\n");
        para();
    }
    escalona();
    restaura_contexto(quadro);
}
