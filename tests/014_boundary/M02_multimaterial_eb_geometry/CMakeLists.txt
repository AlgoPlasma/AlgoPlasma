# SPDX-License-Identifier: GPL-3.0-only
cmake_minimum_required(VERSION 3.20)
project(M02_multimaterial_eb_geometry_tests LANGUAGES CXX)
include(CTest)
set(m02_test_driver ON)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../../M_Boundary/M02_multimaterial_eb_geometry" m02)

# 2026-12-20 17:30 +0800 | Kunpeng Zhong | create (Codex-assisted)
