#!/bin/bash

for p in 1 2 4 8 16
do
    echo "mpirun -np $p ./lab1_v2" | \
    qsub -q defaultq \
         -l select=1:ncpus=$p \
         -l walltime=02:00:00 \
         -j oe \
         -o v2_${p}cores.log \
         -N v2_${p}cores
done
