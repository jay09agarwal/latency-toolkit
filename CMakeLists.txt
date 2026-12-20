# ---------------------------------------------------------------
# Latency Toolkit — top-level build file
# ---------------------------------------------------------------
cmake_minimum_required(VERSION 3.20)
project(latency_toolkit LANGUAGES CXX)

# C++20, no compiler-specific extensions (-std=c++20, not gnu++20)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Writes build/compile_commands.json so VS Code / clangd understands the code
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Default build type: RelWithDebInfo = -O2 -g -DNDEBUG
#   -O2 : our baseline optimisation level
#   -g  : keep symbols so perf and gdb show function names
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE RelWithDebInfo CACHE STRING "Build type" FORCE)
endif()

# Our library. Header-only for now ("INTERFACE" = nothing to compile,
# it just hands out the include path and settings to whoever links it).
add_library(lt INTERFACE)
target_include_directories(lt INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(lt INTERFACE -Wall -Wextra -Wpedantic)

add_subdirectory(examples)

enable_testing()
# add_subdirectory(tests)

# Benchmarks only if Google Benchmark is installed
find_package(benchmark QUIET)
if(benchmark_FOUND)
  add_subdirectory(bench)
else()
  message(STATUS "Google Benchmark not found: skipping bench/")
endif()
