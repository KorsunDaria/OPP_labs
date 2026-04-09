#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define TAU 0.01

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);
    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    int N = 7500;
    double eps = 1e-5;

    // Считаем, сколько строк достанется этому процессу
    int base = N / size;
    int rem = N % size;
    int rows = base + (rank < rem ? 1 : 0);

    int *counts = malloc(size * sizeof(int));
    int *displs = malloc(size * sizeof(int));

    for (int i = 0; i < size; i++) {
        counts[i] = base + (i < rem ? 1 : 0);
        displs[i] = (i == 0 ? 0 : displs[i - 1] + counts[i - 1]);
    }
    int start = displs[rank];

    // Выделяем память
    double *x_loc = malloc(rows * sizeof(double));
    double *b_loc = malloc(rows * sizeof(double));
    double *x_full = malloc(N * sizeof(double));
    double *Ax_loc = malloc(rows * sizeof(double));

    // Инициализация
    for (int i = 0; i < rows; i++) {
        x_loc[i] = 0.0;
        b_loc[i] = N + 1.0;
    }

    double err = 1.0;
    double t1 = MPI_Wtime();

    // Основной цикл итераций
    while (err > eps) {
        // Собираем полные куски вектора x со всех процессов в x_full
        MPI_Allgatherv(x_loc, rows, MPI_DOUBLE, x_full, counts, displs, MPI_DOUBLE, MPI_COMM_WORLD);

        for (int i = 0; i < rows; i++) {
                                                                                                                                                                51, 9      Начало
    }
    int start = displs[rank];

    // Выделяем память
    double *x_loc = malloc(rows * sizeof(double));
    double *b_loc = malloc(rows * sizeof(double));
    double *x_full = malloc(N * sizeof(double));
    double *Ax_loc = malloc(rows * sizeof(double));

    // Инициализация
    for (int i = 0; i < rows; i++) {
        x_loc[i] = 0.0;
        b_loc[i] = N + 1.0;
    }

    double err = 1.0;
    double t1 = MPI_Wtime();

    // Основной цикл итераций
    while (err > eps) {
        // Собираем полные куски вектора x со всех процессов в x_full
        MPI_Allgatherv(x_loc, rows, MPI_DOUBLE, x_full, counts, displs, MPI_DOUBLE, MPI_COMM_WORLD);

        for (int i = 0; i < rows; i++) {
            int gi = start + i;
            double s = 0.0;
            for (int j = 0; j < N; j++) {
                if (j == gi) s += 2.0 * x_full[j];
                else s += 1.0 * x_full[j];
            }
            Ax_loc[i] = s;
        }

        double err_loc = 0.0;
        for (int i = 0; i < rows; i++) {
            double r = Ax_loc[i] - b_loc[i];
            err_loc += r * r;
            x_loc[i] -= TAU * r;
        }

        // Суммируем ошибку со всех процессов
        MPI_Allreduce(&err_loc, &err, 1, MPI_DOUBLE, MPI_SUM, MPI_COMM_WORLD);
        err = sqrt(err);
    }

    double t2 = MPI_Wtime();
    if (rank == 0) printf("Time: %lf seconds\n", t2 - t1);

    free(x_loc); free(b_loc); free(x_full); free(Ax_loc); free(counts); free(displs);
    MPI_Finalize();
    return 0;
}
