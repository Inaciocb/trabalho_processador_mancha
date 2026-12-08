# Sistemas Operacionais sobre o processador Mancha

**Alunos: Inácio Buemo e Kaio Fernandes** — ELC1080, UFSM, 2026/2.

| Pasta | O que é | Como rodar |
| --- | --- | --- |
| [`t1/`](t1/README.md) | T1: programas em assembly (número aleatório, relógio) | `make -C t1 rodar PROGRAMA=gera_aleatorio` |
| [`t2/`](t2/README.md) | T2: mini SO com processos, escalonadores e chamadas de sistema | `make -C t2 roda` |
| [`t3/`](t3/README.md) | T3: o SO do T2 com paginação, carga sob demanda e substituição FIFO/LRU; o `rodar` padrão mostra proteção (int 1 e 5) e dois processos isolados | `make -C t3 rodar` |
| `enunciados/` | enunciados dos trabalhos e o manual da CPU (`mancha.pdf`) | |

As pastas `simulador_completo/` (CPU, montador, simulador), `compilador_c/`
(compilador `mcc`) e `bios_mancha/` (BIOS e exemplos) foram fornecidas pelo
professor e não são alteradas.

Antes de tudo, compile as ferramentas uma vez, a partir desta pasta: `make`.
