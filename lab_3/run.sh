#!/bin/bash
#PBS -N lab3
#PBS -l select=2:ncpus=8:mpiprocs=8
#PBS -l walltime=01:00:00
#PBS -j oe
#PBS -o output.log

cd "$PBS_O_WORKDIR"

# Читаем число выделенных процессов
MPI_NP=$(wc -l "$PBS_NODEFILE" | awk '{ print $1 }')

echo "Number of MPI processes allocated: $MPI_NP"
echo "PBS_NODEFILE:"
cat "$PBS_NODEFILE"
echo

# Размеры матриц для эксперимента (можно менять)
declare -a SIZES=(128 256 512 1024 1728)

# Количество процессов для запуска (можно менять)
declare -a PROCS=(1 2 4 8 16)

for N in "${SIZES[@]}"
do
    for P in "${PROCS[@]}"
    do
        echo "=============================="
        echo "Running with $P MPI processes, matrix size: ${N}x${N}"
        /usr/bin/time -f "Time: %e seconds" \
            mpirun -np $P /mnt/storage/home/hpcusers/hpcuser15/lab3/lab3 $N $N $N
        echo
    done
done