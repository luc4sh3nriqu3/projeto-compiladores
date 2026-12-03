#!/bin/bash

ARQUIVO_SAIDA="resultados_testes.txt"

echo "========================================" > "$ARQUIVO_SAIDA"
echo "RELATÓRIO DE TESTES DO COMPILADOR C-" >> "$ARQUIVO_SAIDA"
echo "Data: $(date)" >> "$ARQUIVO_SAIDA"
echo "========================================" >> "$ARQUIVO_SAIDA"

for arquivo in teste_*.c; do
    # Verifica se existem arquivos correspondentes
    [ -e "$arquivo" ] || continue

    echo "" >> "$ARQUIVO_SAIDA"
    echo "========================================" >> "$ARQUIVO_SAIDA"
    echo "ARQUIVO: $arquivo" >> "$ARQUIVO_SAIDA"
    echo "========================================" >> "$ARQUIVO_SAIDA"

    ./cminus "$arquivo" >> "$ARQUIVO_SAIDA" 2>&1

done

echo "" >> "$ARQUIVO_SAIDA"
echo "========================================" >> "$ARQUIVO_SAIDA"
echo "FIM DOS TESTES" >> "$ARQUIVO_SAIDA"

echo "Testes finalizados!"
echo "Resultados salvos em: $ARQUIVO_SAIDA"