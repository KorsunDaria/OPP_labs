#include <math.h>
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

  // ---- Разбиение строк ----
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

  // ---- Локальные данные ----
  double *x_loc = malloc(rows * sizeof(double));
  double *b_loc = malloc(rows * sizeof(double));
  double *Ax_loc = malloc(rows * sizeof(double));

  // буфер для кольцевой передачи
  int max_rows = base + 1;
  double *x_buf = malloc(max_rows * sizeof(double));

  for (int i = 0; i < rows; i++) {
    x_loc[i] = 0.0;
    b_loc[i] = N + 1.0;
  }

  double err = 1.0;
  double t1 = MPI_Wtime();

  while (err > eps) {

    for (int i = 0; i < rows; i++)
      Ax_loc[i] = 0.0;

    // --- Кольцевая прокрутка ---
    int owner = rank;
    int cur_count = rows;

    // копируем свой кусок в буфер
    for (int i = 0; i < cur_count; i++)
      x_buf[i] = x_loc[i];

    for (int step = 0; step < size; step++) {

      int global_start = displs[owner];

      // считаем вклад текущего блока
      for (int i = 0; i < rows; i++) {
        int gi = start + i;

        for (int j = 0; j < cur_count; j++) {
          int gj = global_start + j;

          if (gi == gj)
            Ax_loc[i] += 2.0 * x_buf[j];
          else
            Ax_loc[i] += 1.0 * x_buf[j];
        }
      }

      // передача по кольцу
      int send_to = (rank + 1) % size;
      int recv_from = (rank - 1 + size) % size;

      int next_owner = (owner - 1 + size) % size;
      int next_count = counts[next_owner];

      MPI_Sendrecv_replace(x_buf, max_rows, MPI_DOUBLE,
                           send_to, 0,
                           recv_from, 0,
                           MPI_COMM_WORLD, MPI_STATUS_IGNORE);

      owner = next_owner;
      cur_count = next_count;
    }

    // --- Обновление и ошибка ---
    double err_loc = 0.0;

    for (int i = 0; i < rows; i++) {
      double r = Ax_loc[i] - b_loc[i];
      err_loc += r * r;
      x_loc[i] -= TAU * r;
    }

    MPI_Allreduce(&err_loc, &err, 1, MPI_DOUBLE,
                  MPI_SUM, MPI_COMM_WORLD);

    err = sqrt(err);
  }

  double t2 = MPI_Wtime();

  if (rank == 0)
    printf("Time (Ring): %lf seconds\n", t2 - t1);

  free(x_loc);
  free(b_loc);
  free(Ax_loc);
  free(x_buf);
  free(counts);
  free(displs);

  MPI_Finalize();
  return 0;
}