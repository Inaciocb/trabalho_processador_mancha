# T3 legível: plano de implementação

> **Para agentes:** SUB-SKILL OBRIGATÓRIA: use superpowers:subagent-driven-development (recomendado) ou superpowers:executing-plans para executar este plano tarefa por tarefa. Os passos usam checkbox (`- [ ]`).

**Objetivo:** refazer o SO do T3 numa pasta nova `t3/`, a partir do SO do T2, com o código mais fácil possível de ler e explicar para estudantes iniciantes. O resultado deve cumprir as Partes I, II e III do enunciado do T3 (`enunciados/t3.pdf` depois da Tarefa 1).

**Arquitetura:** o núcleo é escrito no C do `mcc`, com um arquivo por assunto em `t3/nucleo/`. Os arquivos conversam só por funções declaradas em `nucleo/so.h`, porque o `mcc` não tem `extern`. O `ponte.asm` faz o que o C não alcança. Programas de usuário são compilados sozinhos a partir do endereço virtual 0, com dados fixos em `0x8000`. Eles ficam num disco simulado gerado no build. Os testes são cenários: o SO roda sem tela pelo `executor`, e um script procura linhas esperadas na saída.

**Ferramentas:** `mcc` (`compilador_c/bin/mcc`), `montador` e `mob2bin` (`simulador_completo/bin/`), BIOS `bios_mancha/src/bios.asm`, `cc` do sistema para as ferramentas de build, `make` e `sh`.

**Spec:** documento "T3 do zero — esquema do SO Mancha", https://claude.ai/artifact/P2evhUyGxpUAJUXUG1rLdi, além de `CLAUDE.md` na raiz. Código de referência: `so3/` (o T3 atual, que funciona; apagado na Tarefa 8) e `so/` (o T2, renomeado para `t2/` na Tarefa 1).

## Restrições globais

- **Legibilidade acima de tudo.** Quando houver dúvida, escolha a forma que um iniciante lê de primeira. Evite otimizações como "copiar só se mudou", contadores especiais para pular laços e truques de bits quando uma conta resolve (`idade / 2`, não `idade >> 1`).
- Todo arquivo começa com um comentário de 2 a 6 linhas: o que o arquivo faz e qual parte do enunciado atende (T2 ou T3, Parte I/II/III).
- Funções curtas (alvo: até ~40 linhas). Nomes em português, por extenso: `pega_quadro`, não `aloca_q`. Abreviações só as do hardware (`pid`, `ip`, `sp`, `sr`).
- Subconjunto do `mcc`: só `int` (16 bits com sinal), `char`, ponteiros, arrays e structs. Não existem `unsigned`, `switch`, `static`, `extern`, `enum` nem struct por valor. `>>` é sempre lógico. O `mcc` não aceita `-D`, então a configuração entra por `build/config.h`, gerado pelo Makefile.
- **Variáveis globais ficam no arquivo que as define**, e os outros arquivos as acessam por funções. Duas definições do mesmo nome global em arquivos diferentes quebram a montagem.
- Comentários e mensagens em português. Mensagens do núcleo saem sem acento, porque a console é ASCII.
- Não alterar `simulador_completo/`, `compilador_c/` nem `bios_mancha/`.
- Commits em português, um por tarefa (ou mais), terminando com `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`. Não commitar os binários e `.asm` regenerados dessas três pastas, que aparecem modificados no `git status`.
- **Mensagens do núcleo com formato fixo** (os testes dependem delas):
  - `[SO] iniciando: escalonador <nome>, quantum <Q>, relogio a cada <I> instr`
  - `[SO] memoria: <N> quadros para processos (<primeiro> a <ultimo>)`
  - `[SO] cria pid <P> (<programa>)`
  - `[SO] fim pid <P> (<programa>), <F> faltas de pagina`
  - `[SO] pid <P> (<programa>) morto: <motivo> em ip=<XXXX>`, onde motivo é `escrita proibida (int 1)`, `instrucao privilegiada (int 2)`, `divisao por zero (int 3)`, `instrucao ilegal (int 4)` ou `pagina ausente (int 5)`
  - `[SO] fim do sistema`, impresso quando o pid 1 morre, logo antes das métricas e do `halt`
  - `[SO] PANICO: <texto>`
  - toda mensagem do núcleo começa com `\n` para não grudar na linha de um processo
- Os testes só procuram **mensagens do núcleo e métricas**, nunca texto de processos. A saída dos processos se mistura caractere a caractere por causa da preempção.
- **Aulas (`aulas/`, ignorada pelo git).** Ao fim de cada tarefa, antes do commit, atualize as aulas que ela toca (tabela em `aulas/README.md`) e acrescente de 1 a 3 perguntas com resposta em `07-perguntas.md`. As regras:
  - escreva para um iniciante: frases curtas e nenhum termo sem explicação na primeira vez;
  - cada assunto aponta para `arquivo:linha` no `t3/`;
  - diagramas em texto (caixas e setas ASCII) dentro de blocos de código;
  - respeite o limite de linhas de cada arquivo e o total de **400 linhas** (`wc -l aulas/*.md | tail -1`). Se passar, corte o que é menos importante para a apresentação, em vez de acrescentar;
  - substitua a linha "Ainda não escrita" quando escrever a aula.

## Foco de revisão

1. **Falta de quadro no meio da criação de um processo:** `SO_CRIA_PROC` devolve -1 e todos os quadros já pegos voltam ao gerenciador. Teste na Tarefa 5: cenário `varios_poucos_quadros` exige `quadros em uso no fim: 0`.
2. **Processo morre enquanto tem páginas de código na fila do FIFO:** os quadros dele precisam sair da fila. Uma vítima "fantasma" mapearia a página de outro processo. Teste na Tarefa 7: cenário `protecao_fifo` (PROGRAMA=protecao, poucos quadros, FIFO) termina com `quadros em uso no fim: 0`.
3. **Falta de dados com o `ip` numa página de código já carregada:** o processo deve morrer, não entrar em laço recarregando. Teste na Tarefa 6: o cenário `protecao` continua passando com carga sob demanda (o `pilha` estoura a pilha e morre por `pagina ausente (int 5)`).
4. **`QUADROS` maior que a memória disponível:** é limitado ao que existe, sem estourar o vetor. Teste na Tarefa 7: o cenário `init` roda com `QUADROS=999` e imprime `[SO] memoria:` com o total real.
5. **Memória insuficiente até para o primeiro processo:** o SO para com pânico claro, sem travar. Teste na Tarefa 7: cenário `sem_memoria` (QUADROS=2) espera `PANICO: nao foi possivel criar o primeiro processo`.

