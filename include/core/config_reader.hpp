#pragma once

#include "core/config.hpp"
#include <string>

namespace lbm {

/**
 * @brief Класс для чтения конфигурации из YAML файлов
 */
class ConfigReader {
public:
    /**
     * @brief Прочитать конфигурацию из YAML файла
     * @param filename путь к файлу конфигурации
     * @return структура с конфигурацией
     */
    static CaseConfig readFromFile(const std::string& filename);

private:
    static SimulationConfig readSimulation(const void* node);
    static DomainConfig readDomain(const void* node);
    static LatticeConfig readLattice(const void* node);
    static PhysicsConfig readPhysics(const void* node);
    static InitialConditions readInitial(const void* node);
    static GeometryConfig readGeometry(const void* node);
    static std::vector<BoundaryConditionConfig> readBoundaryConditions(const void* node);
    
    static Vec3R readVec3(const void* node);
};

} // namespace lbm

