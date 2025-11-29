#include "geometry/geometry_manager.hpp"
#include "boundary/zou_he.hpp"  // Для полного определения BoundaryNormal
#include <cmath>
#include <iostream>

namespace lbm {

GeometryManager::GeometryManager(const DomainSize& domain)
    : domain_(domain) {
    node_types_.resize(domain_.totalNodes(), NodeType::FLUID);
}

NodeType GeometryManager::getNodeType(Index x, Index y, Index z) const {
    if (!isInside(x, y, z)) {
        return NodeType::SOLID;
    }
    return node_types_[getIndex(x, y, z)];
}

void GeometryManager::setNodeType(Index x, Index y, Index z, NodeType type) {
    if (isInside(x, y, z)) {
        node_types_[getIndex(x, y, z)] = type;
    }
}

void GeometryManager::initializeAllFluid() {
    std::fill(node_types_.begin(), node_types_.end(), NodeType::FLUID);
}

void GeometryManager::addCylinder(const Vec3R& center, Real radius, int axis) {
    // Цилиндр вдоль указанной оси
    // axis = 0 (X), 1 (Y), 2 (Z)
    
    const Real r2 = radius * radius;
    
    for (Index iz = 0; iz < domain_.Nz; ++iz) {
        for (Index iy = 0; iy < domain_.Ny; ++iy) {
            for (Index ix = 0; ix < domain_.Nx; ++ix) {
                Real dist2 = 0.0;
                
                if (axis == 2) {  // Цилиндр вдоль Z
                    const Real dx = static_cast<Real>(ix) - center.x;
                    const Real dy = static_cast<Real>(iy) - center.y;
                    dist2 = dx*dx + dy*dy;
                } else if (axis == 1) {  // Цилиндр вдоль Y
                    const Real dx = static_cast<Real>(ix) - center.x;
                    const Real dz = static_cast<Real>(iz) - center.z;
                    dist2 = dx*dx + dz*dz;
                } else {  // Цилиндр вдоль X
                    const Real dy = static_cast<Real>(iy) - center.y;
                    const Real dz = static_cast<Real>(iz) - center.z;
                    dist2 = dy*dy + dz*dz;
                }
                
                if (dist2 <= r2) {
                    setNodeType(ix, iy, iz, NodeType::SOLID);
                }
            }
        }
    }
}

void GeometryManager::addSphere(const Vec3R& center, Real radius) {
    const Real r2 = radius * radius;
    
    for (Index iz = 0; iz < domain_.Nz; ++iz) {
        for (Index iy = 0; iy < domain_.Ny; ++iy) {
            for (Index ix = 0; ix < domain_.Nx; ++ix) {
                const Real dx = static_cast<Real>(ix) - center.x;
                const Real dy = static_cast<Real>(iy) - center.y;
                const Real dz = static_cast<Real>(iz) - center.z;
                const Real dist2 = dx*dx + dy*dy + dz*dz;
                
                if (dist2 <= r2) {
                    setNodeType(ix, iy, iz, NodeType::SOLID);
                }
            }
        }
    }
}

void GeometryManager::addBox(const Vec3R& min_corner, const Vec3R& max_corner) {
    const Index xmin = static_cast<Index>(min_corner.x);
    const Index ymin = static_cast<Index>(min_corner.y);
    const Index zmin = static_cast<Index>(min_corner.z);
    const Index xmax = static_cast<Index>(max_corner.x);
    const Index ymax = static_cast<Index>(max_corner.y);
    const Index zmax = static_cast<Index>(max_corner.z);
    
    for (Index iz = zmin; iz <= zmax && iz < domain_.Nz; ++iz) {
        for (Index iy = ymin; iy <= ymax && iy < domain_.Ny; ++iy) {
            for (Index ix = xmin; ix <= xmax && ix < domain_.Nx; ++ix) {
                setNodeType(ix, iy, iz, NodeType::SOLID);
            }
        }
    }
}

void GeometryManager::setInlet(BoundaryNormal normal, Index position) {
    switch (normal) {
        case BoundaryNormal::X_MIN:
            for (Index iz = 0; iz < domain_.Nz; ++iz) {
                for (Index iy = 0; iy < domain_.Ny; ++iy) {
                    setNodeType(position, iy, iz, NodeType::INLET);
                }
            }
            break;
        case BoundaryNormal::X_MAX:
            for (Index iz = 0; iz < domain_.Nz; ++iz) {
                for (Index iy = 0; iy < domain_.Ny; ++iy) {
                    setNodeType(domain_.Nx - 1 - position, iy, iz, NodeType::INLET);
                }
            }
            break;
        case BoundaryNormal::Y_MIN:
            for (Index iz = 0; iz < domain_.Nz; ++iz) {
                for (Index ix = 0; ix < domain_.Nx; ++ix) {
                    setNodeType(ix, position, iz, NodeType::INLET);
                }
            }
            break;
        case BoundaryNormal::Y_MAX:
            for (Index iz = 0; iz < domain_.Nz; ++iz) {
                for (Index ix = 0; ix < domain_.Nx; ++ix) {
                    setNodeType(ix, domain_.Ny - 1 - position, iz, NodeType::INLET);
                }
            }
            break;
        case BoundaryNormal::Z_MIN:
            for (Index iy = 0; iy < domain_.Ny; ++iy) {
                for (Index ix = 0; ix < domain_.Nx; ++ix) {
                    setNodeType(ix, iy, position, NodeType::INLET);
                }
            }
            break;
        case BoundaryNormal::Z_MAX:
            for (Index iy = 0; iy < domain_.Ny; ++iy) {
                for (Index ix = 0; ix < domain_.Nx; ++ix) {
                    setNodeType(ix, iy, domain_.Nz - 1 - position, NodeType::INLET);
                }
            }
            break;
    }
}

void GeometryManager::setOutlet(BoundaryNormal normal, Index position) {
    // Аналогично setInlet, но устанавливаем OUTLET
    switch (normal) {
        case BoundaryNormal::X_MIN:
            for (Index iz = 0; iz < domain_.Nz; ++iz) {
                for (Index iy = 0; iy < domain_.Ny; ++iy) {
                    if (getNodeType(position, iy, iz) != NodeType::SOLID) {
                        setNodeType(position, iy, iz, NodeType::OUTLET);
                    }
                }
            }
            break;
        case BoundaryNormal::X_MAX:
            for (Index iz = 0; iz < domain_.Nz; ++iz) {
                for (Index iy = 0; iy < domain_.Ny; ++iy) {
                    if (getNodeType(domain_.Nx - 1, iy, iz) != NodeType::SOLID) {
                        setNodeType(domain_.Nx - 1, iy, iz, NodeType::OUTLET);
                    }
                }
            }
            break;
        case BoundaryNormal::Y_MIN:
            for (Index iz = 0; iz < domain_.Nz; ++iz) {
                for (Index ix = 0; ix < domain_.Nx; ++ix) {
                    if (getNodeType(ix, position, iz) != NodeType::SOLID) {
                        setNodeType(ix, position, iz, NodeType::OUTLET);
                    }
                }
            }
            break;
        case BoundaryNormal::Y_MAX:
            for (Index iz = 0; iz < domain_.Nz; ++iz) {
                for (Index ix = 0; ix < domain_.Nx; ++ix) {
                    if (getNodeType(ix, domain_.Ny - 1, iz) != NodeType::SOLID) {
                        setNodeType(ix, domain_.Ny - 1, iz, NodeType::OUTLET);
                    }
                }
            }
            break;
        case BoundaryNormal::Z_MIN:
            for (Index iy = 0; iy < domain_.Ny; ++iy) {
                for (Index ix = 0; ix < domain_.Nx; ++ix) {
                    if (getNodeType(ix, iy, position) != NodeType::SOLID) {
                        setNodeType(ix, iy, position, NodeType::OUTLET);
                    }
                }
            }
            break;
        case BoundaryNormal::Z_MAX:
            for (Index iy = 0; iy < domain_.Ny; ++iy) {
                for (Index ix = 0; ix < domain_.Nx; ++ix) {
                    if (getNodeType(ix, iy, domain_.Nz - 1) != NodeType::SOLID) {
                        setNodeType(ix, iy, domain_.Nz - 1, NodeType::OUTLET);
                    }
                }
            }
            break;
    }
}

std::vector<Vec3i> GeometryManager::getNodesByType(NodeType type) const {
    std::vector<Vec3i> nodes;
    
    for (Index iz = 0; iz < domain_.Nz; ++iz) {
        for (Index iy = 0; iy < domain_.Ny; ++iy) {
            for (Index ix = 0; ix < domain_.Nx; ++ix) {
                if (getNodeType(ix, iy, iz) == type) {
                    nodes.push_back(Vec3i(ix, iy, iz));
                }
            }
        }
    }
    
    return nodes;
}

std::map<NodeType, size_t> GeometryManager::getNodeStatistics() const {
    std::map<NodeType, size_t> stats;
    stats[NodeType::FLUID] = 0;
    stats[NodeType::SOLID] = 0;
    stats[NodeType::INLET] = 0;
    stats[NodeType::OUTLET] = 0;
    stats[NodeType::PERIODIC] = 0;
    
    for (const auto& type : node_types_) {
        stats[type]++;
    }
    
    return stats;
}

void GeometryManager::printStatistics() const {
    auto stats = getNodeStatistics();
    
    std::cout << "\n=== Geometry Statistics ===" << std::endl;
    std::cout << "Domain size: " << domain_.Nx << " x " 
              << domain_.Ny << " x " << domain_.Nz << std::endl;
    std::cout << "Total nodes: " << domain_.totalNodes() << std::endl;
    std::cout << "FLUID nodes:  " << stats[NodeType::FLUID] << std::endl;
    std::cout << "SOLID nodes:  " << stats[NodeType::SOLID] << std::endl;
    std::cout << "INLET nodes:  " << stats[NodeType::INLET] << std::endl;
    std::cout << "OUTLET nodes: " << stats[NodeType::OUTLET] << std::endl;
    std::cout << "==========================\n" << std::endl;
}

} // namespace lbm