---

## Mapa de arquivos

```
trabalho_processador_mancha/
├── README.md, CLAUDE.md, Makefile     (atualizados)
├── enunciados/   t1.pdf t2.pdf t3.pdf mancha.pdf
├── docs/plano-t3.md                    (este plano)
├── t1/           exercícios do T1 + README + Makefile
├── t2/           o antigo so/ (sem mudanças de conteúdo)
└── t3/
    ├── README.md            como rodar, como testar, mapa dos arquivos
    ├── Makefile             configuração no topo; alvos ajuda/rodar/tela/testar/relatorio/limpar
    ├── nucleo/
    │   ├── so.h             constantes, structs e TODOS os protótipos do núcleo (o "índice")
    │   ├── so.c             so_inicia, so_trata_interrupcao (roteiro de 5 passos), exceções
    │   ├── processos.c      tabela de processos, criar, matar, estados, bloquear/desbloquear
    │   ├── escalonador.c    fila de prontos, 3 escalonadores, quantum e preempção
    │   ├── chamadas.c       as 5 chamadas de sistema e as pendências de E/S
    │   ├── paginacao.c      tabela de páginas de cada processo, falta de página   (T3)
    │   ├── quadros.c        quadros físicos: livres, donos, FIFO, LRU             (T3)
    │   ├── disco.c          onde cada programa está no disco; ler páginas         (T3)
    │   ├── console.c        núcleo imprimindo + buffer de entrada da console
    │   ├── tempo.c          tempo em instruções (struct t32) e leitura do relógio
    │   ├── metricas.c       contadores e impressão final
    │   ├── ponte.asm        vetor de interrupções, portas, halt, laço ocioso, primeiro rete
    │   └── fim.asm          rótulo _fim_nucleo (montado por último)
    ├── programas/
    │   ├── base/            entrada.asm runtime_so.asm inicio_dados.asm fim.asm so.h biblioteca_usuario.c
    │   └── init.c calc.c eco.c misto.c eterno.c invasor.c ola.c protecao.c vetor.c
    │       autocod.c salto.c pilha.c gemeo.c varios.c grande.c
    ├── ferramentas/         executor.c (copiado de so3), gera_disco.c
    ├── testes/testar.sh     cenários e linhas esperadas
    ├── relatorio.sh
    ├── resultados/          saídas do relatório (versionadas)
    └── build/               tudo que é gerado (no .gitignore)
```

### `nucleo/so.h`: o contrato entre os módulos

Todas as tarefas do núcleo usam estes nomes. Uma tarefa pode **acrescentar** protótipos, mas não renomear.

```c
#include "config.h"      // gerado: ESCALONADOR QUANTUM INTERVALO QUADROS SUBSTITUICAO PRIMEIRO_PROGRAMA
#include "programas.h"   // gerado: PROG_INIT ... N_PROGRAMAS

// quadro de 16 palavras (ordem em bios_mancha/README.md)
#define Q_R0 0
#define Q_R1 1
#define Q_SP 6
#define Q_IP 7
#define Q_SR 8
#define Q_PT 12
#define SR_S 0x8000      // supervisor
#define SR_P 0x4000      // paginação ligada

// números de interrupção
#define INT_ESCRITA_PROIBIDA 1
#define INT_PRIVILEGIADA     2
#define INT_DIVISAO_ZERO     3
#define INT_ILEGAL           4
#define INT_PAGINA_AUSENTE   5
#define INT_CHAMADA          7
#define INT_CONSOLE          8
#define INT_RELOGIO          10

// paginação (mancha.pdf seção 8)
#define TAM_PAGINA           512
#define TIPO_SO_LEITURA      0x4000   // tipo 1
#define TIPO_LEITURA_ESCRITA 0xC000   // tipo 3
#define MASCARA_TIPO         0xC000
#define BIT_ACESSO           0x2000
#define MASCARA_QUADRO       0x1FFF
#define ENTRADA_DADOS        128      // entradas 128..255 = acessos a dados
#define PAGINA_INICIO_DADOS  64       // endereço virtual 0x8000
#define PAGINA_PILHA         127      // 0xFE00..0xFFFF

// processos
#define MAX_PROCESSOS 8
#define LIVRE 0
#define PRONTO 1
#define BLOQUEADO 2
#define EXECUTANDO 3
#define ESPERA_NADA 0
#define ESPERA_LEITURA 1
#define ESPERA_ESCRITA 2
#define ESPERA_PROCESSO 3

// uso de um quadro físico (quadros.c)
#define QUADRO_LIVRE 0
#define QUADRO_TABELA 1
#define QUADRO_DADOS 2
#define QUADRO_PILHA 3
#define QUADRO_CODIGO 4

struct t32 { int a; int b; };      // valor = a * 10000 + b

struct processo {
    int estado;
    int pid;
    int programa;
    int quadro[16];          // registradores salvos
    int tabela_paginas;      // número do quadro físico que guarda a tabela
    int espera;              // ESPERA_*: por que está bloqueado
    int espera_arg;          // caractere a escrever ou pid esperado
    int prio;                // prioridade em milésimos (500 = 0,5)
    int proximo;             // próximo na fila de prontos (-1 = fim)
    int metricas;            // índice do registro em metricas.c
};
```

Protótipos por arquivo (cada tarefa implementa os do seu arquivo):

