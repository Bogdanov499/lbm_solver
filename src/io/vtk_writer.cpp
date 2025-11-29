#include "io/vtk_writer.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <cmath>
#include <sys/stat.h>
#include <sys/types.h>

namespace lbm {

VTKWriter::VTKWriter(const std::string& output_dir)
    : output_dir_(output_dir), file_prefix_("lbm") {
    createOutputDirectory();
}

void VTKWriter::write(const DataStorage& storage,
                      const GeometryManager& geometry,
                      Index timestep) {
    
    const std::string filename = generateFileName(timestep);
    std::ofstream file(filename);
    
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file " << filename << std::endl;
        return;
    }
    
    std::cout << "Writing VTK file: " << filename << std::endl;
    
    const DomainSize& domain = storage.getDomainSize();
    
    // Записываем заголовок и сетку
    writeHeader(file, domain);
    writeGrid(file, domain);
    
    // Point data
    const Index total_points = domain.totalNodes();
    file << "\nPOINT_DATA " << total_points << "\n";
    
    // Скалярные поля
    const auto& density = storage.getDensity();
    writeScalarField(file, "density", density);
    
    const Real cs2 = storage.getLattice()->getSpeedOfSoundSq();
    const auto pressure = computePressure(density, cs2);
    writeScalarField(file, "pressure", pressure);
    
    const auto& velocity = storage.getVelocity();
    const auto velocity_mag = computeVelocityMagnitude(velocity);
    writeScalarField(file, "velocity_magnitude", velocity_mag);
    
    // Векторное поле скорости
    writeVectorField(file, "velocity", velocity);
    
    // Поле типов узлов (для визуализации геометрии)
    std::vector<Real> node_types(total_points);
    for (Index iz = 0; iz < domain.Nz; ++iz) {
        for (Index iy = 0; iy < domain.Ny; ++iy) {
            for (Index ix = 0; ix < domain.Nx; ++ix) {
                const Index idx = iz * domain.Ny * domain.Nx + iy * domain.Nx + ix;
                node_types[idx] = static_cast<Real>(geometry.getNodeType(ix, iy, iz));
            }
        }
    }
    writeScalarField(file, "node_type", node_types);
    
    file.close();
    std::cout << "VTK file written successfully" << std::endl;
}

void VTKWriter::writeGeometry(const GeometryManager& geometry) {
    const std::string filename = output_dir_ + "/" + file_prefix_ + "_geometry.vtk";
    std::ofstream file(filename);
    
    if (!file.is_open()) {
        std::cerr << "Error: Cannot open file " << filename << std::endl;
        return;
    }
    
    const DomainSize& domain = geometry.getDomainSize();
    
    writeHeader(file, domain);
    writeGrid(file, domain);
    
    // Только поле типов узлов
    const Index total_points = domain.totalNodes();
    file << "\nPOINT_DATA " << total_points << "\n";
    
    std::vector<Real> node_types(total_points);
    for (Index iz = 0; iz < domain.Nz; ++iz) {
        for (Index iy = 0; iy < domain.Ny; ++iy) {
            for (Index ix = 0; ix < domain.Nx; ++ix) {
                const Index idx = iz * domain.Ny * domain.Nx + iy * domain.Nx + ix;
                node_types[idx] = static_cast<Real>(geometry.getNodeType(ix, iy, iz));
            }
        }
    }
    writeScalarField(file, "node_type", node_types);
    
    file.close();
    std::cout << "Geometry VTK file written: " << filename << std::endl;
}

std::string VTKWriter::generateFileName(Index timestep) const {
    std::ostringstream oss;
    oss << output_dir_ << "/" << file_prefix_ << "_"
        << std::setfill('0') << std::setw(6) << timestep << ".vtk";
    return oss.str();
}

void VTKWriter::writeHeader(std::ofstream& file, const DomainSize& domain) {
    file << "# vtk DataFile Version 3.0\n";
    file << "LBM Simulation Data\n";
    file << "ASCII\n";
    file << "DATASET STRUCTURED_POINTS\n";
    file << "DIMENSIONS " << domain.Nx << " " << domain.Ny << " " << domain.Nz << "\n";
    file << "ORIGIN 0 0 0\n";
    file << "SPACING 1 1 1\n";
}

void VTKWriter::writeGrid(std::ofstream& file, const DomainSize& domain) {
    // Для STRUCTURED_POINTS сетка уже определена в заголовке
    // Ничего дополнительного не нужно
}

void VTKWriter::writeScalarField(std::ofstream& file,
                                 const std::string& name,
                                 const std::vector<Real>& data) {
    file << "\nSCALARS " << name << " double 1\n";
    file << "LOOKUP_TABLE default\n";
    
    for (const auto& value : data) {
        file << value << "\n";
    }
}

void VTKWriter::writeVectorField(std::ofstream& file,
                                 const std::string& name,
                                 const std::vector<Vec3R>& data) {
    file << "\nVECTORS " << name << " double\n";
    
    for (const auto& vec : data) {
        file << vec.x << " " << vec.y << " " << vec.z << "\n";
    }
}

std::vector<Real> VTKWriter::computeVelocityMagnitude(const std::vector<Vec3R>& velocity) const {
    std::vector<Real> magnitude(velocity.size());
    
    for (size_t i = 0; i < velocity.size(); ++i) {
        magnitude[i] = std::sqrt(velocity[i].x * velocity[i].x +
                                 velocity[i].y * velocity[i].y +
                                 velocity[i].z * velocity[i].z);
    }
    
    return magnitude;
}

std::vector<Real> VTKWriter::computePressure(const std::vector<Real>& density, Real cs2) const {
    std::vector<Real> pressure(density.size());
    
    for (size_t i = 0; i < density.size(); ++i) {
        // В LBM: p = ρ * c_s²
        pressure[i] = density[i] * cs2;
    }
    
    return pressure;
}

void VTKWriter::createOutputDirectory() {
    // Создаем директорию если не существует (рекурсивно)
    #ifdef _WIN32
        _mkdir(output_dir_.c_str());
    #else
        // Для Unix/macOS используем system команду для рекурсивного создания
        std::string cmd = "mkdir -p " + output_dir_;
        int result = system(cmd.c_str());
        (void)result;  // Игнорируем результат если директория уже существует
    #endif
}

} // namespace lbm

