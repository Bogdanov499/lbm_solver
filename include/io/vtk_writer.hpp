#pragma once

#include "core/types.hpp"
#include "solver/data_storage.hpp"
#include "geometry/geometry_manager.hpp"
#include <string>
#include <memory>
#include <fstream>

namespace lbm {

/**
 * @brief Класс для записи данных в формат VTK
 * 
 * VTK (Visualization Toolkit) - формат для визуализации в ParaView.
 * Поддерживает структурированные сетки (structured grids) и различные поля данных.
 * 
 * Сохраняет:
 * - Геометрию сетки
 * - Скалярные поля: плотность, давление, |u|
 * - Векторные поля: скорость (ux, uy, uz)
 * - Поле типов узлов (для визуализации геометрии)
 */
class VTKWriter {
public:
    /**
     * @brief Конструктор
     * @param output_dir директория для выходных файлов
     */
    VTKWriter(const std::string& output_dir = "./output");
    
    /**
     * @brief Записать данные в VTK файл
     * @param storage хранилище данных
     * @param geometry геометрия
     * @param timestep номер временного шага (для имени файла)
     */
    void write(const DataStorage& storage,
               const GeometryManager& geometry,
               Index timestep);
    
    /**
     * @brief Записать только геометрию (без данных потока)
     */
    void writeGeometry(const GeometryManager& geometry);
    
    /**
     * @brief Установить директорию для вывода
     */
    void setOutputDirectory(const std::string& dir) {
        output_dir_ = dir;
    }
    
    /**
     * @brief Установить префикс имени файла
     */
    void setFilePrefix(const std::string& prefix) {
        file_prefix_ = prefix;
    }

private:
    std::string output_dir_;
    std::string file_prefix_;
    
    /**
     * @brief Создать имя файла для заданного временного шага
     */
    std::string generateFileName(Index timestep) const;
    
    /**
     * @brief Записать заголовок VTK файла
     */
    void writeHeader(std::ofstream& file, const DomainSize& domain);
    
    /**
     * @brief Записать геометрию сетки
     */
    void writeGrid(std::ofstream& file, const DomainSize& domain);
    
    /**
     * @brief Записать скалярное поле
     */
    void writeScalarField(std::ofstream& file,
                          const std::string& name,
                          const std::vector<Real>& data);
    
    /**
     * @brief Записать векторное поле
     */
    void writeVectorField(std::ofstream& file,
                          const std::string& name,
                          const std::vector<Vec3R>& data);
    
    /**
     * @brief Вычислить модуль скорости
     */
    std::vector<Real> computeVelocityMagnitude(const std::vector<Vec3R>& velocity) const;
    
    /**
     * @brief Вычислить давление из плотности
     * В LBM: p = ρ * c_s²
     */
    std::vector<Real> computePressure(const std::vector<Real>& density, Real cs2) const;
    
    /**
     * @brief Создать директорию если не существует
     */
    void createOutputDirectory();
};

} // namespace lbm

