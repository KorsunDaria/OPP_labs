#include <fstream>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv) {
  if (argc < 2) {
    std::cerr << "Usage: " << argv[0] << " N\n";
    return 2;
  }

  const int n = std::stoi(argv[1]);
  if (n <= 0) {
    std::cerr << "Error: N must be > 0\n";
    return 2;
  }

  // Создаем матрицу n x n со значениями 1.0 на недиагональных элементах
  // и 2.0 на диагональных элементах
  std::vector<double> a(n * n, 1.0);
  for (int i = 0; i < n; ++i) {
    a[i * n + i] = 2.0;
  }

  // Записываем матрицу в бинарный файл "matrix"
  {
    std::ofstream out("matrix", std::ios::binary);
    if (!out) {
      std::cerr << "Error: cannot open for write: matrix\n";
      return 2;
    }

    out.write(reinterpret_cast<const char*>(a.data()),
              static_cast<std::streamsize>(a.size() * sizeof(double)));

    if (!out) {
      std::cerr << "Error: write failed: matrix\n";
      return 2;
    }
  }

  std::cout << "Matrix file created: matrix (N=" << n << ")\n";
  std::cout << "Matrix contains:\n";
  std::cout << "- Diagonal elements: 2.0\n";
  std::cout << "- Off-diagonal elements: 1.0\n";

  return 0;
}