// quadros.c -- o gerenciador de quadros físicos (T3, Partes I e III).
//
// A memória física é dividida em quadros de 512 bytes. Para cada quadro
// guardamos: para que está sendo usado, de qual processo é e qual página
// virtual guarda. Os números dos quadros livres ficam numa pilha: pegar
// um quadro = desempilhar; devolver = empilhar. (Procurar um livre quadro
// a quadro também funcionaria, mas o núcleo ficaria lento demais.)
//
// Parte III: quando não há quadro livre, uma página de CÓDIGO de algum
// processo é escolhida como vítima e perde o quadro (FIFO ou LRU).
//
// Só os primeiros 64 KB da memória são alcançáveis pelo núcleo (ponteiros
// de 16 bits, núcleo sem paginação): quadros 0 a 127. Desses, o começo é
// do núcleo e do 104 em diante (0xD000) ficam as pilhas da BIOS.

#include "so.h"

#define MAX_QUADROS          128
#define ULTIMO_QUADRO_LIVRE  103
#define BIT_USADA            128    // bit mais alto da idade (0 a 255)
#define IDADE_MAXIMA         255    // página que acabou de chegar

struct info_quadro {
    int uso;         // QUADRO_LIVRE, QUADRO_TABELA, QUADRO_DADOS...
    int dono;        // índice do processo na tabela de processos
    int pagina;      // página virtual guardada aqui (só para código)
    int idade;       // LRU: quanto maior, mais usada recentemente
};

struct info_quadro quadros[MAX_QUADROS];   // índice = número do quadro
int primeiro_quadro;                       // faixa dos quadros dos processos
int ultimo_quadro;

int livres[MAX_QUADROS];                   // pilha de quadros livres
int quantos_livres;

// Os quadros de código, na ordem em que foram carregados (o primeiro é o
// mais antigo). Só eles podem ser vítimas. O FIFO usa a ordem; o LRU só
// usa a lista para não ter de olhar todos os quadros.
//
// Devolver um quadro NÃO o tira da fila na hora (quando um processo morre
// seriam vários quadros, cada um procurado na fila inteira): ele só deixa
// de ser QUADRO_CODIGO. Antes de usar a fila, arruma_fila_de_codigo tira
// de uma vez todos os que deixaram de ser código.
int fila_codigo[MAX_QUADROS];
int tamanho_fila;
int fila_suja;              // algum quadro de código foi devolvido?

// ============================================================ FILA DE CÓDIGO

void arruma_fila_de_codigo(void)
{
    int k;
    int n;

    if (!fila_suja) {
        return;
    }
    fila_suja = 0;
    n = 0;
    for (k = 0; k < tamanho_fila; k++) {
        if (quadros[fila_codigo[k]].uso == QUADRO_CODIGO) {
            fila_codigo[n] = fila_codigo[k];     // fica, na mesma ordem
            n = n + 1;
        }
    }
    tamanho_fila = n;
}

void entra_na_fila_de_codigo(int q)
{
    fila_codigo[tamanho_fila] = q;
    tamanho_fila = tamanho_fila + 1;
}

// ============================================================ LIVRES

// marca o quadro q como livre e o põe de volta na pilha
void devolve_quadro(int q)
{
    if (quadros[q].uso == QUADRO_CODIGO) {
        fila_suja = 1;
    }
    quadros[q].uso = QUADRO_LIVRE;
    quadros[q].dono = -1;
    quadros[q].pagina = -1;
    livres[quantos_livres] = q;
    quantos_livres = quantos_livres + 1;
}

void quadros_inicia(void)
{
    int fim;
    int q;

    // o primeiro quadro livre é o primeiro inteiro depois do núcleo
    fim = fim_nucleo();
    primeiro_quadro = (fim >> 9) & 127;      // fim / 512, sem sinal
    if ((fim & (TAM_PAGINA - 1)) != 0) {
        primeiro_quadro = primeiro_quadro + 1;
    }
    ultimo_quadro = ULTIMO_QUADRO_LIVRE;
    if (primeiro_quadro > ultimo_quadro) {
        k_puts("\n[SO] PANICO: o nucleo nao deixou memoria para processos\n");
        para();
    }
    // o parâmetro QUADROS limita quantos quadros os processos podem usar
    if (ultimo_quadro - primeiro_quadro + 1 > QUADROS) {
        ultimo_quadro = primeiro_quadro + QUADROS - 1;
    }

    // do último para o primeiro: assim o primeiro a sair é o de menor número
    tamanho_fila = 0;
    fila_suja = 0;
    quantos_livres = 0;
    for (q = ultimo_quadro; q >= primeiro_quadro; q--) {
        devolve_quadro(q);
    }

    k_puts("\n[SO] memoria: ");
    k_int(quadros_total());
    k_puts(" quadros para processos (");
    k_int(primeiro_quadro);
    k_puts(" a ");
    k_int(ultimo_quadro);
    k_puts(")\n");
}

