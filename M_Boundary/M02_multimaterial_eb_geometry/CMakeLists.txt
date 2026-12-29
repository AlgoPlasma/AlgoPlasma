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

# Check the selected headers and library together, including after a prefix change.
include(CMakePushCheckState)
include(CheckCXXSourceCompiles)
cmake_push_check_state(RESET)
set(CMAKE_REQUIRED_INCLUDES "${IMPLICIT_MPFR_INCLUDE_DIR}" "${GMP_INCLUDE_DIR}")
set(CMAKE_REQUIRED_LIBRARIES "${IMPLICIT_MPFR_LIBRARY}" ${GMP_LIBRARIES})
unset(M02_HAS_MPFR_4_2 CACHE)
check_cxx_source_compiles([=[
  #include <mpfr.h>
  #if MPFR_VERSION < MPFR_VERSION_NUM(4, 2, 0)
  #error MPFR 4.2.0 or newer is required
  #endif
  int main() {
    mpfr_t x;
    mpfr_init2(x, 64);
    mpfr_sinpi(x, x, MPFR_RNDN);
    mpfr_cospi(x, x, MPFR_RNDN);
    mpfr_acospi(x, x, MPFR_RNDN);
    mpfr_clear(x);
  }
]=] M02_HAS_MPFR_4_2)
cmake_pop_check_state()
if(NOT M02_HAS_MPFR_4_2)
  message(FATAL_ERROR "M02 requires MPFR >= 4.2.0 with mpfr_sinpi, mpfr_cospi and mpfr_acospi. "
    "Check ${IMPLICIT_MPFR_INCLUDE_DIR}/mpfr.h and ${IMPLICIT_MPFR_LIBRARY}.")
endif()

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
# The supported IBEX/GAOL backend initializes before main. Restrict the
# interposition to GAOL's two lifecycle calls. The archive is scanned
# before IBEX, so pull its adapter in at the final link explicitly.
get_target_property(_m02_gaol_type Ibex::gaol TYPE)
get_target_property(_m02_ibex_type Ibex::ibex TYPE)
if(NOT _m02_gaol_type STREQUAL "STATIC_LIBRARY" OR NOT _m02_ibex_type STREQUAL "STATIC_LIBRARY")
  message(FATAL_ERROR "M02 requires static IBEX and GAOL for floating-point environment isolation")
endif()
get_target_property(_m02_geometry_type algoplasma_geometry TYPE)
if(_m02_geometry_type STREQUAL "STATIC_LIBRARY")
  set(_m02_link_scope INTERFACE)
  target_link_options(algoplasma_geometry INTERFACE "LINKER:--undefined=__wrap__ZN4gaol4initEi")
else()
  set(_m02_link_scope PRIVATE)
endif()
target_link_options(algoplasma_geometry ${_m02_link_scope}
  "LINKER:--wrap=_ZN4gaol4initEi"
  "LINKER:--wrap=_ZN4gaol7cleanupEv")
unset(_m02_link_scope)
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

# 2026-12-28 12:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)
