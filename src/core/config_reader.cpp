#include "core/config_reader.hpp"
#include <yaml-cpp/yaml.h>
#include <stdexcept>
#include <iostream>

namespace lbm {

CaseConfig ConfigReader::readFromFile(const std::string& filename) {
    std::cout << "Reading configuration from: " << filename << std::endl;
    
    YAML::Node config = YAML::LoadFile(filename);
    
    CaseConfig case_config;
    
    // Читаем основные секции
    if (config["simulation"]) {
        YAML::Node node = config["simulation"];
        case_config.simulation = readSimulation(&node);
    }
    
    if (config["domain"]) {
        YAML::Node node = config["domain"];
        case_config.domain = readDomain(&node);
    } else {
        throw std::runtime_error("'domain' section is required in config");
    }
    
    if (config["lattice"]) {
        YAML::Node node = config["lattice"];
        case_config.lattice = readLattice(&node);
    }
    
    if (config["physics"]) {
        YAML::Node node = config["physics"];
        case_config.physics = readPhysics(&node);
    } else {
        throw std::runtime_error("'physics' section is required in config");
    }
    
    if (config["initial_conditions"]) {
        YAML::Node node = config["initial_conditions"];
        case_config.initial = readInitial(&node);
    }
    
    if (config["geometry"]) {
        YAML::Node node = config["geometry"];
        case_config.geometry = readGeometry(&node);
    }
    
    if (config["boundary_conditions"]) {
        YAML::Node node = config["boundary_conditions"];
        case_config.boundary_conditions = readBoundaryConditions(&node);
    }
    
    std::cout << "Configuration loaded successfully" << std::endl;
    return case_config;
}

SimulationConfig ConfigReader::readSimulation(const void* node_ptr) {
    const YAML::Node& node = *static_cast<const YAML::Node*>(node_ptr);
    
    SimulationConfig config;
    config.name = node["name"].as<std::string>("Unnamed");
    config.max_steps = node["max_steps"].as<Index>(1000);
    config.output_interval = node["output_interval"].as<Index>(100);
    config.output_dir = node["output_dir"].as<std::string>("./output");
    
    return config;
}

DomainConfig ConfigReader::readDomain(const void* node_ptr) {
    const YAML::Node& node = *static_cast<const YAML::Node*>(node_ptr);
    
    DomainConfig config;
    
    if (node["size"] && node["size"].IsSequence() && node["size"].size() == 3) {
        config.Nx = node["size"][0].as<Index>();
        config.Ny = node["size"][1].as<Index>();
        config.Nz = node["size"][2].as<Index>();
    } else {
        throw std::runtime_error("'domain.size' must be [Nx, Ny, Nz]");
    }
    
    return config;
}

LatticeConfig ConfigReader::readLattice(const void* node_ptr) {
    const YAML::Node& node = *static_cast<const YAML::Node*>(node_ptr);
    
    LatticeConfig config;
    config.type = node["type"].as<std::string>("D3Q19");
    
    return config;
}

PhysicsConfig ConfigReader::readPhysics(const void* node_ptr) {
    const YAML::Node& node = *static_cast<const YAML::Node*>(node_ptr);
    
    PhysicsConfig config;
    config.model = node["model"].as<std::string>("NavierStokesIsothermal");
    config.viscosity = node["viscosity"].as<Real>(0.1);
    
    return config;
}

InitialConditions ConfigReader::readInitial(const void* node_ptr) {
    const YAML::Node& node = *static_cast<const YAML::Node*>(node_ptr);
    
    InitialConditions config;
    config.density = node["density"].as<Real>(1.0);
    
    if (node["velocity"]) {
        YAML::Node vel_node = node["velocity"];
        config.velocity = readVec3(&vel_node);
    } else {
        config.velocity = Vec3R(0, 0, 0);
    }
    
    return config;
}

GeometryConfig ConfigReader::readGeometry(const void* node_ptr) {
    const YAML::Node& node = *static_cast<const YAML::Node*>(node_ptr);
    
    GeometryConfig config;
    
    // Чтение объектов
    if (node["objects"] && node["objects"].IsSequence()) {
        for (const auto& obj_node : node["objects"]) {
            GeometryObjectConfig obj;
            
            obj.type = obj_node["type"].as<std::string>();
            obj.node_type = obj_node["node_type"].as<std::string>("solid");
            
            // Параметры зависят от типа
            if (obj.type == "cylinder") {
                YAML::Node center_node = obj_node["center"];
                obj.center = readVec3(&center_node);
                obj.radius = obj_node["radius"].as<Real>();
                obj.axis = obj_node["axis"].as<int>(2);
            } else if (obj.type == "sphere") {
                YAML::Node center_node = obj_node["center"];
                obj.center = readVec3(&center_node);
                obj.radius = obj_node["radius"].as<Real>();
            } else if (obj.type == "box") {
                YAML::Node min_node = obj_node["min_corner"];
                YAML::Node max_node = obj_node["max_corner"];
                obj.min_corner = readVec3(&min_node);
                obj.max_corner = readVec3(&max_node);
            } else if (obj.type == "walls") {
                if (obj_node["boundaries"] && obj_node["boundaries"].IsSequence()) {
                    for (const auto& b : obj_node["boundaries"]) {
                        obj.boundaries.push_back(b.as<std::string>());
                    }
                }
            }
            
            config.objects.push_back(obj);
        }
    }
    
    // Опционально - загрузка из файла
    if (node["mesh_file"]) {
        config.mesh_file = node["mesh_file"].as<std::string>();
    }
    
    return config;
}

std::vector<BoundaryConditionConfig> ConfigReader::readBoundaryConditions(const void* node_ptr) {
    const YAML::Node& node = *static_cast<const YAML::Node*>(node_ptr);
    
    std::vector<BoundaryConditionConfig> configs;
    
    if (node.IsSequence()) {
        for (const auto& bc_node : node) {
            BoundaryConditionConfig bc;
            
            bc.type = bc_node["type"].as<std::string>();
            
            if (bc_node["location"]) {
                bc.location = bc_node["location"].as<std::string>();
            }
            
            if (bc_node["bc_type"]) {
                bc.bc_type = bc_node["bc_type"].as<std::string>();
            }
            
            if (bc_node["velocity"]) {
                YAML::Node vel_node = bc_node["velocity"];
                bc.velocity = readVec3(&vel_node);
            }
            
            if (bc_node["density"]) {
                bc.density = bc_node["density"].as<Real>();
            }
            
            if (bc_node["apply_to"]) {
                bc.apply_to = bc_node["apply_to"].as<std::string>();
            }
            
            configs.push_back(bc);
        }
    }
    
    return configs;
}

Vec3R ConfigReader::readVec3(const void* node_ptr) {
    const YAML::Node& node = *static_cast<const YAML::Node*>(node_ptr);
    
    if (node.IsSequence() && node.size() == 3) {
        return Vec3R(
            node[0].as<Real>(),
            node[1].as<Real>(),
            node[2].as<Real>()
        );
    }
    
    throw std::runtime_error("Vec3 must be [x, y, z]");
}

} // namespace lbm

