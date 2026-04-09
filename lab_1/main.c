// lab_mpi_fixed.cpp
#include <mpi.h>

#include <cmath>
#include <iostream>
#include <vector>

const double EPS = 1e-5;
const int N = 10000;  // Уменьшено до разумного размера

void fillA(std::vector<double>& A_local, int rows_local, int N, int start_row) {
  for (int i = 0; i < rows_local; i++) {
    int gi = start_row + i;
    for (int j = 0; j < N; j++) {
      A_local[i * N + j] = (gi == j) ? 2.0 : 1.0;
    }
  }
}

// Вариант 1: векторы x и b дублируются в каждом процессе
void variant1(int rank, int size, int rows_local,
              const std::vector<double>& A_local, double& time_used) {
  MPI_Barrier(MPI_COMM_WORLD);
  double start = MPI_Wtime();

  std::vector<double> x(N, 0.0);
  std::vector<double> b(N, N + 1.0);
  std::vector<double> Ax_local(rows_local, 0.0);
  std::vector<double> Ax_full(N, 0.0);

  double tau = 0.1;
  int iter = 0;
  double global_norm;

  do {
    // Локальное умножение
    for (int i = 0; i < rows_local; i++) {
      Ax_local[i] = 0.0;
      for (int j = 0; j < N; j++) {
        Ax_local[i] += A_local[i * N + j] * x[j];
      }
    }

    // Сбор всех частей
    std::vector<int> counts(size), displs(size);
    int offset = 0;
    for (int i = 0; i < size; i++) {
      int rows_i = N / size + ((i < (N % size)) ? 1 : 0);
      counts[i] = rows_i;
      displs[i] = offset;
      offset += rows_i;
    }

    MPI_Allgatherv(Ax_local.data(), rows_local, MPI_DOUBLE, Ax_full.data(),
                   counts.data(), displs.data(), MPI_DOUBLE, MPI_COMM_WORLD);

    // Обновление x
    for (int i = 0; i < N; i++) {
      x[i] -= tau * (Ax_full[i] - b[i]);
    }

    // Невязка
    double residual = 0.0;
    for (int i = 0; i < N; i++) {
      double diff = Ax_full[i] - b[i];
      residual += diff * diff;
    }

    MPI_Allreduce(&residual, &global_norm, 1, MPI_DOUBLE, MPI_SUM,
                  MPI_COMM_WORLD);
    global_norm = sqrt(global_norm);
    iter++;

  } while (global_norm > EPS && iter < 1000);

  double end = MPI_Wtime();
  time_used = end - start;

  if (rank == 0) {
    std::cout << "[V1] Iter: " << iter << ", Norm: " << global_norm
              << ", Time: " << time_used << " sec" << std::endl;
  }
}

// Вариант 2: векторы x и b распределены
void variant2(int rank, int size, int rows_local,
              const std::vector<double>& A_local, double& time_used) {
  MPI_Barrier(MPI_COMM_WORLD);
  double start = MPI_Wtime();

  std::vector<double> x_local(rows_local, 0.0);
  std::vector<double> b_local(rows_local, N + 1.0);
  std::vector<double> Ax_local(rows_local, 0.0);
  std::vector<double> x_full(N, 0.0);

  double tau = 0.1;
  int iter = 0;
  double global_norm;

  do {
    // Сбор x_local
    std::vector<int> counts(size), displs(size);
    int offset = 0;
    for (int i = 0; i < size; i++) {
      int rows_i = N / size + ((i < (N % size)) ? 1 : 0);
      counts[i] = rows_i;
      displs[i] = offset;
      offset += rows_i;
    }

    MPI_Allgatherv(x_local.data(), rows_local, MPI_DOUBLE, x_full.data(),
                   counts.data(), displs.data(), MPI_DOUBLE, MPI_COMM_WORLD);

    // Умножение
    for (int i = 0; i < rows_local; i++) {
      Ax_local[i] = 0.0;
      for (int j = 0; j < N; j++) {
        Ax_local[i] += A_local[i * N + j] * x_full[j];
      }
    }

    // Обновление x_local
    for (int i = 0; i < rows_local; i++) {
      x_local[i] -= tau * (Ax_local[i] - b_local[i]);
    }

    // Невязка
    double residual_local = 0.0;
    for (int i = 0; i < rows_local; i++) {
      double diff = Ax_local[i] - b_local[i];
      residual_local += diff * diff;
    }

    MPI_Allreduce(&residual_local, &global_norm, 1, MPI_DOUBLE, MPI_SUM,
                  MPI_COMM_WORLD);
    global_norm = sqrt(global_norm);
    iter++;

  } while (global_norm > EPS && iter < 1000);

  double end = MPI_Wtime();
  time_used = end - start;

  if (rank == 0) {
    std::cout << "[V2] Iter: " << iter << ", Norm: " << global_norm
              << ", Time: " << time_used << " sec" << std::endl;
  }
}

int main(int argc, char** argv) {
  MPI_Init(&argc, &argv);

  int rank, size;
  MPI_Comm_rank(MPI_COMM_WORLD, &rank);
  MPI_Comm_size(MPI_COMM_WORLD, &size);

  if (argc < 2) {
    if (rank == 0) {
      std::cout << "Usage: mpirun -np <cores> ./program <variant>" << std::endl;
      std::cout << "variant = 1 (duplicated) or 2 (distributed)" << std::endl;
    }
    MPI_Finalize();
    return 1;
  }

  int variant = atoi(argv[1]);

  // Распределение строк
  int rows_local = N / size;
  if (rank < (N % size)) rows_local++;

  int start_row = 0;
  int prefix = 0;
  for (int i = 0; i < rank; i++) {
    prefix += (N / size) + ((i < (N % size)) ? 1 : 0);
  }
  start_row = prefix;

  // Матрица A (локальная часть)
  std::vector<double> A_local(rows_local * N);
  fillA(A_local, rows_local, N, start_row);

  double time_used = 0.0;

  if (variant == 1) {
    variant1(rank, size, rows_local, A_local, time_used);
  } else if (variant == 2) {
    variant2(rank, size, rows_local, A_local, time_used);
  }

  MPI_Finalize();
  return 0;
}