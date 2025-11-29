#pragma once

#include "boundary/boundary_condition_base.hpp"

namespace lbm {

/**
 * @brief Тип граничного условия Zou-He
 */
enum class ZouHeType {
    VELOCITY_INLET,  // Заданная скорость на входе
    PRESSURE_OUTLET  // Заданное давление (плотность) на выходе
};

/**
 * @brief Направление нормали к границе
 */
enum class BoundaryNormal {
    X_MIN,  // Граница в плоскости x = 0
    X_MAX,  // Граница в плоскости x = Nx-1
    Y_MIN,  // Граница в плоскости y = 0
    Y_MAX,  // Граница в плоскости y = Ny-1
    Z_MIN,  // Граница в плоскости z = 0
    Z_MAX   // Граница в плоскости z = Nz-1
};

/**
 * @brief Граничное условие Zou-He для inlet/outlet
 * 
 * Zou-He это точное граничное условие для LBM, которое позволяет
 * задавать скорость или плотность на границе.
 * 
 * Основная идея:
 * 1. Известные величины: касательные компоненты скорости и либо нормальная
 *    скорость (inlet), либо плотность (outlet)
 * 2. Неизвестные функции распределения определяются из условий:
 *    - Сохранение массы: Σf_i = ρ
 *    - Сохранение импульса: Σc_i*f_i = ρu
 *    - Bounce-back для не-равновесной части
 * 
 * Ссылка: Zou, Q., & He, X. (1997). Physics of Fluids, 9(6), 1591-1598.
 */
class ZouHeBC : public BoundaryConditionBase {
public:
    /**
     * @brief Конструктор для inlet с заданной скоростью
     */
    ZouHeBC(std::shared_ptr<LatticeBase> lattice,
            BoundaryNormal normal,
            const Vec3R& velocity);
    
    /**
     * @brief Конструктор для outlet с заданной плотностью
     */
    ZouHeBC(std::shared_ptr<LatticeBase> lattice,
            BoundaryNormal normal,
            Real density);
    
    void apply(DataStorage& storage, 
              const std::vector<Vec3i>& nodes) override;
    
    std::string getName() const override;

private:
    std::shared_ptr<LatticeBase> lattice_;
    BoundaryNormal normal_;
    ZouHeType type_;
    Vec3R velocity_;  // Для VELOCITY_INLET
    Real density_;    // Для PRESSURE_OUTLET
    
    // Вспомогательные функции для разных ориентаций
    void applyXMin(DataStorage& storage, Index x, Index y, Index z);
    void applyXMax(DataStorage& storage, Index x, Index y, Index z);
    void applyYMin(DataStorage& storage, Index x, Index y, Index z);
    void applyYMax(DataStorage& storage, Index x, Index y, Index z);
    void applyZMin(DataStorage& storage, Index x, Index y, Index z);
    void applyZMax(DataStorage& storage, Index x, Index y, Index z);
};

} // namespace lbm