| Arquivo | Funções |
| --- | --- |
| ponte.asm | `int porta_le(int porta)`, `void porta_escreve(int porta, int valor)`, `int le_relogio(void)`, `void copia_quadro(int *origem, int *destino)`, `void k_putc(int c)`, `void k_puts(char *s)`, `int fim_nucleo(void)`, `void zera_quadro(int q)`, `int disco_le(int face, int trilha, int setor, int *destino)`, `void para(void)`, `void so_ocioso(void)` |
| console.c | `void k_int(int v)`, `void k_hex(int v)`, `void k_t32(struct t32 *t)`, `void k_int_col(int v, int largura)`, `void k_t32_col(struct t32 *t, int largura)`, `void k_str_col(char *s, int largura)`, `void console_recebe(void)`, `int console_tem_caractere(void)`, `int console_pega_caractere(void)`, `int console_pode_escrever(void)`, `void console_escreve(int c)` |
| tempo.c | `void t32_soma_int(struct t32 *t, int v)`, `void t32_soma(struct t32 *t, struct t32 *u)`, `void t32_sub(struct t32 *r, struct t32 *x, struct t32 *y)`, `void t32_div(struct t32 *r, struct t32 *t, int n)`, `void tempo_nova_interrupcao(void)`, `void tempo_tique(void)`, `void tempo_agora(struct t32 *destino)` |
| processos.c | `void processos_inicia(void)`, `struct processo *processo_no_indice(int i)`, `int indice_atual(void)` (-1 = nenhum), `void define_indice_atual(int i)`, `int busca_pid(int pid)`, `int cria_processo(int programa)` (pid ou -1), `void mata_processo(int i)`, `void muda_estado(int i, int novo)`, `void bloqueia_atual(int motivo, int arg)`, `void desbloqueia(int i, int resultado)`, `int sistema_terminou(void)` |
| escalonador.c | `void escalonador_inicia(void)`, `void torna_pronto(int i)`, `void sai_da_fila(int i)`, `void processo_perdeu_cpu(int i)`, `void escalonador_relogio(void)`, `void escalona(void)`, `char *nome_escalonador(void)` |
| chamadas.c | `void trata_chamada(void)`, `void trata_pendencias(void)` |
| disco.c | `int programa_existe(int prog)`, `char *nome_do_programa(int prog)`, `int paginas_de_codigo(int prog)`, `int paginas_de_dados(int prog)`, `int pagina_comeca_no_meio(int prog, int pagina)`, `int le_pagina_de_codigo(int prog, int pagina, int quadro)`, `int le_pagina_de_dados(int prog, int k, int quadro)` (0 = ok) |
| quadros.c | `void quadros_inicia(void)`, `int *endereco_do_quadro(int q)`, `int pega_quadro(int dono, int uso, int pagina)` (-1 = sem quadro), `void devolve_quadros_do_processo(int dono)`, `int quadros_total(void)`, `int quadros_em_uso(void)`; na Tarefa 7 também `int escolhe_vitima(void)` e `void envelhece_quadros(void)` |
| paginacao.c | `int cria_memoria_do_processo(int i)` (0/-1), `void libera_memoria_do_processo(int i)`, `void mapeia_codigo(int i, int pagina, int q)`, `void desmapeia_codigo(int i, int pagina)`, `int pagina_foi_acessada(int i, int pagina)` (lê e zera o bit), `int trata_falta_de_pagina(int i)` (1 = resolvida, 0 = matar) |
| metricas.c | `void metricas_inicia(void)`, `int metricas_novo_processo(int pid, int programa)`, `void metricas_muda_estado(int m, int antigo, int novo)`, `void metricas_terminou(int m)`, `void metricas_interrupcao(int irq)`, `void metricas_preempcao(int m)`, `void metricas_falta(int m)`, `int metricas_faltas(int m)`, `void metricas_substituicao(void)`, `void metricas_cpu_ociosa(int ociosa)`, `void imprime_metricas(void)` |
| so.c | `void so_inicia(int *quadro)`, `void so_trata_interrupcao(int irq, int *quadro)`, `char *nome_interrupcao(int irq)` |

---

### Task 1 (Tarefa 1): reorganizar o repositório (t1/, t2/, enunciados/, README de índice)

**Arquivos:**
- Criar o branch `t3-legivel` a partir de `main`, antes de qualquer mudança.
- Mover: `so/` → `t2/` (`git mv`); `mancha.pdf` → `enunciados/` (`git mv`); `t1.pdf`, `t2.pdf`, `t3.pdf` (não versionados) → `enunciados/` e `git add`.
- Mover os exercícios do T1: `simulador_completo/exemplos/{gera_aleatorio,mede_execucao,le_relogio,teste_aleatorio}.{asm,mob}` → `t1/` (`git mv`).
- Criar: `t1/Makefile`, `t1/README.md` (o conteúdo de T1 do README atual da raiz, com os caminhos ajustados), `t1/.gitignore` (`build/`). O `.gitignore` da raiz já existe (ignora `aulas/`) e entra neste commit. `t2/` já tem o seu.
- Modificar: `Makefile` da raiz (alvos `t1 t2 t3` no lugar de `so so3`; `so3` continua até a Tarefa 8), `README.md` da raiz (vira índice), `CLAUDE.md` (novo mapa).

- [ ] **Passo 1: criar o branch e mover os arquivos** com `git mv`, como listado acima.
- [ ] **Passo 2: `t1/Makefile`.** O alvo `all` monta cada `.asm` com `../simulador_completo/bin/montador X.asm -o X.mob`. O alvo `rodar` recebe `PROGRAMA=gera_aleatorio` e roda `../simulador_completo/bin/simulador $(PROGRAMA).mob`.
- [ ] **Passo 3: README da raiz como índice.** Uma tabela com pasta → o que é → comando para rodar (`make -C t1 rodar`, `make -C t2 roda`, `make -C t3 ajuda`). Uma linha dizendo que `simulador_completo/`, `compilador_c/` e `bios_mancha/` vieram do professor e ficam intactos. Os enunciados ficam em `enunciados/`. O texto do T2 que hoje está nesse README vai para `t2/README.md`, se ainda não estiver lá: confira antes de apagar.
- [ ] **Passo 4: verificar.**
  Rodar: `make -C t1 && make -C t2 && make -C t2 roda | tail -5`
  Esperado: o T1 monta os 4 `.mob` sem erro, e a saída do T2 termina com a linha `====` do fim das métricas.
- [ ] **Passo 5: commit** com a mensagem "Reorganiza o repositório: t1/, t2/, enunciados/ e README de índice".

---

### Task 2 (Tarefa 2): build do t3: programas de usuário e disco

