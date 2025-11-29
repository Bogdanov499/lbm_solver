#include "boundary/bounce_back.hpp"

namespace lbm {

BounceBackBC::BounceBackBC(std::shared_ptr<LatticeBase> lattice)
    : lattice_(lattice) {
    if (!lattice_) {
        throw std::runtime_error("Lattice pointer is null");
    }
}

void BounceBackBC::apply(DataStorage& storage, const std::vector<Vec3i>& nodes) {
    // Bounce-back: частицы отражаются в противоположном направлении
    // f_i(x_wall, t+1) = f_opposite(i)(x_wall, t)
    
    const Index Q = lattice_->getQ();
    
    for (const auto& node : nodes) {
        const Index x = node.x;
        const Index y = node.y;
        const Index z = node.z;
        
        // Проверка границ
        if (x >= storage.getNx() || y >= storage.getNy() || z >= storage.getNz()) {
            continue;
        }
        
        // Временный массив для хранения значений
        std::vector<Real> f_temp(Q);
        
        // Читаем текущие значения
        for (Index i = 0; i < Q; ++i) {
            f_temp[i] = storage.getF(x, y, z, i);
        }
        
        // Применяем bounce-back: меняем направления местами
        for (Index i = 0; i < Q; ++i) {
            const Index opp = lattice_->getOpposite(i);
            storage.setF(x, y, z, i, f_temp[opp]);
        }
    }
}

} // namespace lbm

