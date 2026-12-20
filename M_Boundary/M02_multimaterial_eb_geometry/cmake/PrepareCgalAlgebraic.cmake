# SPDX-License-Identifier: GPL-3.0-only
# Private build-only corrections for audited CGAL 5.6 headers. The original
# installation is read-only; its copyright and license block are preserved.
if(NOT CGAL_VERSION VERSION_EQUAL "5.6")
  message(FATAL_ERROR "Algebraic overlay requires audited CGAL 5.6; re-audit the dependency before changing this gate")
endif()
find_file(ALGOPLASMA_CGAL_CURVE_HEADER CGAL/Algebraic_kernel_d/Curve_analysis_2.h
  PATHS ${CGAL_INCLUDE_DIRS} NO_DEFAULT_PATH REQUIRED)
file(SHA256 "${ALGOPLASMA_CGAL_CURVE_HEADER}" _curve_original_sha)
if(NOT _curve_original_sha STREQUAL "3ffafc837ffc2f5032320e7b113f9bdcdc10914cf3cfc89a525c8bc6540ec9d5")
  message(FATAL_ERROR "Unreviewed Curve_analysis_2.h SHA ${_curve_original_sha}; re-audit the private algebraic overlay")
endif()
function(_algoplasma_replace_once variable old new)
  string(FIND "${${variable}}" "${old}" _first)
  if(_first EQUAL -1)
    message(FATAL_ERROR "Audited algebraic replacement was not found: ${old}")
  endif()
  string(LENGTH "${old}" _length)
  math(EXPR _after "${_first}+${_length}")
  string(SUBSTRING "${${variable}}" ${_after} -1 _tail)
  string(FIND "${_tail}" "${old}" _second)
  if(NOT _second EQUAL -1)
    message(FATAL_ERROR "Audited algebraic replacement is not unique: ${old}")
  endif()
  string(REPLACE "${old}" "${new}" _result "${${variable}}")
  set(${variable} "${_result}" PARENT_SCOPE)
endfunction()
# Preserve generated header mtimes when a target-only reconfigure changes no
# audited bytes. Dependency-sensitive object reuse still checks all bytes.
function(_algoplasma_write_overlay path contents)
  if(EXISTS "${path}")
    file(READ "${path}" _existing)
    if(_existing STREQUAL contents)
      return()
    endif()
  endif()
  file(WRITE "${path}" "${contents}")
endfunction()
file(READ "${ALGOPLASMA_CGAL_CURVE_HEADER}" _curve)
foreach(_field mult_of_prim_res_root mult_of_content_root mult_of_prim_lcoeff_root)
  _algoplasma_replace_once(_curve "        size_type ${_field};" "        size_type ${_field} = 0;")
endforeach()
foreach(_field index_of_prim_res_root index_of_content_root index_of_prim_lcoeff_root)
  _algoplasma_replace_once(_curve "        size_type ${_field};" "        size_type ${_field} = -1;")
endforeach()
_algoplasma_replace_once(_curve "            Self D=shear_transformation((Self&)*this, s);"
  "            Self D(kernel(),\n                   CGAL::internal::shear(primitive_polynomial_2(), Coefficient(s)),\n                   CGAL::EXCEPTION_STRATEGY);\n            shear_transformation(*this, s, D);")
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/cmake/NativeAnalysisLifetimeCA.inc" _lifetime_ca)
_algoplasma_replace_once(_curve "    //! \\brief Copy constructor\n" "${_lifetime_ca}\n    //! \\brief Copy constructor\n")
set(ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY "${CMAKE_CURRENT_BINARY_DIR}/private-cgal")
set(_overlay_header "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/CGAL/Algebraic_kernel_d/Curve_analysis_2.h")
file(MAKE_DIRECTORY "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/CGAL/Algebraic_kernel_d")
_algoplasma_write_overlay("${_overlay_header}" "${_curve}")
file(SHA256 "${_overlay_header}" _curve_overlay_sha)
if(NOT _curve_overlay_sha STREQUAL "a78fb3fbe2ed8f2fd51960f282c7bc378a8ea5cd97c5229767eadbcc93130fa8")
  message(FATAL_ERROR "Algebraic overlay differs from the audited candidate: ${_curve_overlay_sha}")
