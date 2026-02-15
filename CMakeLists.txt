cmake_minimum_required(VERSION 3.24)

project(CAE-Toolkit VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

option(FEM2D_WARNINGS_AS_ERRORS "Treat warnings as errors" OFF)
option(FEM2D_ENABLE_SANITIZERS "Enable ASan/UBSan" OFF)
option(FEM2D_ENABLE_CLANG_TIDY "Enable clang-tidy" OFF)
option(FEM2D_USE_SYSTEM_DEPS "Prefer system-installed dependencies" ON)
option(FEM2D_ALLOW_FETCH "Allow FetchContent downloads when deps are missing" OFF)

include(ProjectOptions)

include(cmake/CPM.cmake)

if (EXISTS "/opt/homebrew")
  list(PREPEND CMAKE_PREFIX_PATH "/opt/homebrew")
endif()
if (EXISTS "/usr/local")
  list(PREPEND CMAKE_PREFIX_PATH "/usr/local")
endif()

if (FEM2D_USE_SYSTEM_DEPS)
  find_package(Eigen3 3.4 QUIET CONFIG)
  find_package(nlohmann_json QUIET CONFIG)
  find_package(fmt QUIET CONFIG)
  find_package(CLI11 QUIET CONFIG)
  find_package(Catch2 QUIET CONFIG)
  find_package(spdlog QUIET CONFIG)
endif()

if (NOT Eigen3_FOUND)
  # Homebrew's Eigen sometimes installs only headers with a config file that isn't
  # found via CMAKE_PREFIX_PATH on some systems. Fallback to header-only import.
  find_path(EIGEN3_INCLUDE_DIR Eigen/Core
    PATHS /opt/homebrew/include /usr/local/include
    PATH_SUFFIXES eigen3
  )
  if (EIGEN3_INCLUDE_DIR)
    add_library(Eigen3::Eigen INTERFACE IMPORTED)
    set_target_properties(Eigen3::Eigen PROPERTIES
      INTERFACE_INCLUDE_DIRECTORIES "${EIGEN3_INCLUDE_DIR}"
    )
    set(Eigen3_FOUND TRUE)
  endif()
endif()
if (NOT Eigen3_FOUND)
  if (FEM2D_ALLOW_FETCH)
    CPMAddPackage(
      NAME eigen
      GIT_REPOSITORY https://gitlab.com/libeigen/eigen.git
      GIT_TAG 3.4.0
    )
  else()
    message(FATAL_ERROR "Eigen3 not found. Install with: brew install eigen")
  endif()
endif()

if (NOT nlohmann_json_FOUND)
  if (FEM2D_ALLOW_FETCH)
    CPMAddPackage(
      NAME nlohmann_json
      GIT_REPOSITORY https://github.com/nlohmann/json.git
      GIT_TAG v3.11.3
    )
  else()
    message(FATAL_ERROR "nlohmann_json not found. Install with: brew install nlohmann-json")
  endif()
endif()

if (NOT fmt_FOUND)
  if (FEM2D_ALLOW_FETCH)
    CPMAddPackage(
      NAME fmt
      GIT_REPOSITORY https://github.com/fmtlib/fmt.git
      GIT_TAG 10.2.1
    )
  else()
    message(FATAL_ERROR "fmt not found. Install with: brew install fmt")
  endif()
endif()

if (NOT CLI11_FOUND)
  if (FEM2D_ALLOW_FETCH)
    CPMAddPackage(
      NAME CLI11
      GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
      GIT_TAG v2.4.2
    )
  else()
    message(FATAL_ERROR "CLI11 not found. Install with: brew install cli11")
  endif()
endif()

if (NOT Catch2_FOUND)
  if (FEM2D_ALLOW_FETCH)
    CPMAddPackage(
      NAME Catch2
      GIT_REPOSITORY https://github.com/catchorg/Catch2.git
      GIT_TAG v3.5.2
    )
  else()
    message(FATAL_ERROR "Catch2 not found. Install with: brew install catch2")
  endif()
endif()

if (NOT spdlog_FOUND)
  if (FEM2D_ALLOW_FETCH)
    CPMAddPackage(
      NAME spdlog
      GIT_REPOSITORY https://github.com/gabime/spdlog.git
      GIT_TAG v1.13.0
      OPTIONS
        "SPDLOG_FMT_EXTERNAL ON"
        "SPDLOG_BUILD_TESTS OFF"
        "SPDLOG_BUILD_BENCH OFF"
    )
  endif()
endif()

include(CTest)

add_subdirectory(libs/common)
add_subdirectory(libs/cg)
add_subdirectory(libs/fem2d)

add_subdirectory(apps/fem2d_cli)
add_subdirectory(apps/cg_bench)

if(BUILD_TESTING)
  add_subdirectory(tests/fem2d_tests)
  add_subdirectory(tests/cg_tests)
endif()
