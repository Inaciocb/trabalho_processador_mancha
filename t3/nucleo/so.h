// so.h -- o "índice" do núcleo: constantes, estruturas e as funções
// que outro arquivo chama, arquivo por arquivo.
//
// O mcc não tem "extern": uma variável global só existe no arquivo que a
// define. Por isso os arquivos do núcleo conversam só por funções, e as
// que outro arquivo chama estão declaradas aqui. Para saber onde algo está, procure aqui primeiro.

#ifndef SO_H
#define SO_H

#include "config.h"      // gerado: ESCALONADOR, QUANTUM, INTERVALO, QUADROS...
#include "programas.h"   // gerado: PROG_INIT, PROG_CALC... N_PROGRAMAS

// ---------------------------------------------------------------- hardware

// Posições no quadro de 16 palavras que a CPU salva a cada interrupção
// (r0..r7 e depois s0..s7; ver bios_mancha/README.md)
#define Q_R0  0
#define Q_R1  1
#define Q_SP  6
#define Q_IP  7
#define Q_SR  8          // s0: registrador de estado
#define Q_PT  12         // s4: endereço da tabela de páginas

// bits do registrador de estado (sr)
#define SR_S  0x8000     // modo supervisor
#define SR_P  0x4000     // paginação ligada

// números das interrupções
#define INT_ESCRITA_PROIBIDA 1
#define INT_PRIVILEGIADA     2
#define INT_DIVISAO_ZERO     3
#define INT_ILEGAL           4
#define INT_PAGINA_AUSENTE   5
#define INT_CHAMADA          7
#define INT_CONSOLE          8
#define INT_RELOGIO          10

// números das chamadas de sistema (os mesmos em programas/base/so.h)
#define SO_LE           1
#define SO_ESCREVE      2
#define SO_CRIA_PROC    3
#define SO_MATA_PROC    4
#define SO_ESPERA_PROC  5

// ---------------------------------------------------------------- paginação
// Uma entrada da tabela de páginas: (tipo << 14) | (acesso << 13) | quadro
#define TAM_PAGINA           512
#define TIPO_SO_LEITURA      0x4000   // tipo 1: ler sim, escrever dá int 1
#define TIPO_LEITURA_ESCRITA 0xC000   // tipo 3: ler e escrever
#define MASCARA_TIPO         0xC000   // tipo 0 = página ausente (int 5)
#define BIT_ACESSO           0x2000   // a CPU liga quando a página é usada
#define MASCARA_QUADRO       0x1FFF

// A tabela tem 256 entradas: 0..127 valem para buscar instruções e
// 128..255 para ler/escrever dados (mesmo número de página + 128).
#define ENTRADA_DADOS        128
#define PAGINA_INICIO_DADOS  64       // endereço virtual 0x8000
#define PAGINA_PILHA         127      // endereço virtual 0xFE00 a 0xFFFF

// ---------------------------------------------------------------- processos
#define MAX_PROCESSOS 8

// estados de um processo
#define LIVRE      0     // entrada da tabela sem processo
#define PRONTO     1
#define BLOQUEADO  2
#define EXECUTANDO 3

// por que um processo está bloqueado
#define ESPERA_NADA     0
#define ESPERA_LEITURA  1
#define ESPERA_ESCRITA  2
#define ESPERA_PROCESSO 3

// para que serve um quadro físico (quadros.c)
#define QUADRO_LIVRE  0
#define QUADRO_TABELA 1
#define QUADRO_DADOS  2
#define QUADRO_PILHA  3
#define QUADRO_CODIGO 4

// Tempo em instruções: passa de 32767 (o maior int do mcc), então guardamos
// em dois pedaços: valor = a * 10000 + b
struct t32 {
    int a;
    int b;
};

struct processo {
    int estado;
    int pid;                 // número de série; nunca se repete
    int programa;            // PROG_*
    int quadro[16];          // registradores salvos
    int tabela_paginas;      // número do quadro físico com a tabela de páginas
    int espera;              // ESPERA_*: por que está bloqueado
    int espera_arg;          // caractere a escrever ou pid esperado
    int prio;                // prioridade em milésimos (500 = 0,5)
    int proximo;             // próximo na fila de prontos (-1 = fim)
    int metricas;            // índice do registro em metricas.c
};