endif()
file(WRITE "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/provenance.txt"
  "CGAL=${CGAL_VERSION}\nsource=${ALGOPLASMA_CGAL_CURVE_HEADER}\nsource_sha256=${_curve_original_sha}\noverlay_sha256=${_curve_overlay_sha}\nchanges=six event initializers; initialized public shear intermediate\n")
find_file(ALGOPLASMA_CGAL_FUNCTORS_HEADER
  CGAL/Curved_kernel_via_analysis_2/Curved_kernel_via_analysis_2_functors.h
  PATHS ${CGAL_INCLUDE_DIRS} NO_DEFAULT_PATH REQUIRED)
file(SHA256 "${ALGOPLASMA_CGAL_FUNCTORS_HEADER}" _functors_original_sha)
if(NOT _functors_original_sha STREQUAL "06c7a45882a27da3ddd6284d880bb2298f428eb8135455f3342baeeef7aa9eb2")
  message(FATAL_ERROR "Unreviewed curved-kernel functors SHA ${_functors_original_sha}; re-audit the private algebraic overlay")
endif()
file(READ "${ALGOPLASMA_CGAL_FUNCTORS_HEADER}" _functors)
_algoplasma_replace_once(_functors
  "        // if arcs overlap, just store their common part, otherwise compute\n        // point-wise intersections\n"
  "        // Normalize the actual selected branches before deciding overlap.\n        // The point-only fallback simplifies too late for shared factors.\n        Arc_2::simplify(cv1, cv2);\n\n        // if arcs overlap, just store their common part, otherwise compute\n        // point-wise intersections\n")
set(_functors_overlay_header "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/CGAL/Curved_kernel_via_analysis_2/Curved_kernel_via_analysis_2_functors.h")
file(MAKE_DIRECTORY "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/CGAL/Curved_kernel_via_analysis_2")
_algoplasma_write_overlay("${_functors_overlay_header}" "${_functors}")
file(SHA256 "${_functors_overlay_header}" _functors_overlay_sha)
if(NOT _functors_overlay_sha STREQUAL "10dffb2e23eb5d739259321eb66549158e5b2dd8a5eb878c6eb08387ea1f55af")
  message(FATAL_ERROR "Curved-kernel overlay differs from the audited candidate: ${_functors_overlay_sha}")
endif()
file(APPEND "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/provenance.txt"
  "functors_source=${ALGOPLASMA_CGAL_FUNCTORS_HEADER}\nfunctors_source_sha256=${_functors_original_sha}\nfunctors_overlay_sha256=${_functors_overlay_sha}\nfunctors_changes=normalize selected arcs before Intersect_2 overlap classification\n")
add_library(algoplasma_cgal_algebraic_overlay INTERFACE)
target_include_directories(algoplasma_cgal_algebraic_overlay BEFORE INTERFACE "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}")
message(STATUS "Private algebraic overlay: ${_overlay_header} (${_curve_overlay_sha})")
message(STATUS "Private intersection overlay: ${_functors_overlay_header} (${_functors_overlay_sha})")

# Private native owner lifecycle hooks, including the original audited headers.
find_file(_lifetime_pair_source CGAL/Algebraic_kernel_d/Curve_pair_analysis_2.h
  PATHS ${CGAL_INCLUDE_DIRS} NO_DEFAULT_PATH REQUIRED)
file(SHA256 "${_lifetime_pair_source}" _lifetime_pair_original_sha)
if(NOT _lifetime_pair_original_sha STREQUAL "c2225cb81ff999dca29221bff74f7ce3334b1e3237eca6a478f500871646ed9b")
  message(FATAL_ERROR "Unreviewed Curve_pair_analysis_2.h SHA ${_lifetime_pair_original_sha}")
