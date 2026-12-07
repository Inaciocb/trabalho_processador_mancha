; inicio_dados.asm -- separa o código dos dados (T3, Parte I).
;
; É montado depois de todo o código e antes de todos os dados. Marca onde
; o código termina e faz os dados começarem SEMPRE no endereço virtual
; 0x8000 (página 64). Assim código e dados nunca dividem uma página: as
; páginas de código podem ser só leitura e as de dados, leitura e escrita.

_fim_codigo:
        .org    0x8000
_inicio_dados:
