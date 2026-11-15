# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.20)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    project(L02_embedded_boundary_tests LANGUAGES CXX)
endif()

enable_testing()
find_package(MPI REQUIRED COMPONENTS CXX)
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../../L_Boundary/L02_embedded_boundary"
                 "${CMAKE_CURRENT_BINARY_DIR}/l02_eb")

add_executable(test_sampled_sdf test_sampled_sdf.cpp)
target_link_libraries(test_sampled_sdf PRIVATE AlgoPlasma::L02_EB)
add_test(NAME L02_EB_sampled_sdf COMMAND test_sampled_sdf)

add_executable(test_virtual_interpolation test_virtual_interpolation.cpp)
target_link_libraries(test_virtual_interpolation PRIVATE AlgoPlasma::L02_EB)
add_test(NAME L02_EB_virtual_interpolation COMMAND test_virtual_interpolation)

add_executable(test_eb_geometry test_eb_geometry.cpp)
target_link_libraries(test_eb_geometry PRIVATE AlgoPlasma::L02_EB)
function(l02_eb_mpi name ranks)
    add_test(NAME ${name} COMMAND ${MPIEXEC_EXECUTABLE} ${MPIEXEC_NUMPROC_FLAG} ${ranks}
        ${MPIEXEC_PREFLAGS} $<TARGET_FILE:test_eb_geometry> ${MPIEXEC_POSTFLAGS} ${ARGN})
    set_tests_properties(${name} PROPERTIES TIMEOUT 120
        ENVIRONMENT "OMP_NUM_THREADS=1;OMPI_MCA_rmaps_base_oversubscribe=1")
endfunction()

foreach(ranks IN ITEMS 1 2 4)
    l02_eb_mpi(L02_EB_geometry_${ranks} ${ranks})
endforeach()
l02_eb_mpi(L02_EB_geometry_weighted_4 4 --weighted)

set(L02_EB_SPHERE_SDF "${CMAKE_CURRENT_BINARY_DIR}/fixtures/sphere65.sdf")
add_test(NAME L02_EB_make_sphere_sdf
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/make_sphere_sdf.py"
        --output "${L02_EB_SPHERE_SDF}" --n 65 --radius 0.25)
set_tests_properties(L02_EB_make_sphere_sdf PROPERTIES FIXTURES_SETUP L02_EB_SDF TIMEOUT 60)
foreach(ranks IN ITEMS 1 4)
    l02_eb_mpi(L02_EB_sdf_geometry_${ranks} ${ranks} --sdf "${L02_EB_SPHERE_SDF}")
    set_tests_properties(L02_EB_sdf_geometry_${ranks} PROPERTIES FIXTURES_REQUIRED L02_EB_SDF)
endforeach()

add_executable(test_ceb_geometry test_ceb_geometry.cpp)
target_link_libraries(test_ceb_geometry PRIVATE AlgoPlasma::L02_EB)

set(L02_EB_CEB_FIXTURES "${CMAKE_CURRENT_BINARY_DIR}/fixtures/ceb")
add_test(NAME L02_EB_make_ceb_fixture
    COMMAND ${Python3_EXECUTABLE} "${CMAKE_CURRENT_SOURCE_DIR}/make_ceb_fixture.py"
        --output-dir "${L02_EB_CEB_FIXTURES}")
set_tests_properties(L02_EB_make_ceb_fixture PROPERTIES
    FIXTURES_SETUP L02_EB_CEB TIMEOUT 60)
add_test(NAME L02_EB_ceb COMMAND test_ceb_geometry --dir "${L02_EB_CEB_FIXTURES}")
set_tests_properties(L02_EB_ceb PROPERTIES
    FIXTURES_REQUIRED L02_EB_CEB TIMEOUT 120)

# Optional read-only verification against a production packet.  Configure with
# -DL02_EB_REAL_CEB_PACKET=/path/to/geometry.ceb; no path is checked in.
set(L02_EB_REAL_CEB_PACKET "" CACHE FILEPATH
    "Optional CARTEB03 packet for the read-only L02 CEB integration test")
if(L02_EB_REAL_CEB_PACKET AND EXISTS "${L02_EB_REAL_CEB_PACKET}")
    add_test(NAME L02_EB_ceb_real_packet
        COMMAND test_ceb_geometry --packet "${L02_EB_REAL_CEB_PACKET}")
    set_tests_properties(L02_EB_ceb_real_packet PROPERTIES TIMEOUT 300)
endif()
