; ponte.asm -- a parte do núcleo em assembly (T2 e T3).
;
; O C do mcc não sabe escrever no vetor de interrupções, acessar portas de
; E/S, executar "halt" nem fazer o primeiro "rete". Este arquivo faz só
; isso; todo o resto do SO está nos .c.
;
; Toda interrupção chega a um "ponto de entrada" daqui, que chama a função
; C so_trata_interrupcao(irq, quadro). "quadro" é o endereço onde a CPU
; empilhou os 16 registradores do processo interrompido. O C troca esse
; quadro pelo do processo que deve rodar, e o "rete" no fim o retoma.
;
; Duas convenções de chamada convivem aqui:
;  - BIOS: argumentos nos registradores r0..r3;
;  - mcc:  argumentos na pilha, em (bp+4), (bp+6)...; funções C se chamam
;          _f_<nome>; o resultado volta em r0.

        .equ    INT_BOOT      = 0
        .equ    INT_ESCRITA   = 1
        .equ    INT_PRIV      = 2
        .equ    INT_DIV0      = 3
        .equ    INT_ILEGAL    = 4
        .equ    INT_PAGINA    = 5
        .equ    INT_CHAMADA   = 7
        .equ    INT_CONSOLE   = 8
        .equ    INT_RELOGIO   = 10

; ============================================================ INICIALIZAÇÃO
;
; A BIOS (_start em bios.asm) chama _kernel_inicio, em modo supervisor e com
; as interrupções desligadas. Aqui o núcleo "se instala" e põe o primeiro
; processo para rodar.
_kernel_inicio:
        ; 1. relógio: a BIOS trata a interrupção 10 e depois pula para o
        ;    endereço guardado em "retomada_escalonador"
        ld      r0, _so_entrada_relogio
        st      r0, (retomada_escalonador)

        ; 2. chamadas de sistema 1 a 5: a BIOS trata "trap 7" consultando a
        ;    tabela_syscalls[r0]; as 5 posições apontam para o núcleo
        ld      r0, _so_entrada_chamada
        ld      r1, tabela_syscalls
        add     r1, 2                   ; pula a posição 0
        ld      r2, 5
_ki_laco_chamadas:
        st      r0, (r1)
        add     r1, 2
        add     r2, -1
        cmp     r2, 0
        jmpc    ne, _ki_laco_chamadas

        ; 3. vetor de interrupções: o campo "ip" do quadro N fica no
        ;    endereço N * 8. Trocamos o tratador da BIOS pelo nosso nas
        ;    exceções (um processo errado morre, a máquina continua), na
        ;    falta de página (T3) e na console. O quadro 0 só serve para o
        ;    boot; depois dele, um "trap 0" de usuário vira exceção.
        ld      r0, _so_entrada_boot
        st      r0, (0)
        ld      r0, _so_entrada_escrita
        st      r0, (8)
        ld      r0, _so_entrada_priv
        st      r0, (16)
        ld      r0, _so_entrada_div0
        st      r0, (24)
        ld      r0, _so_entrada_ilegal
        st      r0, (32)
        ld      r0, _so_entrada_pagina
        st      r0, (40)                ; quadro 5: falta de página
        ld      r0, _so_entrada_console
        st      r0, (64)

        ; 4. so_inicia(quadro) monta o quadro do primeiro processo no lugar
        ;    onde as interrupções empilham (pilha_sistema - 32)
        ld      r0, pilha_sistema
        add     r0, -32
        push    r0
        call    _f_so_inicia
        add     sp, 2

        ; 5. o primeiro "rete": desempilha esse quadro e o processo começa
        ld      sp, pilha_sistema
        add     sp, -32
        rete

; ============================================================ PONTOS DE ENTRADA
;
; Cada interrupção chega com sp apontando para o quadro de 16 palavras.
; Cada entrada só diz qual interrupção foi e vai para a parte comum.

_so_entrada_boot:
        ld      r0, INT_BOOT
        jmp     _so_entrada_comum
_so_entrada_escrita:
        ld      r0, INT_ESCRITA
        jmp     _so_entrada_comum
_so_entrada_priv:
        ld      r0, INT_PRIV
        jmp     _so_entrada_comum
_so_entrada_div0:
        ld      r0, INT_DIV0
        jmp     _so_entrada_comum
_so_entrada_ilegal:
        ld      r0, INT_ILEGAL
        jmp     _so_entrada_comum
_so_entrada_pagina:
        ld      r0, INT_PAGINA
        jmp     _so_entrada_comum
_so_entrada_console:
        ld      r0, INT_CONSOLE
        jmp     _so_entrada_comum
