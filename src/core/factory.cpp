#include "core/factory.hpp"
#include "lattice/d3q19.hpp"
#include "lattice/d3q27.hpp"
#include "physics/navier_stokes_isothermal.hpp"
#include "boundary/bounce_back.hpp"
#include "boundary/zou_he.hpp"
#include "boundary/periodic.hpp"
#include <stdexcept>

namespace lbm {

std::shared_ptr<LatticeBase> LatticeFactory::create(const std::string& type) {
    if (type == "D3Q19") {
        return std::make_shared<D3Q19Lattice>();
    } else if (type == "D3Q27") {
        return std::make_shared<D3Q27Lattice>();
    } else {
        throw std::runtime_error("Unknown lattice type: " + type);
    }
}

std::shared_ptr<PhysicsModelBase> PhysicsFactory::create(
    const PhysicsConfig& config,
    std::shared_ptr<LatticeBase> lattice
) {
    if (config.model == "NavierStokesIsothermal") {
        return std::make_shared<NavierStokesIsothermal>(lattice, config.viscosity);
    } else {
        throw std::runtime_error("Unknown physics model: " + config.model);
    }
}

std::shared_ptr<BoundaryConditionBase> BoundaryConditionFactory::create(
    const BoundaryConditionConfig& config,
    std::shared_ptr<LatticeBase> lattice
) {
    if (config.type == "BounceBack") {
        return std::make_shared<BounceBackBC>(lattice);
    } else if (config.type == "ZouHe") {
        BoundaryNormal normal = parseLocation(config.location);
        
        if (config.bc_type == "velocity_inlet") {
            return std::make_shared<ZouHeBC>(lattice, normal, config.velocity);
        } else if (config.bc_type == "pressure_outlet") {
            return std::make_shared<ZouHeBC>(lattice, normal, config.density);
        } else {
            throw std::runtime_error("Unknown ZouHe bc_type: " + config.bc_type);
        }
    } else if (config.type == "Periodic") {
        BoundaryNormal normal = parseLocation(config.location);
        return std::make_shared<PeriodicBC>(lattice, normal);
    } else {
        throw std::runtime_error("Unknown boundary condition type: " + config.type);
    }
}

BoundaryNormal BoundaryConditionFactory::parseLocation(const std::string& location) {
    if (location == "x_min") return BoundaryNormal::X_MIN;
    if (location == "x_max") return BoundaryNormal::X_MAX;
    if (location == "y_min") return BoundaryNormal::Y_MIN;
    if (location == "y_max") return BoundaryNormal::Y_MAX;
    if (location == "z_min") return BoundaryNormal::Z_MIN;
    if (location == "z_max") return BoundaryNormal::Z_MAX;
    
    throw std::runtime_error("Unknown location: " + location);
}

} // namespace lbm

