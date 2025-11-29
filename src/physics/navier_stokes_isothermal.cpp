#include "physics/navier_stokes_isothermal.hpp"
#include <stdexcept>

namespace lbm {

NavierStokesIsothermal::NavierStokesIsothermal(std::shared_ptr<LatticeBase> lattice, Real nu)
    : lattice_(lattice), nu_(nu) {
    
    if (!lattice_) {
        throw std::runtime_error("Lattice pointer is null");
    }
    
    if (nu <= 0.0) {
        throw std::runtime_error("Viscosity must be positive");
    }
    
    computeTauFromViscosity();
}

void NavierStokesIsothermal::computeTauFromViscosity() {
    // ν = c_s² * (τ - 0.5)
    // τ = ν / c_s² + 0.5
    const Real cs2 = lattice_->getSpeedOfSoundSq();
    tau_ = nu_ / cs2 + 0.5;
    
    if (tau_ <= 0.5) {
        throw std::runtime_error("Relaxation time τ must be > 0.5 for stability");
    }
    
    omega_ = 1.0 / tau_;
}

void NavierStokesIsothermal::setViscosity(Real nu) {
    if (nu <= 0.0) {
        throw std::runtime_error("Viscosity must be positive");
    }
    nu_ = nu;
    computeTauFromViscosity();
}

void NavierStokesIsothermal::setTau(Real tau) {
    if (tau <= 0.5) {
        throw std::runtime_error("Relaxation time τ must be > 0.5 for stability");
    }
    tau_ = tau;
    omega_ = 1.0 / tau_;
    
    // Обновляем вязкость
    const Real cs2 = lattice_->getSpeedOfSoundSq();
    nu_ = cs2 * (tau_ - 0.5);
}

Real NavierStokesIsothermal::computeEquilibrium(Index i, Real rho, const Vec3R& u) const {
    // Равновесная функция распределения (Maxwell-Boltzmann в дискретной форме):
    // f_i^eq = w_i * ρ * [1 + (c_i·u)/c_s² + (c_i·u)²/(2c_s⁴) - u²/(2c_s²)]
    
    const Real cs2 = lattice_->getSpeedOfSoundSq();
    const Real cs4 = cs2 * cs2;
    const Real wi = lattice_->getWeight(i);
    const Vec3i ci = lattice_->getDirection(i);
    
    // c_i · u (скалярное произведение)
    const Real cu = static_cast<Real>(ci.x) * u.x + 
                    static_cast<Real>(ci.y) * u.y + 
                    static_cast<Real>(ci.z) * u.z;
    
    // u² (квадрат модуля скорости)
    const Real u_sq = u.x * u.x + u.y * u.y + u.z * u.z;
    
    // Вычисляем равновесное распределение
    const Real feq = wi * rho * (1.0 + 
                                  cu / cs2 + 
                                  0.5 * cu * cu / cs4 - 
                                  0.5 * u_sq / cs2);
    
    return feq;
}

Real NavierStokesIsothermal::collision(Real f, Index i, Real rho, const Vec3R& u) const {
    // BGK оператор столкновений:
    // f_i^* = f_i - ω * (f_i - f_i^eq)
    // где ω = 1/τ
    
    const Real feq = computeEquilibrium(i, rho, u);
    const Real f_new = f - omega_ * (f - feq);
    
    return f_new;
}

} // namespace lbm