**Arquivos:**
- Criar: `t3/Makefile`, `t3/.gitignore` (`build/`), `t3/programas/base/{entrada.asm,inicio_dados.asm,fim.asm,runtime_so.asm,so.h,biblioteca_usuario.c}`, `t3/programas/*.c` (os 14 de `so3/usuario/`, incluindo `varios.c`, trocando `#include "lib_usuario.c"` por `#include "biblioteca_usuario.c"`), `t3/ferramentas/executor.c` (cópia sem mudanças de `so3/ferramentas/executor.c`), `t3/ferramentas/gera_disco.c`.

**Interfaces:**
- Produz `build/programas.h`, com `#define PROG_<NOME> <n>` na ordem de `PROGRAMAS` e `#define N_PROGRAMAS <n>`. É gerado pelo Makefile a partir da lista, e essa lista é a única fonte da numeração. Na Tarefa 7 `grande` entra no fim, para não mudar os números dos outros.
- Produz `build/disco.img` e `build/tabela_disco.h`, com os vetores `int prog_setor_codigo[]`, `prog_paginas_codigo[]`, `prog_setor_dados[]`, `prog_paginas_dados[]`, `char *prog_nome[]`, `#define N_MEIO <m>` e `int meio_programa[m+1]`, `meio_pagina[m+1]` (lista das páginas de código que começam no meio de uma instrução, terminada por -1).
- Produz `build/programas/<nome>.img`: imagem de 64 KB do programa, a partir do endereço 0.

**Layout de um programa** (é o que `gera_disco.c` lê):
- endereço 0: `jmp _entrada_inicio` (4 bytes); endereço 4: `.dw _fim_codigo`; endereço 6: `.dw _fim_dados`. O código começa em 8.
- `inicio_dados.asm` contém `_fim_codigo:` seguido de `.org 0x8000` e `_inicio_dados:`. `fim.asm` contém `_fim_dados:`.
- Ordem da montagem (uma passada só): `entrada.asm runtime_so.asm biblioteca.codigo.asm <prog>.codigo.asm inicio_dados.asm biblioteca.dados.asm <prog>.dados.asm fim.asm`. As partes `.codigo`/`.dados` são o `.asm` do mcc cortado na linha `.data` (`sed '/^\.data/,$d'` e `sed -n '/^\.data/,$p'`), como faz hoje o `so3/Makefile`. A biblioteca é `compilador_c/rt/biblioteca.asm`.
- `.img` = `mob2bin <prog>.mob 65536 <prog>.img`.

**`gera_disco.c`**, uso `gera_disco disco.img tabela_disco.h prog1.img prog2.img ...` (o nome de cada programa vem do nome do arquivo):
- páginas de código = teto(fim_codigo / 512); páginas de dados = teto((fim_dados − 0x8000) / 512);
- no disco, cada programa ocupa as suas páginas de código e logo depois as de dados, um setor por página, a partir do setor livre seguinte;
- "começa no meio": percorre as instruções de 8 até `fim_codigo` com `instrucao_decodifica`/`instrucao_requer_imediato` de `simulador_completo/src/instrucao.c`. Uma instrução de 4 bytes cuja segunda palavra cai no início de uma página marca essa página (mesma lógica de `so3/ferramentas/cruza_paginas.c`);
- erro e saída 1 se `fim_codigo > 0x8000`, se os dados passarem de 63 páginas ou se o disco passar de 1440 setores;
- imprime uma linha por programa: `  <nome>  codigo: setor S, P paginas  dados: setor S, P paginas  meio: [lista]`.

**Makefile** (só a parte desta tarefa; o topo já traz o bloco de configuração completo da Tarefa 3):
- alvo padrão `ajuda`: imprime os alvos e os parâmetros com uma linha de explicação cada;
- `disco`: compila `build/gera_disco` e `build/executor` (`cc -std=gnu11 -O2 -I../simulador_completo/src`, mais os `.c` do simulador que cada um precisa, como em `so3/Makefile`) e gera `build/disco.img`;
- programas: `mcc -I../compilador_c/inc -Iprogramas/base -Ibuild programas/X.c -o build/programas/X.asm`;
- cada bloco do Makefile tem um comentário de uma linha dizendo o que faz.

- [ ] **Passo 1: copiar programas e base** de `so3/usuario/`, ajustando `entrada.asm` (`.dw _fim_codigo`, `.dw _fim_dados`) e criando `inicio_dados.asm`/`fim.asm` como descrito. `so.h` inclui `programas.h` no lugar de `so_chamadas.h` e define os números das chamadas (`SO_LE 1` … `SO_ESPERA_PROC 5`). Os mesmos números continuam em `runtime_so.asm`, com um comentário apontando um para o outro.
- [ ] **Passo 2: escrever `gera_disco.c` e o Makefile** com os alvos `ajuda`, `disco` e `limpar`.
- [ ] **Passo 3: verificar o disco.**
  Rodar: `cd t3 && make disco`
  Esperado: 14 linhas, uma por programa, sem erro; `build/tabela_disco.h` e `build/programas.h` existem.
  Rodar: `cmp <(head -c 512 build/disco.img) <(head -c 512 build/programas/init.img) && echo igual`
  Esperado: `igual` (a primeira página de código do init é o setor 0).
- [ ] **Passo 4: commit** com a mensagem "T3: build dos programas de usuário e do disco".

---

### Task 3 (Tarefa 3): núcleo mínimo: um processo roda com paginação (Parte I, carga completa)

**Arquivos:**
- Criar: `t3/nucleo/{so.h,so.c,processos.c,escalonador.c,chamadas.c,console.c,tempo.c,disco.c,quadros.c,paginacao.c,ponte.asm,fim.asm}`, `t3/testes/testar.sh`.
- Modificar: `t3/Makefile` (configuração, núcleo, `rodar`, `testar`).

**Interfaces:** produz todo o contrato de `so.h` acima, menos métricas (Tarefa 4), substituição (Tarefa 7) e falta de página sob demanda (Tarefa 6). Nesta tarefa, as chamadas a `metricas_*` ainda não existem: não as escreva. A Tarefa 4 as acrescenta.

**Configuração no topo do Makefile** (escrita em `build/config.h` a cada build; o núcleo é sempre recompilado, para nunca rodar com a configuração errada):

