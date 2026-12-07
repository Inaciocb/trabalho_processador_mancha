// disco.c -- onde cada programa está no disco, e como ler suas páginas (T3).
//
// O disco é montado no build (ferramentas/gera_disco.c). Cada programa
// ocupa setores seguidos: primeiro as páginas de código, depois as de
// dados. Uma página = um setor = 512 bytes. A tabela_disco.h, gerada junto
// com o disco, diz onde cada programa começa.

#include "so.h"
#include "tabela_disco.h"     // prog_setor_codigo[], prog_paginas_codigo[]...

// Geometria do disco: 2 faces x 40 trilhas x 18 setores por trilha.
// Numeramos os setores em sequência ("setor linear") e convertemos aqui.
int le_setor(int setor_linear, int quadro)
{
    int face;
    int trilha;
    int setor;

    face = setor_linear / 720;              // 720 = 40 trilhas x 18 setores
    trilha = (setor_linear / 18) % 40;
    setor = setor_linear % 18;
    return disco_le(face, trilha, setor, endereco_do_quadro(quadro));
}

int programa_existe(int prog)
{
    return prog >= 0 && prog < N_PROGRAMAS;
}

char *nome_do_programa(int prog)
{
    return prog_nome[prog];
}

int paginas_de_codigo(int prog)
{
    return prog_paginas_codigo[prog];
}

int paginas_de_dados(int prog)
{
    return prog_paginas_dados[prog];
}

// Lê a página de código "pagina" do programa para o quadro físico "quadro".
int le_pagina_de_codigo(int prog, int pagina, int quadro)
{
    return le_setor(prog_setor_codigo[prog] + pagina, quadro);
}

// Lê a k-ésima página de dados (k = 0 é a do endereço 0x8000).
int le_pagina_de_dados(int prog, int k, int quadro)
{
    return le_setor(prog_setor_dados[prog] + k, quadro);
}

// A página começa no meio de uma instrução de 4 bytes? (a instrução começa
// no fim da página anterior; ver trata_falta_de_pagina em paginacao.c)
int pagina_comeca_no_meio(int prog, int pagina)
{
    int i;

    i = 0;
    while (meio_programa[i] >= 0) {
        if (meio_programa[i] == prog && meio_pagina[i] == pagina) {
            return 1;
        }
        i = i + 1;
    }
    return 0;
}
