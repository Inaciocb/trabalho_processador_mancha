// paginacao.c -- a memória de cada processo (T3, Partes I e II).
//
// Cada processo tem uma tabela de páginas: 256 entradas de 2 bytes, que
// cabem exatamente num quadro. A CPU consulta essa tabela a cada acesso:
//   entradas   0..127: para BUSCAR INSTRUÇÕES na página 0..127
//   entradas 128..255: para LER/ESCREVER DADOS na página 0..127
// Uma entrada = tipo | quadro físico. Tipo 0 = ausente (interrupção 5).
//
// Mapa virtual de todo processo (igual para todos!):
//   páginas 0..     código      (tipo 1: só leitura)
//   páginas 64..    dados       (tipo 3: leitura e escrita)
//   página  127     pilha       (tipo 3)

#include "so.h"

// a tabela de páginas do processo i, vista como um vetor de 256 entradas
int *tabela_do_processo(int i)
{
    return endereco_do_quadro(processo_no_indice(i)->tabela_paginas);
}

// Põe a página de código "pagina" no quadro q, nas DUAS metades da tabela:
// na de instruções (para executar) e na de dados (para ler). Nas duas é só
// leitura: escrever no próprio código dá a interrupção 1.
void mapeia_codigo(int i, int pagina, int q)
{
    int *tabela;

    tabela = tabela_do_processo(i);
    tabela[pagina] = TIPO_SO_LEITURA | q;
    tabela[ENTRADA_DADOS + pagina] = TIPO_SO_LEITURA | q;
}

// Tira a página de código da tabela (as duas metades): o próximo acesso
// a ela dá falta de página.
void desmapeia_codigo(int i, int pagina)
{
    int *tabela;

    tabela = tabela_do_processo(i);
    tabela[pagina] = 0;
    tabela[ENTRADA_DADOS + pagina] = 0;
}

// A página de código foi usada desde a última pergunta? A CPU liga o bit de
// acesso sozinha; nós lemos e desligamos (usado pelo LRU, Parte III).
int pagina_foi_acessada(int i, int pagina)
{
    int *tabela;

    tabela = tabela_do_processo(i);
    if ((tabela[pagina] & BIT_ACESSO) == 0) {
        return 0;
    }
    tabela[pagina] = tabela[pagina] & ~BIT_ACESSO;
    return 1;
}

// faltou memória no meio da criação: devolve o que já foi pego
int desiste_da_criacao(int i)
{
    libera_memoria_do_processo(i);
    return -1;
}

// Monta a memória do processo i (SO_CRIA_PROC): tabela, pilha, dados e
// código. Devolve 0, ou -1 se faltou memória. Cada quadro entra na tabela
// assim que é pego: se algo falhar depois, libera_memoria_do_processo
// encontra e devolve tudo o que já foi pego.
int cria_memoria_do_processo(int i)
{
    struct processo *p;
    int *tabela;
    int q;
    int k;

    p = processo_no_indice(i);

    // 1. a tabela de páginas: um quadro zerado (todas as entradas ausentes)
    q = pega_quadro(i, QUADRO_TABELA, -1);
    if (q < 0) {
        return -1;
    }
    zera_quadro(q);
    p->tabela_paginas = q;
    tabela = endereco_do_quadro(q);

    // 2. a pilha: uma página zerada no topo da memória virtual
    q = pega_quadro(i, QUADRO_PILHA, PAGINA_PILHA);
    if (q < 0) {
        return desiste_da_criacao(i);
    }
    zera_quadro(q);
    tabela[ENTRADA_DADOS + PAGINA_PILHA] = TIPO_LEITURA_ESCRITA | q;

    // 3. os dados (variáveis globais e textos), lidos do disco
    for (k = 0; k < paginas_de_dados(p->programa); k++) {
        q = pega_quadro(i, QUADRO_DADOS, PAGINA_INICIO_DADOS + k);
        if (q < 0) {
            return desiste_da_criacao(i);
        }
        tabela[ENTRADA_DADOS + PAGINA_INICIO_DADOS + k] = TIPO_LEITURA_ESCRITA | q;
        if (le_pagina_de_dados(p->programa, k, q) != 0) {
            return desiste_da_criacao(i);
        }
    }

    // 4. o código, inteiro, lido do disco
    for (k = 0; k < paginas_de_codigo(p->programa); k++) {
        q = pega_quadro(i, QUADRO_CODIGO, k);
        if (q < 0) {
            return desiste_da_criacao(i);
        }
        mapeia_codigo(i, k, q);
        if (le_pagina_de_codigo(p->programa, k, q) != 0) {
            return desiste_da_criacao(i);
        }
    }
    return 0;
}

// se a entrada e da tabela tem uma página presente, devolve o quadro dela
void devolve_entrada(int *tabela, int e)
{
    if ((tabela[e] & MASCARA_TIPO) != 0) {
        devolve_quadro(tabela[e] & MASCARA_QUADRO);
        tabela[e] = 0;
    }
}

// SO_MATA_PROC: devolve os quadros de todas as páginas presentes na tabela
// (o mesmo mapa da criação) e, por último, o da própria tabela.
void libera_memoria_do_processo(int i)
{
    struct processo *p;
    int *tabela;
    int k;

    p = processo_no_indice(i);
    tabela = tabela_do_processo(i);
    for (k = 0; k < paginas_de_codigo(p->programa); k++) {
        devolve_entrada(tabela, k);
        tabela[ENTRADA_DADOS + k] = 0;      // o espelho do código: mesmo quadro
    }
    for (k = 0; k < paginas_de_dados(p->programa); k++) {
        devolve_entrada(tabela, ENTRADA_DADOS + PAGINA_INICIO_DADOS + k);
    }
    devolve_entrada(tabela, ENTRADA_DADOS + PAGINA_PILHA);
    devolve_quadro(p->tabela_paginas);
}

// Interrupção 5. Na Parte I tudo o que o processo pode usar foi mapeado
// na criação: qualquer falta é um acesso proibido.
int trata_falta_de_pagina(int i)
{
    return 0;
}
