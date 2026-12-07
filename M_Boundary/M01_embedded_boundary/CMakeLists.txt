# SPDX-License-Identifier: Apache-2.0
# Standalone M01 embedded-boundary core.  It can be configured directly or
# added as a subdirectory by a host project.
cmake_minimum_required(VERSION 3.20)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(M01_embedded_boundary VERSION 1.0.0 LANGUAGES CXX)
endif()

find_package(MPI REQUIRED COMPONENTS CXX)
find_package(OpenMP REQUIRED COMPONENTS CXX)

# Opt-in CEB reconstruction modules (eb/eb_ceb_wall_flux.hpp and
# eb/eb_ceb_high_order.hpp).  The default legacy library remains Eigen-free;
# enabling either option only adds its source and the private Eigen include
# path.
option(M01_EB_ENABLE_CEB_WALL_FLUX
    "Build the distance-weighted CEB wall-flux stencil (requires Eigen)" OFF)
option(M01_EB_ENABLE_CEB_HIGH_ORDER
    "Build the cubic CEB face/cell and quartic axis stencils (requires Eigen)"
    OFF)
set(M01_EB_EIGEN_INCLUDE_DIR "" CACHE PATH
    "Eigen 3 include directory used only when a CEB reconstruction is enabled")

if(M01_EB_ENABLE_CEB_WALL_FLUX OR M01_EB_ENABLE_CEB_HIGH_ORDER)
    find_package(Eigen3 QUIET)
    if(NOT TARGET Eigen3::Eigen)
        if(NOT M01_EB_EIGEN_INCLUDE_DIR)
            message(FATAL_ERROR
                "A CEB reconstruction option is ON; it needs Eigen3::Eigen or "
                "-DM01_EB_EIGEN_INCLUDE_DIR=<dir containing Eigen/SVD>")
        endif()
        if(NOT EXISTS "${M01_EB_EIGEN_INCLUDE_DIR}/Eigen/SVD")
            message(FATAL_ERROR
                "M01_EB_EIGEN_INCLUDE_DIR does not contain Eigen/SVD: "
                "${M01_EB_EIGEN_INCLUDE_DIR}")
        endif()
    endif()
endif()

add_library(algoplasma_m01_eb STATIC
    src/sampled_sdf.cpp
    src/eb_geometry.cpp
    src/eb_ceb.cpp
    src/eb_boundary.cpp
    src/virtual_interpolation.cpp
)
add_library(AlgoPlasma::M01_EB ALIAS algoplasma_m01_eb)

target_compile_features(algoplasma_m01_eb PUBLIC cxx_std_17)
target_include_directories(algoplasma_m01_eb PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(algoplasma_m01_eb PUBLIC
    MPI::MPI_CXX
    OpenMP::OpenMP_CXX
)

if(M01_EB_ENABLE_CEB_WALL_FLUX)
    target_sources(algoplasma_m01_eb PRIVATE src/eb_ceb_wall_flux.cpp)
    target_compile_definitions(algoplasma_m01_eb
        PUBLIC ALGOPLASMA_M01_EB_HAVE_CEB_WALL_FLUX=1)
endif()

if(M01_EB_ENABLE_CEB_HIGH_ORDER)
    target_sources(algoplasma_m01_eb PRIVATE src/eb_ceb_high_order.cpp)
    target_compile_definitions(algoplasma_m01_eb
        PUBLIC ALGOPLASMA_M01_EB_HAVE_CEB_HIGH_ORDER=1)
endif()

if(M01_EB_ENABLE_CEB_WALL_FLUX OR M01_EB_ENABLE_CEB_HIGH_ORDER)
    if(TARGET Eigen3::Eigen)
        target_link_libraries(algoplasma_m01_eb PRIVATE Eigen3::Eigen)
    else()
        target_include_directories(algoplasma_m01_eb PRIVATE
            "${M01_EB_EIGEN_INCLUDE_DIR}")
    endif()
endif()

# M01 contribution history (Git author dates; edit times include timezone).
# 2026-11-15 22:19 +08:00 | Zhe Liu | git c67a98f
# 2026-11-29 14:20 +08:00 | Zhe Liu | edit (Codex-assisted)
