cmake_minimum_required(VERSION 3.16)
project(V2GScheduler VERSION 0.1.0 LANGUAGES CXX)

# Use C++17 everywhere, and fail if the compiler does not support it.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Core library: all simulator logic lives here, so that both the
# command-line program and the tests can use the same code.
add_library(v2g_core
    src/Units.cpp
    src/PriceSeries.cpp
    src/CsvLoader.cpp
    src/Charger.cpp
    src/Vehicle.cpp
    src/Schedule.cpp
    src/Scheduler.cpp
    src/RuleBasedScheduler.cpp
    src/ImmediateChargingScheduler.cpp
    src/SimulationResult.cpp
    src/Simulation.cpp
)
target_include_directories(v2g_core PUBLIC include)
target_compile_options(v2g_core PRIVATE -Wall -Wextra -Wpedantic)

# Command-line program.
add_executable(v2g_sim src/main.cpp)
target_link_libraries(v2g_sim PRIVATE v2g_core)

# Tests.
enable_testing()
add_subdirectory(tests)