```make
ESCALONADOR  ?= 2     # 1 = simples, 2 = round-robin, 3 = prioridade
QUANTUM      ?= 4     # em interrupções de relógio
INTERVALO    ?= 5000  # instruções entre interrupções de relógio
QUADROS      ?= 999   # máximo de quadros para processos (999 = todos)
SUBSTITUICAO ?= lru   # fifo ou lru (Parte III)
PROGRAMA     ?= init  # primeiro processo
ENTRADA      ?= -e 300000:ola -e 900000:mundo -e 2000000:fim
```

`config.h` traz `#define SUBSTITUICAO_FIFO 1`, `#define SUBSTITUICAO_LRU 2`, `#define SUBSTITUICAO <1|2>` e `#define PRIMEIRO_PROGRAMA PROG_<PROGRAMA em maiúsculas>`.

Núcleo: `mcc -Ibuild -Inucleo nucleo/X.c -o build/nucleo/X.asm` para cada `.c`. Montagem: `montador ../bios_mancha/src/bios.asm nucleo/ponte.asm build/nucleo/*.asm nucleo/fim.asm -o build/so.mob`, com `fim.asm` por último. `rodar`: `build/executor -n 20000000 -D build/disco.img build/so.mob $(ENTRADA)`. `testar`: `sh testes/testar.sh`.

**Comportamento de cada arquivo:**
- `ponte.asm`: parte de `so3/src/ponte.asm`, com as mesmas entradas e funções. Acrescente comentários de bloco explicando cada uma para quem nunca viu assembly do Mancha.
- `so.c`: `so_trata_interrupcao` segue o roteiro de 5 passos, um passo por linha, cada um com comentário:
  1. `salva_contexto(quadro)`: se `indice_atual() >= 0`, copia o quadro para `processo->quadro`;
  2. trata a interrupção (chamada, relógio, console ou exceção);
  3. `trata_pendencias()`;
  4. se `sistema_terminou()`: imprime `[SO] fim do sistema` e chama `para()`;
  5. `escalona()` e `restaura_contexto(quadro)`: copia o quadro do processo escolhido, ou o do laço ocioso, que roda com `sr = 0xA000`.

  **Sempre copiar nos dois sentidos**, sem otimização. Exceção com `SR_S` ligado no quadro (núcleo ou laço ocioso) vira PÂNICO. Exceção de processo imprime a mensagem `morto:` e chama `mata_processo`. `so_inicia` configura o relógio (portas 0x22/0x23 = INTERVALO, porta 0x30 = 5), imprime a linha `iniciando`, chama `quadros_inicia`, cria `PRIMEIRO_PROGRAMA` (se falhar: `[SO] PANICO: nao foi possivel criar o primeiro processo` e `para()`), escalona e restaura.
- `processos.c`: o pid começa em 1 e só cresce; o índice na tabela é reaproveitado. `cria_processo` acha um índice livre, chama `cria_memoria_do_processo` e monta o quadro inicial: `ip=0`, `sp=0xFFFE`, `sr=SR_P`, `quadro[Q_PT] = endereço da tabela`, `prio=500`. Depois chama `torna_pronto` e imprime `cria pid`. `mata_processo` tira o processo da fila, libera a memória, imprime `fim pid` (faltas = 0 até a Tarefa 4), desbloqueia com resultado 0 quem esperava esse pid e, se o pid for 1, marca o fim do sistema.
- `escalonador.c`: a fila de prontos é uma lista encadeada pelo campo `proximo`. Os três `escolhe` ficam em `#if ESCALONADOR == n`, com as regras do T2 (ver `so3/src/so.c`, funções `escolhe`, `escalona`, `trata_relogio`, `tira_da_cpu`). `processo_perdeu_cpu` recalcula `prio = (prio + t_exec*1000/QUANTUM) / 2` só quando `ESCALONADOR == 3`. `escalonador_relogio` decrementa o quantum e, quando ele chega a 0 e há alguém na fila, preempta.
- `chamadas.c`: as 5 chamadas leem os argumentos e escrevem o resultado em `processo_no_indice(indice_atual())->quadro`. E/S sempre bloqueante (o modo sem bloqueio do T2 sai). `SO_ESPERA_PROC` devolve -1 para pid inexistente ou para o próprio pid. `trata_pendencias` percorre os bloqueados por leitura ou escrita e completa o que puder.
- `console.c`: buffer de entrada circular de 32 caracteres (lógica de `console_drena`/`console_retira` em `so3`) e as funções de impressão.
- `tempo.c`: copiar a lógica de `t32_*`, `le_agora` e `tique_relogio` de `so3/src/so.c`, renomeando para `tempo_agora`, `tempo_tique` e `tempo_nova_interrupcao`, e explicando num comentário por que existe o "adiantado".
- `disco.c`: único arquivo que inclui `tabela_disco.h`. Setor linear `s` → face `s/720`, trilha `(s/18)%40`, setor `s%18`.
- `quadros.c`: `struct info_quadro { int uso; int dono; int pagina; }` e um vetor indexado pelo número do quadro físico (`MAX_QUADROS 128`). O primeiro quadro livre é o seguinte a `fim_nucleo()`; o último é `103` (0xD000 em diante são as pilhas da BIOS), limitado a `QUADROS` quadros. Imprime a linha `memoria`. `pega_quadro` procura o primeiro `QUADRO_LIVRE`, sem vítima por enquanto.
- `paginacao.c`, Parte I: `cria_memoria_do_processo` pega a tabela (e zera), a pilha (zera, entrada `ENTRADA_DADOS+PAGINA_PILHA`), os dados (lidos do disco, entradas `ENTRADA_DADOS+PAGINA_INICIO_DADOS+k`, `TIPO_LEITURA_ESCRITA`) e **todas** as páginas de código (lidas do disco, `mapeia_codigo`). `mapeia_codigo(i, pag, q)` grava `TIPO_SO_LEITURA | q` na entrada `pag` **e** na `ENTRADA_DADOS + pag`: o espelho faz a escrita no código dar a interrupção 1. Se faltar quadro, devolve tudo e retorna -1. `trata_falta_de_pagina` retorna 0 nesta tarefa: toda falta é erro.