endif()
file(READ "${_lifetime_pair_source}" _lifetime_pair)
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/cmake/NativeAnalysisLifetimeCPA.inc" _lifetime_cpa)
_algoplasma_replace_once(_lifetime_pair "    //! \\brief Copy constructor\n" "${_lifetime_cpa}\n    //! \\brief Copy constructor\n")
set(_lifetime_pair_output "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/CGAL/Algebraic_kernel_d/Curve_pair_analysis_2.h")
_algoplasma_write_overlay("${_lifetime_pair_output}" "${_lifetime_pair}")
file(SHA256 "${_lifetime_pair_output}" _lifetime_pair_generated_sha)
if(NOT _lifetime_pair_generated_sha STREQUAL "8c2c2bee817554a32fb3a48bb7e74185942e5405eba9d8d312084ad6e3375dad")
  message(FATAL_ERROR "Unreviewed Curve_pair_analysis_2.h generated SHA ${_lifetime_pair_generated_sha}")
endif()
file(APPEND "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/provenance.txt"
  "lifetime_source=${_lifetime_pair_source}\nsource_sha256=${_lifetime_pair_original_sha}\noverlay_sha256=${_lifetime_pair_generated_sha}\n")

find_file(_lifetime_status_ca_source CGAL/Algebraic_kernel_d/Status_line_CA_1.h
  PATHS ${CGAL_INCLUDE_DIRS} NO_DEFAULT_PATH REQUIRED)
file(SHA256 "${_lifetime_status_ca_source}" _lifetime_status_ca_original_sha)
if(NOT _lifetime_status_ca_original_sha STREQUAL "ce90d97840b02ad1b824a1148e1572307bb001ff2d0d6b5f26dbb543b1bdafaa")
  message(FATAL_ERROR "Unreviewed Status_line_CA_1.h SHA ${_lifetime_status_ca_original_sha}")
