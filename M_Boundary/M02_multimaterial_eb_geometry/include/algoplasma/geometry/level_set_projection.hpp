// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/level_set.hpp>
#include <limits>

namespace algoplasma::geometry::implicit {

/// Local evidence for the original field and its simplex interpolant.
/// Negative/Positive certify strict sign on the closed cell. Bracketed
/// certifies one crossing per line parallel to a common coordinate axis.
/// RegularTrace checks the cell and its coordinate faces recursively for
/// strict sign, a proven zero trace or common strict directional increase
/// or decrease. Unresolved may contain a missed cut, even if all sampled
/// signs agree. These are local tests only.
enum class ProjectionProof { Negative, Positive, Bracketed, RegularTrace, Unresolved };
struct CellProjection {
    double error_bound=0; ///< Absolute original-field units throughout this cell.
    ProjectionProof proof=ProjectionProof::Unresolved;
};
struct ProjectionQuality {
    /// Reject any per-cell bound above this finite nonnegative tolerance.
    double maximum_error=std::numeric_limits<double>::max();
    /// Explicitly accept cells lacking a local sign or regularity proof.
    /// An unproved domain or node sign always prevents conversion.
    bool allow_unresolved_cells=false;
};
struct LevelSetProjection {
    NodalLevelSet field;
    /// Same order as field.values, over cells. An axisymmetric (r,z)
    /// entry applies to every angular sector of that physical rectangle.
    std::vector<CellProjection> cells;
    double maximum_error=0;
    AnalysisConsumption consumption;
};

/// Explicit conversion of one checked sign source and two open phases.
/// Samples preserve proved zeroes, material orientation and matching tags.
/// Use a separate geometry_version for the new field. The supplied budget
/// limits this serial conversion. A subsequent build has its own ledger.
/// For example, project_level_set(source,request,{1.e-6,false}) requires
/// a local certificate and at most 1.e-6 absolute scalar error per cell.
/// Inspect the returned field and cells before requesting nodal topology.
/// A scalar error bound alone gives no guarantee of topology equivalence.
Result<LevelSetProjection> project_level_set(
    const CheckedDefinition&,const MaterialTopologyRequest&,ProjectionQuality={});

/// Axisymmetric source in cylindrical coordinates, with no angle dependence.
Result<LevelSetProjection> project_level_set(
    const CheckedDefinition&,const CylindricalGridView&,const MaterialTopologyOptions&,ProjectionQuality={});
} // namespace algoplasma::geometry::implicit

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
