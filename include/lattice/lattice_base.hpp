#pragma once

#include "core/types.hpp"
#include <vector>

namespace lbm {

/**
 * @brief Базовый класс для схем решетки LBM
 * 
 * Схема решетки определяет:
 * - Количество дискретных направлений скоростей (Q)
 * - Векторы скоростей для каждого направления (c_i)
 * - Веса для каждого направления (w_i)
 * - Скорость звука в единицах решетки (c_s)
 */
class LatticeBase {
public:
    virtual ~LatticeBase() = default;
    
    /**
     * @brief Получить количество направлений
     */
    virtual Index getQ() const = 0;
    
    /**
     * @brief Получить скорость звука
     */
    virtual Real getSpeedOfSound() const = 0;
    
    /**
     * @brief Получить квадрат скорости звука
     */
    virtual Real getSpeedOfSoundSq() const = 0;
    
    /**
     * @brief Получить вектор скорости для направления i
     */
    virtual Vec3i getDirection(Index i) const = 0;
    
    /**
     * @brief Получить вес для направления i
     */
    virtual Real getWeight(Index i) const = 0;
    
    /**
     * @brief Получить противоположное направление для i
     * Используется в bounce-back граничных условиях
     */
    virtual Index getOpposite(Index i) const = 0;
    
    /**
     * @brief Получить имя схемы (для логов)
     */
    virtual std::string getName() const = 0;

protected:
    LatticeBase() = default;
};

} // namespace lbm