- [ ] **Passo 1: escrever `testes/testar.sh` com o primeiro cenário.** Estrutura: uma função `cenario <nome> "<parâmetros do make>" <regex>...` roda `make -s rodar <parâmetros> > build/testes/<nome>.txt 2>&1` e procura cada regex com `grep -E`. Imprime `OK   <nome>` ou `FALHOU <nome>: faltou /<regex>/ (veja build/testes/<nome>.txt)`. No fim imprime o total e sai com código 1 se algo falhou. Cada cenário tem um comentário dizendo o que prova.

```sh
# um processo sozinho: cria, escreve pela chamada de sistema, termina
cenario ola "PROGRAMA=ola" \
    '\[SO\] cria pid 1 \(ola\)' \
    '\[SO\] fim pid 1 \(ola\)' \
    '\[SO\] fim do sistema'
```

- [ ] **Passo 2: rodar e ver falhar.** Rodar: `cd t3 && make testar`. Esperado: `FALHOU ola` (ainda não há núcleo).
- [ ] **Passo 3: escrever o núcleo** conforme o comportamento acima.
- [ ] **Passo 4: acrescentar o cenário `init`** e rodar os dois:

```sh
# o cenário do T2: vários processos, bloqueio na leitura, espera e morte
cenario init "" \
    '\[SO\] pid 6 \(invasor\) morto: instrucao privilegiada \(int 2\)' \
    '\[SO\] fim pid 3 \(eco\)' \
    '\[SO\] fim pid 5 \(eterno\)' \
    '\[SO\] fim pid 7 \(ola\)' \
    '\[SO\] fim pid 1 \(init\)'
cenario init_prioridade "ESCALONADOR=3" '\[SO\] fim pid 1 \(init\)'
cenario init_simples    "ESCALONADOR=1" '\[SO\] fim pid 1 \(init\)'
```

  Rodar: `make testar`. Esperado: 4 OK. Se travar até o limite de 20 milhões de instruções, a pista está em `build/testes/<nome>.txt`.
- [ ] **Passo 5: conferir o intervalo do relógio.** O `executor` imprime no stderr `maior trecho continuo no nucleo: N`. Esperado: N < 5000 (INTERVALO). Se não for, reporte em vez de aumentar o intervalo escondido.
- [ ] **Passo 6: aulas.** Atualizar `01-como-rodar.md` (make rodar, make testar, como ler `build/testes/*.txt`), `02-visao-geral.md` (resumo do hardware, mapa de `nucleo/` com uma linha por arquivo, diagrama dos 5 passos de `so_trata_interrupcao` saindo do `ponte.asm`), `03-processos.md` (diagrama de estados LIVRE→PRONTO→EXECUTANDO→BLOQUEADO, fila de prontos, as 5 chamadas) e `04-paginacao.md` (diagrama endereço virtual → entrada da tabela → quadro físico; o que `cria_memoria_do_processo` monta, com o mapa de memória virtual 0x0000/0x8000/0xFE00), mais 1 a 3 perguntas em `07-perguntas.md`. Conferir `wc -l aulas/*.md | tail -1` ≤ 400.
- [ ] **Passo 7: commit** com a mensagem "T3: núcleo legível com processos isolados por paginação (Parte I)".

---

### Task 4 (Tarefa 4): métricas do T2 + faltas por processo

**Arquivos:**
- Criar: `t3/nucleo/metricas.c`.
- Modificar: `processos.c` (chamar `metricas_novo_processo`, `metricas_muda_estado`, `metricas_terminou`; a linha `fim pid` usa `metricas_faltas`), `escalonador.c` (`metricas_preempcao`), `so.c` (`metricas_interrupcao`, `metricas_cpu_ociosa` em `restaura_contexto`, `imprime_metricas` antes do `para`), `testes/testar.sh`.

**Interfaces:** consome `tempo_agora`, `t32_*` e as funções `k_*`. Os registros (máximo 24) ficam em `metricas.c` e sobrevivem à morte do processo. Cada registro guarda pid, programa, criação, término, preempções, faltas, `entradas[4]`, `tempo[4]`, o instante da última mudança de estado, a soma e a contagem das respostas e o instante do último desbloqueio. O tempo de resposta é medido de BLOQUEADO→PRONTO até PRONTO→EXECUTANDO. `metricas_novo_processo` devolve -1 se os 24 registros acabaram, e então `cria_processo` falha (devolve -1), como no T2.

**Formato** (as linhas que os testes leem estão marcadas com `*`):

```
================ METRICAS DO SO ================
escalonador: <nome>, quantum <Q> x <I> instr
substituicao: <FIFO|LRU>, <N> quadros para processos
processos criados: <n>                                   *
tempo total:       <t> instr                             *
tempo ocioso:      <t> instr
preempcoes:        <n>
faltas de pagina:  <n>                                   *
substituicoes:     <n>                                   *
quadros em uso no fim: <n>                               *
interrupcoes: (uma linha por tipo com contagem > 0: nome_interrupcao e contagem)
pid programa  retorno preemp faltas resp.media (n)
<uma linha por processo>
pid programa pron bloq exec     pronto  bloqueado   executando
<uma linha por processo>
================================================
```

- [ ] **Passo 1: acrescentar ao cenário `init`** as regex `'processos criados: +7'`, `'tempo total: +[0-9]+ instr'` e `'quadros em uso no fim: +0'`. Rodar `make testar` e ver `init` falhar.
- [ ] **Passo 2: escrever `metricas.c` e as chamadas** nos outros arquivos.
- [ ] **Passo 3: rodar** `make testar`. Esperado: tudo OK. Comparar a olho `build/testes/init.txt` com `t2/resultados/rr-q4.txt`: as mesmas colunas e a mesma ordem de grandeza nos tempos.
- [ ] **Passo 4: aulas.** Atualizar `03-processos.md`: uma seção curta "métricas" (o que cada número significa e como o tempo é medido em instruções), mais 1 a 3 perguntas em `07-perguntas.md`. Conferir `wc -l aulas/*.md | tail -1` ≤ 400.
- [ ] **Passo 5: commit** com a mensagem "T3: métricas do T2 e faltas de página por processo".

---

### Task 5 (Tarefa 5): verificar a proteção e vários processos do mesmo programa (Parte I)

**Arquivos:**
- Modificar: `t3/testes/testar.sh` (e o núcleo, se algum cenário revelar um defeito).

