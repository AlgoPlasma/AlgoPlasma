# SPDX-License-Identifier: GPL-3.0-only
# Public examples remain available with BUILD_TESTING=OFF.
add_executable(level_set_step "${m02_examples}/level_set_step.cpp")
target_link_libraries(level_set_step PRIVATE AlgoPlasma::M02_EB_Geometry)
add_executable(material_topology_getting_started "${m02_examples}/material_topology_getting_started.cpp")
target_link_libraries(material_topology_getting_started PRIVATE AlgoPlasma::M02_EB_Geometry)
add_executable(material_moments_getting_started "${m02_examples}/material_moments_getting_started.cpp")
target_link_libraries(material_moments_getting_started PRIVATE AlgoPlasma::M02_EB_Geometry)
add_executable(hall_channel_case EXCLUDE_FROM_ALL "${m02_examples}/hall_channel/hall_channel_case.cpp")
target_link_libraries(hall_channel_case PRIVATE AlgoPlasma::M02_EB_Geometry
  nlohmann_json::nlohmann_json)
set(topology_gallery "${m02_examples}/topology_gallery")
add_executable(hall_levels_example EXCLUDE_FROM_ALL ${topology_gallery}/hall_levels.cpp ${topology_gallery}/hall_output.cpp)
target_link_libraries(hall_levels_example PRIVATE AlgoPlasma::M02_EB_Geometry
  nlohmann_json::nlohmann_json)
add_executable(hall_moments EXCLUDE_FROM_ALL
  "${m02_examples}/hall_channel/hall_moments.cpp" ${topology_gallery}/hall_levels.cpp)
target_link_libraries(hall_moments PRIVATE AlgoPlasma::M02_EB_Geometry)
add_executable(four_materials_example EXCLUDE_FROM_ALL ${topology_gallery}/four_materials.cpp ${topology_gallery}/four_material_output.cpp)
target_link_libraries(four_materials_example PRIVATE AlgoPlasma::M02_EB_Geometry
  nlohmann_json::nlohmann_json)

# 2026-12-27 14:57 +0800 | Kunpeng Zhong | create (Codex-assisted)
