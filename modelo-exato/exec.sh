#!/bin/bash
# [EN] Quick single-run helper: sets up the Gurobi environment, builds the
# project, and solves ONE instance of instance set C (start vector 0,
# planning horizon 15 days, vacation/instance index 2). NOTE: this
# project's main.c documents instance letters "A" or "B" (see grb.sh and
# main.c comments); "C" is not one of the documented instance sets and
# rscpDATA only ships instanceA/ and instanceB/ folders, so this specific
# line would fail to find its data files as-is. See grb.sh for the
# actual instance-B run used by this project.

export GUROBI_HOME="/home/gpantuza/gurobi/linux64"

export PATH="${PATH}:${GUROBI_HOME}/bin"

export LD_LIBRARY_PATH="${LD_LIBRARY_PATH}:${GUROBI_HOME}/lib"


#sudo nice --19
#  dia_inicial   matriz_ferias  numero_dias

make && echo "Compilado com sucesso!" && ./rscpGRB B 0 15 0



