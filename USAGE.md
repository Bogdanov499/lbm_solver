# Руководство по использованию LBM Solver

## Содержание
1. [Быстрый старт](#быстрый-старт)
2. [Архитектура проекта](#архитектура-проекта)
3. [Компоненты системы](#компоненты-системы)
4. [Создание собственной симуляции](#создание-собственной-симуляции)
5. [Визуализация результатов](#визуализация-результатов)
6. [Расширение функциональности](#расширение-функциональности)

---

## Быстрый старт

### Сборка проекта

```bash
cd lbm_solver
mkdir build && cd build
cmake ..
make -j
```

### Запуск примера

```bash
cd examples
./cylinder_flow
```

Результаты будут сохранены в `./output/cylinder_*.vtk`

---

## Архитектура проекта

### Структура каталогов

```
lbm_solver/
├── include/              # Заголовочные файлы
│   ├── core/            # Базовые типы данных
│   ├── lattice/         # Схемы решетки (D3Q19, D3Q27)
│   ├── physics/         # Физические модели
│   ├── boundary/        # Граничные условия
│   ├── solver/          # CPU/GPU решатели
│   ├── geometry/        # Генератор геометрии
│   └── io/              # Вывод данных (VTK, HDF5)
├── src/                 # Реализация
├── examples/            # Примеры использования
└── tests/               # Тесты
```

### Философия дизайна

1. **Модульность**: Каждый компонент независим и может быть заменен
2. **Расширяемость**: Легко добавить новые физические модели или граничные условия
3. **Производительность**: Оптимизация для CPU с заделом на GPU
4. **Читаемость**: Код документирован и понятен

---

## Компоненты системы

### 1. Lattice (Схема решетки)

**Что это**: Определяет дискретные направления скоростей частиц.

**Доступные схемы**:
- `D3Q19`: 19 направлений (стандарт для 3D)
- `D3Q27`: 27 направлений (более точная)

**Использование**:
```cpp
#include "lattice/d3q19.hpp"

auto lattice = std::make_shared<D3Q19Lattice>();
std::cout << "Скорость звука: " << lattice->getSpeedOfSound() << std::endl;
```

**Ключевые методы**:
- `getQ()` - количество направлений
- `getDirection(i)` - вектор скорости для направления i
- `getWeight(i)` - вес для направления i
- `getOpposite(i)` - противоположное направление (для bounce-back)

---

### 2. DataStorage (Хранение данных)

**Что это**: Управляет памятью для функций распределения f_i(x,y,z) и макропеременных.

**Использование**:
```cpp
#include "solver/data_storage.hpp"

DomainSize domain(Nx, Ny, Nz);
auto storage = std::make_shared<DataStorage>(domain, lattice);

// Инициализация равновесным распределением
storage->initializeEquilibrium(rho0, u0);

// Доступ к данным
Real f = storage->getF(x, y, z, i);
MacroVars vars = storage->getMacroVars(x, y, z);
```

**Внутренняя организация**: 
- SoA (Structure of Arrays) для эффективности кеша CPU
- Double buffering для streaming шага

---

### 3. PhysicsModel (Физическая модель)

**Что это**: Реализует оператор столкновений (collision operator).

**Доступные модели**:
- `NavierStokesIsothermal`: BGK аппроксимация для изотермических течений

**Использование**:
```cpp
#include "physics/navier_stokes_isothermal.hpp"

Real nu = 0.02;  // Кинематическая вязкость
auto physics = std::make_shared<NavierStokesIsothermal>(lattice, nu);

std::cout << "Время релаксации τ: " << physics->getTau() << std::endl;
```

**Формула BGK**: `f_i* = f_i - ω(f_i - f_i^eq)`

где `ω = 1/τ`, а `τ` связано с вязкостью: `ν = c_s² × (τ - 0.5)`

**Расширение**: Создайте класс, наследующий `PhysicsModelBase`, для добавления:
- Тепловых эффектов
- Многокомпонентных потоков
- MRT (Multiple Relaxation Time) моделей

---

### 4. BoundaryConditions (Граничные условия)

**Что это**: Определяют поведение на границах расчетной области.

**Доступные условия**:

#### BounceBack - твердые стенки
```cpp
#include "boundary/bounce_back.hpp"

auto bb_bc = std::make_shared<BounceBackBC>(lattice);
auto solid_nodes = geometry->getSolidNodes();
solver->addBoundaryCondition(bb_bc, solid_nodes);
```

#### ZouHe - inlet/outlet
```cpp
#include "boundary/zou_he.hpp"

// Inlet с заданной скоростью
Vec3R inlet_velocity(0.1, 0.0, 0.0);
auto inlet_bc = std::make_shared<ZouHeBC>(
    lattice, BoundaryNormal::X_MIN, inlet_velocity);

// Outlet с заданной плотностью
auto outlet_bc = std::make_shared<ZouHeBC>(
    lattice, BoundaryNormal::X_MAX, 1.0);
```

#### Periodic - периодические границы
```cpp
#include "boundary/periodic.hpp"

auto periodic_bc = std::make_shared<PeriodicBC>(
    lattice, BoundaryNormal::Z_MIN);
```

---

### 5. GeometryManager (Геометрия)

**Что это**: Управляет геометрией расчетной области и маркировкой узлов.

**Использование**:
```cpp
#include "geometry/geometry_manager.hpp"

auto geometry = std::make_shared<GeometryManager>(domain);

// Инициализация
geometry->initializeAllFluid();

// Добавление объектов
Vec3R center(50, 50, 25);
geometry->addCylinder(center, radius, 2);  // Ось Z
geometry->addSphere(center, radius);
geometry->addBox(min_corner, max_corner);

// Установка inlet/outlet
geometry->setInlet(BoundaryNormal::X_MIN, 0);
geometry->setOutlet(BoundaryNormal::X_MAX, Nx-1);

// Получение узлов
auto solid_nodes = geometry->getSolidNodes();
```

---

### 6. CPUSolver (Решатель)

**Что это**: Главный цикл LBM симуляции.

**Использование**:
```cpp
#include "solver/cpu_solver.hpp"

auto solver = std::make_shared<CPUSolver>(storage, physics, geometry);

// Добавление граничных условий
solver->addBoundaryCondition(bc, nodes);

// Инициализация
solver->initialize(rho0, u0);

// Главный цикл
for (int step = 0; step < max_steps; ++step) {
    solver->step();
    
    if (step % output_interval == 0) {
        vtk_writer->write(*storage, *geometry, step);
    }
}
```

**Алгоритм одного шага**:
1. **Collision**: Применение оператора столкновений
2. **Streaming**: Перенос частиц по направлениям
3. **Boundary Conditions**: Применение граничных условий
4. **Update Macros**: Обновление ρ и u

---

### 7. VTKWriter (Вывод данных)

**Что это**: Сохранение результатов в формат VTK для ParaView.

**Использование**:
```cpp
#include "io/vtk_writer.hpp"

auto vtk_writer = std::make_shared<VTKWriter>("./output");
vtk_writer->setFilePrefix("simulation");

// Сохранение геометрии
vtk_writer->writeGeometry(*geometry);

// Сохранение данных потока
vtk_writer->write(*storage, *geometry, timestep);
```

**Сохраняемые поля**:
- Скалярные: плотность, давление, модуль скорости
- Векторные: скорость (ux, uy, uz)
- Типы узлов (для визуализации геометрии)

---

## Создание собственной симуляции

### Шаблон

```cpp
#include "core/types.hpp"
#include "lattice/d3q19.hpp"
#include "solver/data_storage.hpp"
#include "physics/navier_stokes_isothermal.hpp"
#include "boundary/bounce_back.hpp"
#include "boundary/zou_he.hpp"
#include "geometry/geometry_manager.hpp"
#include "solver/cpu_solver.hpp"
#include "io/vtk_writer.hpp"

using namespace lbm;

int main() {
    // 1. Параметры
    const Index Nx = 200, Ny = 100, Nz = 10;
    const Real nu = 0.01;
    const Real u_inlet = 0.1;
    
    // 2. Создание компонентов
    DomainSize domain(Nx, Ny, Nz);
    auto lattice = std::make_shared<D3Q19Lattice>();
    auto storage = std::make_shared<DataStorage>(domain, lattice);
    auto physics = std::make_shared<NavierStokesIsothermal>(lattice, nu);
    auto geometry = std::make_shared<GeometryManager>(domain);
    
    // 3. Настройка геометрии
    geometry->initializeAllFluid();
    // ... добавление объектов ...
    
    // 4. Создание решателя
    auto solver = std::make_shared<CPUSolver>(storage, physics, geometry);
    
    // 5. Граничные условия
    // ... добавление BC ...
    
    // 6. Инициализация
    solver->initialize(1.0, Vec3R(u_inlet, 0, 0));
    
    // 7. Главный цикл
    auto vtk_writer = std::make_shared<VTKWriter>("./output");
    
    for (Index step = 1; step <= 10000; ++step) {
        solver->step();
        
        if (step % 100 == 0) {
            vtk_writer->write(*storage, *geometry, step);
        }
    }
    
    return 0;
}
```

---

## Визуализация результатов

### Использование ParaView

1. **Установка ParaView**: [paraview.org](https://www.paraview.org/)

2. **Открытие файлов**:
   - File → Open → Выберите `cylinder_*.vtk`
   - Выберите все файлы для анимации
   - Apply

3. **Визуализация скорости**:
   - В выпадающем списке выберите "velocity_magnitude"
   - Настройте цветовую шкалу

4. **Анимация**:
   - Нажмите кнопку Play для просмотра эволюции потока
   - Для вихревой дорожки Кармана увидите периодическое отделение вихрей

5. **Расширенная визуализация**:
   - Filters → Alphabetical → Glyph (для векторов скорости)
   - Filters → Alphabetical → Stream Tracer (для линий тока)

---

## Расширение функциональности

### Добавление новой физической модели

```cpp
#include "physics/physics_model_base.hpp"

class MyPhysicsModel : public PhysicsModelBase {
public:
    MyPhysicsModel(/* параметры */);
    
    Real computeEquilibrium(Index i, Real rho, const Vec3R& u) const override {
        // Ваша формула для f_i^eq
    }
    
    Real collision(Real f, Index i, Real rho, const Vec3R& u) const override {
        // Ваш оператор столкновений
    }
    
    std::string getName() const override { return "My Model"; }
    // ... остальные методы ...
};
```

### Добавление нового граничного условия

```cpp
#include "boundary/boundary_condition_base.hpp"

class MyBoundaryCondition : public BoundaryConditionBase {
public:
    void apply(DataStorage& storage, 
              const std::vector<Vec3i>& nodes) override {
        for (const auto& node : nodes) {
            // Ваша логика граничного условия
        }
    }
    
    std::string getName() const override { return "My BC"; }
};
```

---

## Важные физические параметры

### Число Рейнольдса
**Re = U × L / ν**

Определяет режим течения:
- Re < 1: ламинарное, вязкое
- Re ~ 100-200: переход к турбулентности, вихревая дорожка Кармана
- Re > 1000: турбулентное

### Число Маха
**Ma = U / c_s**

Должно быть **Ma << 1** (обычно < 0.3) для несжимаемости в LBM.

### Время релаксации
**τ = ν / c_s² + 0.5**

Должно быть **τ > 0.5** для численной устойчивости.

### Безразмерные единицы

В LBM используются безразмерные единицы решетки:
- Δx = 1 (шаг сетки)
- Δt = 1 (шаг по времени)
- c_s = 1/√3 (скорость звука)

Для перехода к физическим единицам используйте масштабирование.

---

## Советы по производительности

1. **Размер сетки**: Начните с небольших размеров для отладки
2. **OpenMP**: Установите OpenMP для автоматической параллелизации циклов
3. **Компиляция**: Используйте `-O3 -march=native` для оптимизации
4. **Вывод данных**: Не сохраняйте каждый шаг, только каждый N-ый
5. **Профилирование**: Используйте `perf` или `gprof` для поиска узких мест

---

## Следующие шаги

- [ ] Реализовать HDF5 writer для больших данных
- [ ] Добавить CUDA решатель для GPU
- [ ] Реализовать тепловую модель
- [ ] Добавить многокомпонентные течения
- [ ] Реализовать MRT (Multiple Relaxation Time) модель
- [ ] Добавить unit тесты

---

## Полезные ссылки

- [ParaView](https://www.paraview.org/) - визуализация
- [The Lattice Boltzmann Method](https://doi.org/10.1007/978-3-319-44649-3) - учебник
- [palabos.org](http://www.palabos.org/) - параллельный LBM солвер (для вдохновения)

---

**Удачи в изучении LBM и вычислительной гидродинамики! 🚀**

