#include <omp.h>

#include <cmath>
#include <iostream>
#include <vector>

int main() {
  const int N = 14000;
  const double TAU = 1e-5;
  const double EPS = 1e-5;

  std::vector<double> x(N, 0.0);
  std::vector<double> b(N, N + 1.0);
  std::vector<double> next_x(N, 0.0);

  double start_time = omp_get_wtime();
  double err = 1.0;

  while (err > EPS) {
#pragma omp parallel for shared(x, next_x, b)
    for (int i = 0; i < N; i++) {
      double s = 0.0;
      for (int j = 0; j < N; j++) {
        if (i == j)
          s += 2.0 * x[j];
        else
          s += 1.0 * x[j];
      }
      double r = s - b[i];
      next_x[i] = x[i] - TAU * r;
    }

    double err_sq = 0.0;
#pragma omp parallel for reduction(+ : err_sq) shared(x, next_x, b)
    for (int i = 0; i < N; i++) {
      double r = (x[i] - next_x[i]) / TAU;
      err_sq += r * r;
    }

    err = std::sqrt(err_sq);

#pragma omp parallel for shared(x, next_x)
    for (int i = 0; i < N; i++) x[i] = next_x[i];
  }

  std::cout << "Variant 1 Time: " << omp_get_wtime() - start_time << " sec"
            << std::endl;
  return 0;
}