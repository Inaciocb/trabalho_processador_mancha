// metricas.c -- números sobre a execução, impressos no fim (T2 Parte III e T3).
//
// Cada processo criado ganha um "registro" aqui. O registro NÃO fica na
// tabela de processos porque a entrada da tabela é reaproveitada quando o
// processo morre, e as métricas têm de durar até o fim do sistema.
//
// Todos os tempos são em instruções (tempo_agora, em tempo.c).

#include "so.h"

#define MAX_REGISTROS 24

struct registro {
    int pid;
    int programa;
    int terminou;
    struct t32 criacao;
    struct t32 termino;
    int preempcoes;
    int faltas;                // faltas de página (T3)
    int entradas[4];           // quantas vezes entrou em cada estado
    struct t32 tempo[4];       // quanto tempo ficou em cada estado
    struct t32 mudou_em;       // instante da última mudança de estado
    struct t32 desbloqueou_em; // instante do último BLOQUEADO -> PRONTO
    int medindo_resposta;      // está entre o desbloqueio e voltar à CPU?
    struct t32 soma_respostas;
    int n_respostas;
};

struct registro registros[MAX_REGISTROS];
int n_registros;

int n_interrupcoes[16];        // por número de interrupção
int n_preempcoes;
int n_substituicoes;
int cpu_ociosa;                // a CPU está no laço ocioso?
struct t32 ociosa_desde;
struct t32 tempo_ocioso;

void metricas_inicia(void)
{
    int k;

    n_registros = 0;
    n_preempcoes = 0;
    n_substituicoes = 0;
    cpu_ociosa = 0;
    tempo_ocioso.a = 0;
    tempo_ocioso.b = 0;
    for (k = 0; k < 16; k++) {
        n_interrupcoes[k] = 0;
    }
}

// zera um tempo
void zera_t32(struct t32 *t)
{
    t->a = 0;
    t->b = 0;
}

// Um registro novo para o processo; devolve o índice, ou -1 se acabaram.
int metricas_novo_processo(int pid, int programa)
{
    struct registro *r;
    int k;

    if (n_registros >= MAX_REGISTROS) {
        return -1;
    }
    r = &registros[n_registros];
    r->pid = pid;
    r->programa = programa;
    r->terminou = 0;
    tempo_agora(&r->criacao);
    r->mudou_em = r->criacao;
    r->preempcoes = 0;
    r->faltas = 0;
    for (k = 0; k < 4; k++) {
        r->entradas[k] = 0;
        zera_t32(&r->tempo[k]);
    }
    r->medindo_resposta = 0;
    zera_t32(&r->soma_respostas);
    r->n_respostas = 0;
    n_registros = n_registros + 1;
    return n_registros - 1;
}

// soma ao estado "estado" o tempo desde a última mudança, até "agora"
void fecha_intervalo(struct registro *r, int estado, struct t32 *agora)
{
    struct t32 duracao;

    t32_sub(&duracao, agora, &r->mudou_em);
    t32_soma(&r->tempo[estado], &duracao);
    r->mudou_em = *agora;
}

// O processo do registro m passou do estado "antigo" para "novo".
// Tempo de resposta = do desbloqueio (BLOQUEADO -> PRONTO) até voltar a
// executar (PRONTO -> EXECUTANDO).
void metricas_muda_estado(int m, int antigo, int novo)
{
    struct registro *r;
    struct t32 agora;
    struct t32 espera;

    r = &registros[m];
    tempo_agora(&agora);
    fecha_intervalo(r, antigo, &agora);
    if (novo != LIVRE) {
        r->entradas[novo] = r->entradas[novo] + 1;
    }
    if (antigo == BLOQUEADO && novo == PRONTO) {
        r->desbloqueou_em = agora;
        r->medindo_resposta = 1;
    }
    if (novo == EXECUTANDO && r->medindo_resposta) {
        t32_sub(&espera, &agora, &r->desbloqueou_em);
        t32_soma(&r->soma_respostas, &espera);
        r->n_respostas = r->n_respostas + 1;
        r->medindo_resposta = 0;
    }
}

void metricas_terminou(int m)
{
    registros[m].terminou = 1;
    tempo_agora(&registros[m].termino);
}

void metricas_interrupcao(int irq)
{
    n_interrupcoes[irq] = n_interrupcoes[irq] + 1;
}

void metricas_preempcao(int m)
{
    registros[m].preempcoes = registros[m].preempcoes + 1;
    n_preempcoes = n_preempcoes + 1;
}

void metricas_falta(int m)
{
    registros[m].faltas = registros[m].faltas + 1;
}

int metricas_faltas(int m)
{
    return registros[m].faltas;
}

void metricas_substituicao(void)
{
    n_substituicoes = n_substituicoes + 1;
}

