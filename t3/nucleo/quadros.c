// quadros.c -- o gerenciador de quadros físicos (T3, Partes I e III).
//
// A memória física é dividida em quadros de 512 bytes. Para cada quadro
// guardamos: para que está sendo usado, de qual processo é e qual página
// virtual guarda. Os números dos quadros livres ficam numa pilha: pegar
// um quadro = desempilhar; devolver = empilhar. (Procurar um livre quadro
// a quadro também funcionaria, mas o núcleo ficaria lento demais.)
//
// Só os primeiros 64 KB da memória são alcançáveis pelo núcleo (ponteiros
// de 16 bits, núcleo sem paginação): quadros 0 a 127. Desses, o começo é
// do núcleo e do 104 em diante (0xD000) ficam as pilhas da BIOS.

#include "so.h"

#define MAX_QUADROS          128
#define ULTIMO_QUADRO_LIVRE  103

struct info_quadro {
    int uso;         // QUADRO_LIVRE, QUADRO_TABELA, QUADRO_DADOS...
    int dono;        // índice do processo na tabela de processos
    int pagina;      // página virtual guardada aqui (só para código)
};

struct info_quadro quadros[MAX_QUADROS];   // índice = número do quadro
int primeiro_quadro;                       // faixa dos quadros dos processos
int ultimo_quadro;

int livres[MAX_QUADROS];                   // pilha de quadros livres
int quantos_livres;

// marca o quadro q como livre e o põe de volta na pilha
void devolve_quadro(int q)
{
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

// Pega um quadro livre para o processo "dono". "uso" diz para que é, e
// "pagina" qual página virtual ele vai guardar. Devolve o número do
// quadro, ou -1 se não há quadro livre.
int pega_quadro(int dono, int uso, int pagina)
{
    int q;

    if (quantos_livres == 0) {
        return -1;
    }
    quantos_livres = quantos_livres - 1;
    q = livres[quantos_livres];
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
