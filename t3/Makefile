# Makefile do T3: compila o SO e os programas, roda e testa.
# Rode "make" (ou "make ajuda") para ver os comandos.

# ============================================================ CONFIGURAÇÃO
# Qualquer valor pode ser trocado na linha de comando, por exemplo:
#   make rodar ESCALONADOR=3 QUANTUM=2

# escalonador: 1 = simples, 2 = round-robin, 3 = prioridade
ESCALONADOR ?= 2
# quantum, em interrupções de relógio
QUANTUM ?= 4
# instruções entre duas interrupções de relógio. Tem de ser maior que o
# maior trecho que o núcleo roda sem interrupções (o executor mostra:
# "maior trecho continuo no nucleo"); senão um tique do relógio se perde.
INTERVALO ?= 10000
# máximo de quadros físicos para os processos (999 = todos os que existem)
QUADROS ?= 999
# algoritmo de substituição de páginas: fifo ou lru
SUBSTITUICAO ?= lru
# programa do primeiro processo
PROGRAMA ?= init

# o que "alguém digita" na console durante a execução (instrução:texto)
ENTRADA ?= -e 300000:ola -e 900000:mundo -e 2000000:fim

# programas de usuário; a posição na lista é o número do programa
# (PROG_INIT = 0, PROG_CALC = 1...). Programa novo entra no FIM da lista.
PROGRAMAS = init calc eco misto eterno invasor ola protecao vetor autocod \
            salto pilha gemeo varios cruza grande

# ============================================================ FERRAMENTAS
RAIZ      = ..
MCC       = $(RAIZ)/compilador_c/bin/mcc
MONTADOR  = $(RAIZ)/simulador_completo/bin/montador
MOB2BIN   = $(RAIZ)/simulador_completo/bin/mob2bin
SIMULADOR = $(RAIZ)/simulador_completo/bin/simulador
SIM_SRC   = $(RAIZ)/simulador_completo/src
BIBLIO    = $(RAIZ)/compilador_c/rt/biblioteca.asm

.PHONY: ajuda disco nucleo rodar tela testar relatorio limpar
.SECONDARY:          # guarda os arquivos intermediários (ajudam a depurar)

ajuda:
	@echo "Comandos do T3 (rode dentro de t3/):"
	@echo "  make rodar      compila tudo e roda o SO sem a tela do simulador"
	@echo "  make tela       roda o SO no simulador com a tela (console, registradores)"
	@echo "  make testar     roda todos os cenarios de teste (OK ou FALHOU)"
	@echo "  make relatorio  gera resultados/escalonadores.txt e resultados/paginacao.txt"
	@echo "  make disco      so compila os programas de usuario e monta o disco"
	@echo "  make limpar     apaga build/"
	@echo ""
	@echo "Parametros (valem em qualquer comando, ex.: make rodar QUANTUM=2):"
	@echo "  ESCALONADOR   1 simples, 2 round-robin, 3 prioridade   (agora: $(ESCALONADOR))"
	@echo "  QUANTUM       interrupcoes de relogio por quantum        (agora: $(QUANTUM))"
	@echo "  INTERVALO     instrucoes entre interrupcoes de relogio   (agora: $(INTERVALO))"
	@echo "  QUADROS       maximo de quadros para processos           (agora: $(QUADROS))"
	@echo "  SUBSTITUICAO  fifo ou lru                                (agora: $(SUBSTITUICAO))"
	@echo "  PROGRAMA      programa do primeiro processo              (agora: $(PROGRAMA))"

limpar:
	rm -rf build

# ============================================================ FERRAMENTAS DE BUILD
# executor: o simulador sem a tela (a saída da console vai para o terminal)
build/executor: ferramentas/executor.c
	@mkdir -p build
	$(CC) -std=gnu11 -O2 -I$(SIM_SRC) -o $@ $< $(SIM_SRC)/cpu.c \
	    $(SIM_SRC)/dispositivos.c $(SIM_SRC)/memoria.c $(SIM_SRC)/objeto.c $(SIM_SRC)/instrucao.c

# gera_disco: junta os programas num disco e escreve a tabela para o núcleo
build/gera_disco: ferramentas/gera_disco.c
	@mkdir -p build
	$(CC) -std=gnu11 -O2 -I$(SIM_SRC) -o $@ $< $(SIM_SRC)/instrucao.c

# ============================================================ PROGRAMAS DE USUÁRIO
# programas.h: PROG_INIT 0, PROG_CALC 1... na ordem da lista PROGRAMAS
build/programas.h: Makefile
	@mkdir -p build
	@echo "// programas.h -- gerado pelo Makefile a partir de PROGRAMAS; nao editar" > $@
	@i=0; for p in $(PROGRAMAS); do \
	    echo "#define PROG_$$(echo $$p | tr a-z A-Z) $$i" >> $@; i=$$((i+1)); done; \
	    echo "#define N_PROGRAMAS $$i" >> $@

