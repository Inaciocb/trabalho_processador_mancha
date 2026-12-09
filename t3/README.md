# T3 — Sistema operacional com paginação (processador Mancha)

Mini SO do T2 (processos, 3 escalonadores, chamadas de sistema, métricas) com memória
virtual paginada: cada processo tem a sua tabela de páginas, o código chega do disco
sob demanda e, quando falta memória, páginas de código são substituídas (FIFO ou LRU).

## Como rodar

Tudo dentro desta pasta (`t3/`):

| Comando | O que faz |
| --- | --- |
| `make` ou `make ajuda` | lista os comandos e parâmetros |
| `make rodar` | compila o que mudou e roda o SO sem a tela; a saída vai para o terminal |
| `make tela` | roda no simulador com a interface (console, registradores, memória) |
| `make testar` | roda os cenários de `testes/testar.sh` e diz `OK`/`FALHOU` para cada um |
| `make relatorio` | gera `resultados/paginacao.txt` (`grande`, FIFO × LRU, cada vez menos quadros) |
| `make limpar` | apaga `build/` |

Parâmetros valem em qualquer comando, por exemplo `make rodar PROGRAMA=grande QUADROS=8`:

| Parâmetro | Padrão | Significado |
| --- | --- | --- |
| `ESCALONADOR` | 2 | 1 simples, 2 round-robin, 3 prioridade |
| `QUANTUM` | 4 | interrupções de relógio por quantum |
| `INTERVALO` | 10000 | instruções entre interrupções de relógio (tem de ser maior que o maior trecho do núcleo) |
| `QUADROS` | 999 | máximo de quadros físicos para os processos (999 = todos) |
| `SUBSTITUICAO` | lru | `fifo` ou `lru` |
| `PROGRAMA` | init | programa do primeiro processo: `init` ou `grande` |

Cada configuração compila numa pasta própria em `build/nucleo/`.

`make rodar` (o padrão) roda o `init`, que mostra a proteção (int 1 e int 5; com quadros
suficientes, só o culpado morre) e depois dois `gemeo` ao mesmo tempo, isolados.

As saídas dos dois `gemeo` saem misturadas caractere a caractere porque a console é
compartilhada (cada um escreve quando é a sua vez na CPU). Isso não é memória
compartilhada: cada um conta só até 5, na sua própria variável.

As chamadas de sistema do T2 (`SO_LE`, `SO_MATA_PROC` etc.) continuam no núcleo, mas o T3
não as testa mais (os testes delas ficaram no `t2/`).

## Os 5 programas de usuário

| Programa | O que faz | O que demonstra |
| --- | --- | --- |
| `init` | primeiro processo: cria `escreve_no_codigo` e `fora_da_memoria` (esperando cada um morrer), depois dois `gemeo`, espera e sai | roda os outros; sem teste de erro, só o fluxo |
| `gemeo` | conta de 1 a 5 numa variável global; roda em dois processos com o mesmo binário | vários processos ao mesmo tempo, isolados |
| `escreve_no_codigo` | tenta escrever no próprio código | proteção: int 1, só ele morre |
| `fora_da_memoria` | salta para um endereço fora do mapa | proteção: int 5, só ele morre |
| `grande` | 8 funções de ~1 página cada, com a `parte1` chamada o tempo todo | substituição FIFO × LRU, faltas e tempo conforme os quadros diminuem, mínimo de quadros |

## Onde está cada coisa

```
nucleo/so.h          o índice: constantes, structs e TODAS as funções, por arquivo
nucleo/ponte.asm     assembly: vetor de interrupções, portas, disco, primeiro rete
nucleo/so.c          so_trata_interrupcao: os 5 passos de toda interrupção
nucleo/processos.c   tabela de processos: criar, matar, bloquear, desbloquear
nucleo/escalonador.c fila de prontos e os escalonadores simples, round-robin e prioridade
nucleo/chamadas.c    as 5 chamadas de sistema e a E/S pendente
nucleo/paginacao.c   tabela de páginas de cada processo e a falta de página
nucleo/quadros.c     quadros físicos: livres, vítima FIFO/LRU, envelhecimento
nucleo/disco.c       onde cada programa está no disco
nucleo/metricas.c    números impressos quando o processo 1 morre
nucleo/console.c     o núcleo escrevendo números; buffer de entrada
nucleo/tempo.c       tempo em instruções (struct t32)
nucleo/fim.asm       marca onde o núcleo acaba (dali em diante, quadros livres)
programas/           programas de usuário; base/ tem o que todos usam
ferramentas/         gera_disco.c (monta o disco) e executor.c (roda sem a tela)
testes/testar.sh     os cenários de teste
```

