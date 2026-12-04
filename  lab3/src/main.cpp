#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <omp.h>
#include <string>
#include <vector>

using Matrix = std::vector<double>;

void multiply_stripe(const Matrix &A, const Matrix &B, Matrix &C, int m, int l,
                     int n, int k, int threads) {
  omp_set_num_threads(threads);
#pragma omp parallel for schedule(static)
  for (int first = 0; first < m; first += k) {
    const int last = std::min(first + k, m);
    for (int i = first; i < last; ++i)
      for (int p = 0; p < l; ++p) {
        const double a = A[static_cast<size_t>(i) * l + p];
        for (int j = 0; j < n; ++j)
          C[static_cast<size_t>(i) * n + j] +=
              a * B[static_cast<size_t>(p) * n + j];
      }
  }
}

// Обычный блочный алгоритм: блоки обходятся в порядке i-j-p.
void multiply_blocked(const Matrix &A, const Matrix &B, Matrix &C, int m, int l,
                      int n, int block, int threads) {
  omp_set_num_threads(threads);
#pragma omp parallel for collapse(2) schedule(static)
  for (int ii = 0; ii < m; ii += block)
    for (int jj = 0; jj < n; jj += block) {
      const int i_end = std::min(ii + block, m);
      const int j_end = std::min(jj + block, n);
      for (int pp = 0; pp < l; pp += block) {
        const int p_end = std::min(pp + block, l);
        for (int i = ii; i < i_end; ++i)
          for (int j = jj; j < j_end; ++j) {
            double sum = C[static_cast<size_t>(i) * n + j];
            for (int p = pp; p < p_end; ++p)
              sum += A[static_cast<size_t>(i) * l + p] *
                     B[static_cast<size_t>(p) * n + j];
            C[static_cast<size_t>(i) * n + j] = sum;
          }
      }
    }
}

// Блочный алгоритм с размером блока, выбранным для работы с кэшем.
void multiply_cache(const Matrix &A, const Matrix &B, Matrix &C, int m, int l,
                    int n, int threads) {
  constexpr int CACHE_BLOCK = 32;
  multiply_blocked(A, B, C, m, l, n, CACHE_BLOCK, threads);
}

// Блочный алгоритм с последовательным чтением строк A и B (порядок i-p-j).
void multiply_rows(const Matrix &A, const Matrix &B, Matrix &C, int m, int l,
                   int n, int block, int threads) {
  omp_set_num_threads(threads);
#pragma omp parallel for collapse(2) schedule(static)
  for (int ii = 0; ii < m; ii += block)
    for (int pp = 0; pp < l; pp += block) {
      const int i_end = std::min(ii + block, m);
      const int p_end = std::min(pp + block, l);
      for (int jj = 0; jj < n; jj += block) {
        const int j_end = std::min(jj + block, n);
        for (int i = ii; i < i_end; ++i)
          for (int p = pp; p < p_end; ++p) {
            const double a = A[static_cast<size_t>(i) * l + p];
            for (int j = jj; j < j_end; ++j)
              C[static_cast<size_t>(i) * n + j] +=
                  a * B[static_cast<size_t>(p) * n + j];
          }
      }
    }
}

int main(int argc, char **argv) {
  int m = 512, l = 512, n = 512;
  int stripe_width = 16, block_size = 32, repetitions = 10;
  if (argc >= 4) {
    m = std::atoi(argv[1]);
    l = std::atoi(argv[2]);
    n = std::atoi(argv[3]);
  }
  if (argc >= 5)
    stripe_width = std::atoi(argv[4]);
  if (argc >= 6)
    block_size = std::atoi(argv[5]);
  if (m <= 0 || l <= 0 || n <= 0 || stripe_width <= 0 || block_size <= 0) {
    std::cerr << "Размеры матриц и блоков должны быть положительными.\n";
    return 1;
  }

  Matrix A(static_cast<size_t>(m) * l), B(static_cast<size_t>(l) * n);
  Matrix C(static_cast<size_t>(m) * n);
  for (size_t i = 0; i < A.size(); ++i)
    A[i] = (i % 100) / 100.0;
  for (size_t i = 0; i < B.size(); ++i)
    B[i] = ((i * 7) % 100) / 100.0;

  std::ofstream csv("results.csv");
  csv << "algorithm,threads,run,time_seconds\n";
  std::cout << "Матрицы: " << m << "x" << l << " и " << l << "x" << n
            << "; запусков: " << repetitions << "\n";
  const int thread_counts[] = {1, 2, 4, 16};

  for (int algorithm = 0; algorithm < 4; ++algorithm) {
    for (int threads : thread_counts) {
      double log_sum = 0.0;
      for (int run = 1; run <= repetitions; ++run) {
        std::fill(C.begin(), C.end(), 0.0);
        const auto start = std::chrono::steady_clock::now();
        if (algorithm == 0)
          multiply_stripe(A, B, C, m, l, n, stripe_width, threads);
        if (algorithm == 1)
          multiply_blocked(A, B, C, m, l, n, block_size, threads);
        if (algorithm == 2)
          multiply_cache(A, B, C, m, l, n, threads);
        if (algorithm == 3)
          multiply_rows(A, B, C, m, l, n, block_size, threads);
        const auto finish = std::chrono::steady_clock::now();
        const double seconds =
            std::chrono::duration<double>(finish - start).count();
        log_sum += std::log(seconds);
        csv << algorithm << ',' << threads << ',' << run << ','
            << std::setprecision(10) << seconds << '\n';
      }
      const double geometric_mean = std::exp(log_sum / repetitions);
      std::cout << "Алгоритм " << algorithm + 1 << ", потоков " << threads
                << ": среднегеометрическое = " << std::fixed
                << std::setprecision(6) << geometric_mean << " с\n";
    }
  }
  std::cout << "Подробные замеры сохранены в results.csv\n";
  return 0;
}
