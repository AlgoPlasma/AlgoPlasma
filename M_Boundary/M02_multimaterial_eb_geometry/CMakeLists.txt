cmake_minimum_required(VERSION 3.20)
project(M02_multimaterial_eb_geometry VERSION 0.1.0 LANGUAGES CXX)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  include(CTest)
endif()
option(ALGOPLASMA_EB_EXTENDED_TESTS "Build and register additional backend and stress tests" OFF)

find_package(CGAL 5.6 REQUIRED COMPONENTS Core)
find_package(nlohmann_json 3.11 REQUIRED)
find_package(Boost REQUIRED)
find_package(Threads REQUIRED)
find_package(IBEX 2.9.1 REQUIRED)
include(cmake/PrepareCgalAlgebraic.cmake)
include(cmake/PrepareCgalNef.cmake)
find_path(IMPLICIT_MPFR_INCLUDE_DIR mpfr.h REQUIRED)
find_library(IMPLICIT_MPFR_LIBRARY mpfr REQUIRED)

# This is a build-local, audited CGAL overlay, never an installed header.
function(m02_use_algebraic_headers target)
  target_link_libraries(${target} PRIVATE algoplasma_cgal_algebraic_overlay)
  target_include_directories(${target} BEFORE PRIVATE "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}")
endfunction()

add_library(algoplasma_geometry)
include(cmake/GeometrySources.cmake)
add_library(AlgoPlasma::M02_EB_Geometry ALIAS algoplasma_geometry)
add_library(AlgoPlasma::Geometry ALIAS algoplasma_geometry)
target_link_libraries(algoplasma_geometry PUBLIC "$<BUILD_INTERFACE:algoplasma_cgal_nef_overlay>")
target_compile_features(algoplasma_geometry PUBLIC cxx_std_17)
target_include_directories(algoplasma_geometry PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
target_link_libraries(algoplasma_geometry PUBLIC CGAL::CGAL PRIVATE nlohmann_json::nlohmann_json)
target_link_libraries(algoplasma_geometry PRIVATE Boost::headers Threads::Threads)
target_include_directories(algoplasma_geometry PRIVATE ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(algoplasma_geometry PRIVATE Ibex::ibex ${IMPLICIT_MPFR_LIBRARY})
target_link_libraries(algoplasma_geometry PRIVATE CGAL::CGAL_Core)
target_compile_options(algoplasma_geometry PRIVATE -Wall -Wextra -Wpedantic)
m02_use_algebraic_headers(algoplasma_geometry)

# Embedding the library in a host does not build the repository demos or tests.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR OR m02_test_driver)
  get_filename_component(m02_repo "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
  set(m02_examples "${m02_repo}/examples/M02_multimaterial_eb_geometry")
  set(m02_tests "${m02_repo}/tests/014_boundary/M02_multimaterial_eb_geometry")
  if(EXISTS "${m02_examples}/Targets.cmake")
    include("${m02_examples}/Targets.cmake")
  endif()
  if(BUILD_TESTING)
    include("${m02_tests}/Targets.cmake")
    include("${m02_tests}/Regression.cmake")
  endif()
endif()

# 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 15:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 16:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 18:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 19:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
# 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-01 21:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-01 22:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-01 22:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-01 23:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 00:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 00:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 00:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 17:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 17:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 17:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 17:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 18:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 18:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 21:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 21:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 21:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 21:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 22:04 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 22:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 23:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 23:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 23:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 23:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 23:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-02 23:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 00:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 00:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 00:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 00:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 01:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 01:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 11:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 11:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 13:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 13:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 14:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 14:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-03 15:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 16:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 16:43 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 16:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 17:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 17:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 18:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 18:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 18:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 18:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 18:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 18:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 19:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 19:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 19:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 19:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 20:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 20:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 20:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 21:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 21:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 22:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-04 23:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-05 19:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-06 16:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-07 12:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-13 12:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-13 18:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-13 18:16 +0800 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-17 11:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
