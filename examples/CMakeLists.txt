# Examples CMakeLists.txt

# Пример 1: Обтекание цилиндра
add_executable(cylinder_flow cylinder_flow.cpp)
target_link_libraries(cylinder_flow lbm_core)

# Пример 2: Простой тест
add_executable(simple_channel simple_channel.cpp)
target_link_libraries(simple_channel lbm_core)

# Debug test
add_executable(debug_test debug_test.cpp)
target_link_libraries(debug_test lbm_core)

# Minimal test
add_executable(minimal_test minimal_test.cpp)
target_link_libraries(minimal_test lbm_core)

# Trace test
add_executable(trace_test trace_test.cpp)
target_link_libraries(trace_test lbm_core)

# Копируем примеры в build directory
set_target_properties(cylinder_flow PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/examples"
)
set_target_properties(simple_channel PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/examples"
)

message(STATUS "Building examples:")
message(STATUS "  - cylinder_flow")
message(STATUS "  - simple_channel")

