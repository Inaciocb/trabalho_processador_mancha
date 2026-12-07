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

# ---------------------------------------------------------------- resumo
echo ""
if [ $falhas -eq 0 ]; then
    echo "todos os $total cenarios passaram"
else
    echo "$falhas de $total cenarios falharam"
    exit 1
fi
