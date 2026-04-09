import matplotlib.pyplot as plt

# --- Ввод данных ---
# Число ядер
cores = [1, 2, 4, 8, 16]

# Время работы программы для каждого числа ядер (секунды)
# Вставь свои замеры здесь
time_variant1 = [38.166790, 38.636543, 19.170250, 4.933923, 2.559076]
time_variant2 = [38.152501, 38.714106, 19.269523, 4.932962, 2.559034]

# --- Расчёт ускорения и эффективности ---
def speedup(time_list):
    T1 = time_list[0]
    return [T1 / t for t in time_list]

def efficiency(speedup_list, cores):
    return [s / c for s, c in zip(speedup_list, cores)]

speedup_v1 = speedup(time_variant1)
efficiency_v1 = efficiency(speedup_v1, cores)

speedup_v2 = speedup(time_variant2)
efficiency_v2 = efficiency(speedup_v2, cores)

# --- Построение графиков ---
plt.figure(figsize=(15, 5))

# 1. Время работы
plt.subplot(1, 3, 1)
plt.plot(cores, time_variant1, 'o-', label='Вариант 1')
plt.plot(cores, time_variant2, 's--', label='Вариант 2')
plt.xlabel('Число ядер')
plt.ylabel('Время, с')
plt.title('Время работы')
plt.grid(True)
plt.legend()

# 2. Ускорение
plt.subplot(1, 3, 2)
plt.plot(cores, speedup_v1, 'o-', label='Вариант 1')
plt.plot(cores, speedup_v2, 's--', label='Вариант 2')
plt.xlabel('Число ядер')
plt.ylabel('Ускорение')
plt.title('Ускорение')
plt.grid(True)
plt.legend()

# 3. Эффективность
plt.subplot(1, 3, 3)
plt.plot(cores, efficiency_v1, 'o-', label='Вариант 1')
plt.plot(cores, efficiency_v2, 's--', label='Вариант 2')
plt.xlabel('Число ядер')
plt.ylabel('Эффективность')
plt.title('Эффективность')
plt.grid(True)
plt.legend()

plt.tight_layout()
plt.show()
