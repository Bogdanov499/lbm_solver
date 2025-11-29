#include "core/case_builder.hpp"
#include "core/factory.hpp"
#include "physics/navier_stokes_isothermal.hpp"
#include <iostream>
#include <iomanip>

namespace lbm {

CaseBuilder::CaseBuilder(const CaseConfig& config) : config_(config) {
    std::cout << "\n========================================" << std::endl;
    std::cout << "  LBM Solver: " << config_.simulation.name << std::endl;
    std::cout << "========================================\n" << std::endl;
    
    // Строим все компоненты
    buildLattice();
    buildStorage();
    buildPhysics();
    buildGeometry();
    buildSolver();
    buildBoundaryConditions();
    buildOutput();
    
    std::cout << "\n=== Case built successfully ===" << std::endl;
}

void CaseBuilder::buildLattice() {
    std::cout << "Building lattice: " << config_.lattice.type << std::endl;
    lattice_ = LatticeFactory::create(config_.lattice.type);
}

void CaseBuilder::buildStorage() {
    std::cout << "Building data storage..." << std::endl;
    DomainSize domain(config_.domain.Nx, config_.domain.Ny, config_.domain.Nz);
    storage_ = std::make_shared<DataStorage>(domain, lattice_);
    std::cout << "  Domain: " << config_.domain.Nx << " x " 
              << config_.domain.Ny << " x " << config_.domain.Nz << std::endl;
}

void CaseBuilder::buildPhysics() {
    std::cout << "Building physics model: " << config_.physics.model << std::endl;
    physics_ = PhysicsFactory::create(config_.physics, lattice_);
    std::cout << "  Viscosity: " << config_.physics.viscosity << std::endl;
    
    if (config_.physics.model == "NavierStokesIsothermal") {
        auto ns = std::dynamic_pointer_cast<NavierStokesIsothermal>(physics_);
        std::cout << "  Relaxation time tau: " << ns->getTau() << std::endl;
    }
}

void CaseBuilder::buildGeometry() {
    std::cout << "Building geometry..." << std::endl;
    DomainSize domain(config_.domain.Nx, config_.domain.Ny, config_.domain.Nz);
    geometry_ = std::make_shared<GeometryManager>(domain);
    
    // Инициализируем все как FLUID
    geometry_->initializeAllFluid();
    
    // Применяем объекты
    for (const auto& obj : config_.geometry.objects) {
        applyGeometryObject(obj);
    }
    
    // TODO: Если указан mesh_file - загрузить из файла
    
    geometry_->printStatistics();
}

void CaseBuilder::applyGeometryObject(const GeometryObjectConfig& obj) {
    std::cout << "  Adding " << obj.type << " (" << obj.node_type << ")" << std::endl;
    
    if (obj.type == "cylinder") {
        geometry_->addCylinder(obj.center, obj.radius, obj.axis);
    } else if (obj.type == "sphere") {
        geometry_->addSphere(obj.center, obj.radius);
    } else if (obj.type == "box") {
        geometry_->addBox(obj.min_corner, obj.max_corner);
    } else if (obj.type == "walls") {
        // Добавляем стенки
        const DomainSize& domain = geometry_->getDomainSize();
        for (const auto& boundary : obj.boundaries) {
            if (boundary == "x_min") {
                for (Index iz = 0; iz < domain.Nz; ++iz) {
                    for (Index iy = 0; iy < domain.Ny; ++iy) {
                        geometry_->setNodeType(0, iy, iz, NodeType::SOLID);
                    }
                }
            } else if (boundary == "x_max") {
                for (Index iz = 0; iz < domain.Nz; ++iz) {
                    for (Index iy = 0; iy < domain.Ny; ++iy) {
                        geometry_->setNodeType(domain.Nx-1, iy, iz, NodeType::SOLID);
                    }
                }
            } else if (boundary == "y_min") {
                for (Index iz = 0; iz < domain.Nz; ++iz) {
                    for (Index ix = 0; ix < domain.Nx; ++ix) {
                        geometry_->setNodeType(ix, 0, iz, NodeType::SOLID);
                    }
                }
            } else if (boundary == "y_max") {
                for (Index iz = 0; iz < domain.Nz; ++iz) {
                    for (Index ix = 0; ix < domain.Nx; ++ix) {
                        geometry_->setNodeType(ix, domain.Ny-1, iz, NodeType::SOLID);
                    }
                }
            }
            // z_min, z_max аналогично
        }
    }
}

void CaseBuilder::buildSolver() {
    std::cout << "Building solver..." << std::endl;
    solver_ = std::make_shared<CPUSolver>(storage_, physics_, geometry_);
}

void CaseBuilder::buildBoundaryConditions() {
    std::cout << "Building boundary conditions..." << std::endl;
    
    for (const auto& bc_config : config_.boundary_conditions) {
        std::cout << "  Adding " << bc_config.type;
        if (!bc_config.location.empty()) {
            std::cout << " at " << bc_config.location;
        }
        std::cout << std::endl;
        
        auto bc = BoundaryConditionFactory::create(bc_config, lattice_);
        
        // Определяем узлы для применения
        std::vector<Vec3i> nodes;
        
        if (bc_config.apply_to == "solid") {
            nodes = geometry_->getSolidNodes();
        } else if (bc_config.apply_to == "inlet") {
            nodes = geometry_->getInletNodes();
        } else if (bc_config.apply_to == "outlet") {
            nodes = geometry_->getOutletNodes();
        } else if (bc_config.type == "ZouHe") {
            // Для ZouHe определяем узлы по location
            const DomainSize& domain = geometry_->getDomainSize();
            if (bc_config.location == "x_min") {
                for (Index iz = 0; iz < domain.Nz; ++iz) {
                    for (Index iy = 0; iy < domain.Ny; ++iy) {
                        if (geometry_->getNodeType(0, iy, iz) != NodeType::SOLID) {
                            nodes.push_back(Vec3i(0, iy, iz));
                        }
                    }
                }
            } else if (bc_config.location == "x_max") {
                for (Index iz = 0; iz < domain.Nz; ++iz) {
                    for (Index iy = 0; iy < domain.Ny; ++iy) {
                        if (geometry_->getNodeType(domain.Nx-1, iy, iz) != NodeType::SOLID) {
                            nodes.push_back(Vec3i(domain.Nx-1, iy, iz));
                        }
                    }
                }
            }
            // y и z аналогично
        }
        
        solver_->addBoundaryCondition(bc, nodes);
    }
}

void CaseBuilder::buildOutput() {
    std::cout << "Building output..." << std::endl;
    vtk_writer_ = std::make_shared<VTKWriter>(config_.simulation.output_dir);
    vtk_writer_->setFilePrefix(config_.simulation.name);
    std::cout << "  Output directory: " << config_.simulation.output_dir << std::endl;
}

void CaseBuilder::run() {
    std::cout << "\n=== Starting simulation ===" << std::endl;
    std::cout << "Max steps: " << config_.simulation.max_steps << std::endl;
    std::cout << "Output interval: " << config_.simulation.output_interval << std::endl;
    
    // Инициализация
    solver_->initialize(config_.initial.density, config_.initial.velocity);
    
    // Сохраняем геометрию
    vtk_writer_->writeGeometry(*geometry_);
    
    // Сохраняем начальное состояние
    vtk_writer_->write(*storage_, *geometry_, 0);
    
    // Главный цикл
    for (Index step = 1; step <= config_.simulation.max_steps; ++step) {
        solver_->step();
        
        if (step % config_.simulation.output_interval == 0) {
            std::cout << "Step " << step << " / " << config_.simulation.max_steps 
                      << " (" << (100.0 * step / config_.simulation.max_steps) << "%)" << std::endl;
            vtk_writer_->write(*storage_, *geometry_, step);
        }
    }
    
    std::cout << "\n=== Simulation completed ===" << std::endl;
    std::cout << "Results saved in " << config_.simulation.output_dir << std::endl;
}

} // namespace lbm

