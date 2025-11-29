#include "boundary/periodic.hpp"

namespace lbm {

PeriodicBC::PeriodicBC(std::shared_ptr<LatticeBase> lattice,
                       BoundaryNormal normal)
    : lattice_(lattice), normal_(normal) {
    if (!lattice_) {
        throw std::runtime_error("Lattice pointer is null");
    }
}

void PeriodicBC::apply(DataStorage& storage, const std::vector<Vec3i>& nodes) {
    // Для периодических условий nodes не используется,
    // мы обрабатываем все граничные узлы в соответствующем направлении
    
    switch (normal_) {
        case BoundaryNormal::X_MIN:
        case BoundaryNormal::X_MAX:
            applyPeriodicX(storage);
            break;
        case BoundaryNormal::Y_MIN:
        case BoundaryNormal::Y_MAX:
            applyPeriodicY(storage);
            break;
        case BoundaryNormal::Z_MIN:
        case BoundaryNormal::Z_MAX:
            applyPeriodicZ(storage);
            break;
    }
}

void PeriodicBC::applyPeriodicX(DataStorage& storage) {
    // Копируем функции распределения с одной стороны на другую
    const Index Nx = storage.getNx();
    const Index Ny = storage.getNy();
    const Index Nz = storage.getNz();
    const Index Q = lattice_->getQ();
    
    for (Index iz = 0; iz < Nz; ++iz) {
        for (Index iy = 0; iy < Ny; ++iy) {
            for (Index i = 0; i < Q; ++i) {
                // Копируем из Nx-2 в 0 и из 1 в Nx-1
                const Real f_left = storage.getF(1, iy, iz, i);
                const Real f_right = storage.getF(Nx-2, iy, iz, i);
                
                storage.setF(0, iy, iz, i, f_right);
                storage.setF(Nx-1, iy, iz, i, f_left);
            }
        }
    }
}

void PeriodicBC::applyPeriodicY(DataStorage& storage) {
    const Index Nx = storage.getNx();
    const Index Ny = storage.getNy();
    const Index Nz = storage.getNz();
    const Index Q = lattice_->getQ();
    
    for (Index iz = 0; iz < Nz; ++iz) {
        for (Index ix = 0; ix < Nx; ++ix) {
            for (Index i = 0; i < Q; ++i) {
                const Real f_bottom = storage.getF(ix, 1, iz, i);
                const Real f_top = storage.getF(ix, Ny-2, iz, i);
                
                storage.setF(ix, 0, iz, i, f_top);
                storage.setF(ix, Ny-1, iz, i, f_bottom);
            }
        }
    }
}

void PeriodicBC::applyPeriodicZ(DataStorage& storage) {
    const Index Nx = storage.getNx();
    const Index Ny = storage.getNy();
    const Index Nz = storage.getNz();
    const Index Q = lattice_->getQ();
    
    for (Index iy = 0; iy < Ny; ++iy) {
        for (Index ix = 0; ix < Nx; ++ix) {
            for (Index i = 0; i < Q; ++i) {
                const Real f_back = storage.getF(ix, iy, 1, i);
                const Real f_front = storage.getF(ix, iy, Nz-2, i);
                
                storage.setF(ix, iy, 0, i, f_front);
                storage.setF(ix, iy, Nz-1, i, f_back);
            }
        }
    }
}

} // namespace lbm

