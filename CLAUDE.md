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
| `t3/` | **T3 legível** em construção (plano em `docs/plano-t3.md`, ledger em `.superpowers/sdd/plano-t3/progress.md`) | Sim |
| `so3/` | T3 antigo, só referência; apagado na Tarefa 8 do plano | Não |
| `enunciados/` | PDFs dos trabalhos e `mancha.pdf` | — |
| `aulas/` | material de estudo do usuário, **ignorado pelo git**, máx. ~400 linhas no total; atualizado a cada tarefa do plano | Sim |

Os arquivos `.asm` gerados e binários em `bios_mancha/exemplos/*`, `compilador_c/exemplos/*`
e `*/bin/` costumam aparecer modificados no `git status` só por recompilação — não são
mudanças reais; não commitar sem o usuário pedir.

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

- Partes I e II implementadas (commits "T3 etapa 5: paginação sob demanda do código",
  testes de proteção). Programa `varios` + alvo `make varios` em andamento (não commitado).
- **Parte III ainda não começou**: não há FIFO/LRU, nem escrita de volta ao disco,
  nem limite configurável de quadros, nem relatório de paginação.
  `aloca_quadro()` hoje simplesmente devolve -1 quando acaba.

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
  `rete` mora lá; o núcleo roda em `pilha_nucleo` (pegadinha documentada no README da BIOS).
- Disco: `bios_disco_le_setor` síncrono; setor linear `lin` → face `lin/720`,
  trilha `(lin/18)%40`, setor `lin%18`.
- Relógio portas 0x20–0x23 (contador/limite), controlador de interrupções 0x30.
  Tempos medidos em instruções.

## Arquitetura do `so3/`

- `src/so.c` (~1300 linhas, C do mcc): núcleo inteiro. Único ponto de entrada
  `so_trata_interrupcao(irq, quadro)`: salva contexto → trata → `trata_pendencias` →
  `escalona` → `despacha`. Contexto salvo "preguiçoso" (só copia ao trocar de processo;
  `regs` aponta o quadro vivo).
  - Processos: `struct processo tabela[MAX_PROC=8]`, `atual` (-1 = nenhum/ocioso),
    fila de prontos via `prox`, métricas em `registros[MAX_REG=24]` (sobrevivem à morte).
  - Memória: `monta_memoria` (tabela de páginas + dados do disco + pilha na entrada 255),
    `trata_falta` (carrega página de código, espelha em 128+pag como só leitura,
    corrige `ip-2` se a página começa no meio de instrução — `pagina_cruza`),
    `libera_memoria`, `trata_excecao` (mata processo ou PÂNICO se no núcleo).
  - Escalonadores escolhidos por `#if ESCALONADOR` (1 simples, 2 RR, 3 prioridade).
- `src/mem.c/.h`: gerenciador de quadros (pilha de livres). `MAX_QUADROS=128`:
  só os primeiros 64 KB são alcançáveis (ponteiros de 16 bits, núcleo sem paginação);
  `QUADRO_LIMITE=104` (0xD000, acima ficam as pilhas da BIOS). Os quadros livres
  começam em `fim_nucleo()` (`src/fim_nucleo.asm`, montado por último).
- `src/ponte.asm`: o que o C não faz — instala entradas no vetor/`tabela_syscalls`/
  `retomada_escalonador`, portas, `halt`, laço ocioso, `disco_le`, `zera_quadro`.
  Duas convenções: BIOS (args em r0..r3) e mcc (args na pilha, rótulos `_f_<nome>`).
- `src/so_chamadas.h`: números das chamadas e `PROG_*` (índice do programa no disco).
  **Duplicado** em `usuario/runtime_so.asm` — manter em sincronia.
- `usuario/`: programas de teste em C (`init`, `calc`, `eco`, `misto`, `eterno`,
  `invasor`, `ola`, `protecao`, `vetor`, `autocod`, `salto`, `pilha`, `gemeo`, `varios`)
  + `lib_usuario.c`, `so.h`, `runtime_so.asm`, `entrada.asm` (cabeçalho: endereço 4 =
  tamanho, 6 = início dos dados), `inicio_dados.asm`, `fim.asm`.
- `ferramentas/`: `gera_disco.sh` (gera `build/usuario/disco.img` e
  `programas_disco.h` com `prog_setor`, `prog_codigo`, `prog_dados`, `prog_dados_ini`,
  `pagina_cruza`...), `confere_disco.sh`, `cruza_paginas.c`, `executor.c`
  (simulador sem interface, para rodar e coletar saída).
- `tests/`: testes nativos (`mem.c`, `nucleo.c`) compilados com cc do host.
- `resultados/` + `relatorio.sh`: relatório de configurações (vindo do T2).

### Adicionar um programa de usuário
1. Criar `usuario/<nome>.c` (`#include "lib_usuario.c"`, `int main(void)`).
2. Acrescentar `PROG_<NOME>` em `src/so_chamadas.h` e atualizar `N_PROGRAMAS`.
3. Acrescentar o nome em `PROGRAMAS` no `Makefile` **na mesma ordem** (gera_disco confere).

## Build e execução (dentro de `so3/`)

```sh
make                                  # núcleo build/so.mob + disco + executor
make ESCALONADOR=3 QUANTUM=2 roda     # roda sem interface com outra config
make roda PRIMEIRO=protecao           # = make protecao  (primeiro processo ≠ init)
make varios
make testes                           # testes nativos + autoteste de memória no boot
make confere-disco
make relatorio
```
Cada configuração compila em `build/e<E>-q<Q>-i<I>-b<B>[-m][-<prog>]/`.
Para depurar, os intermediários ficam em `build/usuario/` (`.asm`, `.mob`, `.full`, `.bin`).
Se mexer em `compilador_c` ou `simulador_completo`, recompilar com `make` nessas pastas.

## Armadilhas do mcc (C restrito)

- Só `int` (16 bits com sinal), `char` (sem sinal), ponteiros, arrays, structs.
  Sem `unsigned`/`long`/`short`/`float`, sem `enum`/`union`, sem struct por valor.
  (Para o contador `unsigned` do LRU, usar `int` e tratar o bit 15 com cuidado:
  `>>` é sempre lógico no mcc.)
- Sem `switch`/`case` nem `goto` (usar `if`/`else if`). Inicializador de global só
  constante; array `char[]` precisa do tamanho explícito. (Declaração no meio do bloco
  e `for (int i...)` são aceitos, mas o código do projeto declara tudo no início.)
- Tempos de 32 bits usam `struct t32` com `t32_soma`/`t32_sub`/`t32_div`.
- Sem `printf` no núcleo: usar `k_puts`, `k_int`, `k_hex`, `k_putc`.
- O mcc não otimiza: núcleo é caro (30–60% das instruções). `INTERVALO` precisa ser
  maior que o maior trecho do núcleo.

## Como trabalhar com o usuário

- Explicar em português, ligando o código ao item do enunciado (ex.: "T3 Parte II,
  item da falta de código"). Quando o usuário disser "parte I/II/III", perguntar ou
  inferir se é do T2 ou T3 — por padrão é **T3**.
- Antes de afirmar que algo funciona, rodar `make` / `make roda` / `make testes` e
  mostrar a saída relevante (linhas `[SO] ...`).
- Commits: em português, mensagens curtas no estilo "T3 etapa N: ..."; não commitar
  binários/asm gerados das outras pastas sem pedido.
