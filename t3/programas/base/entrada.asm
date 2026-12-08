; entrada.asm -- o começo de TODO programa de usuário (T3, Parte I).
;
; Cada programa é montado sozinho, a partir do endereço virtual 0. Com
; paginação, todo processo começa com ip=0, que cai aqui.
;
; Os primeiros 8 bytes são uma "capa" que o gera_disco.c lê para saber o
; tamanho do programa:
;
;   endereço 0: jmp _entrada_inicio   (4 bytes: pula a capa)
;   endereço 4: onde o código termina (_fim_codigo, em inicio_dados.asm)
;   endereço 6: onde os dados terminam (_fim_dados, em fim.asm)
;
; Mapa de memória virtual de todo processo:
;   0x0000 ... código (só leitura)
;   0x8000 ... dados: variáveis globais e textos (leitura e escrita)
;   0xFE00 ... 0xFFFF pilha (uma página, montada pelo SO)

_entrada:
        jmp     _entrada_inicio
        .dw     _fim_codigo
        .dw     _fim_dados

_entrada_inicio:
        call    _f_main
        jmp     _f_fim_processo         ; main voltou: o processo termina
