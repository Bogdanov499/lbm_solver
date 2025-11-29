#pragma once

#include "core/types.hpp"
#include "solver/data_storage.hpp"
#include "physics/physics_model_base.hpp"
#include "boundary/boundary_condition_base.hpp"
#include "geometry/geometry_manager.hpp"
#include <memory>
#include <vector>
#include <map>

namespace lbm {

/**
 * @brief CPU решатель для LBM
 * 
 * Реализует основной цикл метода решеточных уравнений Больцмана:
 * 1. Collision - применение оператора столкновений
 * 2. Streaming - перенос частиц по направлениям
 * 3. Boundary Conditions - применение граничных условий
 * 4. Update Macros - обновление макропеременных
 */
class CPUSolver {
public:
    /**
     * @brief Конструктор
     * @param storage хранилище данных
     * @param physics физическая модель
     * @param geometry геометрия расчётной области
     */
    CPUSolver(std::shared_ptr<DataStorage> storage,
              std::shared_ptr<PhysicsModelBase> physics,
              std::shared_ptr<GeometryManager> geometry);
    
    /**
     * @brief Добавить граничное условие
     * @param bc граничное условие
     * @param nodes узлы, к которым применяется условие
     */
    void addBoundaryCondition(std::shared_ptr<BoundaryConditionBase> bc,
                              const std::vector<Vec3i>& nodes);
    
    /**
     * @brief Инициализация решателя
     * @param rho0 начальная плотность
     * @param u0 начальная скорость
     */
    void initialize(Real rho0 = 1.0, const Vec3R& u0 = Vec3R(0, 0, 0));
    
    /**
     * @brief Выполнить один временной шаг
     * @return текущий номер шага
     */
    Index step();
    
    /**
     * @brief Выполнить несколько временных шагов
     * @param n_steps количество шагов
     */
    void run(Index n_steps);
    
    /**
     * @brief Получить текущий номер шага
     */
    Index getCurrentStep() const { return current_step_; }
    
    /**
     * @brief Получить хранилище данных
     */
    std::shared_ptr<DataStorage> getStorage() const { return storage_; }
    
    /**
     * @brief Получить физическую модель
     */
    std::shared_ptr<PhysicsModelBase> getPhysics() const { return physics_; }
    
    /**
     * @brief Получить геометрию
     */
    std::shared_ptr<GeometryManager> getGeometry() const { return geometry_; }
    
    /**
     * @brief Вывести информацию о решателе
     */
    void printInfo() const;

private:
    std::shared_ptr<DataStorage> storage_;
    std::shared_ptr<PhysicsModelBase> physics_;
    std::shared_ptr<GeometryManager> geometry_;
    
    // Граничные условия с их узлами
    std::vector<std::pair<std::shared_ptr<BoundaryConditionBase>, 
                          std::vector<Vec3i>>> boundary_conditions_;
    
    Index current_step_;
    
    /**
     * @brief Шаг collision - применение оператора столкновений
     */
    void collisionStep();
    
    /**
     * @brief Шаг streaming - перенос частиц
     */
    void streamingStep();
    
    /**
     * @brief Применение граничных условий
     */
    void applyBoundaryConditions();
    
    /**
     * @brief Обновление макропеременных
     */
    void updateMacroVariables();
};

/**
 * @brief GPU решатель (заглушка для будущего)
 * 
 * В будущем здесь будет CUDA реализация с:
 * - Kernel функциями для collision и streaming
 * - Оптимизацией доступа к памяти (coalesced access)
 * - Shared memory для кеширования
 * - Асинхронными вычислениями
 */
class GPUSolver {
public:
    GPUSolver(std::shared_ptr<DataStorageGPU> storage,
              std::shared_ptr<PhysicsModelBase> physics,
              std::shared_ptr<GeometryManager> geometry) {
        // TODO: CUDA implementation
        throw std::runtime_error("GPU solver not implemented yet");
    }
    
    // TODO: Аналогичный интерфейс как у CPUSolver
    // void initialize();
    // Index step();
    // void run(Index n_steps);
};

} // namespace lbm

