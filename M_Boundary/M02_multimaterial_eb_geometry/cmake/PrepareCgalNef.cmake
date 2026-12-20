# SPDX-License-Identifier: GPL-3.0-only
# An audited build-only correction. The installed dependency stays read-only.
include_guard(GLOBAL)
if(NOT CGAL_VERSION VERSION_EQUAL "5.6")
  message(FATAL_ERROR "Nef overlay requires audited CGAL 5.6; re-audit before changing this gate")
endif()

# CMake 3.20 has no find_file(NO_CACHE). Clear both scopes explicitly so a
# previous include root or a user-provided cache entry cannot select a header.
unset(ALGOPLASMA_CGAL_NEF_HEADER CACHE)
set(ALGOPLASMA_CGAL_NEF_HEADER "ALGOPLASMA_CGAL_NEF_HEADER-NOTFOUND")
find_file(ALGOPLASMA_CGAL_NEF_HEADER CGAL/Nef_3/SNC_constructor.h
  PATHS ${CGAL_INCLUDE_DIRS} NO_DEFAULT_PATH)
if(NOT ALGOPLASMA_CGAL_NEF_HEADER)
  message(FATAL_ERROR "Cannot find audited SNC_constructor.h in the current CGAL_INCLUDE_DIRS")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${ALGOPLASMA_CGAL_NEF_HEADER}")
file(SHA256 "${ALGOPLASMA_CGAL_NEF_HEADER}" _nef_original_sha)
if(NOT _nef_original_sha STREQUAL "e33653b3a3821c16427ff8ce5eadd81402379832d6b017e672470a963f8cf873")
  message(FATAL_ERROR "Unreviewed SNC_constructor.h SHA ${_nef_original_sha}; re-audit the private Nef overlay")
endif()
file(READ "${ALGOPLASMA_CGAL_NEF_HEADER}" _nef_original)
set(_nef_old "new_vertex(p, BOP(e->mark(), f->mark()))")
set(_nef_new "new_vertex(p, BOP(e->mark(), f->mark(), inv))")
string(LENGTH "${_nef_original}" _nef_original_length)
string(LENGTH "${_nef_old}" _nef_needle_length)
string(REPLACE "${_nef_old}" "" _nef_without_matches "${_nef_original}")
string(LENGTH "${_nef_without_matches}" _nef_without_length)
math(EXPR _nef_removed_length "${_nef_original_length}-${_nef_without_length}")
math(EXPR _nef_expected_length "2*${_nef_needle_length}")
if(NOT _nef_removed_length EQUAL _nef_expected_length)
  message(FATAL_ERROR "Audited Nef center-mark replacement must occur exactly twice")
endif()
string(REPLACE "${_nef_old}" "${_nef_new}" _nef_candidate "${_nef_original}")
string(SHA256 _nef_candidate_sha "${_nef_candidate}")
if(NOT _nef_candidate_sha STREQUAL "3f0b9f6528de0eed931359f6bee898f923981d7d55cdef5a409246cb3ad17fe2")
  message(FATAL_ERROR "Nef candidate differs from the audited header: ${_nef_candidate_sha}")
endif()

# The spherical simplifier must also remember a face when removing the last
# self-edge. Keep this independent of the existing Boolean-selection repair.
unset(ALGOPLASMA_CGAL_NEF_SM_HEADER CACHE)
set(ALGOPLASMA_CGAL_NEF_SM_HEADER "ALGOPLASMA_CGAL_NEF_SM_HEADER-NOTFOUND")
find_file(ALGOPLASMA_CGAL_NEF_SM_HEADER CGAL/Nef_3/SNC_SM_overlayer.h
  PATHS ${CGAL_INCLUDE_DIRS} NO_DEFAULT_PATH)
if(NOT ALGOPLASMA_CGAL_NEF_SM_HEADER)
  message(FATAL_ERROR "Cannot find audited SNC_SM_overlayer.h in the current CGAL_INCLUDE_DIRS")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
  "${ALGOPLASMA_CGAL_NEF_SM_HEADER}")
file(SHA256 "${ALGOPLASMA_CGAL_NEF_SM_HEADER}" _nef_sm_original_sha)
if(NOT _nef_sm_original_sha STREQUAL "67ab7b58bc5fbd68b7f4bec225cb5665e32e6eb9c1e1b20d7e8091689563cba6")
  message(FATAL_ERROR "Unreviewed SNC_SM_overlayer.h SHA ${_nef_sm_original_sha}; re-audit the private Nef overlay")
endif()
file(READ "${ALGOPLASMA_CGAL_NEF_SM_HEADER}" _nef_sm_original)
set(_nef_sm_old [=[          if ( is_closed_at_source(e) )
            Vitem[e->source()] = Pitem[e->incident_sface()];

          if ( is_closed_at_source(e->twin()))
            Vitem[e->target()] = Pitem[e->incident_sface()];]=])
set(_nef_sm_new [=[          // Remember the incident face before either adjacency is removed.
          // A self-edge isolates its vertex only after both removals.
          Vitem[e->source()] = Pitem[e->incident_sface()];
          Vitem[e->target()] = Pitem[e->incident_sface()];]=])
