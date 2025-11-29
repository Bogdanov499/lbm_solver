#pragma once

#include "core/types.hpp"
#include "lattice/lattice_base.hpp"
#include <memory>

namespace lbm {

/**
 * @brief Базовый класс для физических моделей LBM
 * 
 * Определяет интерфейс для различных физических моделей:
 * - Изотермические течения (Navier-Stokes)
 * - Тепловые течения
 * - Многокомпонентные течения
 * - MRT (Multiple Relaxation Time) модели
 */
class PhysicsModelBase {
public:
    virtual ~PhysicsModelBase() = default;
    
    /**
     * @brief Вычисляет равновесную функцию распределения
     * @param i индекс направления
     * @param rho плотность
     * @param u скорость
     * @return f_i^eq
     */
    virtual Real computeEquilibrium(Index i, Real rho, const Vec3R& u) const = 0;
    
    /**
     * @brief Применяет оператор столкновений
     * @param f текущая функция распределения f_i
     * @param i индекс направления
     * @param rho плотность
     * @param u скорость
     * @return новая f_i после столкновения
     */
    virtual Real collision(Real f, Index i, Real rho, const Vec3R& u) const = 0;
    
    /**
     * @brief Получить имя модели
     */
    virtual std::string getName() const = 0;
    
    /**
     * @brief Получить кинематическую вязкость
     */
    virtual Real getViscosity() const = 0;
    
    /**
     * @brief Установить кинематическую вязкость
     */
    virtual void setViscosity(Real nu) = 0;

protected:
    PhysicsModelBase() = default;
};

} // namespace lbm

