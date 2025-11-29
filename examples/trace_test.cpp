/**
 * @file trace_test.cpp
 * @brief Трассировка записи значений
 */

#include "core/types.hpp"
#include "lattice/d3q19.hpp"

#include <iostream>
#include <iomanip>
#include <vector>

using namespace lbm;

int main() {
    std::cout << std::setprecision(10);
    
    const Index Nx = 3;
    const Index Ny = 3;
    const Index Nz = 2;
    const Index Q = 19;
    
    // Создаем массив вручную
    std::vector<Real> f(Nx * Ny * Nz * Q, 0.0);
    
    auto lattice = std::make_shared<D3Q19Lattice>();
    
    // Вычисляем индекс вручную (как в getFIndex)
    auto computeIndex = [&](Index x, Index y, Index z, Index i) -> Index {
        return i * Nz * Ny * Nx + z * Ny * Nx + y * Nx + x;
    };
    
    // Параметры для равновесия
    const Real rho0 = 1.0;
    const Vec3R u0(0.01, 0, 0);
    const Real cs2 = 1.0 / 3.0;
    const Real u_sq = u0.dot(u0);
    
    // Записываем для узла (1,1,1)
    const Index tx = 1, ty = 1, tz = 1;
    
    std::cout << "Записываем равновесное распределение для узла (" << tx << "," << ty << "," << tz << "):\n" << std::endl;
    
    for (Index i = 0; i < Q; ++i) {
        const Vec3i ci = lattice->getDirection(i);
        const Real wi = lattice->getWeight(i);
        
        const Real cu = static_cast<Real>(ci.x) * u0.x + 
                        static_cast<Real>(ci.y) * u0.y + 
                        static_cast<Real>(ci.z) * u0.z;
        
        const Real feq = wi * rho0 * (1.0 + cu / cs2 + 
                                       0.5 * cu * cu / (cs2 * cs2) - 
                                       0.5 * u_sq / cs2);
        
        const Index idx = computeIndex(tx, ty, tz, i);
        
        std::cout << "i=" << i << ": ci=(" << ci.x << "," << ci.y << "," << ci.z 
                  << "), w=" << wi << ", cu=" << cu << ", feq=" << feq 
                  << ", idx=" << idx;
        
        if (idx >= f.size()) {
            std::cout << " <- OUT OF BOUNDS!";
        }
        
        f[idx] = feq;
        std::cout << std::endl;
    }
    
    // Теперь читаем обратно
    std::cout << "\nЧитаем обратно:" << std::endl;
    for (Index i = 0; i < Q; ++i) {
        const Index idx = computeIndex(tx, ty, tz, i);
        std::cout << "f[" << i << "] = " << f[idx];
        if (f[idx] > 1.0 || f[idx] < -1.0) {
            std::cout << " <- ПЛОХО!";
        }
        std::cout << std::endl;
    }
    
    // Проверим, не перезаписали ли мы случайно другие индексы
    std::cout << "\nПроверка всех индексов вокруг:" << std::endl;
    for (Index i = 0; i < Q; ++i) {
        const Index idx = computeIndex(tx, ty, tz, i);
        // Проверяем соседние индексы
        if (idx > 0 && f[idx-1] != 0.0) {
            std::cout << "f[idx-1] для i=" << i << " не ноль: " << f[idx-1] << std::endl;
        }
        if (idx < f.size()-1 && f[idx+1] != 0.0 && (i == Q-1 || computeIndex(tx,ty,tz,i+1) != idx+1)) {
            std::cout << "f[idx+1] для i=" << i << " не ноль: " << f[idx+1] << std::endl;
        }
    }
    
    return 0;
}

