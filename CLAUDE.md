# CLAUDE.md — Trabalhos de SO sobre o processador Mancha

Disciplina ELC1080 (Sistemas Operacionais "A", UFSM, 2026/2, prof. João Vicente Lima).
Alunos: Inácio Buemo e Kaio Fernandes. **Tudo em português**: código, comentários,
mensagens de commit, conversa. Enunciados em `enunciados/t1.pdf`, `t2.pdf`, `t3.pdf`;
manual da CPU em `enunciados/mancha.pdf` (seção 8 = paginação).

## Mapa do repositório

| Pasta | O que é | Mexer? |
|---|---|---|
| `simulador_completo/` | CPU (`src/cpu.c`, MMU em `traduz`), dispositivos (`src/dispositivos.h`), `montador`, `mob2bin`, simulador com curses | Só ler (o original não deve ser alterado; exceção histórica: bug de `cpu_interrompe` já corrigido) |
| `compilador_c/` | `mcc`, compilador de um **subconjunto** de C → asm Mancha. `rt/biblioteca.asm`, `inc/mancha.h` | Raramente |
| `bios_mancha/` | Firmware: `src/bios.asm` (vetor, drivers, `trap 7` + `tabela_syscalls`) e exemplos (`multitarefa_c`, `paginacao_usuario*`, `paginacao_disco*`). `README.md` é a referência técnica principal | Só ler |
| `t1/` | **T1** (gera_aleatorio, mede_execucao, le_relogio, teste_aleatorio) + README + Makefile | Concluído |
| `t2/` | **T2** (antes `so/`): mini SO (processos, 3 escalonadores, bloqueio, métricas). `t2/README.md` documenta arquitetura e decisões | Concluído, congelado |
| `t3/` | **T3** legível: Partes I, II e III prontas (plano em `.claude/plano-t3.md`). `t3/README.md` é a referência | Sim |
| `enunciados/` | PDFs dos trabalhos e `mancha.pdf` | — |
| `aulas/` | material de estudo do usuário, **ignorado pelo git**, máx. 400 linhas; exercícios com `aulas/corrigir.sh` | Sim |

Tudo o que o `make` gera (`bin/`, `build/`, `*.mob`, `*.bin`, `*.img` e os `.asm` que o mcc
gera a partir de um `.c`) está no `.gitignore`: num clone novo, rode `make` na raiz.
Também ignorados: `aulas/`, `.claude/` (agentes programador/revisor/professor e o plano
antigo `plano-t3.md`).

## Os enunciados em resumo

- **T1**: familiarização. Programa asm que gera número aleatório (entregue).
- **T2**: SO com 5 chamadas (`SO_LE`, `SO_ESCREVE`, `SO_CRIA_PROC`, `SO_MATA_PROC`,
  `SO_ESPERA_PROC`; nº em r0, args r1–r4, `trap 7`, retorno em r0).
  Parte I tabela de processos/pid≠entrada; Parte II bloqueio por E/S e espera;
  Parte III round-robin com quantum + escalonador por prioridade
  `prio = (prio + t_exec/t_quantum)/2` (inicial 0,5; menor = mais prioritário) e
  métricas impressas quando o init morre (tempos em instruções).
- **T3**: paginação.
  - Parte I: programas montados sozinhos a partir do endereço virtual 0, guardados no
    disco; `SO_CRIA_PROC` cria tabela de páginas, aloca quadros, carrega; gerenciador
    de quadros livres; handler próprio da interrupção 5; verificar proteção
    (escrita em código → int 1; fora do mapeado → int 5 → mata processo) e vários
    processos do mesmo binário.
  - Parte II: carga **sob demanda só do código** (falta de dados não tem endereço
    recuperável). Falta de código: endereço = `ip` salvo.
  - Parte III: substituição de páginas **FIFO e LRU (envelhecimento** com bit de
    acesso, contador deslocado a cada tique); tipo 3 (modificada) volta ao disco via
    `bios_disco_escreve_setor`; marcar ausente na tabela do processo *dono*; faltas por
    processo; limitar artificialmente os quadros e comparar faltas/tempo, achar o
    mínimo; relatório FIFO × LRU.

## Estado atual do T3 (dez/2026)

- Partes I, II e III implementadas em `t3/`, 8 cenários em `make testar`, relatório em
  `t3/resultados/`. O T3 antigo (`so3/`) foi removido do git (está no histórico).
