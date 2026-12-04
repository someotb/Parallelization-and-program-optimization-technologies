
import csv
import math
import matplotlib.pyplot as plt
from collections import defaultdict

data = defaultdict(list)

with open("../data/results.csv", newline="") as file:
    reader = csv.DictReader(file)

    for row in reader:
        key = (row["implementation"], int(row["threads"]))
        data[key].append(row)

threads = [1, 2, 4, 8]


def geometric_mean(values):
    return math.exp(
        sum(math.log(x) for x in values) / len(values)
    )


# Среднегеометрическое времени
sequential_time = geometric_mean([
    float(row["time_seconds"])
    for row in data[("Sequential", 1)]
])

parallel_times = []

for thread_count in threads:
    values = [
        float(row["time_seconds"])
        for row in data[("OpenMP", thread_count)]
    ]

    parallel_times.append(geometric_mean(values))


# График производительности
plt.figure(figsize=(12, 8))

plt.plot(
    threads,
    [sequential_time] * len(threads),
    marker="o",
    markersize=8,
    linewidth=2,
    linestyle="--",
    label="Последовательная реализация"
)

plt.plot(
    threads,
    parallel_times,
    marker="o",
    markersize=8,
    linewidth=2,
    label="OpenMP"
)

plt.title("Зависимость времени выполнения от числа потоков")
plt.xlabel("Количество потоков")
plt.ylabel("Время выполнения (с)")
plt.xticks(threads)
plt.grid(True)
plt.legend()
plt.tight_layout()

plt.savefig("performance.png", dpi=300)
plt.show()


# Профилирование отдельных частей
print("\nПРОФИЛИРОВАНИЕ")
print("-" * 85)

print(
    f"{'Реализация':<15}"
    f"{'Потоки':<10}"
    f"{'Умножение A*x':<18}"
    f"{'Скалярные':<15}"
    f"{'Обновление':<15}"
    f"{'Общее время':<15}"
)

profile_rows = []

for implementation, thread_count in [
    ("Sequential", 1),
    ("OpenMP", 1),
    ("OpenMP", 2),
    ("OpenMP", 4),
    ("OpenMP", 8)
]:

    rows = data[(implementation, thread_count)]

    matvec = sum(
        float(r["matvec_seconds"]) for r in rows
    ) / len(rows)

    dot = sum(
        float(r["dot_seconds"]) for r in rows
    ) / len(rows)

    update = sum(
        float(r["update_seconds"]) for r in rows
    ) / len(rows)

    total = geometric_mean([
        float(r["time_seconds"]) for r in rows
    ])

    print(
        f"{implementation:<15}"
        f"{thread_count:<10}"
        f"{matvec:<18.6f}"
        f"{dot:<15.6f}"
        f"{update:<15.6f}"
        f"{total:<15.6f}"
    )

    profile_rows.append({
        "implementation": implementation,
        "threads": thread_count,
        "matvec": matvec,
        "dot": dot,
        "update": update,
        "total": total
    })


# Сохранение таблицы профилирования
with open("profiling.csv", "w", newline="") as file:
    fields = [
        "implementation", "threads",
        "matvec", "dot", "update", "total"
    ]

    writer = csv.DictWriter(file, fieldnames=fields)
    writer.writeheader()
    writer.writerows(profile_rows)


# Анализ точности
print("\nАНАЛИЗ ТОЧНОСТИ")
print("-" * 75)

print(
    f"{'Реализация':<15}"
    f"{'Потоки':<10}"
    f"{'Ошибка решения':<23}"
    f"{'Невязка':<20}"
)

for implementation, thread_count in [
    ("Sequential", 1),
    ("OpenMP", 1),
    ("OpenMP", 2),
    ("OpenMP", 4),
    ("OpenMP", 8)
]:

    rows = data[(implementation, thread_count)]

    error = max(
        float(r["error"]) for r in rows
    )

    residual = max(
        float(r["residual"]) for r in rows
    )

    print(
        f"{implementation:<15}"
        f"{thread_count:<10}"
        f"{error:<23.10e}"
        f"{residual:<20.10e}"
    )

print("\nГрафик сохранён в performance.png")
print("Таблица профилирования сохранена в profiling.csv")

print("\nТАБЛИЦА ПРОИЗВОДИТЕЛЬНОСТИ")
print("-" * 45)

print(f"{'Потоки':<12}{'Время (с)':<15}{'Ускорение':<15}")

for i, count in enumerate(threads):
    speedup = sequential_time / parallel_times[i]

    print(
        f"{count:<12}"
        f"{parallel_times[i]:<15.6f}"
        f"{speedup:<15.3f}"
    )

print(f"\nПоследовательное время: {sequential_time:.6f} с")