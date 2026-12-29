// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/shared_geometry.hpp>
namespace algoplasma::geometry::implicit {
namespace detail {struct AssemblyContext;struct AssembledGeometryAccess;}
/// Exactly one original atomic occurrence OR shared overlay occurrence owns the
/// parameter base. New endpoints retain edge parameters, not invented vertices.
struct AssembledBacking {
    std::optional<PiecewiseBoundaryOccurrenceRef> original;
    std::optional<SharedBoundaryOccurrenceRef> shared;
    std::string t0="0",t1="1";
    std::optional<PiecewiseBoundaryOccurrenceRef> original_point;
    std::optional<SharedBoundaryOccurrenceRef> shared_point;
};
struct AssembledSector {
    PiecewiseVolumeSupportRef component;
    std::optional<PiecewiseBoundaryOccurrenceRef> original_sector;
    std::optional<SharedBoundaryOccurrenceRef> shared_sector;
    std::optional<std::size_t> original_surface_cell,original_native_volume;
    unsigned original_side=0;
    ExactPhysicalPoint germ;std::vector<Sign> all_plane_signs; // This actual cell C4 plane order.
    std::optional<SharedFacePieceRef> shared_piece;unsigned spatial_cell_side=0;
    std::vector<PieceSourceFactRef> original_facts; // Actual incident original surface-cell facts.
    std::optional<PieceSourceFactRef> plane_owner; // Owner anchor only; its own fact domain may be elsewhere.
    explicit AssembledSector(PiecewiseVolumeSupportRef p):component(std::move(p)){}
};
struct AssembledSectorPair {std::size_t first=0,second=0;bool through_opening=false;};
struct AssembledFeatureRecord {
    std::string key;int dimension=0;bool closed=false;
    std::vector<PiecewiseSegment> segments;
    std::vector<ExactPhysicalPoint> points;
    std::vector<AssembledBacking> backing;
    std::vector<PiecewiseVolumeSupportRef> closure_components;
    std::vector<std::pair<PiecewiseVolumeSupportRef,PiecewiseVolumeSupportRef>> contact_pairs;
    std::vector<AssembledSector> sectors;
    std::vector<AssembledSectorPair> sector_pairs;
    std::vector<CellKey> adjacent_cells; // Complete physical grid star, including diagonals.
};
class AssembledFeatureSupportRef;
struct AssembledOccurrence {
    std::size_t feature=0;int dimension=0;bool isolated=false;
    ExactPhysicalPoint source,target;
    std::vector<AssembledBacking> backing;
    std::array<std::size_t,2> endpoint_occurrences{};
    std::vector<std::size_t> atomic_occurrences,incident_occurrences;
};
class AssembledOccurrenceRef {
public:
    const AssembledOccurrence& record()const noexcept;
    AssembledFeatureSupportRef feature()const;
    std::optional<std::array<AssembledOccurrenceRef,2>> endpoints()const;
    std::size_t ordinal()const noexcept{return ordinal_;}
    std::size_t atomic_occurrence_count()const noexcept;AssembledOccurrenceRef atomic_occurrence(std::size_t)const;
    std::size_t incident_occurrence_count()const noexcept;AssembledOccurrenceRef incident_occurrence(std::size_t)const;
    std::weak_ptr<const void> lifetime()const noexcept;bool same_owner(const AssembledOccurrenceRef&)const noexcept;
private:
    std::shared_ptr<const detail::AssemblyContext> owner_;std::size_t ordinal_;
    AssembledOccurrenceRef(std::shared_ptr<const detail::AssemblyContext>,std::size_t);
    friend struct detail::AssembledGeometryAccess;
};
class AssembledFeatureSupportRef {
public:
    const std::string& key()const noexcept;int dimension()const noexcept;
    std::size_t ordinal()const noexcept{return ordinal_;}
    const AssembledFeatureRecord& record()const noexcept;
    Result<PiecewiseFeatureQuery> query(const PhysicalPoint&,const AnalysisBudget& = {})const;
    Result<PiecewiseFeatureQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
    Result<GeometryPosition> position(std::size_t segment,const std::string& exact_parameter,const AnalysisBudget& = {})const;
    std::weak_ptr<const void> lifetime()const noexcept;bool same_owner(const AssembledFeatureSupportRef&)const noexcept;
private:
    std::shared_ptr<const detail::AssemblyContext> owner_;std::size_t ordinal_;
    AssembledFeatureSupportRef(std::shared_ptr<const detail::AssemblyContext>,std::size_t);
    friend struct detail::AssembledGeometryAccess;
};
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