- Decisões que diferem do enunciado ao pé da letra (explicadas no código e nas aulas):
  só páginas de **código** são vítimas e nada volta ao disco (código é só leitura; dados
  não podem ser recarregados porque a CPU não guarda o endereço de dados que faltou);
  `INTERVALO` padrão 10000 (o núcleo legível passa de 5000 instruções seguidas).

## Fatos do hardware que sempre importam

- Vetor de interrupções nos 128 primeiros bytes: 16 quadros de `{ip, sp, cs, ds}`.
  Entrada 5 (`ip` no endereço físico 40) é sobrescrita pelo SO.
- Interrupções: 0 boot, 1 violação (escrita em página só-leitura), 2 privilegiada,
  3 div/0, 4 ilegal, 5 página ausente, 7 syscall, 8 console, 9 disco, 10 relógio.
- `sr`: S (supervisor), I (E/S permitida), D (interrupções desabilitadas), P (paginação).
  Processo de usuário: `S=0, I=0, P=1`. Toda interrupção liga S, I, D.
- Quadro de 16 palavras salvo na pilha (ordem em `bios_mancha/README.md`); em `so.c`:
  `Q_R0=0, Q_R1=1, Q_SP=6, Q_IP=7, Q_SR=8, Q_PT=12` (s4 = pt).
- Página = 512 bytes; endereço virtual 16 bits = 7 bits página + 9 deslocamento.
  Tabela de 256 entradas: 0–127 código (busca de instrução), 128–255 dados.
  Entrada = `(tipo<<14)|(acesso<<13)|quadro`; tipo 0 ausente, 1 só leitura,
  2 RW limpa, 3 RW modificada.
- `pilha_sistema` é reaproveitada por toda interrupção: nada que deva sobreviver a um
  `rete` mora lá; o núcleo do t3 roda nessa mesma pilha, abaixo do quadro (`ponte.asm`,
  `_so_entrada_comum`), por isso nunca liga interrupções.
- Disco: `bios_disco_le_setor` síncrono; setor linear `lin` → face `lin/720`,
  trilha `(lin/18)%40`, setor `lin%18`.
- Relógio portas 0x20–0x23 (contador/limite), controlador de interrupções 0x30.
  Tempos medidos em instruções.

## Arquitetura do `t3/`

- `nucleo/so.h`: o índice — constantes, structs e o protótipo de **toda** função, por
  arquivo. O mcc não tem `extern`: cada global é privada do seu arquivo (e o nome tem de
  ser único no programa inteiro, senão a montagem quebra); os arquivos conversam só por
  funções.
- `nucleo/so.c`: `so_trata_interrupcao(irq, quadro)` em 5 passos: `salva_contexto` →
  trata (relógio/chamada/console/`trata_excecao`) → `trata_pendencias` → fim do sistema
  (`imprime_metricas`) → `escalona` + `restaura_contexto`. O contexto é copiado nos dois
  sentidos a toda interrupção; sem processo, roda `so_ocioso` (sr=0xA000).
- `processos.c` (tabela de 8, pid de série, `muda_estado` avisa as métricas),
  `escalonador.c` (fila via `proximo`; `#if ESCALONADOR`), `chamadas.c` (5 chamadas; E/S
  na hora se o dispositivo está pronto, senão bloqueia), `metricas.c` (24 registros que sobrevivem à morte), `console.c`,
  `tempo.c` (`struct t32` = a*10000+b; `ja_adiantado` trata o relógio que zera com o
  núcleo rodando).
- `paginacao.c`: `cria_memoria_do_processo` (tabela, pilha na página 127, dados do disco;
  código ausente), `mapeia_codigo` (entrada pag + espelho 128+pag, só leitura),
  `libera_memoria_do_processo` (percorre a tabela), `trata_falta_de_pagina` (7 perguntas;
  `ip-2` se a página "começa no meio").
- `quadros.c`: info por quadro {uso, dono, pagina, idade}; livres numa pilha; `fila_codigo`
  (quadros de código em ordem de chegada; a fila tem sempre só quadros de código;
  `arruma_fila_de_codigo` tira os devolvidos ao liberar); vítima FIFO = cabeça, LRU = menor idade; `envelhece_quadros`
  a cada tique; página nova entra com idade 255. Quadros alcançáveis: do fim do núcleo
  (`fim.asm`) até 103 (0xD000 = pilhas da BIOS), limitados por `QUADROS`.