_so_entrada_relogio:
        ld      r0, INT_RELOGIO

; so_trata_interrupcao(irq = r0, quadro = sp) e depois "rete"
_so_entrada_comum:
        ld      r1, sp
        push    r1                      ; 2º argumento: quadro
        push    r0                      ; 1º argumento: irq
        call    _f_so_trata_interrupcao
        add     sp, 4
        rete

; Chamada de sistema: a BIOS chega aqui por "call", então o quadro está em
; sp+2 (em sp está o endereço de retorno). Depois do "ret", a BIOS grava r0
; no quadro e faz "rete". Por isso devolvemos em r0 o r0 que ficou no
; quadro escolhido (que pode ser de outro processo, se houve troca).
_so_entrada_chamada:
        ld      r1, sp
        add     r1, 2
        push    r1                      ; 2º argumento: quadro
        ld      r0, INT_CHAMADA
        push    r0                      ; 1º argumento: irq
        call    _f_so_trata_interrupcao
        add     sp, 4
        ld      r0, (sp+2)              ; r0 do quadro que vai rodar
        ret

; ============================================================ FUNÇÕES PARA O C

; int porta_le(int porta)
_f_porta_le:
        push    bp
        ld      bp, sp
        ld      r1, (bp+4)
        in      r0, (r1)
        ld      sp, bp
        pop     bp
        ret

; void porta_escreve(int porta, int valor)
_f_porta_escreve:
        push    bp
        ld      bp, sp
        ld      r1, (bp+4)
        ld      r0, (bp+6)
        out     r0, (r1)
        ld      sp, bp
        pop     bp
        ret

; int le_relogio(void) -- contador do relógio (portas 0x20 alta, 0x21
; baixa). O contador anda a cada instrução: se a parte alta mudar entre as
; duas leituras, lê de novo.
_f_le_relogio:
        in      r1, (0x20)
        in      r0, (0x21)
        in      r2, (0x20)
        cmp     r1, r2
        jmpc    ne, _f_le_relogio
        shl     r1, 8
        or      r0, r1
        ret

; void copia_quadro(int *origem, int *destino) -- copia 16 palavras
_f_copia_quadro:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        ld      r1, (bp+6)
        call    bios_copia_quadro
        ld      sp, bp
        pop     bp
        ret

; void k_putc(int c) e void k_puts(char *s) -- o núcleo escreve na console
; usando a BIOS (bem mais rápido que o mesmo laço compilado pelo mcc)
_f_k_putc:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        call    bios_putc
        ld      sp, bp
        pop     bp
        ret

_f_k_puts:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        call    bios_imprime
        ld      sp, bp
        pop     bp
        ret

; int fim_nucleo(void) -- primeiro endereço depois do núcleo (fim.asm)
_f_fim_nucleo:
        ld      r0, _fim_nucleo
        ret

; void zera_quadro(int q) -- escreve zero nos 512 bytes do quadro físico q
_f_zera_quadro:
        push    bp
        ld      bp, sp
        ld      r1, (bp+4)
        shl     r1, 9                   ; endereço = q * 512
        ld      r2, 0
        ld      r3, 32                  ; 32 voltas de 16 bytes
_zq_laco:
        st      r2, (r1)
        st      r2, (r1+2)
        st      r2, (r1+4)
        st      r2, (r1+6)
        st      r2, (r1+8)
        st      r2, (r1+10)
        st      r2, (r1+12)
        st      r2, (r1+14)
        add     r1, 16
        add     r3, -1
        cmp     r3, 0
        jmpc    ne, _zq_laco
        ld      sp, bp
        pop     bp
        ret

; int disco_le(int face, int trilha, int setor, int *destino) -- lê um
; setor de 512 bytes (síncrono: a máquina espera); devolve 0 se deu certo
_f_disco_le:
        push    bp
        ld      bp, sp
        ld      r0, (bp+4)
        ld      r1, (bp+6)
        ld      r2, (bp+8)
        ld      r3, (bp+10)
        call    bios_disco_le_setor
        call    bios_disco_erro
        ld      sp, bp
        pop     bp
        ret

; void para(void) -- desliga a máquina
_f_para:
        halt
        ret

; void so_ocioso(void) -- o que a CPU executa quando nenhum processo está
; pronto: um laço em modo supervisor com interrupções ligadas. A próxima
; interrupção traz o controle de volta ao núcleo. ("halt" não serve: no
; simulador ele desliga a CPU de vez.)
_f_so_ocioso:
        jmp     _f_so_ocioso
