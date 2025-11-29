#include "boundary/zou_he.hpp"
#include <stdexcept>

namespace lbm {

ZouHeBC::ZouHeBC(std::shared_ptr<LatticeBase> lattice,
                 BoundaryNormal normal,
                 const Vec3R& velocity)
    : lattice_(lattice), normal_(normal), type_(ZouHeType::VELOCITY_INLET),
      velocity_(velocity), density_(1.0) {
    if (!lattice_) {
        throw std::runtime_error("Lattice pointer is null");
    }
}

ZouHeBC::ZouHeBC(std::shared_ptr<LatticeBase> lattice,
                 BoundaryNormal normal,
                 Real density)
    : lattice_(lattice), normal_(normal), type_(ZouHeType::PRESSURE_OUTLET),
      velocity_(0, 0, 0), density_(density) {
    if (!lattice_) {
        throw std::runtime_error("Lattice pointer is null");
    }
}

std::string ZouHeBC::getName() const {
    std::string name = "Zou-He (";
    name += (type_ == ZouHeType::VELOCITY_INLET) ? "Velocity Inlet" : "Pressure Outlet";
    name += ")";
    return name;
}

void ZouHeBC::apply(DataStorage& storage, const std::vector<Vec3i>& nodes) {
    for (const auto& node : nodes) {
        const Index x = node.x;
        const Index y = node.y;
        const Index z = node.z;
        
        // Проверка границ
        if (x >= storage.getNx() || y >= storage.getNy() || z >= storage.getNz()) {
            continue;
        }
        
        // Вызываем соответствующую функцию в зависимости от ориентации
        switch (normal_) {
            case BoundaryNormal::X_MIN:
                applyXMin(storage, x, y, z);
                break;
            case BoundaryNormal::X_MAX:
                applyXMax(storage, x, y, z);
                break;
            case BoundaryNormal::Y_MIN:
                applyYMin(storage, x, y, z);
                break;
            case BoundaryNormal::Y_MAX:
                applyYMax(storage, x, y, z);
                break;
            case BoundaryNormal::Z_MIN:
                applyZMin(storage, x, y, z);
                break;
            case BoundaryNormal::Z_MAX:
                applyZMax(storage, x, y, z);
                break;
        }
    }
}

void ZouHeBC::applyXMin(DataStorage& storage, Index x, Index y, Index z) {
    // Zou-He для границы x = 0 (поток входит в направлении +X)
    // Упрощенная реализация для D3Q19
    
    const Real cs2 = lattice_->getSpeedOfSoundSq();
    
    if (type_ == ZouHeType::VELOCITY_INLET) {
        // Задана скорость, вычисляем плотность
        const Real ux = velocity_.x;
        const Real uy = velocity_.y;
        const Real uz = velocity_.z;
        
        // Вычисляем плотность из известных компонент
        // Упрощенная формула для начала
        Real rho = 1.0;  // Можно улучшить
        
        // Устанавливаем макропеременные
        storage.setMacroVars(x, y, z, MacroVars(rho, velocity_));
        
        // Инициализируем неизвестные функции распределения
        // используя равновесное распределение
        const Index Q = lattice_->getQ();
        for (Index i = 0; i < Q; ++i) {
            const Vec3i ci = lattice_->getDirection(i);
            const Real wi = lattice_->getWeight(i);
            
            const Real cu = ci.x * ux + ci.y * uy + ci.z * uz;
            const Real u_sq = ux*ux + uy*uy + uz*uz;
            
            const Real feq = wi * rho * (1.0 + cu/cs2 + 
                                         0.5*cu*cu/(cs2*cs2) - 
                                         0.5*u_sq/cs2);
            storage.setF(x, y, z, i, feq);
        }
    } else {
        // PRESSURE_OUTLET: задана плотность
        // Вычисляем скорость из соседних узлов
        Vec3R u(0, 0, 0);
        if (x + 1 < storage.getNx()) {
            u = storage.getMacroVars(x+1, y, z).velocity;
        }
        
        storage.setMacroVars(x, y, z, MacroVars(density_, u));
        
        // Устанавливаем равновесное распределение
        const Index Q = lattice_->getQ();
        for (Index i = 0; i < Q; ++i) {
            const Vec3i ci = lattice_->getDirection(i);
            const Real wi = lattice_->getWeight(i);
            
            const Real cu = ci.x * u.x + ci.y * u.y + ci.z * u.z;
            const Real u_sq = u.x*u.x + u.y*u.y + u.z*u.z;
            
            const Real feq = wi * density_ * (1.0 + cu/cs2 + 
                                              0.5*cu*cu/(cs2*cs2) - 
                                              0.5*u_sq/cs2);
            storage.setF(x, y, z, i, feq);
        }
    }
}

void ZouHeBC::applyXMax(DataStorage& storage, Index x, Index y, Index z) {
    // Аналогично XMin, но для противоположной стороны
    const Real cs2 = lattice_->getSpeedOfSoundSq();
    
    if (type_ == ZouHeType::PRESSURE_OUTLET) {
        Vec3R u(0, 0, 0);
        if (x > 0) {
            u = storage.getMacroVars(x-1, y, z).velocity;
        }
        
        storage.setMacroVars(x, y, z, MacroVars(density_, u));
        
        const Index Q = lattice_->getQ();
        for (Index i = 0; i < Q; ++i) {
            const Vec3i ci = lattice_->getDirection(i);
            const Real wi = lattice_->getWeight(i);
            
            const Real cu = ci.x * u.x + ci.y * u.y + ci.z * u.z;
            const Real u_sq = u.x*u.x + u.y*u.y + u.z*u.z;
            
            const Real feq = wi * density_ * (1.0 + cu/cs2 + 
                                              0.5*cu*cu/(cs2*cs2) - 
                                              0.5*u_sq/cs2);
            storage.setF(x, y, z, i, feq);
        }
    }
}

void ZouHeBC::applyYMin(DataStorage& storage, Index x, Index y, Index z) {
    // Аналогично для границы Y
    const Real cs2 = lattice_->getSpeedOfSoundSq();
    Vec3R u = velocity_;
    Real rho = density_;
    
    storage.setMacroVars(x, y, z, MacroVars(rho, u));
    
    const Index Q = lattice_->getQ();
    for (Index i = 0; i < Q; ++i) {
        const Vec3i ci = lattice_->getDirection(i);
        const Real wi = lattice_->getWeight(i);
        
        const Real cu = ci.x * u.x + ci.y * u.y + ci.z * u.z;
        const Real u_sq = u.x*u.x + u.y*u.y + u.z*u.z;
        
        const Real feq = wi * rho * (1.0 + cu/cs2 + 
                                     0.5*cu*cu/(cs2*cs2) - 
                                     0.5*u_sq/cs2);
        storage.setF(x, y, z, i, feq);
    }
}

void ZouHeBC::applyYMax(DataStorage& storage, Index x, Index y, Index z) {
    applyYMin(storage, x, y, z);  // Упрощение
}

void ZouHeBC::applyZMin(DataStorage& storage, Index x, Index y, Index z) {
    applyYMin(storage, x, y, z);  // Упрощение
}

void ZouHeBC::applyZMax(DataStorage& storage, Index x, Index y, Index z) {
    applyYMin(storage, x, y, z);  // Упрощение
}

} // namespace lbm

