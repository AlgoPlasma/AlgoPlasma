// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "piecewise_affine_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
struct BoundedNefLimits {
    std::size_t native_calls=4096,live_native_objects=256,raw_entities=32768;
    std::size_t coordinate_bits=4096;
};
struct BoundedNefStatistics {
    std::size_t native_calls=0,returned_objects=0,peak_live_objects=0;
    std::size_t peak_raw_entities=0,scanned_entities=0,maximum_coordinate_bits=0;
};
struct BoundedNefSummary {
    std::size_t vertices=0,halfedges=0,halffacets=0,volumes=0;
    std::size_t shalfedges=0,shalfloops=0,sfaces=0;
    std::size_t shells=0,cycles=0,incidences=0,raw_entities=0;
    std::size_t maximum_coordinate_bits=0;
    unsigned marked_dimensions=0; // Bits 0/1/2/3; actual finite cells' own marks.
    bool empty=true;
};
struct BoundedNefData;
class BoundedNefAccess;
/// No mutable native value or arbitrary unbounded Boolean is exposed.
/// Move-only values prevent uncharged native aliases; material views share one
/// immutable owner rather than copying a native SNC.
class BoundedSet {
public:
    BoundedSet(BoundedSet&&) noexcept=default;
    BoundedSet& operator=(BoundedSet&&) noexcept=default;
    BoundedSet(const BoundedSet&)=delete;
    BoundedSet& operator=(const BoundedSet&)=delete;
    const BoundedNefSummary& summary()const noexcept;
    const std::array<std::string,3>& lower()const noexcept;
    const std::array<std::string,3>& upper()const noexcept;
    const BoundedNefLimits& limits()const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    explicit BoundedSet(std::shared_ptr<const BoundedNefData> p):data_(std::move(p)){}
    std::shared_ptr<const BoundedNefData> data_;
    friend class BoundedNefAccess;
};
/// Mutable scratch only; it is never owned by a frozen set or material support.
struct BoundedNefExecution {
    AnalysisWork& work;
    BoundedNefLimits limits;
    BoundedNefStatistics statistics;
};
enum class BoundedHalfspace {ClosedNegative,OpenNegative};
enum class BoundedTruth {False,True,Unresolved};
struct BoundedPredicate {
    BoundedTruth state=BoundedTruth::Unresolved;
    std::vector<Diagnostic> diagnostics;
};
struct BoundedLocation {
    BoundedTruth member=BoundedTruth::Unresolved;
    int dimension=-1; // Native returned cell; not a material-boundary decision.
    std::vector<Diagnostic> diagnostics;
};
/// Private exact gate probe. Coefficients mean ax+by+cz+d*R, with exactly one
/// nonzero normal and |d| equal to that normal. Point rows are (constant,R).
/// This mathematical predicate cannot construct a BoundedSet certificate.
using BoundedExtendedPoint=std::array<std::array<std::string,2>,4>;
BoundedPredicate bounded_nef_exact_axis_incidence(const Affine3Coefficients&,
    const BoundedExtendedPoint&,BoundedNefExecution&);
/// Dedicated six-halfspace bootstrap; canonical exact rational box coordinates.
/// Every returned BoundedSet has a valid finite same-BoxProof certificate.
BoundedSet bounded_nef_box(const std::array<std::string,3>& lower,
    const std::array<std::string,3>& upper,BoundedNefExecution&);
BoundedSet bounded_nef_empty(const BoundedSet& scope,BoundedNefExecution&);
BoundedSet bounded_nef_alias(const BoundedSet&,BoundedNefExecution&);
BoundedSet bounded_nef_clip(const BoundedSet&,const Affine3Coefficients&,
    BoundedHalfspace,BoundedNefExecution&);