- [ ] **Passo 1: acrescentar os cenários:**

```sh
# escrita no código -> int 1; salto e pilha fora do mapa -> int 5; a máquina continua
cenario protecao "PROGRAMA=protecao" \
    '\[SO\] pid 2 \(vetor\) morto: escrita proibida \(int 1\)' \
    '\[SO\] pid 3 \(autocod\) morto: escrita proibida \(int 1\)' \
    '\[SO\] pid 4 \(salto\) morto: pagina ausente \(int 5\)' \
    '\[SO\] pid 5 \(pilha\) morto: pagina ausente \(int 5\)' \
    '\[SO\] fim pid 6 \(gemeo\)' '\[SO\] fim pid 7 \(gemeo\)' \
    '\[SO\] fim pid 1 \(protecao\)' 'quadros em uso no fim: +0'
# o mesmo binário vira 7 processos ao mesmo tempo (limite da tabela)
cenario varios "PROGRAMA=varios" \
    '\[SO\] fim pid 8 \(gemeo\)' '\[SO\] fim pid 1 \(varios\)' 'quadros em uso no fim: +0'
# memória acaba antes da tabela: SO_CRIA_PROC devolve -1 sem vazar quadros
cenario varios_poucos_quadros "PROGRAMA=varios QUADROS=14" \
    '\[SO\] fim pid 1 \(varios\)' 'quadros em uso no fim: +0'
```

  Em `varios_poucos_quadros`, ajuste `QUADROS` para o menor valor em que o `varios` e pelo menos 2 gemeos cabem, mas um 8º processo não. Assim o caminho "sem quadro na criação" é exercitado; confira na saída que a última criação devolveu -1.
- [ ] **Passo 2: rodar** `make testar`. Esperado: tudo OK. Se algo falhar, corrija o núcleo e explique a causa na mensagem do commit.
- [ ] **Passo 3: aulas.** Atualizar `04-paginacao.md`: seção "proteção" (por que escrever no código dá int 1 e sair do mapa dá int 5, com o espelho do código na metade de dados) e "mesmo programa, vários processos", mais 1 a 3 perguntas em `07-perguntas.md`. Conferir `wc -l aulas/*.md | tail -1` ≤ 400.
- [ ] **Passo 4: commit** com a mensagem "T3: testes de proteção e de vários processos do mesmo programa".

---

### Task 6 (Tarefa 6): código carregado sob demanda (Parte II)

**Arquivos:**
- Modificar: `t3/nucleo/paginacao.c` (`cria_memoria_do_processo` deixa de carregar código; `trata_falta_de_pagina` de verdade), `t3/nucleo/so.c` (exceção 5: tenta `trata_falta_de_pagina` antes de matar), `t3/testes/testar.sh`.

**`trata_falta_de_pagina(i)`**, em perguntas na ordem, cada uma com um comentário:
1. `pagina = ip / 512` (o `ip` salvo é o endereço que faltou numa busca de instrução);
2. `pagina >= PAGINA_INICIO_DADOS` → 0 (salto para a área de dados);
3. `pagina >= paginas_de_codigo(prog)` → 0 (fora do programa);
4. entrada `pagina` já presente → 0 (a falta foi num acesso a **dados**, cujo endereço a CPU não guarda);
5. `q = pega_quadro(i, QUADRO_CODIGO, pagina)`, `le_pagina_de_codigo`, `mapeia_codigo`, `metricas_falta`;
6. se `ip % 512 == 0` e `pagina_comeca_no_meio(prog, pagina)`: `ip = ip - 2` (a instrução começou na página anterior; reexecuta inteira);
7. → 1.

- [ ] **Passo 1: acrescentar o cenário:**

```sh
# código chega página a página: cada processo tem pelo menos 1 falta
cenario demanda "" \
    '\[SO\] fim pid 2 \(calc\), [1-9][0-9]* faltas de pagina' \
    '\[SO\] fim pid 1 \(init\), [1-9][0-9]* faltas de pagina' \
    'faltas de pagina: +[1-9]'
```

  Rodar `make testar` e ver `demanda` falhar (faltas = 0 com carga completa).
- [ ] **Passo 2: implementar.**
- [ ] **Passo 3: rodar** `make testar`. Esperado: tudo OK, inclusive `protecao` (Foco de revisão 3).
- [ ] **Passo 4: aulas.** Atualizar `05-falta-de-pagina.md`: fluxograma das 7 perguntas de `trata_falta_de_pagina`, por que só código (a CPU não guarda o endereço de dados) e o caso da instrução que cruza a página, mais 1 a 3 perguntas em `07-perguntas.md`. Conferir `wc -l aulas/*.md | tail -1` ≤ 400.
- [ ] **Passo 5: commit** com a mensagem "T3: carga do código sob demanda (Parte II)".

---

### Task 7 (Tarefa 7): substituição de páginas FIFO e LRU (Parte III)

**Arquivos:**
- Modificar: `t3/nucleo/quadros.c` (vítima, fila FIFO, idade do LRU, limite QUADROS), `t3/nucleo/so.c` (relógio chama `envelhece_quadros` quando `SUBSTITUICAO == SUBSTITUICAO_LRU`), `t3/testes/testar.sh`, `t3/Makefile` (`grande` no fim de `PROGRAMAS`).
- Criar: `t3/programas/grande.c`.

**Interfaces:**
- `struct info_quadro` ganha `int idade;` (0 a 255). A fila FIFO é `int fila_fifo[MAX_QUADROS]` com `int tamanho_fifo`: entra no fim quando um quadro vira `QUADRO_CODIGO`, sai de onde estiver quando o quadro é devolvido (desloca o resto), e a vítima é a cabeça.
- `pega_quadro`: se não há quadro livre, `v = escolhe_vitima()`. Se `v < 0` → -1. Senão: `desmapeia_codigo(dono de v, página de v)`, `metricas_substituicao()`, tira `v` da fila e o reaproveita. Um quadro novo de código começa com `idade = 128`.
- `escolhe_vitima`: só quadros `QUADRO_CODIGO`. FIFO = cabeça da fila; LRU = menor idade (empate: o de menor número).
- `envelhece_quadros`: para cada quadro de código, `idade = idade / 2`; se `pagina_foi_acessada(dono, pagina)`, `idade = idade + 128`.
- `desmapeia_codigo` zera as duas entradas (código e espelho). Páginas de código nunca são modificadas, então nada volta ao disco. Explique isso num comentário (e por que dados nunca são vítimas: a CPU não diz qual endereço de dados faltou).

