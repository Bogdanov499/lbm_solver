#pragma once

#include "lattice/lattice_base.hpp"
#include <array>
#include <cmath>

namespace lbm {

/**
 * @brief Схема решетки D3Q19 для 3D LBM
 * 
 * 19 направлений:
 * - 1 покоящееся: (0,0,0)
 * - 6 вдоль осей: (±1,0,0), (0,±1,0), (0,0,±1)
 * - 12 диагоналей граней: (±1,±1,0), (±1,0,±1), (0,±1,±1)
 * 
 * Эта схема хорошо сбалансирована по точности и производительности.
 */
class D3Q19Lattice : public LatticeBase {
public:
    static constexpr Index Q = 19;
    
    D3Q19Lattice();
    
    Index getQ() const override { return Q; }
    
    Real getSpeedOfSound() const override { return cs_; }
    
    Real getSpeedOfSoundSq() const override { return cs2_; }
    
    Vec3i getDirection(Index i) const override {
        return directions_[i];
    }
    
    Real getWeight(Index i) const override {
        return weights_[i];
    }
    
    Index getOpposite(Index i) const override {
        return opposites_[i];
    }
    
    std::string getName() const override { return "D3Q19"; }

private:
    static constexpr Real cs_ = 0.577350269189626;  // Скорость звука = 1/sqrt(3)
    static constexpr Real cs2_ = 1.0 / 3.0;         // Квадрат скорости звука
    
    // Направления скоростей
    std::array<Vec3i, Q> directions_;
    
    // Веса для равновесного распределения
    std::array<Real, Q> weights_;
    
    // Противоположные направления (для bounce-back)
    std::array<Index, Q> opposites_;
    
    void initializeDirections();
    void initializeWeights();
    void initializeOpposites();
};

} // namespace lbm

