
#include <chrono>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <omp.h>
#include <random>
#include <vector>

using namespace std;

struct Result {
  vector<double> x;
  int iterations = 0;

  double total_time = 0;
  double matvec_time = 0;
  double dot_time = 0;
  double update_time = 0;

  double error = 0;
  double residual = 0;
};

using Clock = chrono::steady_clock;

// Скалярное произведение
double dot(const vector<double> &a, const vector<double> &b, bool parallel) {
  double sum = 0;
  int n = (int)a.size();

  if (parallel) {
#pragma omp parallel for reduction(+ : sum) schedule(static)
    for (int i = 0; i < n; i++)
      sum += a[i] * b[i];
  } else {
    for (int i = 0; i < n; i++)
      sum += a[i] * b[i];
  }

  return sum;
}

// Умножение матрицы на вектор
void matvec(const vector<double> &A, const vector<double> &x,
            vector<double> &result, int n, bool parallel) {

  if (parallel) {
#pragma omp parallel for schedule(static)
    for (int i = 0; i < n; i++) {
      double sum = 0;

      for (int j = 0; j < n; j++)
        sum += A[i * n + j] * x[j];

      result[i] = sum;
    }
  } else {
    for (int i = 0; i < n; i++) {
      double sum = 0;

      for (int j = 0; j < n; j++)
        sum += A[i * n + j] * x[j];

      result[i] = sum;
    }
  }
}

// Обновление векторов
void update(vector<double> &x, vector<double> &r, const vector<double> &p,
            const vector<double> &Ap, double alpha, int n, bool parallel) {

  if (parallel) {
#pragma omp parallel for schedule(static)
    for (int i = 0; i < n; i++) {
      x[i] += alpha * p[i];
      r[i] -= alpha * Ap[i];
    }
  } else {
    for (int i = 0; i < n; i++) {
      x[i] += alpha * p[i];
      r[i] -= alpha * Ap[i];
    }
  }
}

// Метод сопряженных градиентов
Result solve(const vector<double> &A, const vector<double> &b,
             const vector<double> &true_x, int n, bool parallel, int threads) {

  if (parallel)
    omp_set_num_threads(threads);

  Result result;

  vector<double> x(n, 0.0);
  vector<double> r = b;
  vector<double> p = r;
  vector<double> Ap(n);

  double rsold;

  auto total_start = Clock::now();

  auto start = Clock::now();
  rsold = dot(r, r, parallel);
  result.dot_time += chrono::duration<double>(Clock::now() - start).count();

  double initial_norm = sqrt(rsold);
  const double tolerance = 1e-10;

  const int max_iterations = 10000;

  for (int iter = 0; iter < max_iterations; iter++) {

    // Умножение матрицы на вектор
    start = Clock::now();

    matvec(A, p, Ap, n, parallel);

    result.matvec_time +=
        chrono::duration<double>(Clock::now() - start).count();

    // Скалярное произведение
    start = Clock::now();

    double pAp = dot(p, Ap, parallel);

    result.dot_time += chrono::duration<double>(Clock::now() - start).count();

    if (pAp <= 0)
      break;

    double alpha = rsold / pAp;

    // Обновление x и r
    start = Clock::now();

    update(x, r, p, Ap, alpha, n, parallel);

    result.update_time +=
        chrono::duration<double>(Clock::now() - start).count();

    // Проверка точности
    start = Clock::now();

    double rsnew = dot(r, r, parallel);

    result.dot_time += chrono::duration<double>(Clock::now() - start).count();

    result.iterations = iter + 1;

    if (sqrt(rsnew) <= tolerance * initial_norm) {
      rsold = rsnew;
      break;
    }

    double beta = rsnew / rsold;

    // Обновление направления поиска
    start = Clock::now();

    if (parallel) {
#pragma omp parallel for schedule(static)
      for (int i = 0; i < n; i++)
        p[i] = r[i] + beta * p[i];
    } else {
      for (int i = 0; i < n; i++)
        p[i] = r[i] + beta * p[i];
    }

    result.update_time +=
        chrono::duration<double>(Clock::now() - start).count();

    rsold = rsnew;
  }

  result.total_time =
      chrono::duration<double>(Clock::now() - total_start).count();

  result.x = x;

  // Вычисление относительной ошибки
  double error_sum = 0;
  double true_sum = 0;

  for (int i = 0; i < n; i++) {
    error_sum += (x[i] - true_x[i]) * (x[i] - true_x[i]);
    true_sum += true_x[i] * true_x[i];
  }

  result.error = sqrt(error_sum / true_sum);

  // Относительная невязка
  vector<double> Ax(n);
  matvec(A, x, Ax, n, false);

  double residual_sum = 0;
  double b_sum = 0;

  for (int i = 0; i < n; i++) {
    residual_sum += (Ax[i] - b[i]) * (Ax[i] - b[i]);
    b_sum += b[i] * b[i];
  }

  result.residual = sqrt(residual_sum / b_sum);

  return result;
}

// Генерация симметричной положительно определенной матрицы
void generate_system(vector<double> &A, vector<double> &b,
                     vector<double> &true_x, int n) {

  mt19937 generator(42);
  uniform_real_distribution<double> distribution(-0.005, 0.005);

  A.assign(n * n, 0.0);
  true_x.resize(n);
  b.resize(n);

  for (int i = 0; i < n; i++)
    true_x[i] = sin(i + 1.0);

  for (int i = 0; i < n; i++) {
    for (int j = i + 1; j < n; j++) {
      double value = distribution(generator);

      A[i * n + j] = value;
      A[j * n + i] = value;
    }
  }

  for (int i = 0; i < n; i++) {
    double sum = 0;

    for (int j = 0; j < n; j++) {
      if (i != j)
        sum += abs(A[i * n + j]);
    }

    A[i * n + i] = sum + 1.0;
  }

  // Формируем b = A * true_x
  matvec(A, true_x, b, n, false);
}

int main(int argc, char *argv[]) {

  int n = 2500;
  int runs = 5;

  if (argc > 1)
    n = stoi(argv[1]);

  if (argc > 2)
    runs = stoi(argv[2]);

  vector<double> A, b, true_x;

  cout << "Matrix size: " << n << " x " << n << endl;

  generate_system(A, b, true_x, n);

  ofstream file("results.csv");

  file << "implementation,threads,run,time_seconds,"
       << "matvec_seconds,dot_seconds,update_seconds,"
       << "iterations,error,residual\n";

  cout << fixed << setprecision(8);

  // Последовательная реализация
  for (int run = 1; run <= runs; run++) {

    Result res = solve(A, b, true_x, n, false, 1);

    file << "Sequential,1," << run << "," << res.total_time << ","
         << res.matvec_time << "," << res.dot_time << "," << res.update_time
         << "," << res.iterations << "," << res.error << "," << res.residual
         << "\n";

    cout << "Sequential run " << run << ": " << res.total_time << " s"
         << ", error = " << res.error << endl;
  }

  // Параллельная реализация
  int thread_counts[] = {1, 2, 4, 8};

  for (int threads : thread_counts) {

    for (int run = 1; run <= runs; run++) {

      Result res = solve(A, b, true_x, n, true, threads);

      file << "OpenMP," << threads << "," << run << "," << res.total_time << ","
           << res.matvec_time << "," << res.dot_time << "," << res.update_time
           << "," << res.iterations << "," << res.error << "," << res.residual
           << "\n";

      cout << "OpenMP " << threads << " threads, run " << run << ": "
           << res.total_time << " s"
           << ", error = " << res.error << endl;
    }
  }

  file.close();

  cout << "\nResults saved to results.csv" << endl;

  return 0;
}
