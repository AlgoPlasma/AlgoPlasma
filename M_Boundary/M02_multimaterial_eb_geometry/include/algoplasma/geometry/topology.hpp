// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "geometry.hpp"
#include <cstddef>
#include <array>

namespace algoplasma::geometry {
struct CellIdTag; struct FragmentIdTag; struct FaceIdTag; struct FeatureIdTag;
using CellId = Id<CellIdTag>;
using FragmentId = Id<FragmentIdTag>;
using FaceId = Id<FaceIdTag>;
using FeatureId = Id<FeatureIdTag>;
/// Formal layers and integration blocks have distinct identities and entry points.
struct LayerKey { unsigned ml = 0, mg = 0; };
enum class GeometryKind { Cartesian2, FullRevolutionRZ };
enum class TopologyPurpose { FormalLayer, IntegrationSubdivision };
/// Complete nonperiodic tensor grid in SI metres. Strings are parsed exactly.
struct Grid2 {
    std::string version;
    std::vector<std::string> x, y; ///< Cartesian x/y or RZ r/z edges; strictly increasing.
    bool periodic = false, halo = false, partial_coverage = false;
};
struct TopologyBudget {
    std::size_t max_cells = 1000000, max_pieces_per_cell = 100000;
    std::size_t max_edges_per_cell = 400000, max_total_pieces = 2000000;
};
struct BuildRequest {
    std::string topology_version;
    Grid2 grid;
    LayerKey layer;
    TopologyPurpose purpose = TopologyPurpose::FormalLayer;
    unsigned threads = 1;
    bool reverse_cell_order = false;
    bool membranes = false;
    TopologyBudget budget;
};
enum class FaceRole { OrdinaryChannel, MaterialInterface, PhysicalExterior };
enum class SideKind { Fragment, Exterior, ExistingEntity };
/// ExistingEntity is outside an integration block, but inside its existing parent graph.
/// Only Fragment uses index (local to this immutable result); other kinds use entity.
struct FaceSide {
    SideKind kind = SideKind::Exterior;
    std::size_t index = 0;
    std::string entity;
    MaterialId material;
    int sigma = 0; ///< +1: canonical direction is outward from this side, -1: inward.
};
struct CellRecord { CellId id; std::vector<std::size_t> fragments; };
/// Geometry identity and incidence only. No fields, DOFs, WLS data or moments.
struct FragmentRecord {
    FragmentId id;
    std::size_t cell = 0;
    MaterialId material;
    std::vector<RegionTag> regions;
    std::vector<std::size_t> supports, incidences;
};
struct FaceRecord {
    FaceId id;
    FaceRole role;
    std::array<FaceSide,2> sides;
    std::vector<SurfaceTag> surfaces;
    std::vector<std::size_t> supports;
    std::string grid_support; ///< Canonical background-face key, empty for cell-interior interfaces.
};
struct IncidenceRecord { std::size_t fragment, face; unsigned side; int sigma; };
enum class FeatureKind { Vertex, Axis };
struct FeatureRecord {
    FeatureId id;
    FeatureKind kind;
    std::vector<std::size_t> fragments, faces;
    std::size_t support;
};
struct FragmentParent {
    FragmentId parent, root;
};
enum class FaceOrigin { FormalFaceRestriction, InheritedArtificialSeam, ArtificialSeam };
/// One provenance per support piece, rather than an invented one-parent-per-logical-face rule.
struct FaceParent {
    FaceOrigin origin = FaceOrigin::ArtificialSeam;
    std::optional<FaceId> parent, root;
    std::optional<std::size_t> parent_support, root_support;
    int parent_direction = 1, root_direction = 1;
};
struct BuildStatistics { std::size_t convex_pieces = 0, arrangement_edges = 0; unsigned threads = 1; };
struct TopologyStorage;
class TopologyAccess;
class TopologySnapshot;
class LocalDecomposition;
struct SubdivisionRequest;
/// Common read-only entity view. Backend support is accessed through topology_support.hpp.
class TopologyView {
public:
    const std::string& version() const noexcept;
    const std::string& grid_version() const noexcept;
    GeometryKind geometry_kind() const noexcept;
    TopologyPurpose purpose() const noexcept;
    LayerKey layer() const noexcept;
    const std::vector<CellRecord>& cells() const noexcept;
    const std::vector<FragmentRecord>& fragments() const noexcept;
    const std::vector<FaceRecord>& faces() const noexcept;
    const std::vector<IncidenceRecord>& incidences() const noexcept;
    const std::vector<FeatureRecord>& features() const noexcept;
    const BuildStatistics& statistics() const noexcept;
    /// Canonical full semantic serialization, not a hash. Read-only; excludes task order/threads.
    std::string semantic_signature() const;
protected:
    explicit TopologyView(std::shared_ptr<const TopologyStorage> data) : data_(std::move(data)) {}
    std::shared_ptr<const TopologyStorage> data_;
    friend class TopologyAccess;
    friend Result<bool> validate_topology(const TopologyView&);
    friend Result<LocalDecomposition> subdivide(const TopologySnapshot&,std::size_t,const SubdivisionRequest&);
    friend Result<LocalDecomposition> subdivide(const LocalDecomposition&,std::size_t,const SubdivisionRequest&);
};
class TopologySnapshot final : public TopologyView {
    explicit TopologySnapshot(std::shared_ptr<const TopologyStorage> p) : TopologyView(std::move(p)) {}
    friend Result<TopologySnapshot> build_topology(const PreparedGeometry&,const BuildRequest&);
};
class LocalDecomposition final : public TopologyView {
public:
    const std::vector<FragmentParent>& fragment_parents() const noexcept;
    const std::vector<FaceParent>& face_parents() const noexcept; ///< Indexed by face-support index.
    const CellId& root_cell() const noexcept;
    const std::string& path() const noexcept;
private:
    explicit LocalDecomposition(std::shared_ptr<const TopologyStorage> p) : TopologyView(std::move(p)) {}
    friend Result<LocalDecomposition> subdivide(const TopologySnapshot&,std::size_t,const SubdivisionRequest&);
    friend Result<LocalDecomposition> subdivide(const LocalDecomposition&,std::size_t,const SubdivisionRequest&);
};
struct SubdivisionRequest {
    std::string expected_parent_version;
    std::array<unsigned,2> ratio{{2,2}}; ///< Positive integers; at least one exceeds 1.
    TopologyBudget budget;
};
/// All-or-nothing construction. Failure returns no new snapshot; existing snapshots are untouched.
Result<TopologySnapshot> build_topology(const PreparedGeometry&,const BuildRequest&);
/// Integration-only restriction, complete within the selected parent cell/block.
Result<LocalDecomposition> subdivide(const TopologySnapshot&,std::size_t cell,const SubdivisionRequest&);
Result<LocalDecomposition> subdivide(const LocalDecomposition&,std::size_t block,const SubdivisionRequest&);
struct MaterialComponents {
    std::vector<std::optional<std::size_t>> labels; ///< No label outside the requested cells/material.
    std::size_t count = 0;
};
/// Request-based query. nullopt means the complete view; an explicit empty vector returns zero.
/// Paths never leave the specified cell set.
Result<MaterialComponents> material_components(const TopologyView&,const MaterialId&,
                       const std::optional<std::vector<std::size_t>>& cells = std::nullopt);
/// Recheck published structural invariants without mutation. No moments are required.
Result<bool> validate_topology(const TopologyView&);
} // namespace algoplasma::geometry

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
