#!/bin/bash
# [EN] Main run helper for this project: sets up the Gurobi environment,
# builds it, and solves ONE instance of instance set B (start vector 0,
# planning horizon 15 days, vacation/instance index 0) - i.e. the
# vacation-satisfaction model over the 20-machinist instance set. The
# commented-out loop below is left over from an earlier batch-run setup
# (see rscp_DRIVERS_GRB/grb.sh for that pattern) and is not currently
# active.

export GUROBI_HOME="/home/gpantuza/gurobi/linux64"
export PATH="${PATH}:${GUROBI_HOME}/bin"
export LD_LIBRARY_PATH="${LD_LIBRARY_PATH}:${GUROBI_HOME}/lib"

make
#sudo nice --19

#./rscpGRB inst start plan_horizon vacation
	#inst A B
	#start (A) 0..19 (B) 0..9
	#plan_horizon 15 30 45 60 90 180 360
	#vacation 0..19
./rscpGRB B 0 15 0

#./rscpGRB 0 0 15
# s start vector number: 0 a 19
# p planning horizon: 30, 180, 360 days
#60 90 180 360
#for ct in 0 1 2; do
#for p in 180; do #horizonte de planejamnto
#   for s in {0..29}; do #starter 0..39
#       ./rscpGRB ${s} ${p}
#       wait
#   done
#done
#done