# 1. compila o C do programa para assembly
build/programas/%.asm: programas/%.c programas/base/biblioteca_usuario.c programas/base/so.h build/programas.h
	@mkdir -p build/programas
	$(MCC) -I$(RAIZ)/compilador_c/inc -Iprogramas/base -Ibuild $< -o $@

build/programas/biblioteca.asm: $(BIBLIO)
	@mkdir -p build/programas
	cp $< $@

# 2. o mcc põe os dados depois da linha ".data": separa código e dados
build/programas/%.codigo.asm: build/programas/%.asm
	sed '/^\.data/,$$d' $< > $@

build/programas/%.dados.asm: build/programas/%.asm
	sed -n '/^\.data/,$$p' $< > $@

# 3. monta: todo o código primeiro, depois os dados a partir de 0x8000
PARTES = programas/base/entrada.asm programas/base/runtime_so.asm \
         build/programas/biblioteca.codigo.asm build/programas/%.codigo.asm \
         programas/base/inicio_dados.asm \
         build/programas/biblioteca.dados.asm build/programas/%.dados.asm \
         programas/base/fim.asm

build/programas/%.mob: $(PARTES)
	$(MONTADOR) $^ -o $@

# 4. imagem de 64 KB do espaço virtual do programa
build/programas/%.img: build/programas/%.mob
	$(MOB2BIN) $< 65536 $@

# 5. o disco com todos os programas + a tabela que o núcleo usa
build/disco.img: build/gera_disco $(PROGRAMAS:%=build/programas/%.img)
	build/gera_disco build/disco.img build/tabela_disco.h $(PROGRAMAS:%=build/programas/%.img)

build/tabela_disco.h: build/disco.img

disco: build/disco.img build/executor

# ============================================================ NÚCLEO
NUCLEO_C = so processos escalonador chamadas paginacao quadros disco metricas console tempo

# Cada configuração compila numa pasta própria, por exemplo
# build/nucleo/e2-q4-i5000-f999-lru-init/. Assim, trocar um parâmetro
# nunca roda um núcleo velho, e voltar a uma configuração não recompila.
CONFIG = e$(ESCALONADOR)-q$(QUANTUM)-i$(INTERVALO)-f$(QUADROS)-$(SUBSTITUICAO)-$(PROGRAMA)
NUCLEO = build/nucleo/$(CONFIG)

# config.h: os parâmetros acima, para o C
$(NUCLEO)/config.h:
	@mkdir -p $(NUCLEO)
	@echo "// config.h -- gerado pelo Makefile; nao editar" > $@
	@echo "#define ESCALONADOR $(ESCALONADOR)" >> $@
	@echo "#define QUANTUM $(QUANTUM)" >> $@
	@echo "#define INTERVALO $(INTERVALO)" >> $@
	@echo "#define QUADROS $(QUADROS)" >> $@
	@echo "#define SUBSTITUICAO_FIFO 1" >> $@
	@echo "#define SUBSTITUICAO_LRU 2" >> $@
	@echo "#define SUBSTITUICAO SUBSTITUICAO_$(shell echo $(SUBSTITUICAO) | tr a-z A-Z)" >> $@
	@echo "#define PRIMEIRO_PROGRAMA PROG_$(shell echo $(PROGRAMA) | tr a-z A-Z)" >> $@

# cada arquivo do núcleo vira um .asm
$(NUCLEO)/%.asm: nucleo/%.c nucleo/so.h $(NUCLEO)/config.h build/programas.h build/tabela_disco.h
	$(MCC) -I$(NUCLEO) -Ibuild -Inucleo $< -o $@

# junta BIOS + ponte + núcleo; fim.asm por último marca onde o núcleo acaba
$(NUCLEO)/so.mob: $(NUCLEO_C:%=$(NUCLEO)/%.asm) nucleo/ponte.asm nucleo/fim.asm
	$(MONTADOR) $(RAIZ)/bios_mancha/src/bios.asm nucleo/ponte.asm \
	    $(NUCLEO_C:%=$(NUCLEO)/%.asm) nucleo/fim.asm -o $@

nucleo: $(NUCLEO)/so.mob

# ============================================================ RODAR E TESTAR
rodar: $(NUCLEO)/so.mob build/disco.img build/executor
	build/executor -n 20000000 -D build/disco.img $(NUCLEO)/so.mob $(ENTRADA)

tela: $(NUCLEO)/so.mob build/disco.img
	$(SIMULADOR) $(NUCLEO)/so.mob -D build/disco.img

testar: build/disco.img build/executor
	sh testes/testar.sh

relatorio: build/disco.img build/executor
	sh relatorio.sh
