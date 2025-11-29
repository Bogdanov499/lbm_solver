#pragma once

#include "boundary/boundary_condition_base.hpp"

namespace lbm {

/**
 * @brief Граничное условие Bounce-Back для твердых стенок
 * 
 * Простейшее и наиболее популярное граничное условие для no-slip стенок.
 * Частицы, движущиеся к стенке, отражаются обратно в противоположном направлении.
 * 
 * Реализация:
 * f_i(стенка) = f_opposite(i)(из жидкости)
 * 
 * Это создает условие нулевой скорости на стенке (no-slip).
 * Точка, где скорость = 0, находится на полпути между узлом жидкости и узлом стенки.
 */
class BounceBackBC : public BoundaryConditionBase {
public:
    BounceBackBC(std::shared_ptr<LatticeBase> lattice);
    
    void apply(DataStorage& storage, 
              const std::vector<Vec3i>& nodes) override;
    
    std::string getName() const override { return "Bounce-Back"; }

private:
    std::shared_ptr<LatticeBase> lattice_;
};

} // namespace lbm

