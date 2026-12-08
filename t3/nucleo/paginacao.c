// paginacao.c -- a memória de cada processo (T3, Partes I e II).
//
// Cada processo tem uma tabela de páginas: 256 entradas de 2 bytes, que
// cabem exatamente num quadro. A CPU consulta essa tabela a cada acesso:
//   entradas   0..127: para BUSCAR INSTRUÇÕES na página 0..127
//   entradas 128..255: para LER/ESCREVER DADOS na página 0..127
// Uma entrada = tipo | quadro físico. Tipo 0 = ausente (interrupção 5).
//
// Mapa virtual de todo processo (igual para todos!):
//   páginas 0..     código      (tipo 1: só leitura)  -> lido sob demanda
//   páginas 64..    dados       (tipo 3: leitura e escrita)
//   página  127     pilha       (tipo 3)
//
// Parte II: na criação só tabela, pilha e dados vão para a memória. Cada
// página de código vem do disco na primeira vez que o processo tenta
// executá-la (falta de página -> trata_falta_de_pagina).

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
// acesso sozinha, na entrada que usou: a de instrução (executar) ou o
// espelho (ler). Nós olhamos as duas e desligamos (LRU, Parte III).
int pagina_foi_acessada(int i, int pagina)
{
    int *tabela;
    int usada;

    tabela = tabela_do_processo(i);
    usada = ((tabela[pagina] | tabela[ENTRADA_DADOS + pagina]) & BIT_ACESSO) != 0;
    tabela[pagina] = tabela[pagina] & ~BIT_ACESSO;
    tabela[ENTRADA_DADOS + pagina] = tabela[ENTRADA_DADOS + pagina] & ~BIT_ACESSO;
    return usada;
}

// faltou memória no meio da criação: devolve o que já foi pego
int desiste_da_criacao(int i)
{
    libera_memoria_do_processo(i);
    return -1;
}

// Monta a memória do processo i (SO_CRIA_PROC): tabela, pilha e dados. O
// código fica ausente e chega sob demanda (trata_falta_de_pagina).
// Devolve 0, ou -1 se faltou memória. Cada quadro entra na tabela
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
    arruma_fila_de_codigo();
}

// Interrupção 5: o processo usou uma página ausente. Só um caso tem
// conserto: BUSCAR INSTRUÇÃO numa página de código que ainda não veio do
// disco. Devolve 1 se resolveu (o processo repete a instrução) ou 0 se o
// processo deve morrer.
int trata_falta_de_pagina(int i)
{
    struct processo *p;
    int ip;
    int pagina;
    int q;

    p = processo_no_indice(i);
    ip = p->quadro[Q_IP];

    // 1. a CPU guarda o ip da instrução que faltou; a página é ip / 512
    //    (com >>: o ip pode passar de 0x7FFF, e para o mcc isso é negativo)
    pagina = (ip >> 9) & 127;

    // 2. saltou para a área de dados: ali não há código
    if (pagina >= PAGINA_INICIO_DADOS) {
        return 0;
    }
    // 3. saltou para depois do fim do código do programa
    if (pagina >= paginas_de_codigo(p->programa)) {
        return 0;
    }
    // 4. a página do ip já está presente: então quem faltou foi um acesso a
    //    DADOS. A CPU não guarda o endereço do dado, então não há o que
    //    carregar: é um acesso fora do mapa (ex.: a pilha passou de 0xFE00)
    //    Limite conhecido: numa falta de dado o ip salvo já aponta a instrução
    //    seguinte. Se a que errou é a última da página e a seguinte ainda não
    //    foi carregada, o SO carrega essa página e a instrução errada é pulada
    //    em vez de o processo morrer. Só ocorre com programa errado; distinguir
    //    exigiria decodificar a instrução anterior.
    if ((tabela_do_processo(i)[pagina] & MASCARA_TIPO) != 0) {
        return 0;
    }
    // 5. pega um quadro, lê a página do disco e a põe na tabela
    q = pega_quadro(i, QUADRO_CODIGO, pagina);
    if (q < 0) {
        return 0;
    }
    mapeia_codigo(i, pagina, q);
    if (le_pagina_de_codigo(p->programa, pagina, q) != 0) {
        return 0;
    }
    metricas_falta(p->metricas);

    // 6. instrução de 4 bytes que começa no fim da página anterior: a falta
    //    foi na 2ª palavra, e o ip salvo aponta o início desta página. Volta
    //    2 bytes para a instrução inteira ser executada de novo.
    if ((ip & (TAM_PAGINA - 1)) == 0 && pagina_comeca_no_meio(p->programa, pagina)) {
        p->quadro[Q_IP] = ip - 2;
    }
    // 7. resolvido: o processo continua e repete a instrução
    return 1;
}
