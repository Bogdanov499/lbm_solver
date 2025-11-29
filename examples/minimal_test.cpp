/**
 * @file minimal_test.cpp
 * @brief Минимальный тест для отладки индексации
 */

#include "core/types.hpp"
#include "lattice/d3q19.hpp"
#include "solver/data_storage.hpp"

#include <iostream>
#include <iomanip>

using namespace lbm;

int main() {
    std::cout << std::setprecision(10);
    
    // Совсем маленькая сетка
    const Index Nx = 3;
    const Index Ny = 3;
    const Index Nz = 2;
    
    DomainSize domain(Nx, Ny, Nz);
    auto lattice = std::make_shared<D3Q19Lattice>();
    
    std::cout << "Domain: " << Nx << "x" << Ny << "x" << Nz << std::endl;
    std::cout << "Q: " << lattice->getQ() << std::endl;
    std::cout << "Total size: " << domain.totalNodes() * lattice->getQ() << std::endl;
    
    auto storage = std::make_shared<DataStorage>(domain, lattice);
    
    // Тестируем запись и чтение
    std::cout << "\nТест 1: Запись и чтение одного значения" << std::endl;
    const Real test_value = 123.456;
    storage->setF(1, 1, 1, 5, test_value);
    const Real read_value = storage->getF(1, 1, 1, 5);
    std::cout << "Записали: " << test_value << ", Прочитали: " << read_value << std::endl;
    
    if (std::abs(test_value - read_value) > 1e-10) {
        std::cout << "ERROR: Значения не совпадают!" << std::endl;
    } else {
        std::cout << "OK: Значения совпадают" << std::endl;
    }
    
    // Тест 2: Инициализация равновесием
    std::cout << "\nТест 2: Инициализация равновесием" << std::endl;
    storage->initializeEquilibrium(1.0, Vec3R(0.01, 0, 0));
    
    // Проверяем центральный узел
    std::cout << "Проверка узла (1,1,1):" << std::endl;
    for (Index i = 0; i < lattice->getQ(); ++i) {
        Real f = storage->getF(1, 1, 1, i);
        std::cout << "  f[" << i << "] = " << f;
        if (!std::isfinite(f) || f < 0 || f > 10) {
            std::cout << " <- ПЛОХО!";
        }
        std::cout << std::endl;
    }
    
    return 0;
}

