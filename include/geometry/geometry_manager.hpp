#pragma once

#include "core/types.hpp"
#include <vector>
#include <map>
#include <string>

namespace lbm {

// Forward declaration
enum class BoundaryNormal;

/**
 * @brief Менеджер геометрии расчётной области
 * 
 * Отвечает за:
 * - Маркировку узлов сетки (fluid, solid, inlet, outlet, etc.)
 * - Генерацию геометрии (цилиндр, сфера, произвольные формы)
 * - Предоставление списков узлов для граничных условий
 */
class GeometryManager {
public:
    /**
     * @brief Конструктор
     * @param domain размеры расчётной области
     */
    GeometryManager(const DomainSize& domain);
    
    /**
     * @brief Получить тип узла
     */
    NodeType getNodeType(Index x, Index y, Index z) const;
    
    /**
     * @brief Установить тип узла
     */
    void setNodeType(Index x, Index y, Index z, NodeType type);
    
    /**
     * @brief Инициализировать все узлы как FLUID
     */
    void initializeAllFluid();
    
    /**
     * @brief Добавить цилиндр в геометрию
     * @param center центр цилиндра (x, y)
     * @param radius радиус цилиндра
     * @param axis ось цилиндра (0=X, 1=Y, 2=Z)
     * 
     * Для оси Z: цилиндр определяется как (x-cx)² + (y-cy)² ≤ R²
     */
    void addCylinder(const Vec3R& center, Real radius, int axis = 2);
    
    /**
     * @brief Добавить сферу в геометрию
     */
    void addSphere(const Vec3R& center, Real radius);
    
    /**
     * @brief Добавить прямоугольный параллелепипед (box)
     */
    void addBox(const Vec3R& min_corner, const Vec3R& max_corner);
    
    /**
     * @brief Установить inlet (вход) на плоскости
     * @param normal направление нормали к плоскости
     * @param position позиция плоскости вдоль нормали
     */
    void setInlet(BoundaryNormal normal, Index position = 0);
    
    /**
     * @brief Установить outlet (выход) на плоскости
     */
    void setOutlet(BoundaryNormal normal, Index position);
    
    /**
     * @brief Получить список узлов заданного типа
     */
    std::vector<Vec3i> getNodesByType(NodeType type) const;
    
    /**
     * @brief Получить список всех SOLID узлов
     */
    std::vector<Vec3i> getSolidNodes() const {
        return getNodesByType(NodeType::SOLID);
    }
    
    /**
     * @brief Получить список всех INLET узлов
     */
    std::vector<Vec3i> getInletNodes() const {
        return getNodesByType(NodeType::INLET);
    }
    
    /**
     * @brief Получить список всех OUTLET узлов
     */
    std::vector<Vec3i> getOutletNodes() const {
        return getNodesByType(NodeType::OUTLET);
    }
    
    /**
     * @brief Получить количество узлов каждого типа
     */
    std::map<NodeType, size_t> getNodeStatistics() const;
    
    /**
     * @brief Вывести статистику геометрии
     */
    void printStatistics() const;
    
    const DomainSize& getDomainSize() const { return domain_; }

private:
    DomainSize domain_;
    std::vector<NodeType> node_types_;  // Тип для каждого узла [z][y][x]
    
    inline Index getIndex(Index x, Index y, Index z) const {
        return z * domain_.Ny * domain_.Nx + y * domain_.Nx + x;
    }
    
    inline bool isInside(Index x, Index y, Index z) const {
        return x < domain_.Nx && y < domain_.Ny && z < domain_.Nz;
    }
};

} // namespace lbm