string(LENGTH "${_nef_sm_original}" _nef_sm_original_length)
string(LENGTH "${_nef_sm_old}" _nef_sm_needle_length)
string(REPLACE "${_nef_sm_old}" "" _nef_sm_without_matches "${_nef_sm_original}")
string(LENGTH "${_nef_sm_without_matches}" _nef_sm_without_length)
math(EXPR _nef_sm_removed_length "${_nef_sm_original_length}-${_nef_sm_without_length}")
math(EXPR _nef_sm_expected_length "2*${_nef_sm_needle_length}")
if(NOT _nef_sm_removed_length EQUAL _nef_sm_expected_length)
  message(FATAL_ERROR "Audited Nef self-edge face retention replacement must occur exactly twice")
endif()
string(REPLACE "${_nef_sm_old}" "${_nef_sm_new}" _nef_sm_candidate "${_nef_sm_original}")
string(SHA256 _nef_sm_candidate_sha "${_nef_sm_candidate}")
if(NOT _nef_sm_candidate_sha STREQUAL "145463cc1f4e50bd80ea0b016f4c3a8e64aa30a5c730b57db354e1c175dad9e0")
  message(FATAL_ERROR "Nef self-edge candidate differs from the audited header: ${_nef_sm_candidate_sha}")
endif()

# All input/version/replacement/candidate checks precede writing any candidate.
set(ALGOPLASMA_CGAL_NEF_OVERLAY "${CMAKE_CURRENT_BINARY_DIR}/private-cgal-nef")
set(_nef_output "${ALGOPLASMA_CGAL_NEF_OVERLAY}/CGAL/Nef_3/SNC_constructor.h")
set(_nef_existing_sha "")
if(EXISTS "${_nef_output}")
  file(SHA256 "${_nef_output}" _nef_existing_sha)
endif()
if(NOT _nef_existing_sha STREQUAL _nef_candidate_sha)
  file(MAKE_DIRECTORY "${ALGOPLASMA_CGAL_NEF_OVERLAY}/CGAL/Nef_3")
  file(WRITE "${_nef_output}" "${_nef_candidate}")
endif()
file(SHA256 "${_nef_output}" _nef_written_sha)
if(NOT _nef_written_sha STREQUAL _nef_candidate_sha)
  message(FATAL_ERROR "Written Nef overlay SHA differs from the validated candidate")
endif()
set(_nef_sm_output "${ALGOPLASMA_CGAL_NEF_OVERLAY}/CGAL/Nef_3/SNC_SM_overlayer.h")
set(_nef_sm_existing_sha "")
if(EXISTS "${_nef_sm_output}")
  file(SHA256 "${_nef_sm_output}" _nef_sm_existing_sha)
endif()
if(NOT _nef_sm_existing_sha STREQUAL _nef_sm_candidate_sha)
  file(WRITE "${_nef_sm_output}" "${_nef_sm_candidate}")
endif()
file(SHA256 "${_nef_sm_output}" _nef_sm_written_sha)
if(NOT _nef_sm_written_sha STREQUAL _nef_sm_candidate_sha)
  message(FATAL_ERROR "Written Nef self-edge overlay SHA differs from the validated candidate")
endif()
set(_nef_provenance
  "CGAL=${CGAL_VERSION}\nsource=${ALGOPLASMA_CGAL_NEF_HEADER}\nsource_sha256=${_nef_original_sha}\noverlay_sha256=${_nef_written_sha}\nchanges=two edge-facet center vertex Boolean selections receive inv\nlicense=original CGAL GPL-3.0-or-later OR LicenseRef-Commercial notices retained\nself_edge_source=${ALGOPLASMA_CGAL_NEF_SM_HEADER}\nself_edge_source_sha256=${_nef_sm_original_sha}\nself_edge_overlay_sha256=${_nef_sm_written_sha}\nself_edge_changes=two default/indexed simplify branches retain endpoint UF faces before deletion\n")
set(_nef_old_provenance "")
if(EXISTS "${ALGOPLASMA_CGAL_NEF_OVERLAY}/provenance.txt")
  file(READ "${ALGOPLASMA_CGAL_NEF_OVERLAY}/provenance.txt" _nef_old_provenance)
endif()
if(NOT _nef_old_provenance STREQUAL _nef_provenance)
  file(WRITE "${ALGOPLASMA_CGAL_NEF_OVERLAY}/provenance.txt" "${_nef_provenance}")
endif()
# A newly introduced overlay did not exist in an old compiler depfile. Tie the
# opaque native TU to both generated headers so an incremental build cannot
# silently keep its earlier instantiation from the installed include path.
set_property(SOURCE "${CMAKE_CURRENT_SOURCE_DIR}/src/bounded_nef.cpp" APPEND
  PROPERTY OBJECT_DEPENDS "${_nef_output}" "${_nef_sm_output}")
add_library(algoplasma_cgal_nef_overlay INTERFACE)
target_include_directories(algoplasma_cgal_nef_overlay BEFORE INTERFACE
  "$<BUILD_INTERFACE:${ALGOPLASMA_CGAL_NEF_OVERLAY}>")
message(STATUS "Private Nef overlay: ${_nef_output} (${_nef_written_sha})")
message(STATUS "Private Nef self-edge overlay: ${_nef_sm_output} (${_nef_sm_written_sha})")

# 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
