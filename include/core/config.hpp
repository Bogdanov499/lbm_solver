#pragma once

#include "core/types.hpp"
#include <string>
#include <vector>
#include <map>

namespace lbm {

/**
 * @brief Конфигурация симуляции
 * 
 * Читается из YAML файла и содержит все параметры задачи
 */
struct SimulationConfig {
    std::string name;
    Index max_steps;
    Index output_interval;
    std::string output_dir;
};

/**
 * @brief Конфигурация расчетной области
 */
struct DomainConfig {
    Index Nx, Ny, Nz;
};

/**
 * @brief Конфигурация схемы решетки
 */
struct LatticeConfig {
    std::string type;  // "D3Q19" или "D3Q27"
};

/**
 * @brief Конфигурация физической модели
 */
struct PhysicsConfig {
    std::string model;  // "NavierStokesIsothermal"
    Real viscosity;
    // Для будущих моделей:
    // Real temperature;
    // std::vector<Real> diffusion_coeffs;
};

/**
 * @brief Начальные условия
 */
struct InitialConditions {
    Real density;
    Vec3R velocity;
};

/**
 * @brief Конфигурация геометрического объекта
 */
struct GeometryObjectConfig {
    std::string type;  // "cylinder", "sphere", "box", "walls"
    
    // Параметры для разных типов
    Vec3R center;
    Real radius;
    int axis;
    Vec3R min_corner;
    Vec3R max_corner;
    std::vector<std::string> boundaries;  // для walls
    
    std::string node_type;  // "solid", "inlet", "outlet"
};

/**
 * @brief Конфигурация геометрии
 */
struct GeometryConfig {
    std::vector<GeometryObjectConfig> objects;
    std::string mesh_file;  // Опционально - загрузка из файла
};

/**
 * @brief Конфигурация граничного условия
 */
struct BoundaryConditionConfig {
    std::string type;      // "BounceBack", "ZouHe", "Periodic"
    std::string location;  // "x_min", "x_max", "y_min", "y_max", "z_min", "z_max"
    std::string bc_type;   // "velocity_inlet", "pressure_outlet"
    Vec3R velocity;
    Real density;
    std::string apply_to;  // "solid", "inlet", "outlet" - для BounceBack
};

/**
 * @brief Полная конфигурация задачи
 */
struct CaseConfig {
    SimulationConfig simulation;
    DomainConfig domain;
    LatticeConfig lattice;
    PhysicsConfig physics;
    InitialConditions initial;
    GeometryConfig geometry;
    std::vector<BoundaryConditionConfig> boundary_conditions;
};

} // namespace lbm

