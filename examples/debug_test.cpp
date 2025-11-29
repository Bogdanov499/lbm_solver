/**
 * @file debug_test.cpp
 * @brief Минимальный тест для отладки
 */

#include "core/types.hpp"
#include "lattice/d3q19.hpp"
#include "solver/data_storage.hpp"
#include "physics/navier_stokes_isothermal.hpp"

#include <iostream>
#include <iomanip>

using namespace lbm;

int main() {
    std::cout << "=== Debug Test ===" << std::endl;
    std::cout << std::setprecision(10);
    
    // Минимальная сетка
    const Index Nx = 5;
    const Index Ny = 5;
    const Index Nz = 3;
    
    DomainSize domain(Nx, Ny, Nz);
    auto lattice = std::make_shared<D3Q19Lattice>();
    auto storage = std::make_shared<DataStorage>(domain, lattice);
    
    const Real rho0 = 1.0;
    const Vec3R u0(0.01, 0, 0);
    
    std::cout << "\n1. Инициализация..." << std::endl;
    storage->initializeEquilibrium(rho0, u0);
    
    // Проверяем начальное состояние
    std::cout << "\n2. Проверка после инициализации:" << std::endl;
    auto macro_init = storage->getMacroVars(2, 2, 1);
    std::cout << "   rho = " << macro_init.rho << std::endl;
    std::cout << "   u = (" << macro_init.velocity.x << ", " 
              << macro_init.velocity.y << ", " << macro_init.velocity.z << ")" << std::endl;
    
    // Проверяем функции распределения
    Real sum_f = 0;
    std::cout << "\n   f[2,2,1][i]:" << std::endl;
    for (Index i = 0; i < lattice->getQ(); ++i) {
        Real f = storage->getF(2, 2, 1, i);
        sum_f += f;
        std::cout << "   f[" << i << "] = " << f << std::endl;
    }
    std::cout << "   Sum(f) = " << sum_f << " (should be " << rho0 << ")" << std::endl;
    
    // Обновляем макропеременные
    std::cout << "\n3. Update macros..." << std::endl;
    storage->updateMacroVariables();
    
    auto macro_after = storage->getMacroVars(2, 2, 1);
    std::cout << "   rho = " << macro_after.rho << std::endl;
    std::cout << "   u = (" << macro_after.velocity.x << ", " 
              << macro_after.velocity.y << ", " << macro_after.velocity.z << ")" << std::endl;
    
    // Тестируем collision
    std::cout << "\n4. Тестируем collision..." << std::endl;
    auto physics = std::make_shared<NavierStokesIsothermal>(lattice, 0.1);
    std::cout << "   tau = " << physics->getTau() << std::endl;
    
    // Применяем collision к одному узлу
    for (Index i = 0; i < lattice->getQ(); ++i) {
        Real f_old = storage->getF(2, 2, 1, i);
        Real f_new = physics->collision(f_old, i, macro_after.rho, macro_after.velocity);
        storage->setF(2, 2, 1, i, f_new);
        
        if (i < 5) {  // Выводим первые 5
            std::cout << "   f[" << i << "]: " << f_old << " -> " << f_new 
                      << " (diff: " << (f_new - f_old) << ")" << std::endl;
        }
    }
    
    // Проверяем после collision
    sum_f = 0;
    for (Index i = 0; i < lattice->getQ(); ++i) {
        sum_f += storage->getF(2, 2, 1, i);
    }
    std::cout << "\n   После collision: Sum(f) = " << sum_f << std::endl;
    
    storage->updateMacroVariables();
    auto macro_final = storage->getMacroVars(2, 2, 1);
    std::cout << "   rho = " << macro_final.rho << std::endl;
    std::cout << "   u = (" << macro_final.velocity.x << ", " 
              << macro_final.velocity.y << ", " << macro_final.velocity.z << ")" << std::endl;
    
    return 0;
}

