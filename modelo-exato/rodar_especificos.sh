#!/bin/bash

mkdir -p result

export LD_LIBRARY_PATH="/home/leannon/Downloads/gurobi13.0.2_linux64/gurobi1302/linux64/lib:$LD_LIBRARY_PATH"

combinacoes=(
    "9 45 17"
)

echo "Iniciando a execução das instâncias selecionadas..."

for combo in "${combinacoes[@]}"; do
    echo "----------------------------------------"
    echo "Executando: ./rscpGRB $combo"
    ./rscpGRB $combo
done

echo "----------------------------------------"
echo "Todas as instâncias da lista foram finalizadas!"