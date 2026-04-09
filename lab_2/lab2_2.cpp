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
  double err_sq = 0.0;  // ← объявляем здесь

#pragma omp parallel shared(x, next_x, b, err, err_sq)
  {
    while (true) {
#pragma omp for schedule(runtime)
      for (int i = 0; i < N; i++) {
        double s = 0.0;
        for (int j = 0; j < N; j++) {
          if (i == j)
            s += 2.0 * x[j];
          else
            s += x[j];
        }
        next_x[i] = x[i] - TAU * (s - b[i]);
      }

#pragma omp for reduction(+ : err_sq) schedule(runtime)
      for (int i = 0; i < N; i++) {
        double r = (x[i] - next_x[i]) / TAU;
        err_sq += r * r;
      }

#pragma omp single
      {
        err = std::sqrt(err_sq);

        for (int i = 0; i < N; i++) x[i] = next_x[i];
        err_sq = 0.0;
      }

      if (err <= EPS) break;
    }
  }

  std::cout << "Variant 2 Time: " << omp_get_wtime() - start_time << " sec"
            << std::endl;

  return 0;
}
