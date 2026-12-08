#!/bin/sh
# relatorio.sh -- roda o SO em várias configurações e junta os números em
# duas tabelas (T2 Parte III e T3 Parte III):
#
#   resultados/escalonadores.txt  init com os 3 escalonadores x 3 quanta
#   resultados/paginacao.txt      grande com FIFO e LRU, de 30 a 3 quadros
#
# Os números vêm das linhas de métricas que o núcleo imprime no fim.
# A saída completa de cada execução fica em build/relatorio/.

cd "$(dirname "$0")" || exit 1
mkdir -p build/relatorio resultados

# ---------------------------------------------------------------- leitura
# numero "<início da linha>" arquivo -> o primeiro número daquela linha
numero() {
    grep -a "^$1" "$2" | head -1 | grep -o '[0-9][0-9]*' | head -1
}
tempo_total()   { numero 'tempo total:' "$1"; }
tempo_ocioso()  { numero 'tempo ocioso:' "$1"; }
preempcoes()    { numero 'preempcoes:' "$1"; }
faltas()        { numero 'faltas de pagina:' "$1"; }
substituicoes() { numero 'substituicoes:' "$1"; }

# o processo 1 chegou ao fim sozinho? (não: morto, PANICO ou limite de
# instruções do executor, quando nem chega ao "fim do sistema")
terminou() {
    if grep -aq 'fim do sistema' "$1" && ! grep -aq 'morto\|PANICO' "$1"; then
        echo sim
    else
        echo nao
    fi
}

# roda <arquivo de saída> <parâmetros do make>
roda() {
    saida=$1
    shift
    make -s rodar "$@" > "$saida" 2>&1
}

# ---------------------------------------------------------------- tabela 1
t1=resultados/escalonadores.txt
{
    echo "Escalonadores: programa init, relogio a cada 10000 instrucoes"
    echo "(tempos em instrucoes; quantum em tiques do relogio)"
    echo ""
    printf "%-12s %7s %12s %12s %10s %7s\n" escalonador quantum "tempo total" "tempo ocioso" preempcoes faltas
} > $t1
for e in 1 2 3; do
    for q in 1 4 16; do
        f=build/relatorio/e$e-q$q.txt
        roda $f PROGRAMA=init ESCALONADOR=$e QUANTUM=$q
        nome=$(grep -ao 'escalonador [a-z-]*' $f | head -1 | cut -d' ' -f2)
        printf "%-12s %7s %12s %12s %10s %7s\n" "$nome" $q \
            "$(tempo_total $f)" "$(tempo_ocioso $f)" "$(preempcoes $f)" "$(faltas $f)" >> $t1
    done
done
echo "escrito $t1"

# ---------------------------------------------------------------- tabela 2
t2=resultados/paginacao.txt
{
    echo "Paginacao: programa grande, round-robin, quantum 4, relogio a cada 10000 instrucoes"
    echo "(quadros = limite de quadros para o processo: tabela + dados + pilha + codigo)"
    echo ""
    printf "%-9s %7s %7s %13s %12s %9s\n" algoritmo quadros faltas substituicoes "tempo total" terminou
} > $t2
for s in fifo lru; do
    menor=-
    for n in 30 25 20 18 16 14 12 11 10 9 8 7 6 5 4 3; do
        f=build/relatorio/$s-$n.txt
        roda $f PROGRAMA=grande SUBSTITUICAO=$s QUADROS=$n
        fim=$(terminou $f)
        if [ $fim = sim ]; then
            menor=$n
            printf "%-9s %7s %7s %13s %12s %9s\n" $s $n \
                "$(faltas $f)" "$(substituicoes $f)" "$(tempo_total $f)" sim >> $t2
        else
            printf "%-9s %7s %7s %13s %12s %9s\n" $s $n - - - nao >> $t2
        fi
    done
    echo "" >> $t2
    echo "$s: menor numero de quadros em que o grande terminou = $menor" >> $t2
    echo "" >> $t2
done
echo "escrito $t2"
