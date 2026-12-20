# SPDX-License-Identifier: GPL-3.0-only
set(geometry_test_inputs "${m02_tests}/fixtures")

add_executable(geometry_tests "${m02_tests}/geometry_tests.cpp")
target_link_libraries(geometry_tests PRIVATE AlgoPlasma::M02_EB_Geometry
  nlohmann_json::nlohmann_json)
m02_use_algebraic_headers(geometry_tests)

add_executable(implicit_tests "${m02_tests}/implicit_tests.cpp")
target_include_directories(implicit_tests PRIVATE ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(implicit_tests PRIVATE AlgoPlasma::M02_EB_Geometry
  ${IMPLICIT_MPFR_LIBRARY} Threads::Threads)
target_compile_options(implicit_tests PRIVATE -fno-fast-math -frounding-math)
m02_use_algebraic_headers(implicit_tests)

add_executable(topology_tests "${m02_tests}/topology_tests.cpp")
target_include_directories(topology_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(topology_tests PRIVATE AlgoPlasma::M02_EB_Geometry)
m02_use_algebraic_headers(topology_tests)

add_executable(numeric_execution_tests "${m02_tests}/numeric_execution_tests.cpp")
target_include_directories(numeric_execution_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(numeric_execution_tests PRIVATE AlgoPlasma::M02_EB_Geometry
  Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
target_compile_options(numeric_execution_tests PRIVATE -fno-fast-math -frounding-math)
target_link_options(numeric_execution_tests PRIVATE -Wl,--wrap=fegetenv -Wl,--wrap=feholdexcept -Wl,--wrap=fesetround -Wl,--wrap=fegetround)
m02_use_algebraic_headers(numeric_execution_tests)

add_executable(material_topology_tests "${m02_tests}/material_topology_tests.cpp")
target_include_directories(material_topology_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(material_topology_tests PRIVATE AlgoPlasma::M02_EB_Geometry
  Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
target_compile_options(material_topology_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)
target_link_options(material_topology_tests PRIVATE -Wl,--wrap=fegetenv)

add_executable(material_multicell_tests "${m02_tests}/material_multicell_tests.cpp")
target_include_directories(material_multicell_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(material_multicell_tests PRIVATE AlgoPlasma::M02_EB_Geometry
  Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
target_compile_options(material_multicell_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)

add_executable(finite_topology_direction_tests "${m02_tests}/test_finite_topology_directions.cpp")
target_include_directories(finite_topology_direction_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(finite_topology_direction_tests PRIVATE AlgoPlasma::M02_EB_Geometry Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
target_compile_options(finite_topology_direction_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)

add_executable(regular_cell_section_tests "${m02_tests}/regular_cell_section_tests.cpp")
target_include_directories(regular_cell_section_tests PRIVATE "${m02_examples}")
target_include_directories(regular_cell_section_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(regular_cell_section_tests PRIVATE AlgoPlasma::M02_EB_Geometry
  Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
target_compile_options(regular_cell_section_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)
m02_use_algebraic_headers(regular_cell_section_tests)

add_executable(adaptive_shared_face_tests "${m02_tests}/adaptive_shared_face_tests.cpp")
target_include_directories(adaptive_shared_face_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(adaptive_shared_face_tests PRIVATE AlgoPlasma::M02_EB_Geometry
  Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
target_compile_options(adaptive_shared_face_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)

add_executable(cylindrical_grid_tests "${m02_tests}/cylindrical_grid_tests.cpp")
target_include_directories(cylindrical_grid_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(cylindrical_grid_tests PRIVATE AlgoPlasma::M02_EB_Geometry
  Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
target_compile_options(cylindrical_grid_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)
m02_use_algebraic_headers(cylindrical_grid_tests)

add_executable(cylindrical_material_tests "${m02_tests}/cylindrical_material_tests.cpp")
target_include_directories(cylindrical_material_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(cylindrical_material_tests PRIVATE AlgoPlasma::M02_EB_Geometry
  Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
target_compile_options(cylindrical_material_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)
m02_use_algebraic_headers(cylindrical_material_tests)

add_executable(cylindrical_channel_tests "${m02_tests}/cylindrical_channel_tests.cpp")
target_include_directories(cylindrical_channel_tests PRIVATE "${m02_examples}")
target_link_libraries(cylindrical_channel_tests PRIVATE AlgoPlasma::M02_EB_Geometry)
target_compile_options(cylindrical_channel_tests PRIVATE -Wall -Wextra -Wpedantic)
m02_use_algebraic_headers(cylindrical_channel_tests)

add_executable(cylindrical_height_tests "${m02_tests}/cylindrical_height_tests.cpp")
target_link_libraries(cylindrical_height_tests PRIVATE AlgoPlasma::M02_EB_Geometry Threads::Threads)
target_compile_options(cylindrical_height_tests PRIVATE -Wall -Wextra -Wpedantic)
m02_use_algebraic_headers(cylindrical_height_tests)

add_executable(hierarchy_mg_tests "${m02_tests}/hierarchy_mg_tests.cpp")
target_link_libraries(hierarchy_mg_tests PRIVATE AlgoPlasma::M02_EB_Geometry)
target_compile_options(hierarchy_mg_tests PRIVATE -Wall -Wextra -Wpedantic)
m02_use_algebraic_headers(hierarchy_mg_tests)

add_executable(cylindrical_external_grid_tests "${m02_tests}/cylindrical_external_grid_tests.cpp")
target_link_libraries(cylindrical_external_grid_tests PRIVATE AlgoPlasma::M02_EB_Geometry)
target_compile_options(cylindrical_external_grid_tests PRIVATE -Wall -Wextra -Wpedantic)
m02_use_algebraic_headers(cylindrical_external_grid_tests)

add_executable(hierarchy_ml_tests "${m02_tests}/hierarchy_ml_tests.cpp")
target_include_directories(hierarchy_ml_tests PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
target_link_libraries(hierarchy_ml_tests PRIVATE AlgoPlasma::M02_EB_Geometry
  Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
target_compile_options(hierarchy_ml_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)
m02_use_algebraic_headers(hierarchy_ml_tests)

if(ALGOPLASMA_EB_EXTENDED_TESTS)
  add_executable(planar_algebraic_tests "${m02_tests}/planar_algebraic_tests.cpp")
  target_include_directories(planar_algebraic_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
  target_link_libraries(planar_algebraic_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    Ibex::ibex CGAL::CGAL_Core Threads::Threads)
  target_compile_options(planar_algebraic_tests PRIVATE -fno-fast-math -frounding-math)
  m02_use_algebraic_headers(planar_algebraic_tests)

  add_executable(native_difference_regression_tests "${m02_tests}/native_difference_regression_tests.cpp")
  target_include_directories(native_difference_regression_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
  target_link_libraries(native_difference_regression_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    nlohmann_json::nlohmann_json Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
  target_compile_options(native_difference_regression_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)

  add_executable(single_source_material_quota_tests "${m02_tests}/single_source_material_quota_tests.cpp")
  target_include_directories(single_source_material_quota_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(single_source_material_quota_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    Ibex::ibex CGAL::CGAL_Core Threads::Threads algoplasma_cgal_algebraic_overlay)
  target_include_directories(single_source_material_quota_tests BEFORE PRIVATE
    "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}")
  target_compile_options(single_source_material_quota_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)

  add_executable(implicit_topology_tests "${m02_tests}/implicit_topology_tests.cpp")
  target_include_directories(implicit_topology_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
  target_link_libraries(implicit_topology_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
  target_compile_options(implicit_topology_tests PRIVATE -fno-fast-math -frounding-math)
  m02_use_algebraic_headers(implicit_topology_tests)

  add_executable(cylindrical_ml_layout_tests "${m02_tests}/cylindrical_ml_layout_tests.cpp")
  target_include_directories(cylindrical_ml_layout_tests PRIVATE "${m02_examples}")
  target_link_libraries(cylindrical_ml_layout_tests PRIVATE AlgoPlasma::M02_EB_Geometry)
  target_compile_options(cylindrical_ml_layout_tests PRIVATE -Wall -Wextra -Wpedantic)
  m02_use_algebraic_headers(cylindrical_ml_layout_tests)

  add_executable(cylindrical_ml_active_windows_tests "${m02_tests}/cylindrical_ml_active_windows_tests.cpp")
  target_include_directories(cylindrical_ml_active_windows_tests PRIVATE "${m02_examples}")
  target_include_directories(cylindrical_ml_active_windows_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
  target_link_libraries(cylindrical_ml_active_windows_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
  target_compile_options(cylindrical_ml_active_windows_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)
  m02_use_algebraic_headers(cylindrical_ml_active_windows_tests)

  add_executable(native_analysis_lifetime_tests "${m02_tests}/native_analysis_lifetime_tests.cpp")
  target_include_directories(native_analysis_lifetime_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(native_analysis_lifetime_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    Ibex::ibex Threads::Threads CGAL::CGAL_Core algoplasma_cgal_algebraic_overlay)
  target_include_directories(native_analysis_lifetime_tests BEFORE PRIVATE
    "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}")
  target_compile_options(native_analysis_lifetime_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)

  add_executable(neighbor_handoff_tests "${m02_tests}/neighbor_handoff_tests.cpp")
  target_include_directories(neighbor_handoff_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
  target_link_libraries(neighbor_handoff_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    nlohmann_json::nlohmann_json Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
  target_compile_options(neighbor_handoff_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)

  add_executable(line_partition_tests "${m02_tests}/line_partition_tests.cpp")
  target_include_directories(line_partition_tests PRIVATE
    ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
  target_link_libraries(line_partition_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    ${IMPLICIT_MPFR_LIBRARY} Threads::Threads)
  target_compile_options(line_partition_tests PRIVATE -fno-fast-math -frounding-math)
  m02_use_algebraic_headers(line_partition_tests)

  add_executable(algebraic_context_tests "${m02_tests}/algebraic_context_tests.cpp")
  target_include_directories(algebraic_context_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_link_libraries(algebraic_context_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    Threads::Threads CGAL::CGAL_Core)
  target_compile_options(algebraic_context_tests PRIVATE -fno-fast-math -frounding-math)
  m02_use_algebraic_headers(algebraic_context_tests)

  add_executable(finite_geometry_tests "${m02_tests}/test_finite_geometry.cpp")
  target_include_directories(finite_geometry_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
  target_link_libraries(finite_geometry_tests PRIVATE AlgoPlasma::M02_EB_Geometry Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
  target_compile_options(finite_geometry_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)

  add_executable(piecewise_support_tests "${m02_tests}/piecewise_support_tests.cpp")
  target_include_directories(piecewise_support_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
  target_link_libraries(piecewise_support_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    nlohmann_json::nlohmann_json Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
  target_compile_options(piecewise_support_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)
  m02_use_algebraic_headers(piecewise_support_tests)

  add_executable(ordered_clip_regression_tests "${m02_tests}/test_ordered_clip_regressions.cpp")
  target_link_libraries(ordered_clip_regression_tests PRIVATE AlgoPlasma::M02_EB_Geometry)
  target_compile_options(ordered_clip_regression_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)

  add_executable(cylindrical_ml_tests "${m02_tests}/cylindrical_ml_tests.cpp")
  target_include_directories(cylindrical_ml_tests PRIVATE "${m02_examples}")
  target_link_libraries(cylindrical_ml_tests PRIVATE AlgoPlasma::M02_EB_Geometry)
  target_compile_options(cylindrical_ml_tests PRIVATE -Wall -Wextra -Wpedantic)
  m02_use_algebraic_headers(cylindrical_ml_tests)

  add_executable(hierarchy_aggregation_tests "${m02_tests}/hierarchy_aggregation_tests.cpp")
  target_include_directories(hierarchy_aggregation_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src ${IMPLICIT_MPFR_INCLUDE_DIR} ${GMP_INCLUDE_DIR})
  target_link_libraries(hierarchy_aggregation_tests PRIVATE AlgoPlasma::M02_EB_Geometry
    Threads::Threads Ibex::ibex CGAL::CGAL_Core ${IMPLICIT_MPFR_LIBRARY})
  target_compile_options(hierarchy_aggregation_tests PRIVATE -Wall -Wextra -Wpedantic -fno-fast-math -frounding-math)
  m02_use_algebraic_headers(hierarchy_aggregation_tests)

  add_executable(hierarchy_sparse_fine_tests "${m02_tests}/hierarchy_sparse_fine_tests.cpp")
  target_link_libraries(hierarchy_sparse_fine_tests PRIVATE AlgoPlasma::M02_EB_Geometry)
  target_compile_options(hierarchy_sparse_fine_tests PRIVATE -Wall -Wextra -Wpedantic)
  m02_use_algebraic_headers(hierarchy_sparse_fine_tests)
endif()

# 2026-12-17 11:17 +0800 | Kunpeng Zhong | create (Codex-assisted)

# 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-20 14:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-20 17:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)