Programa novo: crie `programas/<nome>.c` e ponha o nome no **fim** da lista
`PROGRAMAS` do `Makefile` (a posição vira o número `PROG_<NOME>`).

## O caminho de uma interrupção

A CPU salva os 16 registradores do processo (o "quadro") na pilha e pula para
`ponte.asm`, que chama `so_trata_interrupcao(irq, quadro)` em `so.c`:

1. **salva** o quadro na tabela de processos;
2. **trata**: relógio (tempo, quantum, envelhecimento do LRU), chamada de sistema,
   console ou erro do processo (falta de página resolvida, ou o processo morre);
3. **pendências**: termina leituras/escritas que esperavam a console;
4. se o processo 1 morreu: imprime as métricas e **encerra**;
5. **escolhe** quem roda e põe os registradores dele no quadro; o `rete` o retoma.

## O caminho de uma falta de página (`trata_falta_de_pagina`)

1. página = `ip` / 512 (a CPU guarda o `ip` da instrução que faltou);
2. página ≥ 64 (área de dados)? morre;
3. página além do código do programa? morre;
4. a página do `ip` já está presente? então faltou um **dado**, cujo endereço a CPU
   não guarda: morre;
5. pega um quadro (talvez tirando a página de uma vítima), lê do disco, mapeia;
6. se a página começa no meio de uma instrução de 4 bytes: `ip -= 2`;
7. o processo continua e repete a instrução.

## Decisões e limites

- **Sem página de código para tirar.** Se todos os quadros estão ocupados por tabela,
  dados e pilha, não há página de código para tirar: o próximo processo que faltar morre
  com int 5, mesmo sem culpa. Ex.: `make rodar QUADROS=9` (ou 6): o `init` morre em
  `ip=003A` porque a criação dos `gemeo` tira as páginas de código dele. A criação não
  reserva quadros de código. Acontece com `fifo` e `lru` e com os 3 escalonadores; o
  padrão (`QUADROS=999`) não cai nisso.

- Só páginas de **código** são vítimas, então uma página modificada (tipo 3) nunca volta ao
  disco: dados não poderiam ser recarregados, pois a CPU não guarda o endereço do dado que faltou.
- Há só ~50 quadros para processos porque o disco da BIOS recebe o endereço de memória em 16 bits.
- Falta de dado na última instrução de uma página cujo sucessor não foi carregado: a instrução
  é pulada em vez de o processo morrer (só com programa errado; ver passo 4 em `paginacao.c`).
- Custo do LRU: ~200 instruções por página de código a cada tique; com ~40 páginas de código
  na memória um tique passaria de `INTERVALO` (o `testar.sh` vigia isso).
- No máximo 24 processos criados por execução (`MAX_REGISTROS` em `metricas.c`).
- `make testar` roda 8 cenários.

## Resultados (`resultados/paginacao.txt`)

Programa `grande`: 13 páginas de código; a `parte1` é chamada entre cada uma das outras.

- **Mínimo: 5 quadros** nos dois algoritmos (tabela + dados + pilha + 2 de código, porque
  uma instrução pode estar partida entre duas páginas). Com 4 o processo não termina.
- Com 16 ou mais quadros todo o código cabe: 13 faltas, nenhuma substituição.
- De 8 a 14 quadros o **LRU faz menos faltas** (14 quadros: 20 faltas × 40 do FIFO; 10: 32 × 47):
  ele guarda a `parte1`, que é usada o tempo todo.
- Com 6 e 7 quadros o **FIFO faz menos faltas** (6: 121 × 221 do LRU; 7: 101 × 118): as páginas em uso não cabem
  e se revezam em ciclo, o pior caso do LRU (ele descarta a página que vai voltar logo).
- O LRU sempre gasta **mais tempo total**: envelhecer as páginas custa núcleo a cada tique
  (com 30 quadros: 1,14 milhão × 0,85 milhão de instruções, com as mesmas 13 faltas).
