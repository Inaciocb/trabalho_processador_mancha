# Makefile do T1: monta os exercícios em assembly e roda no simulador.
#
#   make                                monta os .mob
#   make rodar PROGRAMA=gera_aleatorio  abre o simulador com um programa

MONTADOR  = ../simulador_completo/bin/montador
SIMULADOR = ../simulador_completo/bin/simulador

PROGRAMAS = gera_aleatorio mede_execucao le_relogio teste_aleatorio
PROGRAMA ?= gera_aleatorio

.PHONY: all rodar

all: $(PROGRAMAS:%=%.mob)

%.mob: %.asm
	$(MONTADOR) $< -o $@

rodar: $(PROGRAMA).mob
	$(SIMULADOR) $(PROGRAMA).mob
