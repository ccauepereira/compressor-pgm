#!/usr/bin/env bash
set -euo pipefail

DADOS="${1:-dados/oficiais}"
SAIDA="${2:-saidas/validacao_v0_$(date +%Y%m%d_%H%M%S)}"
PYTHON="${PYTHON:-python3}"
EXE=""
if [ -f encoder.exe ]; then EXE=".exe"; fi

if [ -e "$SAIDA" ]; then
    echo "Erro: $SAIDA ja existe; use um diretorio novo." >&2
    exit 1
fi

shopt -s nullglob
IMAGENS=("$DADOS"/*.pgm)
if [ ${#IMAGENS[@]} -eq 0 ]; then
    echo "Erro: nenhum .pgm em $DADOS" >&2
    exit 1
fi

mkdir -p "$SAIDA/bitstreams" "$SAIDA/reconstruidas" "$SAIDA/paineis"

{
    echo "data=$(date -Iseconds)"
    echo "sistema=$(uname -a)"
    echo "compilador=$(gcc --version | head -n 1)"
    echo "flags=-Wall -Wextra -pedantic -std=c11"
    echo "commit=$(git rev-parse HEAD 2>/dev/null || echo sem-git)"
    echo "branch=$(git rev-parse --abbrev-ref HEAD 2>/dev/null || echo sem-git)"
    echo "dados=$DADOS"
    echo "imagens=${#IMAGENS[@]}"
    echo "parametros=v0_volente_guloso"
} > "$SAIDA/metadados.txt"

sha256sum "${IMAGENS[@]}" > "$SAIDA/hash_antes.sha256"

for imagem in "${IMAGENS[@]}"; do
    nome="$(basename "$imagem" .pgm)"
    bin="$SAIDA/bitstreams/$nome.bin"
    rec="$SAIDA/reconstruidas/$nome.pgm"
    ./encoder$EXE "$imagem" "$bin" --formato v0 --volente guloso
    ./decoder$EXE "$bin" "$rec"
    ./avaliador$EXE "$imagem" "$rec" "$bin" --parametros "v0_volente_guloso" \
        --csv "$SAIDA/resultados.csv" > /dev/null
done

./build/test_bruno_v0$EXE "${IMAGENS[@]}" | tee "$SAIDA/conferencia_sse.txt"
./build/test_bruno_pgm$EXE "${IMAGENS[@]}" | tee "$SAIDA/ida_volta.txt"

for alvo in house ruler.512 5.1.13; do
    if [ -f "$DADOS/$alvo.pgm" ]; then
        "$PYTHON" scripts/paineis.py "$DADOS/$alvo.pgm" "$SAIDA/reconstruidas/$alvo.pgm" \
            "$SAIDA/paineis" --origem v0_fisico
    fi
done

sha256sum -c "$SAIDA/hash_antes.sha256" | tee "$SAIDA/hash_depois.txt"

if grep -qE "^FALHA:|;FALHA$" "$SAIDA/conferencia_sse.txt" "$SAIDA/ida_volta.txt"; then
    echo "RESULTADO: FALHA (veja $SAIDA)"
    exit 1
fi
echo "RESULTADO: OK ($SAIDA)"
