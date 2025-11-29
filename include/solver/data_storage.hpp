#pragma once

#include "core/types.hpp"
#include "lattice/lattice_base.hpp"
#include <vector>
#include <memory>

namespace lbm {

/**
 * @brief Перечисление типов устройств для вычислений
 */
enum class DeviceType {
    CPU,    // Вычисления на CPU
    GPU     // Вычисления на GPU (CUDA)
};

/**
 * @brief Базовый класс для хранения данных LBM
 * 
 * Хранит функции распределения f_i(x,y,z) и макропеременные (ρ, u).
 * Использует SoA (Structure of Arrays) для эффективности на CPU.
 */
class DataStorage {
public:
    /**
     * @brief Конструктор
     * @param domain Размеры расчётной области
     * @param lattice Схема решетки
     * @param device Тип устройства (CPU или GPU)
     */
    DataStorage(const DomainSize& domain, 
                std::shared_ptr<LatticeBase> lattice,
                DeviceType device = DeviceType::CPU);
    
    virtual ~DataStorage() = default;
    
    // Доступ к размерам
    const DomainSize& getDomainSize() const { return domain_; }
    Index getNx() const { return domain_.Nx; }
    Index getNy() const { return domain_.Ny; }
    Index getNz() const { return domain_.Nz; }
    Index getQ() const { return Q_; }
    
    // Доступ к решетке
    std::shared_ptr<LatticeBase> getLattice() const { return lattice_; }
    
    /**
     * @brief Получить функцию распределения f_i в точке (x,y,z)
     * @param x, y, z координаты узла
     * @param i индекс направления
     */
    Real getF(Index x, Index y, Index z, Index i) const;
    
    /**
     * @brief Установить функцию распределения f_i в точке (x,y,z)
     */
    void setF(Index x, Index y, Index z, Index i, Real value);
    
    /**
     * @brief Получить макропеременные в точке (x,y,z)
     */
    MacroVars getMacroVars(Index x, Index y, Index z) const;
    
    /**
     * @brief Установить макропеременные в точке (x,y,z)
     */
    void setMacroVars(Index x, Index y, Index z, const MacroVars& vars);
    
    /**
     * @brief Инициализация равновесным распределением
     * @param rho0 начальная плотность
     * @param u0 начальная скорость
     */
    void initializeEquilibrium(Real rho0 = 1.0, const Vec3R& u0 = Vec3R(0,0,0));
    
    /**
     * @brief Обновить макропеременные из функций распределения
     * Вычисляет ρ = Σf_i и u = Σc_i*f_i / ρ для каждого узла
     */
    void updateMacroVariables();
    
    /**
     * @brief Обмен указателями для double buffering
     * В LBM нужны два набора данных: текущий и новый
     */
    void swapDistributions();
    
    /**
     * @brief Получить указатель на сырые данные f (для CPU)
     * Используется в решателе для прямого доступа
     */
    std::vector<Real>& getFDistribution() { return f_; }
    const std::vector<Real>& getFDistribution() const { return f_; }
    
    std::vector<Real>& getFNewDistribution() { return f_new_; }
    const std::vector<Real>& getFNewDistribution() const { return f_new_; }
    
    /**
     * @brief Получить указатель на данные плотности
     */
    std::vector<Real>& getDensity() { return rho_; }
    const std::vector<Real>& getDensity() const { return rho_; }
    
    /**
     * @brief Получить указатель на данные скорости
     */
    std::vector<Vec3R>& getVelocity() { return velocity_; }
    const std::vector<Vec3R>& getVelocity() const { return velocity_; }
    
    DeviceType getDeviceType() const { return device_; }

protected:
    DomainSize domain_;
    std::shared_ptr<LatticeBase> lattice_;
    Index Q_;  // Количество направлений
    DeviceType device_;
    
    // Функции распределения (SoA layout: f[q][z][y][x])
    // Два массива для streaming (double buffering)
    std::vector<Real> f_;      // Текущее распределение
    std::vector<Real> f_new_;  // Новое распределение после streaming
    
    // Макропеременные
    std::vector<Real> rho_;       // Плотность [z][y][x]
    std::vector<Vec3R> velocity_; // Скорость [z][y][x]
    
    // Вспомогательные функции для индексации
    inline Index getIndex(Index x, Index y, Index z) const {
        return z * domain_.Ny * domain_.Nx + y * domain_.Nx + x;
    }
    
    inline Index getFIndex(Index x, Index y, Index z, Index i) const {
        // SoA: f[q][z][y][x]
        return i * domain_.Nz * domain_.Ny * domain_.Nx + 
               z * domain_.Ny * domain_.Nx + 
               y * domain_.Nx + x;
    }
};

/**
 * @brief Хранилище данных для GPU (заглушка)
 * 
 * В будущем здесь будет CUDA реализация с:
 * - cudaMalloc для выделения памяти на GPU
 * - Kernel функции для collision и streaming
 * - Асинхронные копирования данных CPU <-> GPU
 */
class DataStorageGPU : public DataStorage {
public:
    DataStorageGPU(const DomainSize& domain, 
                   std::shared_ptr<LatticeBase> lattice)
        : DataStorage(domain, lattice, DeviceType::GPU) {
        // TODO: Реализация CUDA
        // cudaMalloc(&d_f_, ...);
        // cudaMalloc(&d_rho_, ...);
    }
    
    ~DataStorageGPU() override {
        // TODO: cudaFree
    }
    
    // TODO: Добавить методы для копирования CPU <-> GPU
    // void copyToDevice();
    // void copyToHost();

private:
    // Указатели на память GPU
    // Real* d_f_ = nullptr;
    // Real* d_rho_ = nullptr;
    // Vec3R* d_velocity_ = nullptr;
};

} // namespace lbm

