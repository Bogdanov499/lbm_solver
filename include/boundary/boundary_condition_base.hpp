#pragma once

#include "core/types.hpp"
#include "lattice/lattice_base.hpp"
#include "solver/data_storage.hpp"
#include <memory>
#include <vector>

namespace lbm {

/**
 * @brief Базовый класс для граничных условий
 * 
 * Граничные условия применяются к определенным узлам сетки
 * и модифицируют функции распределения для обеспечения
 * нужного физического поведения на границах.
 */
class BoundaryConditionBase {
public:
    virtual ~BoundaryConditionBase() = default;
    
    /**
     * @brief Применить граничное условие
     * @param storage хранилище данных
     * @param nodes список узлов, к которым применяется условие
     */
    virtual void apply(DataStorage& storage, 
                      const std::vector<Vec3i>& nodes) = 0;
    
    /**
     * @brief Получить имя граничного условия
     */
    virtual std::string getName() const = 0;

protected:
    BoundaryConditionBase() = default;
};

} // namespace lbm