// endereço físico onde o quadro q começa
int *endereco_do_quadro(int q)
{
    return (int *) (q * TAM_PAGINA);
}

// ============================================================ SUBSTITUIÇÃO

// Qual quadro de código perde a página? -1 se não há nenhum.
int escolhe_vitima(void)
{
    int vitima;
    int q;
    int k;

    arruma_fila_de_codigo();
    if (tamanho_fila == 0) {
        return -1;
    }
    vitima = fila_codigo[0];
#if SUBSTITUICAO == SUBSTITUICAO_LRU
    // LRU: a de menor idade (a usada há mais tempo); no empate, o menor número
    for (k = 1; k < tamanho_fila; k++) {
        q = fila_codigo[k];
        if (quadros[q].idade < quadros[vitima].idade
            || (quadros[q].idade == quadros[vitima].idade && q < vitima)) {
            vitima = q;
        }
    }
#endif
    // FIFO: a primeira da fila, a que está na memória há mais tempo
    return vitima;
}

// LRU por envelhecimento, a cada tique do relógio: a idade de cada página
// de código anda um bit para a direita (metade) e, se a página foi usada
// desde o último tique, ganha o bit mais alto (+128).
// Exemplo, começando em 0:  usada, não usada, usada, não usada
//                    idade:  128,   64,        160,   80
void envelhece_quadros(void)
{
    int q;
    int k;

    arruma_fila_de_codigo();
    for (k = 0; k < tamanho_fila; k++) {
        q = fila_codigo[k];
        quadros[q].idade = quadros[q].idade / 2;
        if (pagina_foi_acessada(quadros[q].dono, quadros[q].pagina)) {
            quadros[q].idade = quadros[q].idade + BIT_USADA;
        }
    }
}

// Sem quadro livre: tira a página de código de uma vítima. A página sai da
// tabela do processo DONO dela (pode ser outro processo): o próximo acesso
// a ela dá falta e ela é lida de novo do disco.
//   Nada volta para o disco: só código é vítima, e código é só leitura,
//   então a cópia do disco continua certa. Dados nunca são vítimas porque,
//   numa falta de dados, a CPU não diz qual endereço faltou (aula 5), e o
//   SO não teria como trazê-los de volta.
int libera_uma_vitima(void)
{
    int v;

    v = escolhe_vitima();
    if (v < 0) {
        return -1;
    }
    desmapeia_codigo(quadros[v].dono, quadros[v].pagina);
    metricas_substituicao();
    devolve_quadro(v);
    return 0;
}

// Pega um quadro para o processo "dono". "uso" diz para que é, e "pagina"
// qual página virtual ele vai guardar. Se não há quadro livre, uma página
// de código perde o seu. Devolve o número do quadro, ou -1 se não há.
int pega_quadro(int dono, int uso, int pagina)
{
    int q;

    if (quantos_livres == 0 && libera_uma_vitima() < 0) {
        return -1;
    }
    quantos_livres = quantos_livres - 1;
    q = livres[quantos_livres];
    if (uso == QUADRO_CODIGO) {
        // q ainda está marcado livre: se sobrou na fila de quando era código,
        // a arrumação o tira agora, antes de ele entrar de novo no fim
        arruma_fila_de_codigo();
        entra_na_fila_de_codigo(q);
        // a página chegou porque o processo acabou de usá-la: para o LRU ela
        // é a mais nova de todas (com 128 ela já seria a vítima da próxima
        // falta, antes de o relógio ter chance de ver que foi usada)
        quadros[q].idade = IDADE_MAXIMA;
    }
    quadros[q].uso = uso;
    quadros[q].dono = dono;
    quadros[q].pagina = pagina;
    return q;
}

int quadros_total(void)
{
    return ultimo_quadro - primeiro_quadro + 1;
}

int quadros_em_uso(void)
{
    return quadros_total() - quantos_livres;
}
