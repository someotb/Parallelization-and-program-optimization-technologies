
#include <stdio.h>
#include <stdlib.h>
#include <omp.h>
#include <math.h>
#include <string.h>

#define RUNS 3

// Проверка сортировки
int is_sorted(const int *a, int n) {
    for (int i = 1; i < n; i++) {
        if (a[i - 1] > a[i])
            return 0;
    }
    return 1;
}

// Сравнение для qsort
int compare(const void *a, const void *b) {
    int x = *(const int *)a;
    int y = *(const int *)b;

    return (x > y) - (x < y);
}

// Последовательная четно-нечетная сортировка
void odd_even_sequential(int *a, int n) {
    for (int phase = 0; phase < n; phase++) {
        int start = phase % 2;

        for (int i = start; i < n - 1; i += 2) {
            if (a[i] > a[i + 1]) {
                int temp = a[i];
                a[i] = a[i + 1];
                a[i + 1] = temp;
            }
        }
    }
}

// Параллельная четно-нечетная сортировка
void odd_even_parallel(int *a, int n, int threads) {
    omp_set_num_threads(threads);

    #pragma omp parallel
    {
        for (int phase = 0; phase < n; phase++) {
            int start = phase % 2;

            #pragma omp for schedule(static)
            for (int i = start; i < n - 1; i += 2) {
                if (a[i] > a[i + 1]) {
                    int temp = a[i];
                    a[i] = a[i + 1];
                    a[i + 1] = temp;
                }
            }
        }
    }
}

// Генерация массива
void generate_array(int *a, int n) {
    for (int i = 0; i < n; i++)
        a[i] = rand();
}

// Проверка совпадения двух массивов
int arrays_equal(const int *a, const int *b, int n) {
    for (int i = 0; i < n; i++) {
        if (a[i] != b[i])
            return 0;
    }

    return 1;
}

int main(void) {
    int sizes[] = {10000, 20000, 30000, 40000};
    int thread_counts[] = {1, 2, 4, 8};

    int sizes_count = sizeof(sizes) / sizeof(sizes[0]);
    int threads_count = sizeof(thread_counts) / sizeof(thread_counts[0]);

    FILE *file = fopen("results.csv", "w");

    if (file == NULL) {
        printf("Cannot create results.csv\n");
        return 1;
    }

    fprintf(file, "n,threads,run,time_seconds,correct\n");

    srand(42);

    for (int s = 0; s < sizes_count; s++) {
        int n = sizes[s];

        int *original = malloc(n * sizeof(int));
        int *expected = malloc(n * sizeof(int));
        int *a = malloc(n * sizeof(int));

        if (!original || !expected || !a) {
            printf("Memory allocation error\n");
            return 1;
        }

        generate_array(original, n);

        // Эталонная сортировка
        memcpy(expected, original, n * sizeof(int));
        qsort(expected, n, sizeof(int), compare);

        printf("\nArray size: %d\n", n);

        for (int t = 0; t < threads_count; t++) {
            int threads = thread_counts[t];
            double times[RUNS];

            for (int run = 0; run < RUNS; run++) {
                memcpy(a, original, n * sizeof(int));

                double start = omp_get_wtime();

                odd_even_parallel(a, n, threads);

                double end = omp_get_wtime();

                times[run] = end - start;

                int correct =
                    is_sorted(a, n) &&
                    arrays_equal(a, expected, n);

                printf(
                    "%d threads, run %d: %.6f s, %s\n",
                    threads,
                    run + 1,
                    times[run],
                    correct ? "OK" : "ERROR"
                );

                fprintf(
                    file,
                    "%d,%d,%d,%.9f,%d\n",
                    n,
                    threads,
                    run + 1,
                    times[run],
                    correct
                );

                if (!correct) {
                    printf("Sorting verification failed!\n");
                    fclose(file);
                    return 1;
                }
            }

            // Среднегеометрическое время
            double geometric_mean = 1.0;

            for (int run = 0; run < RUNS; run++)
                geometric_mean *= pow(times[run], 1.0 / RUNS);

            printf(
                "Geometric mean, %d threads: %.6f s\n",
                threads,
                geometric_mean
            );
        }

        free(original);
        free(expected);
        free(a);
    }

    fclose(file);

    printf("\nAll tests completed successfully.\n");
    printf("Results saved to results.csv\n");

    return 0;
}
