# Cases - Библиотека задач

Эта директория содержит готовые конфигурации для различных задач CFD.

## Структура

Каждая задача находится в отдельной поддиректории и содержит:
- `config.yaml` - конфигурационный файл
- `README.md` - описание задачи
- `mesh.vtk` (опционально) - геометрия из файла

## Доступные задачи

### 1. `cylinder_flow/` - Обтекание цилиндра (базовая)
- **Параметры**: Re ≈ 0.8 (вязкое течение)
- **Время расчета**: ~1-2 минуты
- **Результат**: Симметричное обтекание

**Запуск:**
```bash
cd build
./lbm --config ../cases/cylinder_flow/config.yaml
```

### 2. `cylinder_karman/` - Вихревая дорожка Кармана
- **Параметры**: Re ≈ 100 (переходный режим)
- **Время расчета**: ~5-10 минут
- **Результат**: Периодическое отделение вихрей

**Запуск:**
```bash
cd build
./lbm --config ../cases/cylinder_karman/config.yaml
```

**⚠️ Внимание**: Требует больше времени и может быть нестабильна. Следите за значениями плотности.

### 3. `simple_channel/` - Простое течение
- **Параметры**: Канал без препятствий
- **Время расчета**: <1 минута
- **Результат**: Развитие профиля Пуазейля

**Запуск:**
```bash
cd build
./lbm --config ../cases/simple_channel/config.yaml
```

---

## Создание своей задачи

### Шаг 1: Создайте директорию
```bash
mkdir cases/my_case
```

### Шаг 2: Создайте config.yaml

Используйте один из примеров как шаблон:
```bash
cp cases/cylinder_flow/config.yaml cases/my_case/config.yaml
```

### Шаг 3: Измените параметры

Отредактируйте `config.yaml`:
- Размер домена
- Параметры потока (скорость, вязкость)
- Геометрию объектов
- Граничные условия

### Шаг 4: Запустите
```bash
cd build
./lbm --config ../cases/my_case/config.yaml
```

---

## Формат конфигурационного файла

### Полный пример

```yaml
simulation:
  name: "My_Simulation"      # Имя (используется в именах файлов)
  max_steps: 1000            # Количество временных шагов
  output_interval: 100       # Сохранять каждые N шагов
  output_dir: "./output"     # Директория для результатов

domain:
  size: [Nx, Ny, Nz]         # Размер расчетной области

lattice:
  type: "D3Q19"              # или "D3Q27"

physics:
  model: "NavierStokesIsothermal"
  viscosity: 0.1             # Кинематическая вязкость ν

initial_conditions:
  density: 1.0               # Начальная плотность ρ₀
  velocity: [ux, uy, uz]     # Начальная скорость

geometry:
  objects:
    # Цилиндр
    - type: "cylinder"
      center: [x, y, z]
      radius: R
      axis: 2               # 0=X, 1=Y, 2=Z
      node_type: "solid"
    
    # Сфера
    - type: "sphere"
      center: [x, y, z]
      radius: R
      node_type: "solid"
    
    # Параллелепипед
    - type: "box"
      min_corner: [x1, y1, z1]
      max_corner: [x2, y2, z2]
      node_type: "solid"
    
    # Стенки
    - type: "walls"
      boundaries: ["x_min", "x_max", "y_min", "y_max", "z_min", "z_max"]
      node_type: "solid"

boundary_conditions:
  # Вход с заданной скоростью
  - type: "ZouHe"
    location: "x_min"       # x_min, x_max, y_min, y_max, z_min, z_max
    bc_type: "velocity_inlet"
    velocity: [ux, uy, uz]
  
  # Выход с заданным давлением
  - type: "ZouHe"
    location: "x_max"
    bc_type: "pressure_outlet"
    density: 1.0
  
  # Bounce-back на твердых поверхностях
  - type: "BounceBack"
    apply_to: "solid"       # solid, inlet, outlet
  
  # Периодические границы
  - type: "Periodic"
    location: "z_min"       # Пара z_min-z_max будет периодической
```

---

## Рекомендации по параметрам

### Число Рейнольдса
```
Re = U × L / ν
```

где:
- U - характерная скорость (обычно u_inlet)
- L - характерный размер (диаметр цилиндра)
- ν - вязкость

**Рекомендуемые диапазоны:**
- Re < 10: ламинарное вязкое течение
- Re ~ 50-100: переход к турбулентности
- Re ~ 100-200: вихревая дорожка Кармана

### Число Маха
```
Ma = U / c_s
```

где c_s = 1/√3 ≈ 0.577

**Требование**: Ma < 0.1 (лучше < 0.05) для несжимаемости

**Рекомендация**: Используйте `u_inlet ≤ 0.05`

### Время релаксации
```
τ = ν / c_s² + 0.5
```

**Требование**: τ > 0.5 для стабильности

**Рекомендация**: τ > 0.6 (ν > 0.03)

---

## Проверка стабильности

После запуска проверьте файлы:
```bash
head -30 output/your_case/Your_Name_000100.vtk
```

**Хорошо** если:
- Плотность: 0.9 - 1.1
- Нет NaN или Inf
- Значения разумные

**Плохо** если:
- Плотность > 10 или < 0.1
- NaN или Inf
- Огромные числа (10^10+)

→ Уменьшите скорость или увеличьте вязкость!

---

## Визуализация

После завершения симуляции:

```bash
# Результаты в:
ls output/your_case/

# Откройте в ParaView:
# File -> Open -> выберите все .vtk файлы
# Apply -> Color by: velocity_magnitude -> Play
```

Подробнее: см. `VISUALIZATION_GUIDE.md`

---

**Удачи в экспериментах!** 🚀

