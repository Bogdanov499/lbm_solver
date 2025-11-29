#pragma once

#include "core/config.hpp"
#include "core/types.hpp"
#include "lattice/lattice_base.hpp"
#include "physics/physics_model_base.hpp"
#include "solver/data_storage.hpp"
#include "solver/cpu_solver.hpp"
#include "geometry/geometry_manager.hpp"
#include "io/vtk_writer.hpp"
#include <memory>

namespace lbm {

/**
 * @brief Строитель задачи из конфигурации
 * 
 * Создает все объекты на основе CaseConfig
 */
class CaseBuilder {
public:
    /**
     * @brief Построить задачу из конфигурации
     * @param config конфигурация задачи
     */
    CaseBuilder(const CaseConfig& config);
    
    /**
     * @brief Запустить симуляцию
     */
    void run();
    
    /**
     * @brief Получить решатель (для дополнительной настройки)
     */
    std::shared_ptr<CPUSolver> getSolver() { return solver_; }
    
    /**
     * @brief Получить геометрию
     */
    std::shared_ptr<GeometryManager> getGeometry() { return geometry_; }

private:
    CaseConfig config_;
    
    std::shared_ptr<LatticeBase> lattice_;
    std::shared_ptr<DataStorage> storage_;
    std::shared_ptr<PhysicsModelBase> physics_;
    std::shared_ptr<GeometryManager> geometry_;
    std::shared_ptr<CPUSolver> solver_;
    std::shared_ptr<VTKWriter> vtk_writer_;
    
    void buildLattice();
    void buildStorage();
    void buildPhysics();
    void buildGeometry();
    void buildSolver();
    void buildBoundaryConditions();
    void buildOutput();
    
    void applyGeometryObject(const GeometryObjectConfig& obj);
};

} // namespace lbm

