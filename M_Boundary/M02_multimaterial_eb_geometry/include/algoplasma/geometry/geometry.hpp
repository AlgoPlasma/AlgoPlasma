// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "definition.hpp"
#include <array>

namespace algoplasma::geometry {
enum class Sign { Negative = -1, Zero = 0, Positive = 1 };
/// Affine origin and derivative orientation (+1/-1) after all active negations.
struct ActiveBranch { SourceId source; int orientation = 1; };
struct Evaluation { Sign sign; std::vector<ActiveBranch> active; };
struct RegionSide { RegionTag region; MaterialId material; };
struct SplitEvidence {
    SplitUseId use;
    SourceId expression;
    std::vector<ActiveBranch> active;
};
struct Classification {
    /// Zero-set alternatives are candidates, not proofs of nonempty adjacent neighborhoods.
    enum class State { Interior, UniformMaterialOnZeroSet, BoundaryCandidates } state;
    std::optional<MaterialId> material;
    std::vector<RegionSide> candidates;
    std::vector<std::vector<SplitUseId>> candidate_paths; ///< Root-to-leaf paths, parallel to candidates.
    std::vector<SplitEvidence> zero_splits; ///< Only scoped uses visited at this point.
};
struct Capabilities {
    int coordinate_dimension;
    bool affine_evaluation, exact_ranges, line_box_intersection_2d;
    bool cartesian2_topology_support, full_revolution_rz_topology_support;
    bool cartesian3_topology = false;
    bool general_curves = false;
};
enum class FaceAxis { X, Y, Z, R, Theta };
enum class NormalState { Smooth, MultipleActiveBranches, AxisRadialIndeterminate, NoRegularBranch };
struct NormalResult { NormalState state; std::vector<std::array<double,3>> cartesian_normals; std::vector<ActiveBranch> branches; };
/// Pointwise coordinate measure factors. RZ: r,r,1,r for dr dtheta dz,
/// dtheta dz, dr dz, dr dtheta respectively; Cartesian: all one. No integration.
struct MetricResult { double volume_jacobian, radial_face, theta_face, axial_face; };
class ExactAccess;
/// Owned prepared geometry for sequential read reuse; copies share exact backend objects.
/// Const access does not promise thread safety of CGAL lazy exact arithmetic.
/// Create independent_context() sequentially for each thread; do not share exact operands
/// or borrowed backend references between those threads.
class PreparedGeometry {
public:
    struct Impl;
    /// Borrowed immutable declaration, valid for the prepared handle's lifetime.
    const CheckedDefinition& definition() const noexcept;
    /// Provider capabilities, not a claim that topology entities have been constructed.
    Capabilities capabilities() const noexcept;
    /// Exact sign and conservative point-value active affine candidates.
    /// Ties do not certify effective interface supports. Unknown IDs/dimensions/numeric strings fail.
    /// @param point_si Coordinates in metres: x,y; x,y,z; or r,z (r>=0).
    Result<Evaluation> evaluate(const SourceId&, const std::vector<std::string>& point_si) const;
    /// Classify through the scoped partition; same-material zero alternatives retain a material.
    /// @param point_si Exact numeric strings in metres; no float conversion for predicates.
    /// @return Candidate paths and active zero evidence; no proof of face adjacency.
    Result<Classification> classify(const std::vector<std::string>& point_si) const;
    /// Unit Cartesian normals for conservative point-value candidate branches.
    /// Each follows its effective affine orientation; min/max ties retain all candidates,
    /// including branches that side evidence may exclude from effective interface supports.
    /// @param point_si Exact SI point on the selected source's zero set, otherwise NOT_ON_ZERO_SET.
    /// @param theta_radians Actual RZ angular position, required for any nonzero radial derivative.
    /// At r=0 a radial derivative gives AxisRadialIndeterminate; no radial vector is invented.
    /// Multiple branches are not averaged; purely axial RZ normals need no theta.
    Result<NormalResult> normal(const SourceId&, const std::vector<std::string>& point_si,
                               std::optional<double> theta_radians = std::nullopt) const;
    /// Map SI coordinates to Cartesian metres. RZ q=(r,z) needs actual theta unless r=0.
    /// Cartesian2 embeds in z=0; wrong dimensions, negative r, and nonfinite values fail.
    Result<std::array<double,3>> physical_point(const std::vector<double>& q_si,
                                              std::optional<double> theta_radians = std::nullopt) const;
    /// Map parameter derivatives to Cartesian gradient (units of caller scalar per metre).
    /// @param q_si Location in metres, as for physical_point().
    /// @param parameter_gradient Cartesian derivatives or RZ ordered (df/dr,df/dtheta,df/dz).
    /// @param theta_radians Actual RZ angular position in radians for transverse components.
    /// RZ uses df/dtheta/r and actual theta for transverse components; r=0 accepts only
    /// a purely axial gradient, otherwise AXIS_LIMIT_REQUIRED. Nonfinite output fails.
    Result<std::array<double,3>> physical_gradient(const std::vector<double>& q_si,
               const std::vector<double>& parameter_gradient, std::optional<double> theta_radians = std::nullopt) const;
    /// Coordinate-positive ordinary grid-face normal; radius is SI metres, theta is radians.
    /// R/Theta require RZ and actual theta at r>0; r=0 returns axis-indeterminate.
    Result<NormalResult> grid_face_normal(FaceAxis axis, double radius_si,
                                         std::optional<double> theta_radians = std::nullopt) const;
    /// Pointwise mapping factors only, not entity integrals; explicit SI radius, finite and >=0.
    Result<MetricResult> metric(double radius_si) const;
    /// Actual RZ domain start in radians; zero for Cartesian coordinates.
    double theta_start_radians() const noexcept;
    /// Actual RZ width in radians (2*pi for explicitly full-circle input); zero for Cartesian.
    double theta_width_radians() const noexcept;
    /// Fresh preparation rebuilds backend numbers; copying a handle does not isolate them.
    /// Call sequentially before dispatching threads; each thread owns its query operands too.
    Result<PreparedGeometry> independent_context() const;
private:
    std::shared_ptr<const Impl> impl_;
    explicit PreparedGeometry(std::shared_ptr<const Impl> p) : impl_(std::move(p)) {}
    friend Result<PreparedGeometry> prepare(const CheckedDefinition&);
    friend class ExactAccess;
};
/// Prepare a checked definition into owned exact support storage; no caller references survive.
/// Backend reconstruction failures return diagnostics without a partial handle.
Result<PreparedGeometry> prepare(const CheckedDefinition&);
/// Programmatic normalize_validate() -> prepare() convenience entry point.
Result<PreparedGeometry> prepare_geometry(DefinitionInput);
/// File read/strict parse -> normalize_validate() -> prepare(); locations include the path.
Result<PreparedGeometry> load_geometry_file(const std::string& path);
} // namespace algoplasma::geometry

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
