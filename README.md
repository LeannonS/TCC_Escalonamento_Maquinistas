# Uma Formulação Matemática e uma Abordagem Metaheurística para o Problema de Escala de Maquinistas: Estudo de Caso do Trem de Passageiros Vitória-Minas

Repositório com os códigos desenvolvidos no Trabalho de Conclusão de Curso em Engenharia de Computação (CEFET-MG), voltado ao Problema de Escala de Maquinistas (*Railroad Crew Scheduling Problem* — RCSP) aplicado ao trem de passageiros da Estrada de Ferro Vitória a Minas (EFVM). O projeto compara uma formulação exata de Programação Linear Inteira (resolvida via Gurobi) com uma metaheurística em C++ baseada em construção gulosa e replanejamento inspirado em *Large Neighborhood Search* (LNS), incorporando o ciclo de descanso 6×2, matriz de sucessões de tarefas e preferências de férias em horizontes de até 360 dias.

## Estrutura do repositório

- `gerador-instancias/`: script em Python (`rscp_instance_B.py`) que gera os arquivos de condição inicial (`start`) e solicitações de férias (`vac`) com semente fixa (`seed=1234`).
- `heuristica/`: implementação da metaheurística em C++17 e scripts de calibração (`IRACE`).
- `modelo-exato/`: formulação exata em C utilizando a API do Gurobi Optimizer (`main.c`, `Makefile` e `rodar_especificos.sh`).

## Como executar

### 1. Gerador de instâncias (Python 3)

```bash
cd gerador-instancias
python3 rscp_instance_B.py
```

Os arquivos `start0..start29` e `vac_{H}_{r}` serão gerados na pasta `instances/`.

### 2. Heurística (C++17 / g++)

No arquivo `heuristica/src/main.cpp`, é possível ajustar os índices iniciais de execução (`inicioS`, `inicioV` e `inicioTamVac`) e o vetor de horizontes (`tamanhosVac`) antes de compilar:

```bash
cd heuristica
make clean
make
make run
```

Os registros de tempo e função objetivo são salvos em `resultados_lote.txt` e a última escala gerada em `resultado.txt`.

### 3. Modelo exato (C / Gurobi)

Ajuste os caminhos de `include` e `lib` do Gurobi no `Makefile` (e no `rodar_especificos.sh`, se necessário) e compile o projeto:

```bash
cd modelo-exato
make
```

Para executar uma única instância, informe `<start> <horizonte> <vac>`:

```bash
./rscpGRB 9 45 17
```

Para rodar um lote de instâncias específicas, adicione as combinações desejadas no array `combinacoes` dentro de `rodar_especificos.sh` e execute:

```bash
chmod +x rodar_especificos.sh
./rodar_especificos.sh
```
