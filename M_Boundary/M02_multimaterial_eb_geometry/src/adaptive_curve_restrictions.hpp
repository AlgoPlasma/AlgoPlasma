// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include "adaptive_leaf_cover.hpp"
#include "algebraic_joint.hpp"
#include <memory>

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveCurveLimits {
    std::size_t maximum_pieces=524288;
    std::size_t maximum_contacts=524288;
    std::size_t maximum_intersections=2097152;
};

struct AdaptiveCurvePlane {
    FaceChart chart; // The positively ordered physical axes of this finite tile.
    FaceAnalysis original;
    AlgebraicPartition exact;
};

struct AdaptiveCurvePoint {
    std::shared_ptr<const AdaptiveCurvePlane> plane;
    AlgebraicPointSupport point;
};

struct AdaptiveCurveAreaUse {
    std::size_t patch,boundary;
    FacePatchSupport patch_support;
    AreaBoundaryRef occurrence;
    int parameter_axis,direction; // Increasing piece parameter relative to increasing original parameter.
};

enum class AdaptiveCurveLift { Side, Endpoint };
struct AdaptiveCurveRootUse {
    std::size_t leaf,surface,boundary;
    std::array<std::size_t,2> regions; // Negative and positive in this actual leaf.
    RootSurfaceSupport surface_support;
    AreaBoundaryRef occurrence;
    AdaptiveCurveLift lift;
    int parameter_axis,direction;
};

// Two endpoint restrictions of a single cut leaf meet on an interior
// analysis tile. Each root belongs to the area at the same index, never
// to the opposite (uncut) leaf. This is not a physical wall feature.
struct AdaptiveCapSeam {
    std::size_t cut_slot;
    std::array<AdaptiveCurveRootUse,2> banks;
};

struct AdaptiveWallBanks {
    std::size_t slot;
    int normal;
    std::array<int,2> directions;
    std::array<std::optional<AdaptiveCurveRootUse>,2> roots;
};

struct AdaptiveCurvePiece {
    std::size_t face;
    std::shared_ptr<const AdaptiveCurvePlane> plane;
    int parameter_axis;
    // The native support is in plane axes, or their exact permutation below.
    bool swapped;
    JointArcSupport arc;
    bool whole_zero_line; // Genuine zero segment on an edge of this finite tile.
    std::array<AdaptiveCurvePoint,2> endpoints; // Increasing piece parameter.
    std::vector<AdaptiveCurveAreaUse> areas;
    std::array<std::optional<AdaptiveCurveRootUse>,2> roots; // Ordinary per-leaf uses only.
    std::shared_ptr<const AdaptiveCapSeam> cap_seam{}; // Mutually exclusive with roots.
    std::shared_ptr<const AdaptiveWallBanks> wall_banks{};
};

enum class AdaptiveCurveContactKind { IsolatedPoint, WholeZeroFace };
struct AdaptiveCurveContact {
    std::size_t face;
    AdaptiveCurveContactKind kind;
    std::optional<AdaptiveCurvePoint> point;
    std::optional<WholeZeroFaceSupport> zero;
    struct AreaPointUse {
        std::size_t patch,boundary;
        FacePatchSupport patch_support;
        AreaBoundaryRef occurrence;
    };
    std::vector<AreaPointUse> area_occurrences;
};

struct AdaptiveCurveRootAddress {
    std::size_t leaf,surface,boundary;
    int normal_axis;
};

struct AdaptiveCurveRootTrack : AdaptiveCurveRootAddress {
    int parameter_axis;
    std::vector<std::size_t> pieces; // Increasing parameter of this actual original occurrence.
};

struct AdaptiveCurveAreaTrack {
    std::size_t face,patch,boundary;
    int parameter_axis;
    std::vector<std::size_t> pieces; // Increasing parameter of this actual original occurrence.
};

struct AdaptiveCurveInventory;
struct AdaptiveCurveInventoryAccess;
struct AdaptiveCurveOutcome {
    explicit AdaptiveCurveOutcome(AdaptiveLeafCoverRef source):cover(std::move(source)){}
    AdaptiveLeafCoverRef cover;
    std::shared_ptr<const AdaptiveLeafFaceInventory> finite_inventory;
    std::vector<AdaptiveCurvePiece> pieces;
    std::vector<AdaptiveCurveContact> contacts;
    std::vector<AdaptiveCurveRootTrack> root_tracks;
    std::vector<AdaptiveCurveAreaTrack> area_tracks;
    std::optional<std::size_t> failed_face;
    std::optional<AdaptiveCurveRootAddress> failed_root;
    std::vector<Diagnostic> diagnostics;
    AnalysisConsumption consumption;
    std::size_t original_planes=0,intersections=0;
    bool complete=false;
private:
    std::shared_ptr<const AdaptiveCurveInventory> inventory_;
    friend struct AdaptiveCurveInventoryAccess;
};

Result<AdaptiveCurveOutcome> build_adaptive_curve_restrictions_with_work(
    const AdaptiveLeafFacesOutcome&,const AdaptiveCurveLimits&,AnalysisWork&,
    const CartesianGrid3* shared_grid=nullptr);
void validate_adaptive_curve_inventory_with_work(const AdaptiveCurveOutcome&,AnalysisWork&);

/// Exact equality in all physical coordinates, including each source plane's fixed coordinate.
JointOperation<bool> equal_adaptive_curve_points_with_work(const AdaptiveCurvePoint&,const AdaptiveCurvePoint&,AnalysisWork&);

struct AdaptiveCurvePosition {
    bool target_reached=false;
    std::array<std::string,3> lower,upper;
};
JointOperation<AdaptiveCurvePosition> locate_adaptive_curve_end_with_work(
    const AdaptiveCurvePiece&,bool upper,const std::string& width,AnalysisWork&);
JointOperation<AdaptiveCurvePosition> locate_adaptive_curve_with_work(
    const AdaptiveCurvePiece&,const std::string& parameter,const std::string& width,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