**`grande.c`:** programa com cerca de 8 funções `parte1`…`parte8` de mais ou menos uma página de código cada (contas repetidas; macros do pré-processador do mcc podem gerar os corpos) e um `main` que, por várias rodadas, chama `parte1` entre cada uma das outras (`parte1, parte2, parte1, parte3, …`). Ele imprime `grande: rodada N` de vez em quando e termina sozinho. A página quente (`parte1`) é o que faz o LRU ganhar do FIFO. Confira no `make disco` que ele tem pelo menos 8 páginas de código.

- [ ] **Passo 1: escrever `grande.c` e os cenários.** `Q` = o menor valor em que o grande termina com LRU, medido no passo 3; comece com `Q = 3 + 4` (tabela, dados, pilha + 4 de código).

```sh
# poucos quadros: as páginas de código se revezam e o processo termina
cenario grande_fifo "PROGRAMA=grande SUBSTITUICAO=fifo QUADROS=Q" \
    '\[SO\] fim pid 1 \(grande\)' 'substituicoes: +[1-9]'
cenario grande_lru  "PROGRAMA=grande SUBSTITUICAO=lru QUADROS=Q" \
    '\[SO\] fim pid 1 \(grande\)' 'substituicoes: +[1-9]'
# processos morrem segurando páginas na fila do FIFO (Foco de revisão 2)
cenario protecao_fifo "PROGRAMA=protecao SUBSTITUICAO=fifo QUADROS=10" \
    '\[SO\] fim pid 1 \(protecao\)' 'quadros em uso no fim: +0'
# QUADROS maior que a memória é limitado ao que existe (Foco 4)
cenario init_quadros_demais "QUADROS=999" '\[SO\] memoria: [0-9]+ quadros' '\[SO\] fim pid 1 \(init\)'
# nem o primeiro processo cabe (Foco 5)
cenario sem_memoria "QUADROS=2" 'PANICO: nao foi possivel criar o primeiro processo'
```

- [ ] **Passo 2: rodar** `make testar`. Esperado: `grande_*` e `protecao_fifo` falham (sem vítima, a criação ou a falta não acha quadro).
- [ ] **Passo 3: implementar e ajustar `Q`.** Rodar `make testar`. Esperado: tudo OK. Conferir no stderr do executor que o maior trecho no núcleo continua < INTERVALO com LRU. O envelhecimento roda a cada tique; se passar do intervalo, reporte.
- [ ] **Passo 4: aulas.** Atualizar `06-substituicao.md`: o que é vítima, diagrama da fila FIFO, exemplo de 4 tiques do envelhecimento do LRU, por que nada volta ao disco, mais 1 a 3 perguntas em `07-perguntas.md`. Conferir `wc -l aulas/*.md | tail -1` ≤ 400.
- [ ] **Passo 5: commit** com a mensagem "T3: substituição de páginas FIFO e LRU (Parte III)".

---

### Task 8 (Tarefa 8): relatório, README do t3 e limpeza

**Arquivos:**
- Criar: `t3/relatorio.sh`, `t3/resultados/{escalonadores.txt,paginacao.txt}`, `t3/README.md`, alvos `tela` e `relatorio` no Makefile.
- Remover: `so3/` (`git rm -r`), alvo `so3` do Makefile da raiz.
- Modificar: `CLAUDE.md` (estado: T3 em `t3/`, Partes I–III prontas, comandos novos).

**`relatorio.sh`:**
- Tabela 1 (`escalonadores.txt`): `PROGRAMA=init` com ESCALONADOR 1, 2, 3 × QUANTUM 1, 4, 16. Colunas: tempo total, tempo ocioso, preempções, faltas.
- Tabela 2 (`paginacao.txt`): `PROGRAMA=grande`, SUBSTITUICAO fifo e lru × QUADROS de 30 descendo até 3. Colunas: faltas, substituições, tempo total e `sim`/`nao` para "terminou" (`nao` quando o executor bate no limite de instruções ou aparece PANICO). No fim, uma linha por algoritmo com o menor QUADROS que terminou.
- Os números saem das linhas `*` das métricas com `grep`/`awk` simples, uma função por coluna.

**`t3/README.md`**, curto, nesta ordem: o que é (2 linhas); como rodar (`make ajuda`, `make rodar`, `make tela`, `make testar`, `make relatorio`); tabela de parâmetros; mapa `nucleo/` com uma linha por arquivo; o caminho de uma interrupção (os 5 passos); o caminho de uma falta de página (as 7 perguntas da Tarefa 6); resumo dos resultados de `paginacao.txt` (FIFO × LRU e o mínimo de quadros) em 3 a 5 linhas.

- [ ] **Passo 1: escrever `relatorio.sh`** e rodar `make relatorio`. Esperado: os dois arquivos em `resultados/`, a tabela 2 com pelo menos um `nao` nos menores limites e LRU com faltas menores ou iguais às do FIFO na maioria das linhas. Se o LRU não ganhar, registre isso no README como resultado, sem forçar.
- [ ] **Passo 2: escrever o README e o alvo `tela`** (`../simulador_completo/bin/simulador build/so.mob -D build/disco.img`). Verificar o alvo `tela` a olho: abre a interface.
- [ ] **Passo 3: apagar `so3/`**, ajustar o Makefile da raiz e o `CLAUDE.md`. Rodar `make -C t3 limpar && make -C t3 testar`. Esperado: tudo OK a partir do zero.
- [ ] **Passo 4: aulas.** Atualizar `06-substituicao.md` (tabela resumida dos resultados e o mínimo de quadros) e revisão final de todas as aulas: total ≤ 400 linhas, nenhum "Ainda não escrita" sobrando, `arquivo:linha` conferidos contra o código final, mais 1 a 3 perguntas em `07-perguntas.md`. Conferir `wc -l aulas/*.md | tail -1` ≤ 400.
- [ ] **Passo 5: commit** com a mensagem "T3: relatório FIFO x LRU, README e remoção do so3 antigo".