BoundedSet bounded_nef_union(const BoundedSet&,const BoundedSet&,BoundedNefExecution&);
BoundedSet bounded_nef_intersection(const BoundedSet&,const BoundedSet&,BoundedNefExecution&);
BoundedSet bounded_nef_difference(const BoundedSet&,const BoundedSet&,BoundedNefExecution&);
BoundedSet bounded_nef_interior(const BoundedSet&,BoundedNefExecution&);
BoundedSet bounded_nef_closure(const BoundedSet&,BoundedNefExecution&);
BoundedPredicate bounded_nef_is_empty(const BoundedSet&,BoundedNefExecution&);
BoundedPredicate bounded_nef_equal(const BoundedSet&,const BoundedSet&,BoundedNefExecution&);
/// Frozen locate only. No Boolean, simplification, closure or locator rebuild.
BoundedLocation bounded_nef_locate(const BoundedSet&,
    const std::array<std::string,3>& decimal_or_exact_fraction,BoundedNefExecution&);

struct BoundedNefExportLimits {
    std::size_t records=262144,coordinate_characters=4194304;
};
struct BoundedNefExportStatistics {
    std::size_t records=0,coordinate_characters=0;
};
struct BoundedNefVertexRecord {
    bool mark=false;
    std::array<std::string,3> point;
    std::vector<std::size_t> incident_volumes;
};
struct BoundedNefEdgeRecord {
    bool mark=false,isolated=false;
    std::size_t twin=0,source=0,target=0;
    std::vector<std::size_t> incident_volumes; // This edge's fan, never endpoint star.
};
enum class BoundedNefCycleKind {Polygon,IsolatedPoint};
struct BoundedNefCycleRecord {
    BoundedNefCycleKind kind=BoundedNefCycleKind::Polygon;
    // Directed walk in native next() order. A spherical occurrence's source
    // points towards the preceding vertex, so the walk uses that edge's twin.
    // The native spherical source remains recoverable as edges[k].twin.
    std::vector<std::size_t> edges;
    std::optional<std::size_t> isolated_vertex;
};
struct BoundedNefPatchRecord {
    bool mark=false;
    Affine3Coefficients plane; // Native exact directed plane; not source direction.
    std::size_t twin=0,volume=0,opposite_volume=0;
    std::vector<BoundedNefCycleRecord> cycles;
};
struct BoundedNefShellRecord {
    std::size_t volume=0;
    bool auxiliary=false;
    std::vector<std::size_t> sphere_faces,vertices,edges,patches;
};
struct BoundedNefVolumeRecord {
    bool mark=false;
    std::vector<std::size_t> shells;
};
struct BoundedNefStructureData;
class BoundedNefStructureAccess;
/// Shares the exact frozen data, without copying any native value or locator.
/// Ordinals are meaningful only within this owning ref.
class BoundedNefStructureRef {
public:
    const std::vector<BoundedNefVertexRecord>& vertices()const noexcept;
    const std::vector<BoundedNefEdgeRecord>& edges()const noexcept;
    const std::vector<BoundedNefPatchRecord>& patches()const noexcept;
    const std::vector<BoundedNefVolumeRecord>& volumes()const noexcept;
    const std::vector<BoundedNefShellRecord>& shells()const noexcept;
    const BoundedNefExportStatistics& statistics()const noexcept;
    const BoundedNefSummary& original_summary()const noexcept;
    std::weak_ptr<const void> lifetime()const noexcept;
private:
    explicit BoundedNefStructureRef(std::shared_ptr<const BoundedNefStructureData> p):data_(std::move(p)){}
    std::shared_ptr<const BoundedNefStructureData> data_;
    friend class BoundedNefStructureAccess;
};
BoundedNefStructureRef bounded_nef_structure_with_work(const BoundedSet&,
    const BoundedNefExportLimits&,BoundedNefExecution&);
BoundedPredicate bounded_nef_structure_matches(const BoundedNefStructureRef&,
    const BoundedSet&,BoundedNefExecution&);
struct BoundedNefStructureLocation {
    BoundedTruth member=BoundedTruth::Unresolved;
    bool outside_box=false;
    int dimension=-1;
    std::optional<std::size_t> ordinal;
    std::vector<std::size_t> incident_volumes;
    std::vector<Diagnostic> diagnostics;
};
BoundedNefStructureLocation bounded_nef_structure_locate(const BoundedNefStructureRef&,
    const std::array<std::string,3>&,BoundedNefExecution&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
