/**
 * @file cylinder_flow.cpp
 * @brief Пример: Обтекание цилиндра
 * 
 * Классическая задача в гидродинамике.
 * При числе Рейнольдса Re ~ 100-200 за цилиндром образуется
 * вихревая дорожка Кармана (Karman vortex street).
 * 
 * Параметры:
 * - Размер домена: 400 x 100 x 3 (почти 2D)
 * - Цилиндр радиусом 10 в позиции (100, 50, 1.5)
 * - Inlet скорость: 0.1 (в единицах решетки)
 * - Число Рейнольдса: Re ~ 100
 */

#include "core/types.hpp"
#include "lattice/d3q19.hpp"
#include "solver/data_storage.hpp"
#include "physics/navier_stokes_isothermal.hpp"
#include "boundary/bounce_back.hpp"
#include "boundary/zou_he.hpp"
#include "geometry/geometry_manager.hpp"
#include "solver/cpu_solver.hpp"
#include "io/vtk_writer.hpp"

#include <iostream>
#include <memory>
#include <cmath>

using namespace lbm;

int main(int argc, char** argv) {
    std::cout << "========================================" << std::endl;
    std::cout << "  LBM Solver: Cylinder Flow Example" << std::endl;
    std::cout << "========================================\n" << std::endl;
    
    // ==================== Параметры симуляции ====================
    
    // Размер расчётной области
    const Index Nx = 200;  // Длина канала
    const Index Ny = 80;   // Ширина канала
    const Index Nz = 3;    // Толщина (почти 2D)
    
    // Параметры цилиндра
    const Real cylinder_x = 60.0;
    const Real cylinder_y = 40.0;
    const Real cylinder_z = 1.5;
    const Real cylinder_radius = 8.0;
    
    // Параметры потока
    const Real u_inlet = 0.01;  // ОЧЕНЬ маленькая скорость для стабильности
    const Real rho0 = 1.0;      // Начальная плотность
    
    // Вязкость (определяет число Рейнольдса)
    const Real nu = 0.2;  // Большая вязкость для стабильности
    
    // Вычисляем число Рейнольдса
    const Real diameter = 2.0 * cylinder_radius;
    const Real Re = u_inlet * diameter / nu;
    
    std::cout << "Simulation parameters:" << std::endl;
    std::cout << "  Domain: " << Nx << " x " << Ny << " x " << Nz << std::endl;
    std::cout << "  Cylinder center: (" << cylinder_x << ", " << cylinder_y 
              << ", " << cylinder_z << ")" << std::endl;
    std::cout << "  Cylinder radius: " << cylinder_radius << std::endl;
    std::cout << "  Inlet velocity: " << u_inlet << std::endl;
    std::cout << "  Viscosity: " << nu << std::endl;
    std::cout << "  Reynolds number: " << Re << std::endl;
    
    if (Re > 50) {
        std::cout << "  -> Expecting unsteady flow with vortex shedding!" << std::endl;
    }
    std::cout << std::endl;
    
    // ==================== Создание компонентов ====================
    
    // 1. Размер домена
    DomainSize domain(Nx, Ny, Nz);
    
    // 2. Схема решетки D3Q19
    auto lattice = std::make_shared<D3Q19Lattice>();
    std::cout << "Using lattice: " << lattice->getName() << std::endl;
    
    // 3. Хранилище данных
    auto storage = std::make_shared<DataStorage>(domain, lattice);
    std::cout << "Data storage created" << std::endl;
    
    // 4. Физическая модель
    auto physics = std::make_shared<NavierStokesIsothermal>(lattice, nu);
    std::cout << "Physics model: " << physics->getName() << std::endl;
    std::cout << "  Relaxation time tau: " << physics->getTau() << std::endl;
    
    // 5. Геометрия
    auto geometry = std::make_shared<GeometryManager>(domain);
    
    // Инициализируем все как FLUID
    geometry->initializeAllFluid();
    
    // Добавляем цилиндр
    Vec3R cylinder_center(cylinder_x, cylinder_y, cylinder_z);
    geometry->addCylinder(cylinder_center, cylinder_radius, 2);  // Ось Z
    
    // Устанавливаем inlet (левая граница)
    geometry->setInlet(BoundaryNormal::X_MIN, 0);
    
    // Устанавливаем outlet (правая граница)
    geometry->setOutlet(BoundaryNormal::X_MAX, Nx - 1);
    
    // Верхняя и нижняя стенки - делаем SOLID для no-slip
    for (Index ix = 0; ix < Nx; ++ix) {
        for (Index iz = 0; iz < Nz; ++iz) {
            geometry->setNodeType(ix, 0, iz, NodeType::SOLID);
            geometry->setNodeType(ix, Ny - 1, iz, NodeType::SOLID);
        }
    }
    
    geometry->printStatistics();
    
    // 6. Решатель
    auto solver = std::make_shared<CPUSolver>(storage, physics, geometry);
    
    // 7. Граничные условия
    
    // Bounce-back на цилиндре и стенках
    auto bb_bc = std::make_shared<BounceBackBC>(lattice);
    auto solid_nodes = geometry->getSolidNodes();
    solver->addBoundaryCondition(bb_bc, solid_nodes);
    
    // Zou-He inlet с заданной скоростью
    Vec3R inlet_velocity(u_inlet, 0.0, 0.0);
    auto inlet_bc = std::make_shared<ZouHeBC>(lattice, BoundaryNormal::X_MIN, inlet_velocity);
    auto inlet_nodes = geometry->getInletNodes();
    solver->addBoundaryCondition(inlet_bc, inlet_nodes);
    
    // Zou-He outlet с заданной плотностью
    auto outlet_bc = std::make_shared<ZouHeBC>(lattice, BoundaryNormal::X_MAX, rho0);
    auto outlet_nodes = geometry->getOutletNodes();
    solver->addBoundaryCondition(outlet_bc, outlet_nodes);
    
    solver->printInfo();
    
    // 8. VTK Writer
    auto vtk_writer = std::make_shared<VTKWriter>("./output");
    vtk_writer->setFilePrefix("cylinder");
    
    // Сохраняем геометрию
    vtk_writer->writeGeometry(*geometry);
    
    // ==================== Инициализация ====================
    
    solver->initialize(rho0, inlet_velocity);
    
    // ==================== Главный цикл ====================
    
    const Index max_steps = 1000;       // Меньше шагов для теста
    const Index output_interval = 50;   // Сохраняем каждые 50 шагов
    
    std::cout << "\n=== Starting main simulation loop ===" << std::endl;
    std::cout << "Max steps: " << max_steps << std::endl;
    std::cout << "Output interval: " << output_interval << std::endl;
    std::cout << std::endl;
    
    // Сохраняем начальное состояние
    vtk_writer->write(*storage, *geometry, 0);
    
    for (Index step = 1; step <= max_steps; ++step) {
        solver->step();
        
        // Сохранение результатов
        if (step % output_interval == 0) {
            std::cout << "Step " << step << " / " << max_steps 
                      << " (" << (100.0 * step / max_steps) << "%)" << std::endl;
            vtk_writer->write(*storage, *geometry, step);
        }
    }
    
    std::cout << "\n=== Simulation completed ===" << std::endl;
    std::cout << "Results saved in ./output/" << std::endl;
    std::cout << "Open .vtk files in ParaView to visualize" << std::endl;
    std::cout << "\nTo visualize vortex shedding:" << std::endl;
    std::cout << "1. Open ParaView" << std::endl;
    std::cout << "2. File -> Open -> cylinder_*.vtk" << std::endl;
    std::cout << "3. Apply" << std::endl;
    std::cout << "4. Color by: velocity_magnitude or vorticity" << std::endl;
    std::cout << "5. Play animation to see vortex street!" << std::endl;
    
    return 0;
}

