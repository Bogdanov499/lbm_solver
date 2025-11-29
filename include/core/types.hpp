#pragma once

#include <cstddef>
#include <array>
#include <vector>
#include <memory>

namespace lbm {

// Основные типы данных
using Real = double;  // Тип для вещественных чисел (можно переключить на float)
using Index = std::size_t;  // Тип для индексов

// Трёхмерный вектор
template<typename T>
struct Vec3 {
    T x, y, z;
    
    Vec3() : x(0), y(0), z(0) {}
    Vec3(T x_, T y_, T z_) : x(x_), y(y_), z(z_) {}
    
    // Операторы
    Vec3 operator+(const Vec3& other) const {
        return Vec3(x + other.x, y + other.y, z + other.z);
    }
    
    Vec3 operator-(const Vec3& other) const {
        return Vec3(x - other.x, y - other.y, z - other.z);
    }
    
    Vec3 operator*(T scalar) const {
        return Vec3(x * scalar, y * scalar, z * scalar);
    }
    
    T dot(const Vec3& other) const {
        return x * other.x + y * other.y + z * other.z;
    }
    
    T lengthSquared() const {
        return x * x + y * y + z * z;
    }
};

using Vec3R = Vec3<Real>;
using Vec3i = Vec3<int>;  // ВАЖНО: int, а не Index! Направления могут быть отрицательными!

// Тип узла сетки
enum class NodeType {
    FLUID,      // Узел с жидкостью
    SOLID,      // Твердая граница (bounce-back)
    INLET,      // Вход
    OUTLET,     // Выход
    PERIODIC    // Периодическая граница
};

// Размеры расчётной области
struct DomainSize {
    Index Nx;  // Размер по X
    Index Ny;  // Размер по Y
    Index Nz;  // Размер по Z
    
    DomainSize(Index nx, Index ny, Index nz) : Nx(nx), Ny(ny), Nz(nz) {}
    
    Index totalNodes() const { return Nx * Ny * Nz; }
};

// Физические параметры
struct PhysicsParams {
    Real nu;           // Кинематическая вязкость
    Real rho0;         // Базовая плотность
    Real u_max;        // Максимальная скорость
    Real tau;          // Время релаксации
    
    PhysicsParams() : nu(0.1), rho0(1.0), u_max(0.1), tau(0.6) {}
};

// Макропеременные в точке
struct MacroVars {
    Real rho;      // Плотность
    Vec3R velocity;  // Скорость
    
    MacroVars() : rho(1.0), velocity() {}
    MacroVars(Real r, const Vec3R& v) : rho(r), velocity(v) {}
};

} // namespace lbm

