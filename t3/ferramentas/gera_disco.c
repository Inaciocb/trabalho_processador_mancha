// gera_disco.c -- monta o disco simulado com os programas de usuário (T3).
//
// uso: gera_disco disco.img tabela_disco.h prog1.img prog2.img ...
//
// Cada progN.img é a imagem de 64 KB de um programa (feita pelo mob2bin),
// a partir do endereço virtual 0. A capa nos endereços 4 e 6 diz onde o
// código e os dados terminam (ver programas/base/entrada.asm).
//
// No disco, cada programa ocupa as suas páginas de código e, logo depois,
// as de dados. Uma página = um setor = 512 bytes. A tabela_disco.h diz ao
// núcleo onde cada programa está; só o nucleo/disco.c a inclui.
//
// A ordem dos programas na linha de comando é a ordem dos PROG_* de
// build/programas.h: os dois saem da mesma lista PROGRAMAS do Makefile.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "instrucao.h"

#define TAM_PAGINA     512
#define INICIO_DADOS   0x8000
#define MAX_PAGINAS_DADOS 63     // páginas 64 a 126; a 127 é a pilha
#define MAX_SETORES    1440      // 2 faces x 40 trilhas x 18 setores
#define MAX_PROGRAMAS  32
#define MAX_MEIO       256

static unsigned char imagem[65536];

// lê a palavra de 16 bits no endereço "e" (a memória do Mancha é big-endian)
static int palavra(int e)
{
    return imagem[e] * 256 + imagem[e + 1];
}

// número de páginas necessárias para "bytes" bytes
static int paginas(int bytes)
{
    return (bytes + TAM_PAGINA - 1) / TAM_PAGINA;
}

// o nome do programa é o nome do arquivo, sem pasta e sem ".img"
static void nome_do_arquivo(const char *caminho, char *nome)
{
    const char *barra = strrchr(caminho, '/');
    strcpy(nome, barra != NULL ? barra + 1 : caminho);
    char *ponto = strrchr(nome, '.');
    if (ponto != NULL) *ponto = '\0';
}

static void erro(const char *programa, const char *texto)
{
    fprintf(stderr, "gera_disco: %s: %s\n", programa, texto);
    exit(1);
}

int main(int argc, char *argv[])
{
    if (argc < 4) {
        fprintf(stderr, "uso: %s disco.img tabela_disco.h prog.img...\n", argv[0]);
        return 1;
    }
    FILE *disco = fopen(argv[1], "wb");
    FILE *tabela = fopen(argv[2], "w");
    if (disco == NULL || tabela == NULL) {
        perror("gera_disco");
        return 1;
    }

    int n = argc - 3;
    if (n > MAX_PROGRAMAS) erro(argv[3], "programas demais");
    char nomes[MAX_PROGRAMAS][64];
    int setor_codigo[MAX_PROGRAMAS], paginas_codigo[MAX_PROGRAMAS];
    int setor_dados[MAX_PROGRAMAS], paginas_dados[MAX_PROGRAMAS];
    int meio_programa[MAX_MEIO], meio_pagina[MAX_MEIO];
    int n_meio = 0;
    int setor = 0;

    for (int p = 0; p < n; p++) {
        const char *arquivo = argv[3 + p];
        nome_do_arquivo(arquivo, nomes[p]);

        FILE *f = fopen(arquivo, "rb");
        if (f == NULL || fread(imagem, 1, sizeof(imagem), f) != sizeof(imagem)) {
            erro(arquivo, "imagem de 64 KB não encontrada");
        }
        fclose(f);

        int fim_codigo = palavra(4);
        int fim_dados = palavra(6);
        if (fim_codigo < 8 || fim_codigo > INICIO_DADOS) erro(nomes[p], "código passa de 0x8000");
        if (fim_dados < INICIO_DADOS) erro(nomes[p], "fim dos dados inválido");

        paginas_codigo[p] = paginas(fim_codigo);
        paginas_dados[p] = paginas(fim_dados - INICIO_DADOS);
        if (paginas_dados[p] > MAX_PAGINAS_DADOS) erro(nomes[p], "dados demais");

        // páginas de código que começam no meio de uma instrução: percorre
        // as instruções uma a uma (o código só tem instruções, a partir do 8)
        int ip = 8;
        while (ip < fim_codigo) {
            instr_decod_t d;
            instrucao_decodifica((uint16_t) palavra(ip), &d);
            int tamanho = (d.info != NULL && instrucao_requer_imediato(&d)) ? 4 : 2;
            if (tamanho == 4 && (ip + 2) % TAM_PAGINA == 0) {
                if (n_meio >= MAX_MEIO) erro(nomes[p], "marcas demais");
                meio_programa[n_meio] = p;
                meio_pagina[n_meio] = (ip + 2) / TAM_PAGINA;
                n_meio++;
            }
            ip += tamanho;
        }

        // grava o código e depois os dados, página a página
        setor_codigo[p] = setor;
        fwrite(imagem, TAM_PAGINA, paginas_codigo[p], disco);
        setor += paginas_codigo[p];
        setor_dados[p] = setor;
        fwrite(imagem + INICIO_DADOS, TAM_PAGINA, paginas_dados[p], disco);
        setor += paginas_dados[p];
        if (setor > MAX_SETORES) erro(nomes[p], "não cabe no disco");

        printf("  %-9s codigo: setor %4d, %2d paginas   dados: setor %4d, %2d paginas\n",
               nomes[p], setor_codigo[p], paginas_codigo[p], setor_dados[p], paginas_dados[p]);
    }

    fprintf(tabela, "// tabela_disco.h -- gerado por ferramentas/gera_disco.c; não editar.\n");
    fprintf(tabela, "// Onde cada programa está no disco (1 setor = 1 página de 512 bytes).\n\n");
    fprintf(tabela, "int prog_setor_codigo[%d] = {", n);
    for (int p = 0; p < n; p++) fprintf(tabela, "%s%d", p ? ", " : " ", setor_codigo[p]);
    fprintf(tabela, " };\nint prog_paginas_codigo[%d] = {", n);
    for (int p = 0; p < n; p++) fprintf(tabela, "%s%d", p ? ", " : " ", paginas_codigo[p]);
    fprintf(tabela, " };\nint prog_setor_dados[%d] = {", n);
    for (int p = 0; p < n; p++) fprintf(tabela, "%s%d", p ? ", " : " ", setor_dados[p]);
    fprintf(tabela, " };\nint prog_paginas_dados[%d] = {", n);
    for (int p = 0; p < n; p++) fprintf(tabela, "%s%d", p ? ", " : " ", paginas_dados[p]);
    fprintf(tabela, " };\nchar *prog_nome[%d] = {", n);
    for (int p = 0; p < n; p++) fprintf(tabela, "%s\"%s\"", p ? ", " : " ", nomes[p]);
    fprintf(tabela, " };\n\n");
    fprintf(tabela, "// páginas de código que começam no meio de uma instrução de 4 bytes\n");
    fprintf(tabela, "// (programa, página); a lista termina em -1\n");
    fprintf(tabela, "int meio_programa[%d] = {", n_meio + 1);
    for (int i = 0; i < n_meio; i++) fprintf(tabela, " %d,", meio_programa[i]);
    fprintf(tabela, " -1 };\nint meio_pagina[%d] = {", n_meio + 1);
    for (int i = 0; i < n_meio; i++) fprintf(tabela, " %d,", meio_pagina[i]);
    fprintf(tabela, " -1 };\n");

    fclose(disco);
    fclose(tabela);
    printf("  disco: %d setores usados de %d\n", setor, MAX_SETORES);
    return 0;
}
