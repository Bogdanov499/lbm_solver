cmake_minimum_required(VERSION 3.15)
project(LBM_Solver VERSION 1.0.0 LANGUAGES CXX)

# Стандарт C++17
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Опции сборки
option(BUILD_TESTS "Build test programs" ON)
option(BUILD_EXAMPLES "Build example programs" ON)
option(ENABLE_CUDA "Enable CUDA support (заглушка пока)" OFF)
option(ENABLE_OPENMP "Enable OpenMP for CPU parallelization" ON)

# Флаги оптимизации
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -Wall -Wextra")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native -DNDEBUG")

# Поиск Boost
# Новые версии Boost (1.70+) - многие компоненты header-only
find_package(Boost 1.65 REQUIRED COMPONENTS 
    program_options
    filesystem
)

# Поиск yaml-cpp для конфигурационных файлов
find_package(PkgConfig REQUIRED)
pkg_check_modules(YAML_CPP REQUIRED yaml-cpp)
message(STATUS "yaml-cpp include: ${YAML_CPP_INCLUDE_DIRS}")
message(STATUS "yaml-cpp libraries: ${YAML_CPP_LIBRARIES}")
message(STATUS "yaml-cpp lib dirs: ${YAML_CPP_LIBRARY_DIRS}")

# OpenMP (опционально)
if(ENABLE_OPENMP)
    find_package(OpenMP)
    if(OpenMP_CXX_FOUND)
        message(STATUS "OpenMP found: ${OpenMP_CXX_VERSION}")
    endif()
endif()

# CUDA (заглушка для будущего)
if(ENABLE_CUDA)
    enable_language(CUDA)
    find_package(CUDAToolkit REQUIRED)
    message(STATUS "CUDA support enabled (будет реализовано позже)")
endif()

# Включаемые директории
include_directories(
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${Boost_INCLUDE_DIRS}
)

# Библиотека ядра LBM
add_library(lbm_core STATIC
    src/core/types.cpp
    src/core/config_reader.cpp
    src/core/factory.cpp
    src/core/case_builder.cpp
    src/lattice/lattice_base.cpp
    src/lattice/d3q19.cpp
    src/lattice/d3q27.cpp
    src/physics/physics_model_base.cpp
    src/physics/navier_stokes_isothermal.cpp
    src/boundary/boundary_condition_base.cpp
    src/boundary/bounce_back.cpp
    src/boundary/zou_he.cpp
    src/boundary/periodic.cpp
    src/solver/data_storage.cpp
    src/solver/cpu_solver.cpp
    src/geometry/geometry_manager.cpp
    src/io/vtk_writer.cpp
)

target_include_directories(lbm_core PUBLIC
    ${YAML_CPP_INCLUDE_DIRS}
)

target_link_directories(lbm_core PUBLIC
    ${YAML_CPP_LIBRARY_DIRS}
)

target_link_libraries(lbm_core PUBLIC
    ${Boost_LIBRARIES}
    ${YAML_CPP_LIBRARIES}
)

if(OpenMP_CXX_FOUND)
    target_link_libraries(lbm_core PUBLIC OpenMP::OpenMP_CXX)
endif()

# Главный исполняемый файл - решатель
add_executable(lbm src/main.cpp)
target_link_libraries(lbm lbm_core)

# Устанавливаем в bin/
install(TARGETS lbm DESTINATION bin)

# Примеры (старые - для обратной совместимости)
if(BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

# Тесты
if(BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# Вывод информации о конфигурации
message(STATUS "")
message(STATUS "========== LBM Solver Configuration ==========")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "C++ standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Boost version: ${Boost_VERSION}")
message(STATUS "OpenMP: ${OpenMP_CXX_FOUND}")
message(STATUS "CUDA: ${ENABLE_CUDA}")
message(STATUS "Build tests: ${BUILD_TESTS}")
message(STATUS "Build examples: ${BUILD_EXAMPLES}")
message(STATUS "==============================================")
message(STATUS "")