- `disco.c` + `build/tabela_disco.h` (gerada por `ferramentas/gera_disco.c`): setores de
  código e de dados de cada programa, nome, lista `meio_programa/meio_pagina`.
- `ponte.asm`: `_kernel_inicio` (vetor, `tabela_syscalls`, `retomada_escalonador`),
  pontos de entrada, portas, `copia_quadro`, `zera_quadro`, `disco_le`, `para`,
  `so_ocioso`. Convenções: BIOS (args em r0..r3) e mcc (pilha, `_f_<nome>`).
- `programas/` (só 5): `init gemeo escreve_no_codigo fora_da_memoria grande`
  (o `init` mostra int 1, int 5 e dois `gemeo`; o `grande` é o da paginação); `base/` tem `entrada.asm` (palavra 4 = fim do código, 6 =
  fim dos dados), `inicio_dados.asm` (`.org 0x8000`), `fim.asm`, `so.h`,
  `biblioteca_usuario.c`, `runtime_so.asm`. Código e dados nunca dividem página.
- `testes/testar.sh`: `cenario <nome> "<params>" <regex>...` (regex com prefixo `!`: esse texto NÃO pode aparecer); também falha se o maior
  trecho do núcleo ≥ INTERVALO. Saídas em `build/testes/<nome>.txt`.

### Adicionar um programa de usuário
1. Criar `programas/<nome>.c` (`#include "biblioteca_usuario.c"`, `int main(void)`).
2. Pôr o nome no **fim** de `PROGRAMAS` no `t3/Makefile` (a posição vira `PROG_<NOME>` em
   `build/programas.h`, gerado).

## Build e execução (dentro de `t3/`)

```sh
make                                  # ajuda: comandos e parâmetros
make rodar                            # roda sem interface (executor)
make rodar ESCALONADOR=3 QUANTUM=2 PROGRAMA=grande QUADROS=10 SUBSTITUICAO=fifo
make tela                             # simulador com interface
make testar                           # 8 cenários
make relatorio                        # resultados/paginacao.txt (grande, FIFO x LRU)
```
Cada configuração compila em `build/nucleo/e<E>-q<Q>-i<I>-f<QUADROS>-<subst>-<prog>/`.
Intermediários dos programas em `build/programas/`. O make do macOS compara horários com
resolução de 1 s: ao trocar um arquivo e recompilar no mesmo segundo, use `make -B`.
Se mexer em `compilador_c` ou `simulador_completo`, recompilar com `make` nessas pastas.

## Armadilhas do mcc (C restrito)

- Só `int` (16 bits com sinal), `char` (sem sinal), ponteiros, arrays, structs.
  Sem `unsigned`/`long`/`short`/`float`, sem `enum`/`union`, sem struct por valor.
  `>>` é sempre lógico no mcc (bom para `ip >> 9` quando ip ≥ 0x8000). Atribuição de
  struct (`*t = u;`) funciona (copia byte a byte).
- Sem `switch`/`case` nem `goto` (usar `if`/`else if`). Inicializador de global só
  constante; array `char[]` precisa do tamanho explícito. (Declaração no meio do bloco
  e `for (int i...)` são aceitos, mas o código do projeto declara tudo no início.)
- Tempos de 32 bits usam `struct t32` com `t32_soma`/`t32_sub`/`t32_div`.
- Sem `printf` no núcleo: usar `k_puts`, `k_int`, `k_hex`, `k_putc`.
- O mcc não otimiza: núcleo é caro (30–60% das instruções; ~46 instruções por volta
  de laço que indexa vetor de struct). `INTERVALO` precisa ser maior que o maior trecho
  do núcleo (o `executor` mostra; `testar.sh` confere).
- O pré-processador não expande linha muito longa (várias macros grandes numa linha só
  dão erros estranhos): uma macro grande por linha.

## Como trabalhar com o usuário

- Explicar em português, ligando o código ao item do enunciado (ex.: "T3 Parte II,
  item da falta de código"). Quando o usuário disser "parte I/II/III", perguntar ou
  inferir se é do T2 ou T3 — por padrão é **T3**.
- Antes de afirmar que algo funciona, rodar `make` / `make rodar` / `make testar` e
  mostrar a saída relevante (linhas `[SO] ...`).
- Commits: em português, mensagens curtas no estilo "T3 etapa N: ..."; não commitar
  binários/asm gerados das outras pastas sem pedido.
