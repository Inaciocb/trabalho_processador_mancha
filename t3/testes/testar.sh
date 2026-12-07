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
cenario() {
    nome=$1
    parametros=$2
    shift 2
    total=$((total + 1))
    saida=build/testes/$nome.txt
    make -s rodar $parametros > "$saida" 2>&1
    for padrao in "$@"; do
        if ! grep -qE -- "$padrao" "$saida"; then
            echo "FALHOU $nome: faltou /$padrao/ (veja $saida)"
            falhas=$((falhas + 1))
            return
        fi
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

# um processo sozinho: cria, escreve pela chamada de sistema, termina
cenario ola "PROGRAMA=ola" \
    '\[SO\] cria pid 1 \(ola\)' \
    '\[SO\] fim pid 1 \(ola\)' \
    '\[SO\] fim do sistema'

# o cenário do T2: vários processos, bloqueio na leitura, espera e morte
cenario init "" \
    '\[SO\] pid 6 \(invasor\) morto: instrucao privilegiada \(int 2\)' \
    '\[SO\] fim pid 3 \(eco\)' \
    '\[SO\] fim pid 5 \(eterno\)' \
    '\[SO\] fim pid 7 \(ola\)' \
    '\[SO\] fim pid 1 \(init\)' \
    'processos criados: +7' \
    'tempo total: +[0-9]+ instr' \
    'quadros em uso no fim: +0'

# o mesmo, com os outros dois escalonadores
cenario init_prioridade "ESCALONADOR=3" '\[SO\] fim pid 1 \(init\)'
cenario init_simples    "ESCALONADOR=1" '\[SO\] fim pid 1 \(init\)'

# escrita no código -> int 1; salto e pilha fora do mapa -> int 5; a máquina continua
cenario protecao "PROGRAMA=protecao" \
    '\[SO\] pid 2 \(vetor\) morto: escrita proibida \(int 1\)' \
    '\[SO\] pid 3 \(autocod\) morto: escrita proibida \(int 1\)' \
    '\[SO\] pid 4 \(salto\) morto: pagina ausente \(int 5\)' \
    '\[SO\] pid 5 \(pilha\) morto: pagina ausente \(int 5\)' \
    '\[SO\] fim pid 6 \(gemeo\)' '\[SO\] fim pid 7 \(gemeo\)' \
    '\[SO\] fim pid 1 \(protecao\)' 'quadros em uso no fim: +0'

# o mesmo binário vira 7 processos ao mesmo tempo (limite da tabela)
cenario varios "PROGRAMA=varios" \
    '\[SO\] fim pid 8 \(gemeo\)' '\[SO\] fim pid 1 \(varios\)' 'quadros em uso no fim: +0'

# a memória acaba no meio da criação do 4º processo: SO_CRIA_PROC devolve -1
# e os quadros que ele já tinha pego voltam (nada vaza)
cenario varios_poucos_quadros "PROGRAMA=varios QUADROS=22" \
    '\[SO\] fim pid 3 \(gemeo\)' '\[SO\] fim pid 1 \(varios\)' 'quadros em uso no fim: +0'

# ---------------------------------------------------------------- Parte II

# código chega página a página: cada processo tem pelo menos 1 falta
cenario demanda "" \
    '\[SO\] fim pid 2 \(calc\), [1-9][0-9]* faltas de pagina' \
    '\[SO\] fim pid 1 \(init\), [1-9][0-9]* faltas de pagina' \
    'faltas de pagina: +[1-9]'

# instrução de 4 bytes partida entre duas páginas: depois de carregar a 2ª
# página o SO volta o ip 2 bytes. (Só o cruza roda, então a linha que ele
# escreve não sai misturada com a de outro processo.)
cenario cruza "PROGRAMA=cruza" \
    'cruza: soma = 256 ' \
    '\[SO\] fim pid 1 \(cruza\), [0-9]+ faltas de pagina'

# ---------------------------------------------------------------- Parte III

# o mínimo de quadros: tabela, dados, pilha + 2 de código (uma instrução
# pode estar partida entre duas páginas). As páginas de código se revezam e
# o grande faz todas as 3360 voltas. ("fim pid" sozinho não basta: sai
# também quando o processo é morto. Só o grande roda: a linha não mistura.)
cenario grande_fifo "PROGRAMA=grande SUBSTITUICAO=fifo QUADROS=5" \
    'grande: 3360 voltas' '\[SO\] fim pid 1 \(grande\)' 'substituicoes: +[1-9]'
cenario grande_lru "PROGRAMA=grande SUBSTITUICAO=lru QUADROS=5" \
    'grande: 3360 voltas' '\[SO\] fim pid 1 \(grande\)' 'substituicoes: +[1-9]'

# processos morrem segurando páginas na fila do FIFO
cenario protecao_fifo "PROGRAMA=protecao SUBSTITUICAO=fifo QUADROS=10" \
    '\[SO\] fim pid 1 \(protecao\)' 'quadros em uso no fim: +0'

# QUADROS maior que a memória é limitado ao que existe
cenario init_quadros_demais "QUADROS=999" \
    '\[SO\] memoria: [0-9]+ quadros' '\[SO\] fim pid 1 \(init\)'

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