endif()
file(READ "${_lifetime_status_ca_source}" _lifetime_status_ca)
_algoplasma_replace_once(_lifetime_status_ca [=[#include <CGAL/Handle_with_policy.h>]=] [=[#include <CGAL/Handle_with_policy.h>
#include <algoplasma_native_analysis_lifetime_hook.hpp>]=])
_algoplasma_replace_once(_lifetime_status_ca [=[                _m_xy_coords(n_arcs)  {
    }]=] [=[                _m_xy_coords(n_arcs)  {
        ::algoplasma::geometry::implicit::detail::retain_native_analysis(ca);
    }]=])
_algoplasma_replace_once(_lifetime_status_ca [=[             _m_num_arcs_minus_inf(0, 0), _m_num_arcs_plus_inf(0, 0) {
    };]=] [=[             _m_num_arcs_minus_inf(0, 0), _m_num_arcs_plus_inf(0, 0) {
        ::algoplasma::geometry::implicit::detail::retain_native_analysis(ca);
    };]=])
set(_lifetime_status_ca_output "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/CGAL/Algebraic_kernel_d/Status_line_CA_1.h")
_algoplasma_write_overlay("${_lifetime_status_ca_output}" "${_lifetime_status_ca}")
file(SHA256 "${_lifetime_status_ca_output}" _lifetime_status_ca_generated_sha)
if(NOT _lifetime_status_ca_generated_sha STREQUAL "8cdc5926403e8f8f4e980800b705b1a462d87fb070470d040029dd3c735738a3")
  message(FATAL_ERROR "Unreviewed Status_line_CA_1.h generated SHA ${_lifetime_status_ca_generated_sha}")
endif()
file(APPEND "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/provenance.txt"
  "lifetime_source=${_lifetime_status_ca_source}\nsource_sha256=${_lifetime_status_ca_original_sha}\noverlay_sha256=${_lifetime_status_ca_generated_sha}\n")

find_file(_lifetime_status_cpa_source CGAL/Algebraic_kernel_d/Status_line_CPA_1.h
  PATHS ${CGAL_INCLUDE_DIRS} NO_DEFAULT_PATH REQUIRED)
file(SHA256 "${_lifetime_status_cpa_source}" _lifetime_status_cpa_original_sha)
if(NOT _lifetime_status_cpa_original_sha STREQUAL "ea048794f931baa372338bf55ecb4819db65c98dae84645f61a353fb1e4becf9")
  message(FATAL_ERROR "Unreviewed Status_line_CPA_1.h SHA ${_lifetime_status_cpa_original_sha}")
endif()
file(READ "${_lifetime_status_cpa_source}" _lifetime_status_cpa)
_algoplasma_replace_once(_lifetime_status_cpa [=[#include <CGAL/Handle_with_policy.h>]=] [=[#include <CGAL/Handle_with_policy.h>
#include <algoplasma_native_analysis_lifetime_hook.hpp>]=])
_algoplasma_replace_once(_lifetime_status_cpa [=[        _m_index(i), _m_cpa(cpa), _m_event(false), _m_intersection(false) {
    }]=] [=[        _m_index(i), _m_cpa(cpa), _m_event(false), _m_intersection(false) {
        ::algoplasma::geometry::implicit::detail::retain_native_analysis(cpa);
    }]=])
set(_lifetime_status_cpa_output "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/CGAL/Algebraic_kernel_d/Status_line_CPA_1.h")
_algoplasma_write_overlay("${_lifetime_status_cpa_output}" "${_lifetime_status_cpa}")
file(SHA256 "${_lifetime_status_cpa_output}" _lifetime_status_cpa_generated_sha)
if(NOT _lifetime_status_cpa_generated_sha STREQUAL "08e2637bf083e8fa106f834c570e3f0441bc86dec924064e6881740c513e7eea")
  message(FATAL_ERROR "Unreviewed Status_line_CPA_1.h generated SHA ${_lifetime_status_cpa_generated_sha}")
endif()
file(APPEND "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/provenance.txt"
  "lifetime_source=${_lifetime_status_cpa_source}\nsource_sha256=${_lifetime_status_cpa_original_sha}\noverlay_sha256=${_lifetime_status_cpa_generated_sha}\n")

# Give each controller its own reproducible candidate stream. A fixed seed
# alone would still replay a thread's earlier choices, bypassing bad_shears.
find_file(_shear_source CGAL/Algebraic_kernel_d/Shear_controller.h
  PATHS ${CGAL_INCLUDE_DIRS} NO_DEFAULT_PATH REQUIRED)
file(SHA256 "${_shear_source}" _shear_original_sha)
if(NOT _shear_original_sha STREQUAL "dfa645f50a15c17ad20005172aa1387fa305356997325f94000586d7a3b81419")
  message(FATAL_ERROR "Unreviewed Shear_controller.h SHA ${_shear_original_sha}")
endif()
file(READ "${_shear_source}" _shear)
_algoplasma_replace_once(_shear [=[#define CGAL_ACK_SHEAR_CONTROLLER 1]=] [=[#define CGAL_ACK_SHEAR_CONTROLLER 1
#define ALGOPLASMA_CGAL_LOCAL_SHEAR 1]=])
_algoplasma_replace_once(_shear [=[#if CGAL_ACK_STATIC_SEED
          #warning Warning, uses static seed!
        rng(CGAL_ACK_STATIC_SEED)
#else
        rng()
#endif
        , m_max(InitialMax)
        , pos_next_factor(0)  {]=] [=[        rng(1u), m_max(InitialMax) {]=])
_algoplasma_replace_once(_shear [=[          if(pos_next_factor==static_cast<int>(value_order().size())) {
            value_order().push_back(get_new_shear_factor());
          }
          return value_order()[pos_next_factor++];]=] [=[          return get_new_shear_factor();]=])
_algoplasma_replace_once(_shear [=[        static std::vector<Int>& value_order() {
          CGAL_STATIC_THREAD_LOCAL_VARIABLE_0(std::vector<Int>, value_order_);
          return value_order_;
        }

        int pos_next_factor;

]=] "")
set(_shear_output "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/CGAL/Algebraic_kernel_d/Shear_controller.h")
_algoplasma_write_overlay("${_shear_output}" "${_shear}")
file(SHA256 "${_shear_output}" _shear_generated_sha)
if(NOT _shear_generated_sha STREQUAL "46c6ba788a7ccbcfffb55b3681817d7471ec5b58820cd7bf1ce4c73ca3204836")
  message(FATAL_ERROR "Unreviewed Shear_controller.h generated SHA ${_shear_generated_sha}")
endif()
file(APPEND "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/provenance.txt"
  "shear_source=${_shear_source}\nsource_sha256=${_shear_original_sha}\noverlay_sha256=${_shear_generated_sha}\n")

# CGAL's handle IDs encode addresses. Their relative order can change which
# exact root is refined first, affecting saved bounds and local proof reuse.
find_file(_pair_kernel_source CGAL/Algebraic_kernel_d/Algebraic_curve_kernel_2.h
  PATHS ${CGAL_INCLUDE_DIRS} NO_DEFAULT_PATH REQUIRED)
file(SHA256 "${_pair_kernel_source}" _pair_kernel_original_sha)
if(NOT _pair_kernel_original_sha STREQUAL "0b4ca7a8ded970eeff2b0a5932f5d2279fa86e0557a6fdd7ac78cd4ea0f42e0b")
  message(FATAL_ERROR "Unreviewed Algebraic_curve_kernel_2.h SHA ${_pair_kernel_original_sha}")
endif()
file(READ "${_pair_kernel_source}" _pair_kernel)
_algoplasma_replace_once(_pair_kernel [=[    //! orders pair items by ids
    struct Pair_id_order {
#ifdef CGAL_ALGEBRAIC_KERNEL_DONT_SWAP
        template<class T1, class T2>
        const std::pair<T1, T2>& operator()(const std::pair<T1, T2>& p) const {
          return p;
        }
#else
        template<class T1, class T2>
        std::pair<T1, T2> operator()(const std::pair<T1, T2>& p) const {

          if(p.first.id() > p.second.id())
            return std::make_pair(p.second, p.first);
          return p;
        }
 #endif
    };]=] [=[    // AlgoPlasma: order the pair by exact polynomials, independent of
    // allocator history. Equality of cache entries still uses both IDs.
#define ALGOPLASMA_CGAL_ORDERED_CURVE_PAIR 1
    struct Pair_id_order {
        template<class T1, class T2>
        std::pair<T1, T2> operator()(const std::pair<T1, T2>& p) const {
          if(p.second.polynomial_2() < p.first.polynomial_2())
            return std::make_pair(p.second, p.first);
          return p;
        }
    };]=])
set(_pair_kernel_output "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/CGAL/Algebraic_kernel_d/Algebraic_curve_kernel_2.h")
_algoplasma_write_overlay("${_pair_kernel_output}" "${_pair_kernel}")
file(SHA256 "${_pair_kernel_output}" _pair_kernel_generated_sha)
if(NOT _pair_kernel_generated_sha STREQUAL "029c006d8142cb66302df629467071be35a3d0fe598e902d16ec10774b66549d")
  message(FATAL_ERROR "Unreviewed Algebraic_curve_kernel_2.h generated SHA ${_pair_kernel_generated_sha}")
endif()
file(APPEND "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/provenance.txt"
  "pair_kernel_source=${_pair_kernel_source}\nsource_sha256=${_pair_kernel_original_sha}\noverlay_sha256=${_pair_kernel_generated_sha}\n")

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/cmake/NativeAnalysisLifetimeHook.hpp.in"
  "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/algoplasma_native_analysis_lifetime_hook.hpp" COPYONLY)
file(SHA256 "${ALGOPLASMA_CGAL_ALGEBRAIC_OVERLAY}/algoplasma_native_analysis_lifetime_hook.hpp" _hook_sha)
if(NOT _hook_sha STREQUAL "973de2c859664a02697ab75e11947a8334d09520a2542cb87f67e8f5d88f6891")
  message(FATAL_ERROR "Unreviewed native lifetime hook SHA ${_hook_sha}")
endif()

# 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-16 16:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)

# 2026-12-20 17:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
