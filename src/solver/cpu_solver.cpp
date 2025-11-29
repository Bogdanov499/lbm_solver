#include "solver/cpu_solver.hpp"
#include <iostream>
#include <iomanip>

#ifdef _OPENMP
#include <omp.h>
#endif

namespace lbm {

CPUSolver::CPUSolver(std::shared_ptr<DataStorage> storage,
                     std::shared_ptr<PhysicsModelBase> physics,
                     std::shared_ptr<GeometryManager> geometry)
    : storage_(storage), physics_(physics), geometry_(geometry), current_step_(0) {
    
    if (!storage_ || !physics_ || !geometry_) {
        throw std::runtime_error("Null pointer in CPUSolver constructor");
    }
}

void CPUSolver::addBoundaryCondition(std::shared_ptr<BoundaryConditionBase> bc,
                                     const std::vector<Vec3i>& nodes) {
    boundary_conditions_.push_back({bc, nodes});
}

void CPUSolver::initialize(Real rho0, const Vec3R& u0) {
    std::cout << "Initializing solver..." << std::endl;
    
    // Инициализируем равновесным распределением
    storage_->initializeEquilibrium(rho0, u0);
    
    // Применяем граничные условия к начальному состоянию
    applyBoundaryConditions();
    
    // Обновляем макропеременные после инициализации
    updateMacroVariables();
    
    current_step_ = 0;
    
    std::cout << "Solver initialized with:" << std::endl;
    std::cout << "  Initial density: " << rho0 << std::endl;
    std::cout << "  Initial velocity: (" << u0.x << ", " << u0.y << ", " << u0.z << ")" << std::endl;
    std::cout << "  Domain: " << storage_->getNx() << " x " 
              << storage_->getNy() << " x " << storage_->getNz() << std::endl;
    std::cout << "  Lattice: " << storage_->getLattice()->getName() << std::endl;
    std::cout << "  Physics: " << physics_->getName() << std::endl;
    std::cout << "  Viscosity: " << physics_->getViscosity() << std::endl;
}

Index CPUSolver::step() {
    // Основной цикл LBM:
    // 1. Collision - применяем оператор столкновений (использует ρ и u)
    // 2. Streaming - перемещаем частицы
    // 3. Boundary conditions - применяем граничные условия
    // 4. Update macros - обновляем ρ и u для следующего шага
    
    collisionStep();
    streamingStep();
    applyBoundaryConditions();
    updateMacroVariables();
    
    current_step_++;
    return current_step_;
}

void CPUSolver::run(Index n_steps) {
    std::cout << "\nStarting simulation for " << n_steps << " steps..." << std::endl;
    
    for (Index i = 0; i < n_steps; ++i) {
        step();
        
        // Вывод прогресса каждые 100 шагов
        if ((i + 1) % 100 == 0) {
            std::cout << "Step " << std::setw(6) << (i + 1) << " / " << n_steps << std::endl;
        }
    }
    
    std::cout << "Simulation completed!" << std::endl;
}

void CPUSolver::collisionStep() {
    // Применяем оператор столкновений ко всем FLUID узлам
    const Index Nx = storage_->getNx();
    const Index Ny = storage_->getNy();
    const Index Nz = storage_->getNz();
    const Index Q = storage_->getQ();
    
    // Можно распараллелить с OpenMP
    #pragma omp parallel for collapse(3) if(Nx*Ny*Nz > 1000)
    for (Index iz = 0; iz < Nz; ++iz) {
        for (Index iy = 0; iy < Ny; ++iy) {
            for (Index ix = 0; ix < Nx; ++ix) {
                
                // Пропускаем SOLID узлы
                if (geometry_->getNodeType(ix, iy, iz) == NodeType::SOLID) {
                    continue;
                }
                
                // Получаем макропеременные
                const MacroVars macro = storage_->getMacroVars(ix, iy, iz);
                
                // Применяем collision ко всем направлениям
                for (Index i = 0; i < Q; ++i) {
                    const Real f = storage_->getF(ix, iy, iz, i);
                    const Real f_new = physics_->collision(f, i, macro.rho, macro.velocity);
                    storage_->setF(ix, iy, iz, i, f_new);
                }
            }
        }
    }
}

void CPUSolver::streamingStep() {
    // Перемещаем частицы по направлениям c_i
    // f_i(x + c_i, t+1) = f_i*(x, t)
    
    const Index Nx = storage_->getNx();
    const Index Ny = storage_->getNy();
    const Index Nz = storage_->getNz();
    const Index Q = storage_->getQ();
    
    auto& f_old = storage_->getFDistribution();
    auto& f_new = storage_->getFNewDistribution();
    auto lattice = storage_->getLattice();
    
    // Сначала СОХРАНЯЕМ текущее состояние (копируем f в отдельный буфер)
    std::vector<Real> f_temp = f_old;
    
    // Streaming: читаем из f_temp, пишем в f_old (да, перезаписываем на месте!)
    for (Index iz = 0; iz < Nz; ++iz) {
        for (Index iy = 0; iy < Ny; ++iy) {
            for (Index ix = 0; ix < Nx; ++ix) {
                for (Index i = 0; i < Q; ++i) {
                    const Vec3i ci = lattice->getDirection(i);
                    
                    // ОБРАТНЫЙ streaming: ищем, откуда пришла частица
                    const int src_x = static_cast<int>(ix) - ci.x;
                    const int src_y = static_cast<int>(iy) - ci.y;
                    const int src_z = static_cast<int>(iz) - ci.z;
                    
                    // Если источник в пределах области
                    if (src_x >= 0 && src_x < static_cast<int>(Nx) &&
                        src_y >= 0 && src_y < static_cast<int>(Ny) &&
                        src_z >= 0 && src_z < static_cast<int>(Nz)) {
                        
                        // Читаем из источника (используя f_temp)
                        const Index idx_src = 
                            i * Nz * Ny * Nx + 
                            static_cast<Index>(src_z) * Ny * Nx + 
                            static_cast<Index>(src_y) * Nx + 
                            static_cast<Index>(src_x);
                        
                        // Пишем в текущий узел
                        const Index idx_dst = 
                            i * Nz * Ny * Nx + 
                            iz * Ny * Nx + 
                            iy * Nx + 
                            ix;
                        
                        f_old[idx_dst] = f_temp[idx_src];
                    }
                    // Если источник за пределами - оставляем как есть (граница)
                }
            }
        }
    }
    
    // Swap НЕ нужен, т.к. мы уже перезаписали f_old
}

void CPUSolver::applyBoundaryConditions() {
    // Применяем все граничные условия
    for (auto& [bc, nodes] : boundary_conditions_) {
        bc->apply(*storage_, nodes);
    }
}

void CPUSolver::updateMacroVariables() {
    // Обновляем плотность и скорость из функций распределения
    storage_->updateMacroVariables();
}

void CPUSolver::printInfo() const {
    std::cout << "\n=== Solver Information ===" << std::endl;
    std::cout << "Current step: " << current_step_ << std::endl;
    std::cout << "Domain: " << storage_->getNx() << " x " 
              << storage_->getNy() << " x " << storage_->getNz() << std::endl;
    std::cout << "Lattice: " << storage_->getLattice()->getName() 
              << " (Q=" << storage_->getQ() << ")" << std::endl;
    std::cout << "Physics: " << physics_->getName() << std::endl;
    std::cout << "Viscosity: " << physics_->getViscosity() << std::endl;
    std::cout << "Boundary conditions: " << boundary_conditions_.size() << std::endl;
    
    for (size_t i = 0; i < boundary_conditions_.size(); ++i) {
        std::cout << "  " << (i+1) << ". " << boundary_conditions_[i].first->getName() 
                  << " (" << boundary_conditions_[i].second.size() << " nodes)" << std::endl;
    }
    
    std::cout << "=========================\n" << std::endl;
}

} // namespace lbm

