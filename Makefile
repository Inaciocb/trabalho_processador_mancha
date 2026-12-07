# Makefile da raiz: compila tudo, na ordem certa.
#
# simulador_completo primeiro (montador), depois compilador_c (usa o
# montador), depois a BIOS e os trabalhos (usam o montador e o mcc).
#
#   make            compila ferramentas e trabalhos
#   make clean      apaga o que foi gerado

.PHONY: all simulador_completo compilador_c bios_mancha t1 t2 so3 clean

all: simulador_completo compilador_c bios_mancha t1 t2 so3

simulador_completo:
	$(MAKE) -C simulador_completo all

compilador_c: simulador_completo
	$(MAKE) -C compilador_c all

bios_mancha: simulador_completo compilador_c
	$(MAKE) -C bios_mancha all

t1: simulador_completo
	$(MAKE) -C t1

t2: simulador_completo compilador_c
	$(MAKE) -C t2 all

# T3 antigo, apagado quando o t3/ novo estiver pronto
so3: simulador_completo compilador_c
	$(MAKE) -C so3 all

clean:
	$(MAKE) -C so3 clean
	$(MAKE) -C t2 clean
	$(MAKE) -C compilador_c clean
	$(MAKE) -C bios_mancha clean
	$(MAKE) -C simulador_completo clean
