
import csv
import math
import matplotlib.pyplot as plt
from collections import defaultdict

data = defaultdict(list)

with open("data/results.csv", newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        algorithm = int(row["algorithm"])
        threads = int(row["threads"])
        time = float(row["time_seconds"])

        data[(algorithm, threads)].append(time)

threads_list = [1, 2, 4, 16]

algorithms = {
    0: "Ленточное разбиение",
    1: "Блочное разбиение",
    2: "Блочное разбиение с учётом кэша",
    3: "Блочное разбиение с обходом строк"
}

plt.figure(figsize=(12, 8))

for algorithm, name in algorithms.items():
    times = []

    for threads in threads_list:
        runs = data[(algorithm, threads)]

        # Среднегеометрическое время
        average = math.prod(runs) ** (1 / len(runs))
        times.append(average)

    plt.plot(
        threads_list,
        times,
        marker="o",
        markersize=8,
        linewidth=2,
        label=name
    )

plt.title("Зависимость времени выполнения от числа потоков")
plt.xlabel("Количество потоков")
plt.ylabel("Время выполнения (с)")
plt.xticks(threads_list)
plt.grid(True)
plt.legend()
plt.tight_layout()
plt.savefig("performance.png", dpi=300)
plt.show()
