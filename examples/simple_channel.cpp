/**
 * @file simple_channel.cpp
 * @brief Простейший тест - течение в канале без препятствий
 */

#include "core/types.hpp"
#include "lattice/d3q19.hpp"
#include "solver/data_storage.hpp"
#include "physics/navier_stokes_isothermal.hpp"
#include "geometry/geometry_manager.hpp"
#include "solver/cpu_solver.hpp"
#include "io/vtk_writer.hpp"

#include <iostream>

using namespace lbm;

int main() {
    std::cout << "=== Simple Channel Test ===" << std::endl;
    
    // Минимальный размер для теста
    const Index Nx = 50;
    const Index Ny = 20;
    const Index Nz = 3;
    
    const Real nu = 0.1;
    const Real u_inlet = 0.01;  // Очень маленькая скорость
    const Real rho0 = 1.0;
    
    std::cout << "Domain: " << Nx << "x" << Ny << "x" << Nz << std::endl;
    std::cout << "u_inlet: " << u_inlet << std::endl;
    std::cout << "nu: " << nu << std::endl;
    
    // Создание компонентов
    DomainSize domain(Nx, Ny, Nz);
    auto lattice = std::make_shared<D3Q19Lattice>();
    auto storage = std::make_shared<DataStorage>(domain, lattice);
    auto physics = std::make_shared<NavierStokesIsothermal>(lattice, nu);
    auto geometry = std::make_shared<GeometryManager>(domain);
    
    // Простая геометрия - только fluid
    geometry->initializeAllFluid();
    
    // Решатель
    auto solver = std::make_shared<CPUSolver>(storage, physics, geometry);
    
    // БЕЗ граничных условий для начала
    
    // Инициализация
    solver->initialize(rho0, Vec3R(u_inlet, 0, 0));
    
    // VTK
    auto vtk_writer = std::make_shared<VTKWriter>("./output");
    vtk_writer->setFilePrefix("simple");
    
    // Сохраняем начальное состояние
    vtk_writer->write(*storage, *geometry, 0);
    
    // Несколько шагов
    for (Index step = 1; step <= 10; ++step) {
        solver->step();
        std::cout << "Step " << step << std::endl;
        
        // Проверяем макропеременные
        auto macro = storage->getMacroVars(Nx/2, Ny/2, 1);
        std::cout << "  Center: rho=" << macro.rho 
                  << ", u=(" << macro.velocity.x << "," << macro.velocity.y << "," << macro.velocity.z << ")" 
                  << std::endl;
        
        if (std::isnan(macro.rho) || std::isnan(macro.velocity.x)) {
            std::cout << "ERROR: NaN detected at step " << step << "!" << std::endl;
            break;
        }
        
        vtk_writer->write(*storage, *geometry, step);
    }
    
    std::cout << "Test completed" << std::endl;
    
    return 0;
}

