
import csv
import math
import matplotlib.pyplot as plt
from collections import defaultdict

data = defaultdict(list)

# Чтение результатов
with open("results.csv", newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        n = int(row["n"])
        threads = int(row["threads"])
        time = float(row["time_seconds"])
        correct = int(row["correct"])

        if correct:
            data[(n, threads)].append(time)


def geometric_mean(values):
    return math.exp(
        sum(math.log(x) for x in values) / len(values)
    )


sizes = [10000, 20000, 30000, 40000]
threads = [1, 2, 4, 8]

# Расчет среднегеометрического времени
means = {}

for n in sizes:
    for t in threads:
        values = data[(n, t)]

        if len(values) == 0:
            raise ValueError(
                f"No valid measurements: n={n}, threads={t}"
            )

        means[(n, t)] = geometric_mean(values)


# Построение графика
plt.figure(figsize=(12, 8))

for n in sizes:
    times = [means[(n, t)] for t in threads]

    plt.plot(
        threads,
        times,
        marker="o",
        markersize=8,
        linewidth=2,
        label=f"{n} элементов"
    )

plt.title("Зависимость времени сортировки от числа потоков")
plt.xlabel("Количество потоков")
plt.ylabel("Время выполнения (с)")
plt.xticks(threads)
plt.grid(True)
plt.legend()
plt.tight_layout()

plt.savefig("performance.png", dpi=300)
plt.show()


# Таблица производительности
print("\nТАБЛИЦА ПРОИЗВОДИТЕЛЬНОСТИ")
print("-" * 90)

print(
    f"{'Размер':<12}"
    f"{'1 поток':<15}"
    f"{'2 потока':<15}"
    f"{'Ускорение':<15}"
    f"{'4 потока':<15}"
    f"{'Ускорение':<15}"
    f"{'8 потоков':<15}"
)

for n in sizes:
    t1 = means[(n, 1)]
    t2 = means[(n, 2)]
    t4 = means[(n, 4)]
    t8 = means[(n, 8)]

    print(
        f"{n:<12}"
        f"{t1:<15.6f}"
        f"{t2:<15.6f}"
        f"{t1 / t2:<15.3f}"
        f"{t4:<15.6f}"
        f"{t1 / t4:<15.3f}"
        f"{t8:<15.6f}"
    )

print("\nГрафик сохранён в performance.png")
