#include "lattice/d3q19.hpp"

namespace lbm {

D3Q19Lattice::D3Q19Lattice() {
    initializeDirections();
    initializeWeights();
    initializeOpposites();
}

void D3Q19Lattice::initializeDirections() {
    // Порядок направлений в D3Q19:
    // 0: (0,0,0) - покой
    // 1-6: вдоль осей
    // 7-18: диагонали граней
    
    directions_[0]  = Vec3i(0, 0, 0);   // Покоящееся
    
    // Вдоль осей (6 направлений)
    directions_[1]  = Vec3i(1, 0, 0);   // +X
    directions_[2]  = Vec3i(-1, 0, 0);  // -X
    directions_[3]  = Vec3i(0, 1, 0);   // +Y
    directions_[4]  = Vec3i(0, -1, 0);  // -Y
    directions_[5]  = Vec3i(0, 0, 1);   // +Z
    directions_[6]  = Vec3i(0, 0, -1);  // -Z
    
    // Диагонали граней (12 направлений)
    // XY плоскость
    directions_[7]  = Vec3i(1, 1, 0);
    directions_[8]  = Vec3i(-1, -1, 0);
    directions_[9]  = Vec3i(1, -1, 0);
    directions_[10] = Vec3i(-1, 1, 0);
    
    // XZ плоскость
    directions_[11] = Vec3i(1, 0, 1);
    directions_[12] = Vec3i(-1, 0, -1);
    directions_[13] = Vec3i(1, 0, -1);
    directions_[14] = Vec3i(-1, 0, 1);
    
    // YZ плоскость
    directions_[15] = Vec3i(0, 1, 1);
    directions_[16] = Vec3i(0, -1, -1);
    directions_[17] = Vec3i(0, 1, -1);
    directions_[18] = Vec3i(0, -1, 1);
}

void D3Q19Lattice::initializeWeights() {
    // Веса для D3Q19:
    // w_0 = 1/3 для покоящегося
    // w_1..6 = 1/18 для осевых направлений
    // w_7..18 = 1/36 для диагональных направлений
    
    weights_[0] = 1.0 / 3.0;  // Покоящееся
    
    // Осевые направления
    for (Index i = 1; i <= 6; ++i) {
        weights_[i] = 1.0 / 18.0;
    }
    
    // Диагональные направления
    for (Index i = 7; i < Q; ++i) {
        weights_[i] = 1.0 / 36.0;
    }
}

void D3Q19Lattice::initializeOpposites() {
    // Для каждого направления i, opposite[i] указывает на направление
    // с противоположным вектором скорости
    // Это нужно для граничных условий bounce-back
    
    opposites_[0] = 0;   // (0,0,0) -> (0,0,0)
    
    // Осевые направления
    opposites_[1] = 2;   // +X <-> -X
    opposites_[2] = 1;
    opposites_[3] = 4;   // +Y <-> -Y
    opposites_[4] = 3;
    opposites_[5] = 6;   // +Z <-> -Z
    opposites_[6] = 5;
    
    // Диагональные направления
    opposites_[7] = 8;   // (1,1,0) <-> (-1,-1,0)
    opposites_[8] = 7;
    opposites_[9] = 10;  // (1,-1,0) <-> (-1,1,0)
    opposites_[10] = 9;
    
    opposites_[11] = 12; // (1,0,1) <-> (-1,0,-1)
    opposites_[12] = 11;
    opposites_[13] = 14; // (1,0,-1) <-> (-1,0,1)
    opposites_[14] = 13;
    
    opposites_[15] = 16; // (0,1,1) <-> (0,-1,-1)
    opposites_[16] = 15;
    opposites_[17] = 18; // (0,1,-1) <-> (0,-1,1)
    opposites_[18] = 17;
}

} // namespace lbm

