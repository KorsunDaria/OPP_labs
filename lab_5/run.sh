#!/bin/bash
#PBS -N lab1
#PBS -l select=2:ncpus=8:mpiprocs=8
#PBS -l walltime=00:10:00
#PBS -j oe
#PBS -o output.log

cd "$PBS_O_WORKDIR"

MPI_NP=$(wc -l "$PBS_NODEFILE" | awk '{ print $1 }')

echo "Number of MPI processes allocated: $MPI_NP"
echo "PBS_NODEFILE:"
cat "$PBS_NODEFILE"
echo

for N in 16 8 4 2
do
    echo "=============================="
    echo "Running with $N MPI processes"
    /usr/bin/time -f "Time: %e seconds" \
        mpirun -np $N ./a.out
done
