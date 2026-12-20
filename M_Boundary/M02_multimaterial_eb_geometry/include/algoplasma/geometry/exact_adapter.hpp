// SPDX-License-Identifier: GPL-3.0-only
#pragma once
/// @file exact_adapter.hpp
/// Explicit geometry-backend boundary for G.T; field consumers can use geometry.hpp alone.
#include "geometry.hpp"
#include <CGAL/Exact_predicates_exact_constructions_kernel.h>
#include <array>
#include <utility>

namespace algoplasma::geometry {
using ExactKernel = CGAL::Exact_predicates_exact_constructions_kernel;
using Exact = ExactKernel::FT;
using Point2 = ExactKernel::Point_2;
/// Exact SI affine support: dimensionless a, offset in metres, original source ID.
struct AffineSupport { SourceId source; std::vector<Exact> coefficients; Exact offset; };
struct ExactRange { Exact lower, upper; };
/// Closed SI box [x0,x1]x[y0,y1]; line intersections require both extents positive.
struct Box2 { Exact x0, y0, x1, y1; };
struct LineBoxIntersection {
    enum class Kind { Empty, Point, Segment } kind;
    SourceId source;
    std::vector<Point2> points; // exact, lexicographically ordered; 0 / 1 / 2 points
};
struct InterfaceUse {
    SplitUseId use;
    SourceId expression;
    bool first_is_negative; ///< Which caller-supplied side is negative for this split expression.
    RegionSide negative, positive;
    std::vector<ActiveBranch> active; ///< Effective supported branches, distinct from point-value tie candidates.
    std::vector<SurfaceTag> surfaces;
};
struct InterfaceResolution {
    enum class State { OrdinarySameMaterial, Resolved, Unresolved } state;
    std::vector<InterfaceUse> uses;
};
/// A proved interface side and an exact, strictly interior point q of its actual leaf.
/// For face publication, the caller proves p is on the face and q lies in the actual
/// adjacent convex fragment, so p+t(q-p) stays in that side for sufficiently small t>0.
/// G.B checks the unique strict leaf path and its one-sided germ, not fragment adjacency.
/// The point also identifies the intended nonempty leaf when a RegionTag is reused.
/// Keep all exact operands in the same sequential/independent context as the geometry.
struct InterfaceSideEvidence {
    RegionSide side;
    Point2 interior_point; ///< SI metres, not a boundary point or a neighborhood proof.
    InterfaceSideEvidence(RegionSide side_in, Point2 point_in)
        : side(std::move(side_in)), interior_point(std::move(point_in)) {}
};
/// Convert decimal, scientific, or integer/integer strings without a double intermediary.
/// Failure EXACT_NUMBER includes malformed/nonfinite syntax or bounded numeric budget overflow:
/// 8192 input characters, 4096 decimal mantissa/canonical integer digits, exponent magnitude <=4096.
Result<Exact> exact_number(const std::string& text);
/// Canonical exact rational output; arbitrary computed Exact values may exceed input budgets.
std::string exact_string(const Exact&);
/// Shared exact geometry operations for topology. All points/boxes are in SI metres.
/// Sequential/context ownership restrictions of PreparedGeometry apply to Exact objects too.
class ExactAccess {
public:
    /// Borrowed supports valid while g survives; never move them into another thread's context.
    static const std::vector<AffineSupport>& affine_supports(const PreparedGeometry&);
    /// Exact-source sign/point-value tie candidates, without an exposed-face claim.
    /// Rejects wrong dimensions, unknown source and negative RZ r.
    static Result<Evaluation> evaluate(const PreparedGeometry&, const SourceId&, const std::vector<Exact>& point_si);
    /// Shared scoped classifier with exact point input; candidates do not establish adjacency.
    static Result<Classification> classify(const PreparedGeometry&, const std::vector<Exact>& point_si);
    /// Two-dimensional exact overload; no conversion through double or numeric strings.
    static Result<Classification> classify(const PreparedGeometry& g, const Point2& p) { return classify(g, std::vector<Exact>{p.x(),p.y()}); }
    /// Exact affine extrema on a closed box. Equal bounds allowed; composite sources fail AFFINE_CAPABILITY.
    static Result<ExactRange> affine_range(const PreparedGeometry&, const SourceId&, const std::vector<Exact>& lower, const std::vector<Exact>& upper);
    /// Exact 2D line/closed-box intersection: empty, one point, or lexicographically sorted endpoints.
    /// Constants fail NO_REGULAR_SUPPORT; reversed/zero extents fail INVALID_BOX; not a volume fragment.
    static Result<LineBoxIntersection> intersect_line_box(const PreparedGeometry&, const SourceId&, const Box2&);
    /// Interpret scoped split-use orientation and SurfaceTags for an already proved interface.
    /// @param support_sources Nonconstant affine sources whose exact zero sets support the face at p.
    /// @param first First region/material side, with adjacency established by the caller.
    /// @param second Other proved side; order is arbitrary and first_is_negative records interpretation.
    /// Compatibility entry: requires one candidate leaf path per side and one distinct active
    /// point branch at their first divergent split. That branch proves a locally affine expression;
    /// multiple point candidates or ambiguous paths return Unresolved. Prefer side evidence below.
    /// Candidate enumeration does not prove nonempty leaves; never picks a first candidate.
    /// Same material returns OrdinarySameMaterial, no matching use Unresolved, conflicting labels fail
    /// SURFACE_CONFLICT. Invalid declared pairs/support points fail. This method does not prove adjacency.
    static Result<InterfaceResolution> resolve_interface(const PreparedGeometry&, const Point2&,
              const std::vector<SourceId>& support_sources, const RegionSide& first, const RegionSide& second);
    /// Interpret an already proved interface using its two actual nonempty leaf paths.
    /// @param support_sources Exact nonconstant affine supports containing the interface point.
    /// @param first Proved first side plus its exact strict interior witness (SI metres).
    /// @param second Other proved side and strict witness; caller order is arbitrary.
    /// Validates unique strict classification, side agreement, closure-path compatibility and the
    /// local signs along p+t(q-p), t->0+. Interprets only the first divergent common split, using
    /// exact (point value, ray derivative) lexicographic min/max/neg evaluation. The two sides'
    /// final active branches are united, then filtered by common zero support and negative-to-positive
    /// direction. Equal value/derivative pairs retain every tied source; no epsilon is chosen.
    /// Bad witnesses fail SIDE_INTERIOR or SIDE_SCOPE; other diagnostics/states match the compatibility entry.
    /// Incompatible local ray signs return Unresolved. Interior witnesses do not replace G.T's
    /// convex-fragment/face-adjacency proof or enumerate every direction at an arbitrary singular point.
    static Result<InterfaceResolution> resolve_interface(const PreparedGeometry&, const Point2&,
              const std::vector<SourceId>& support_sources,
              const InterfaceSideEvidence& first, const InterfaceSideEvidence& second);
};
} // namespace algoplasma::geometry

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
