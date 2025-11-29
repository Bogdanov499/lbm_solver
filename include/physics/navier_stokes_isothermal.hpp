#pragma once

#include "physics/physics_model_base.hpp"
#include <cmath>

namespace lbm {

/**
 * @brief Изотермическая модель Навье-Стокса с BGK аппроксимацией
 * 
 * Реализует BGK (Bhatnagar-Gross-Krook) оператор столкновений:
 * f_i^* = f_i - (f_i - f_i^eq) / τ
 * 
 * Связь с физической вязкостью:
 * ν = c_s² * (τ - 0.5) * Δx² / Δt
 * 
 * В единицах решетки (Δx = Δt = 1):
 * ν = c_s² * (τ - 0.5) = (1/3) * (τ - 0.5)
 * 
 * Ограничения:
 * - τ > 0.5 для численной устойчивости
 * - Mach number Ma << 1 для несжимаемости
 */
class NavierStokesIsothermal : public PhysicsModelBase {
public:
    /**
     * @brief Конструктор
     * @param lattice схема решетки
     * @param nu кинематическая вязкость
     */
    NavierStokesIsothermal(std::shared_ptr<LatticeBase> lattice, Real nu);
    
    Real computeEquilibrium(Index i, Real rho, const Vec3R& u) const override;
    
    Real collision(Real f, Index i, Real rho, const Vec3R& u) const override;
    
    std::string getName() const override { return "Navier-Stokes Isothermal (BGK)"; }
    
    Real getViscosity() const override { return nu_; }
    
    void setViscosity(Real nu) override;
    
    /**
     * @brief Получить время релаксации τ
     */
    Real getTau() const { return tau_; }
    
    /**
     * @brief Установить время релаксации τ
     */
    void setTau(Real tau);

private:
    std::shared_ptr<LatticeBase> lattice_;
    Real nu_;   // Кинематическая вязкость
    Real tau_;  // Время релаксации
    Real omega_; // Параметр релаксации ω = 1/τ
    
    /**
     * @brief Вычисляет tau из вязкости
     */
    void computeTauFromViscosity();
};

} // namespace lbm

