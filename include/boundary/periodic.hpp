#pragma once

#include "boundary/boundary_condition_base.hpp"
#include "boundary/zou_he.hpp"  // Для BoundaryNormal

namespace lbm {

/**
 * @brief Периодические граничные условия
 * 
 * Частицы, выходящие с одной стороны домена, входят с противоположной.
 * Это создает бесконечный домен, полезно для симуляции потоков
 * без влияния входных/выходных границ.
 * 
 * Реализация:
 * f_i(0, y, z) = f_i(Nx-1, y, z)
 * f_i(Nx-1, y, z) = f_i(0, y, z)
 * 
 * Аналогично для Y и Z направлений.
 */
class PeriodicBC : public BoundaryConditionBase {
public:
    PeriodicBC(std::shared_ptr<LatticeBase> lattice,
               BoundaryNormal normal);
    
    void apply(DataStorage& storage, 
              const std::vector<Vec3i>& nodes) override;
    
    std::string getName() const override { return "Periodic"; }

private:
    std::shared_ptr<LatticeBase> lattice_;
    BoundaryNormal normal_;
    
    void applyPeriodicX(DataStorage& storage);
    void applyPeriodicY(DataStorage& storage);
    void applyPeriodicZ(DataStorage& storage);
};

} // namespace lbm

