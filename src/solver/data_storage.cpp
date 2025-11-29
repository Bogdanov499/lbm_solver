#include "solver/data_storage.hpp"
#include <cmath>
#include <stdexcept>
#include <algorithm>

namespace lbm {

DataStorage::DataStorage(const DomainSize& domain, 
                         std::shared_ptr<LatticeBase> lattice,
                         DeviceType device)
    : domain_(domain), lattice_(lattice), Q_(lattice->getQ()), device_(device) {
    
    if (!lattice_) {
        throw std::runtime_error("Lattice pointer is null");
    }
    
    const Index total_nodes = domain_.totalNodes();
    const Index total_size = total_nodes * Q_;
    
    // Выделяем память для функций распределения
    f_.resize(total_size, 0.0);
    f_new_.resize(total_size, 0.0);
    
    // Выделяем память для макропеременных
    rho_.resize(total_nodes, 1.0);
    velocity_.resize(total_nodes, Vec3R(0, 0, 0));
}

Real DataStorage::getF(Index x, Index y, Index z, Index i) const {
    if (x >= domain_.Nx || y >= domain_.Ny || z >= domain_.Nz || i >= Q_) {
        throw std::out_of_range("getF: index out of range");
    }
    const Index idx = getFIndex(x, y, z, i);
    if (idx >= f_.size()) {
        throw std::out_of_range("getF: computed index out of range");
    }
    return f_[idx];
}

void DataStorage::setF(Index x, Index y, Index z, Index i, Real value) {
    if (x >= domain_.Nx || y >= domain_.Ny || z >= domain_.Nz || i >= Q_) {
        throw std::out_of_range("setF: index out of range");
    }
    const Index idx = getFIndex(x, y, z, i);
    if (idx >= f_.size()) {
        throw std::out_of_range("setF: computed index out of range");
    }
    f_[idx] = value;
}

MacroVars DataStorage::getMacroVars(Index x, Index y, Index z) const {
    const Index idx = getIndex(x, y, z);
    return MacroVars(rho_[idx], velocity_[idx]);
}

void DataStorage::setMacroVars(Index x, Index y, Index z, const MacroVars& vars) {
    const Index idx = getIndex(x, y, z);
    rho_[idx] = vars.rho;
    velocity_[idx] = vars.velocity;
}

void DataStorage::initializeEquilibrium(Real rho0, const Vec3R& u0) {
    const Real cs2 = lattice_->getSpeedOfSoundSq();
    
    // Явно обнуляем массивы (на всякий случай)
    std::fill(f_.begin(), f_.end(), 0.0);
    std::fill(f_new_.begin(), f_new_.end(), 0.0);
    
    // Вычисляем u² один раз
    const Real u_sq = u0.dot(u0);
    
    // Проходим по всем узлам
    for (Index iz = 0; iz < domain_.Nz; ++iz) {
        for (Index iy = 0; iy < domain_.Ny; ++iy) {
            for (Index ix = 0; ix < domain_.Nx; ++ix) {
                
                // Устанавливаем макропеременные
                setMacroVars(ix, iy, iz, MacroVars(rho0, u0));
                
                // Вычисляем равновесное распределение для каждого направления
                for (Index i = 0; i < Q_; ++i) {
                    const Vec3i ci = lattice_->getDirection(i);
                    const Real wi = lattice_->getWeight(i);
                    
                    // Скалярное произведение c_i · u
                    const Real cu = static_cast<Real>(ci.x) * u0.x + 
                                    static_cast<Real>(ci.y) * u0.y + 
                                    static_cast<Real>(ci.z) * u0.z;
                    
                    // Равновесная функция распределения:
                    // f_i^eq = w_i * ρ * (1 + c_i·u/cs² + (c_i·u)²/(2cs⁴) - u²/(2cs²))
                    const Real feq = wi * rho0 * (1.0 + cu / cs2 + 
                                                   0.5 * cu * cu / (cs2 * cs2) - 
                                                   0.5 * u_sq / cs2);
                    
                    // Проверка на NaN/Inf
                    if (!std::isfinite(feq)) {
                        throw std::runtime_error("Non-finite feq in initialization!");
                    }
                    
                    setF(ix, iy, iz, i, feq);
                }
            }
        }
    }
    
    // Копируем начальное состояние в f_new_
    f_new_ = f_;
}

void DataStorage::updateMacroVariables() {
    // Обновляем плотность и скорость из функций распределения
    // ρ = Σ f_i
    // ρu = Σ c_i * f_i
    
    for (Index iz = 0; iz < domain_.Nz; ++iz) {
        for (Index iy = 0; iy < domain_.Ny; ++iy) {
            for (Index ix = 0; ix < domain_.Nx; ++ix) {
                
                Real rho = 0.0;
                Vec3R momentum(0, 0, 0);
                
                // Суммируем по всем направлениям
                for (Index i = 0; i < Q_; ++i) {
                    const Real fi = getF(ix, iy, iz, i);
                    const Vec3i ci = lattice_->getDirection(i);
                    
                    rho += fi;
                    momentum.x += fi * static_cast<Real>(ci.x);
                    momentum.y += fi * static_cast<Real>(ci.y);
                    momentum.z += fi * static_cast<Real>(ci.z);
                }
                
                // Вычисляем скорость
                Vec3R u(0, 0, 0);
                if (rho > 1e-10) {  // Избегаем деления на ноль
                    u.x = momentum.x / rho;
                    u.y = momentum.y / rho;
                    u.z = momentum.z / rho;
                }
                
                setMacroVars(ix, iy, iz, MacroVars(rho, u));
            }
        }
    }
}

void DataStorage::swapDistributions() {
    // Обмениваем указатели для double buffering
    // После streaming f_new_ становится текущим f_
    std::swap(f_, f_new_);
}

} // namespace lbm