// ---------------------------------------------------------------- ponte.asm
int  porta_le(int porta);
void porta_escreve(int porta, int valor);
int  le_relogio(void);
void copia_quadro(int *origem, int *destino);    // 16 palavras
void k_putc(int c);
void k_puts(char *s);
int  fim_nucleo(void);
void zera_quadro(int q);
int  disco_le(int face, int trilha, int setor, int *destino);   // 0 = ok
void para(void);
void so_ocioso(void);

// ---------------------------------------------------------------- console.c
void k_int(int v);
void k_hex(int v);
void k_t32(struct t32 *t);
void k_int_col(int v, int largura);
void k_t32_col(struct t32 *t, int largura);
void k_str_col(char *s, int largura);
void console_recebe(void);
int  console_tem_caractere(void);
int  console_pega_caractere(void);
int  console_pode_escrever(void);
void console_escreve(int c);

// ---------------------------------------------------------------- tempo.c
void t32_soma_int(struct t32 *t, int v);
void t32_soma(struct t32 *t, struct t32 *u);
void t32_sub(struct t32 *r, struct t32 *x, struct t32 *y);
void t32_div(struct t32 *r, struct t32 *t, int n);
void tempo_tique(void);
void tempo_agora(struct t32 *destino);

// ---------------------------------------------------------------- processos.c
void processos_inicia(void);
struct processo *processo_no_indice(int i);
int  indice_atual(void);              // -1 = nenhum processo na CPU
void define_indice_atual(int i);
int  busca_pid(int pid);              // índice na tabela, ou -1
int  cria_processo(int programa);     // pid, ou -1
void mata_processo(int i);
void muda_estado(int i, int novo);
void bloqueia_atual(int motivo, int arg);
void desbloqueia(int i, int resultado);
int  sistema_terminou(void);

// ---------------------------------------------------------------- escalonador.c
void escalonador_inicia(void);
void torna_pronto(int i);
void sai_da_fila(int i);
void processo_perdeu_cpu(int i);
void escalonador_relogio(void);
void escalona(void);
char *nome_escalonador(void);

// ---------------------------------------------------------------- chamadas.c
void trata_chamada(void);
void trata_pendencias(void);

// ---------------------------------------------------------------- disco.c
int  programa_existe(int prog);
char *nome_do_programa(int prog);
int  paginas_de_codigo(int prog);
int  paginas_de_dados(int prog);
int  pagina_comeca_no_meio(int prog, int pagina);
int  le_pagina_de_codigo(int prog, int pagina, int quadro);   // 0 = ok
int  le_pagina_de_dados(int prog, int k, int quadro);         // 0 = ok

// ---------------------------------------------------------------- quadros.c
void quadros_inicia(void);
int *endereco_do_quadro(int q);
int  pega_quadro(int dono, int uso, int pagina);   // número do quadro, ou -1
void devolve_quadro(int q);
int  quadros_total(void);
int  quadros_em_uso(void);
void arruma_fila_de_codigo(void);        // Parte III: tira da fila o que não é mais código
void envelhece_quadros(void);            // Parte III: LRU, a cada tique

// ---------------------------------------------------------------- paginacao.c
int  cria_memoria_do_processo(int i);    // 0 = ok, -1 = sem memória
void libera_memoria_do_processo(int i);
void mapeia_codigo(int i, int pagina, int q);
void desmapeia_codigo(int i, int pagina);
int  pagina_foi_acessada(int i, int pagina);
int  trata_falta_de_pagina(int i);       // 1 = resolvida, 0 = matar

// ---------------------------------------------------------------- metricas.c
void metricas_inicia(void);
int  metricas_novo_processo(int pid, int programa);   // índice, ou -1
void metricas_muda_estado(int m, int antigo, int novo);
void metricas_terminou(int m);
void metricas_interrupcao(int irq);
void metricas_preempcao(int m);
void metricas_falta(int m);
int  metricas_faltas(int m);
void metricas_substituicao(void);
void metricas_cpu_ociosa(int ociosa);
void imprime_metricas(void);

// ---------------------------------------------------------------- so.c
void so_inicia(int *quadro);
void so_trata_interrupcao(int irq, int *quadro);
char *nome_interrupcao(int irq);

#endif