// Chamada a cada retorno do núcleo: "ociosa" diz se a CPU vai para o laço
// ocioso. Mede o tempo entre entrar e sair do laço.
void metricas_cpu_ociosa(int ociosa)
{
    struct t32 agora;
    struct t32 duracao;

    if (ociosa && !cpu_ociosa) {
        tempo_agora(&ociosa_desde);
    }
    if (!ociosa && cpu_ociosa) {
        tempo_agora(&agora);
        t32_sub(&duracao, &agora, &ociosa_desde);
        t32_soma(&tempo_ocioso, &duracao);
    }
    cpu_ociosa = ociosa;
}

// ============================================================ IMPRESSÃO

// linha "pid programa " das duas tabelas
void escreve_inicio_da_linha(struct registro *r)
{
    k_int_col(r->pid, 3);
    k_putc(' ');
    k_str_col(nome_do_programa(r->programa), 8);
}

// tabela 1: tempo de retorno, preempções, faltas e tempo médio de resposta
void imprime_tabela_retorno(void)
{
    struct registro *r;
    struct t32 t;
    int k;

    k_puts("\npid programa  retorno preemp faltas  resp.media (n)\n");
    for (k = 0; k < n_registros; k++) {
        r = &registros[k];
        escreve_inicio_da_linha(r);
        if (r->terminou) {
            t32_sub(&t, &r->termino, &r->criacao);
            k_t32_col(&t, 9);
        } else {
            k_puts("   (vivo)");
        }
        k_int_col(r->preempcoes, 7);
        k_int_col(r->faltas, 7);
        if (r->n_respostas > 0) {
            t32_div(&t, &r->soma_respostas, r->n_respostas);
            k_t32_col(&t, 12);
        } else {
            k_puts("           -");
        }
        k_puts(" (");
        k_int(r->n_respostas);
        k_puts(")\n");
    }
}

// tabela 2: quantas vezes e quanto tempo em cada estado
void imprime_tabela_estados(void)
{
    struct registro *r;
    int k;

    k_puts("\n            vezes em estado     tempo em estado (instr)\n");
    k_puts("pid programa pron bloq exec     pronto  bloqueado   executando\n");
    for (k = 0; k < n_registros; k++) {
        r = &registros[k];
        escreve_inicio_da_linha(r);
        k_int_col(r->entradas[PRONTO], 5);
        k_int_col(r->entradas[BLOQUEADO], 5);
        k_int_col(r->entradas[EXECUTANDO], 5);
        k_t32_col(&r->tempo[PRONTO], 11);
        k_t32_col(&r->tempo[BLOQUEADO], 11);
        k_t32_col(&r->tempo[EXECUTANDO], 13);
        k_putc('\n');
    }
}

// soma das faltas de todos os processos
int total_de_faltas(void)
{
    int total;
    int k;

    total = 0;
    for (k = 0; k < n_registros; k++) {
        total = total + registros[k].faltas;
    }
    return total;
}

// os processos ainda vivos têm um intervalo aberto no estado atual
void fecha_intervalos_abertos(struct t32 *agora)
{
    struct processo *p;
    int i;

    for (i = 0; i < MAX_PROCESSOS; i++) {
        p = processo_no_indice(i);
        if (p->estado != LIVRE) {
            fecha_intervalo(&registros[p->metricas], p->estado, agora);
        }
    }
}

void imprime_resumo(struct t32 *agora)
{
    k_puts("\n================ METRICAS DO SO ================\n");
    k_puts("escalonador: ");
    k_puts(nome_escalonador());
    k_puts(", quantum ");
    k_int(QUANTUM);
    k_puts(" x ");
    k_int(INTERVALO);
    k_puts(" instr\nsubstituicao: ");
#if SUBSTITUICAO == SUBSTITUICAO_FIFO
    k_puts("FIFO, ");
#else
    k_puts("LRU, ");
#endif
    k_int(quadros_total());
    k_puts(" quadros para processos\nprocessos criados: ");
    k_int(n_registros);
    k_puts("\ntempo total:       ");
    k_t32(agora);
    k_puts(" instr\ntempo ocioso:      ");
    k_t32(&tempo_ocioso);
    k_puts(" instr\npreempcoes:        ");
    k_int(n_preempcoes);
    k_puts("\nfaltas de pagina:  ");
    k_int(total_de_faltas());
    k_puts("\nsubstituicoes:     ");
    k_int(n_substituicoes);
    k_puts("\nquadros em uso no fim: ");
    k_int(quadros_em_uso());
    k_puts("\n");
}

void imprime_metricas(void)
{
    struct t32 agora;
    int irq;

    metricas_cpu_ociosa(0);           // fecha o último trecho ocioso
    tempo_agora(&agora);
    fecha_intervalos_abertos(&agora);
    imprime_resumo(&agora);

    k_puts("interrupcoes:\n");
    for (irq = 0; irq < 16; irq++) {
        if (n_interrupcoes[irq] > 0) {
            k_puts("  ");
            k_str_col(nome_interrupcao(irq), 32);
            k_int_col(n_interrupcoes[irq], 7);
            k_putc('\n');
        }
    }
    imprime_tabela_retorno();
    imprime_tabela_estados();
    k_puts("================================================\n");
}
