#pragma once

#include "core/config.hpp"
#include "lattice/lattice_base.hpp"
#include "physics/physics_model_base.hpp"
#include "boundary/boundary_condition_base.hpp"
#include "boundary/zou_he.hpp"
#include <memory>
#include <string>

namespace lbm {

/**
 * @brief Фабрика для создания схем решетки
 */
class LatticeFactory {
public:
    static std::shared_ptr<LatticeBase> create(const std::string& type);
};

/**
 * @brief Фабрика для создания физических моделей
 */
class PhysicsFactory {
public:
    static std::shared_ptr<PhysicsModelBase> create(
        const PhysicsConfig& config,
        std::shared_ptr<LatticeBase> lattice
    );
};

/**
 * @brief Фабрика для создания граничных условий
 */
class BoundaryConditionFactory {
public:
    static std::shared_ptr<BoundaryConditionBase> create(
        const BoundaryConditionConfig& config,
        std::shared_ptr<LatticeBase> lattice
    );
    
    static BoundaryNormal parseLocation(const std::string& location);
};

} // namespace lbm

