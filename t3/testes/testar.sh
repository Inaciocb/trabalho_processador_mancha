#!/bin/sh
# testar.sh -- roda cada cenário do SO e confere a saída.
#
# Um cenário = rodar o SO com alguns parâmetros do make e procurar, na
# saída, linhas que provam que ele fez a coisa certa. Só procuramos
# mensagens do núcleo ("[SO] ...") e métricas: o texto dos processos sai
# misturado, porque um processo pode perder a CPU no meio de uma linha.
#
# A saída de cada cenário fica em build/testes/<nome>.txt.

cd "$(dirname "$0")/.." || exit 1
mkdir -p build/testes
falhas=0
total=0

# cenario <nome> "<parâmetros do make>" <regex> <regex>...
# (uma regex começando com "!" tem de NÃO aparecer na saída)
cenario() {
    nome=$1
    parametros=$2
    shift 2
    total=$((total + 1))
    saida=build/testes/$nome.txt
    make -s rodar $parametros > "$saida" 2>&1
    for padrao in "$@"; do
        case $padrao in
        '!'*)
            if grep -qE -- "${padrao#!}" "$saida"; then
                echo "FALHOU $nome: apareceu /${padrao#!}/ (veja $saida)"
                falhas=$((falhas + 1))
                return
            fi ;;
        *)
            if ! grep -qE -- "$padrao" "$saida"; then
                echo "FALHOU $nome: faltou /$padrao/ (veja $saida)"
                falhas=$((falhas + 1))
                return
            fi ;;
        esac
    done
    # o núcleo roda com interrupções desligadas: se ficar mais que INTERVALO
    # instruções seguidas lá dentro, um tique do relógio se perde
    intervalo=$(grep -ao 'relogio a cada [0-9]*' "$saida" | grep -o '[0-9]*$')
    trecho=$(grep -ao 'maior trecho continuo no nucleo: [0-9]*' "$saida" | grep -o '[0-9]*$')
    if [ -n "$intervalo" ] && [ -n "$trecho" ] && [ "$trecho" -ge "$intervalo" ]; then
        echo "FALHOU $nome: nucleo ficou $trecho instrucoes seguidas sem interrupcao (INTERVALO = $intervalo)"
        falhas=$((falhas + 1))
        return
    fi
    echo "OK     $nome"
}

# ---------------------------------------------------------------- Parte I

# o init cria escreve_no_codigo e fora_da_memoria (cada um morre) e depois
# dois gemeo, que terminam isolados um do outro; a maquina continua sempre
cenario init "" \
    '\[SO\] pid 2 \(escreve_no_codigo\) morto: escrita proibida \(int 1\)' \
    '\[SO\] pid 3 \(fora_da_memoria\) morto: pagina ausente \(int 5\)' \
    '\[SO\] fim pid 4 \(gemeo\), [1-9][0-9]* faltas de pagina' \
    '\[SO\] fim pid 5 \(gemeo\), [1-9][0-9]* faltas de pagina' \
    '\[SO\] fim pid 1 \(init\), [1-9][0-9]* faltas de pagina' \
    '\[SO\] fim do sistema' \
    '!\(gemeo\) morto' '!\(init\) morto' \
    'processos criados: +5' \
    'tempo total: +[0-9]+ instr' \
    'faltas de pagina: +[1-9]' \
    'memoria: [0-9]+ quadros para processos \([0-9]+ a 103\)' \
    'quadros em uso no fim: +0'

# o mesmo, com os outros dois escalonadores
cenario init_prioridade "ESCALONADOR=3" \
    '\[SO\] fim pid 1 \(init\)' 'processos criados: +5' 'quadros em uso no fim: +0'
cenario init_simples "ESCALONADOR=1" \
    '\[SO\] fim pid 1 \(init\)' 'processos criados: +5' 'quadros em uso no fim: +0'

# a memoria acaba no meio da criacao do 5o processo: SO_CRIA_PROC devolve -1,
# os quadros que ele ja tinha pego voltam (nada vaza) e o init segue em frente
cenario init_poucos_quadros "QUADROS=7" \
    '\[SO\] fim pid 4 \(gemeo\)' '\[SO\] fim pid 1 \(init\)' \
    '!\(gemeo\) morto' 'processos criados: +4' 'quadros em uso no fim: +0'

# ---------------------------------------------------------------- Parte III

# o mínimo de quadros: tabela, dados, pilha + 2 de código (uma instrução
# pode estar partida entre duas páginas). As páginas de código se revezam e
# o grande faz todas as 3360 voltas. ("fim pid" sozinho não basta: sai
# também quando o processo é morto. Só o grande roda: a linha não mistura.)
cenario grande_fifo "PROGRAMA=grande SUBSTITUICAO=fifo QUADROS=5" \
    'grande: 3360 voltas' '\[SO\] fim pid 1 \(grande\)' 'substituicoes: +[1-9]'
cenario grande_lru "PROGRAMA=grande SUBSTITUICAO=lru QUADROS=5" \
    'grande: 3360 voltas' '\[SO\] fim pid 1 \(grande\)' 'substituicoes: +[1-9]'

# processos morrem segurando paginas na fila de codigo e a memoria aperta:
# sem arruma_fila_de_codigo ao liberar, um quadro que ja virou dado de um
# gemeo ainda esta na fila, vira vitima e o gemeo morre sem culpa
cenario init_lru_apertado "SUBSTITUICAO=lru QUADROS=10" \
    '\[SO\] pid 2 \(escreve_no_codigo\) morto' \
    '\[SO\] fim pid 4 \(gemeo\)' '\[SO\] fim pid 5 \(gemeo\)' \
    '!\(gemeo\) morto' '!\(init\) morto' 'quadros em uso no fim: +0'

# nem o primeiro processo cabe
cenario sem_memoria "QUADROS=2" \
    'PANICO: nao foi possivel criar o primeiro processo'

# ---------------------------------------------------------------- resumo
echo ""
if [ $falhas -eq 0 ]; then
    echo "todos os $total cenarios passaram"
else
    echo "$falhas de $total cenarios falharam"
    exit 1
fi
