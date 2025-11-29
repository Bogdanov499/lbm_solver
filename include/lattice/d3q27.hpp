#pragma once

#include "lattice/lattice_base.hpp"
#include <array>
#include <cmath>

namespace lbm {

/**
 * @brief Схема решетки D3Q27 для 3D LBM
 * 
 * 27 направлений:
 * - 1 покоящееся: (0,0,0)
 * - 6 вдоль осей: (±1,0,0), (0,±1,0), (0,0,±1)
 * - 12 диагоналей граней: (±1,±1,0), (±1,0,±1), (0,±1,±1)
 * - 8 диагоналей через углы куба: (±1,±1,±1)
 * 
 * Более точная схема, чем D3Q19, но требует больше вычислений.
 */
class D3Q27Lattice : public LatticeBase {
public:
    static constexpr Index Q = 27;
    
    D3Q27Lattice();
    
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
    
    std::string getName() const override { return "D3Q27"; }

private:
    static constexpr Real cs_ = 0.577350269189626;  // 1/sqrt(3)
    static constexpr Real cs2_ = 1.0 / 3.0;
    
    std::array<Vec3i, Q> directions_;
    std::array<Real, Q> weights_;
    std::array<Index, Q> opposites_;
    
    void initializeDirections();
    void initializeWeights();
    void initializeOpposites();
};

} // namespace lbm

