#include "lattice/d3q27.hpp"

namespace lbm {

D3Q27Lattice::D3Q27Lattice() {
    initializeDirections();
    initializeWeights();
    initializeOpposites();
}

void D3Q27Lattice::initializeDirections() {
    // Порядок направлений в D3Q27:
    // 0: (0,0,0) - покой
    // 1-6: вдоль осей
    // 7-18: диагонали граней (как в D3Q19)
    // 19-26: диагонали через углы куба
    
    directions_[0]  = Vec3i(0, 0, 0);   // Покоящееся
    
    // Вдоль осей (6 направлений)
    directions_[1]  = Vec3i(1, 0, 0);
    directions_[2]  = Vec3i(-1, 0, 0);
    directions_[3]  = Vec3i(0, 1, 0);
    directions_[4]  = Vec3i(0, -1, 0);
    directions_[5]  = Vec3i(0, 0, 1);
    directions_[6]  = Vec3i(0, 0, -1);
    
    // Диагонали граней (12 направлений)
    directions_[7]  = Vec3i(1, 1, 0);
    directions_[8]  = Vec3i(-1, -1, 0);
    directions_[9]  = Vec3i(1, -1, 0);
    directions_[10] = Vec3i(-1, 1, 0);
    
    directions_[11] = Vec3i(1, 0, 1);
    directions_[12] = Vec3i(-1, 0, -1);
    directions_[13] = Vec3i(1, 0, -1);
    directions_[14] = Vec3i(-1, 0, 1);
    
    directions_[15] = Vec3i(0, 1, 1);
    directions_[16] = Vec3i(0, -1, -1);
    directions_[17] = Vec3i(0, 1, -1);
    directions_[18] = Vec3i(0, -1, 1);
    
    // Диагонали через углы куба (8 направлений)
    directions_[19] = Vec3i(1, 1, 1);
    directions_[20] = Vec3i(-1, -1, -1);
    directions_[21] = Vec3i(1, 1, -1);
    directions_[22] = Vec3i(-1, -1, 1);
    directions_[23] = Vec3i(1, -1, 1);
    directions_[24] = Vec3i(-1, 1, -1);
    directions_[25] = Vec3i(1, -1, -1);
    directions_[26] = Vec3i(-1, 1, 1);
}

void D3Q27Lattice::initializeWeights() {
    // Веса для D3Q27:
    // w_0 = 8/27 для покоящегося
    // w_1..6 = 2/27 для осевых направлений
    // w_7..18 = 1/54 для диагоналей граней
    // w_19..26 = 1/216 для диагоналей углов
    
    weights_[0] = 8.0 / 27.0;  // Покоящееся
    
    // Осевые направления
    for (Index i = 1; i <= 6; ++i) {
        weights_[i] = 2.0 / 27.0;
    }
    
    // Диагонали граней
    for (Index i = 7; i <= 18; ++i) {
        weights_[i] = 1.0 / 54.0;
    }
    
    // Диагонали углов
    for (Index i = 19; i < Q; ++i) {
        weights_[i] = 1.0 / 216.0;
    }
}

void D3Q27Lattice::initializeOpposites() {
    opposites_[0] = 0;   // (0,0,0) -> (0,0,0)
    
    // Осевые направления
    opposites_[1] = 2;
    opposites_[2] = 1;
    opposites_[3] = 4;
    opposites_[4] = 3;
    opposites_[5] = 6;
    opposites_[6] = 5;
    
    // Диагонали граней
    opposites_[7] = 8;
    opposites_[8] = 7;
    opposites_[9] = 10;
    opposites_[10] = 9;
    opposites_[11] = 12;
    opposites_[12] = 11;
    opposites_[13] = 14;
    opposites_[14] = 13;
    opposites_[15] = 16;
    opposites_[16] = 15;
    opposites_[17] = 18;
    opposites_[18] = 17;
    
    // Диагонали углов
    opposites_[19] = 20; // (1,1,1) <-> (-1,-1,-1)
    opposites_[20] = 19;
    opposites_[21] = 22; // (1,1,-1) <-> (-1,-1,1)
    opposites_[22] = 21;
    opposites_[23] = 24; // (1,-1,1) <-> (-1,1,-1)
    opposites_[24] = 23;
    opposites_[25] = 26; // (1,-1,-1) <-> (-1,1,1)
    opposites_[26] = 25;
}

} // namespace lbm

