# SPDX-License-Identifier: Apache-2.0
# Standalone L02 embedded-boundary core.  It can be configured directly or
# added as a subdirectory by a host project.
cmake_minimum_required(VERSION 3.20)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(L02_embedded_boundary VERSION 1.0.0 LANGUAGES CXX)
endif()

find_package(MPI REQUIRED COMPONENTS CXX)
find_package(OpenMP REQUIRED COMPONENTS CXX)

add_library(algoplasma_l02_eb STATIC
    src/sampled_sdf.cpp
    src/eb_geometry.cpp
    src/eb_ceb.cpp
    src/eb_boundary.cpp
    src/virtual_interpolation.cpp
)
add_library(AlgoPlasma::L02_EB ALIAS algoplasma_l02_eb)

target_compile_features(algoplasma_l02_eb PUBLIC cxx_std_17)
target_include_directories(algoplasma_l02_eb PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)
target_link_libraries(algoplasma_l02_eb PUBLIC
    MPI::MPI_CXX
    OpenMP::OpenMP_CXX
)
