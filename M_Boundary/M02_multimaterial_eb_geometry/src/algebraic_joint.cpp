// SPDX-License-Identifier: GPL-3.0-only
#include "algebraic_joint.hpp"
namespace algoplasma::geometry::implicit::detail {
AlgebraicJointWorkspace::AlgebraicJointWorkspace(AnalysisWork& work,const AlgebraicRequest& r)
 :work_(work),limits_{r.maximum_degree,r.maximum_terms,r.maximum_degree_sum,r.maximum_entities,
                     r.maximum_input_bits,r.maximum_coefficient_bits,r.maximum_derived_bits}{}
AlgebraicJointWorkspace::AlgebraicJointWorkspace(AnalysisWork& work,const JointLimits& limits)
 :work_(work),limits_(limits){}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
