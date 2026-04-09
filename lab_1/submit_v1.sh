echo "=== ЗАПУСК ВАРИАНТА 1 (lab1_v1) ==="

for p in 1 2 4 8 16
do
    if [ "$p" -eq 16 ]; then
        SELECT="select=2:ncpus=8:mpiprocs=8"
    else
        SELECT="select=1:ncpus=$p:mpiprocs=$p"
    fi

    echo "mpirun -np $p ./daria_lab1/lab1_v1_2" | \
    qsub -q defaultq \
         -l $SELECT \
         -l walltime=02:00:00 \
         -j oe \
         -o v1_${p}cores.log \
         -N v1_${p}cores

    echo "Отправлен вариант 1 на $p ядер"
done

echo ""
echo "=== ЗАПУСК ВАРИАНТА 2 (lab1_v2) ==="

for p in 1 2 4 8 16
do
    if [ "$p" -aeq 16 ]; then
        SELECT="select=2:ncpus=8:mpiprocs=8"
    else
        SELECT="select=1:ncpus=$p:mpiprocs=$p"
    fi

    echo "mpirun -np $p ./daria_lab1/lab1_v2" | \
    qsub -q defaultq \
         -l $SELECT \
         -l walltime=02:00:00 \
         -j oe \
         -o v2_${p}cores.log \
         -N v2_${p}cores

    echo "Отправлен вариант 2 на $p ядер"
done
~                                                                                                                                                                                                                     
~       