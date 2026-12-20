// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/hierarchy_topology.hpp>

namespace algoplasma::geometry::implicit {
namespace detail {
struct CylindricalMLConnectionData;
struct CylindricalMLMaterialTopologyData;
struct CylindricalMLHierarchyData;
struct CylindricalMLAccess;
}

/// Actual full-turn host nesting and an explicit fine-level validity inventory.
/// Effective rows must form complete children of each covered coarse cell.
/// Unlisted or ineffective fine cells may supply donor geometry as nonactive cells.
struct CylindricalMLCoverageView {
    std::array<std::size_t,3> refinement_ratio;
    const std::vector<FineCellPresence>& fine_inventory;
};

struct CylindricalMLInterfaceSide {
    ImplicitFragmentId fragment;
    FragmentVolumeRef volume;
    ImplicitFaceId original_face;
    ImplicitIncidenceId occurrence;
    FiniteFacePieceRef donor;
    int sigma; ///< Outward incidence against the common physical reference.
    int donor_grid_sigma; ///< Outward incidence against the original increasing grid axis.
};

struct CylindricalMLInterfacePiece {
    std::array<CylindricalMLInterfaceSide,2> sides; ///< Active coarse side, then active fine side.
    FaceRole role;
    GeometricFaceRef geometry; ///< Exact closed common support and its finite boundary.
    FiniteFaceDirectionRef direction;
    Result<OutwardNormalQuery> outward_normals(
        std::size_t side,const ExactPhysicalPoint&,NormalQueryRequest={})const;
};

/// Read-only shared interfaces between already published coarse and fine material graphs.
/// Fragment and incidence IDs refer to these two owned source snapshots.
class CylindricalMLConnection {
public:
    const ImplicitTopologySnapshot& coarse()const noexcept;
    const ImplicitTopologySnapshot& fine()const noexcept;
    const std::vector<CylindricalMLInterfacePiece>& interface_pieces()const noexcept;
    /// Includes any local geometric proof windows used to establish the connection.
    const AnalysisConsumption& consumption()const noexcept;
    Result<std::vector<std::size_t>> interface_pieces(const ImplicitFragmentId&)const;
    Result<ImplicitFragmentId> opposite(std::size_t piece,const ImplicitFragmentId&)const;
private:
    explicit CylindricalMLConnection(std::shared_ptr<const detail::CylindricalMLConnectionData> data)
        :data_(std::move(data)){}
    std::shared_ptr<const detail::CylindricalMLConnectionData> data_;
    friend struct detail::CylindricalMLAccess;
    friend Result<CylindricalMLConnection> connect_cylindrical_ml_faces(
        const ImplicitTopologySnapshot&,const ImplicitTopologySnapshot&,const CylindricalMLCoverageView&,
        const AnalysisBudget&,const MaterialTopologyLimits&);
};

/// Certify the active coarse/fine interface from two adjacent MG0 snapshots
/// of one checked definition and geometry/topology version. Both layouts span
/// the same physical full-turn domain. This path admits a common patch when
/// it equals a complete single-piece fine donor.
Result<CylindricalMLConnection> connect_cylindrical_ml_faces(
    const ImplicitTopologySnapshot& coarse,const ImplicitTopologySnapshot& fine,const CylindricalMLCoverageView&,
    const AnalysisBudget& = {},const MaterialTopologyLimits& = {});

/// Immutable logical coarse layer, effective fine layer, and their active connection.
class CylindricalMLMaterialTopology {
public:
    const HierarchyLevel& coarse()const noexcept;
    const HierarchyLevel& fine()const noexcept;
    /// The original donor windows are available here when both active layers meet.
    /// One-sided window records retain their local source occurrence. The
    /// connection's pieces and formal layers describe the composite physical role.
    const CylindricalMLConnection* connection()const noexcept;
    /// Translate a real active source fragment ID to its formal physical layer body.
    Result<HierarchyFragmentAddress> active_fragment(const ImplicitFragmentId&)const;
    const AnalysisConsumption& consumption()const noexcept;
private:
    explicit CylindricalMLMaterialTopology(std::shared_ptr<const detail::CylindricalMLMaterialTopologyData> data)
        :data_(std::move(data)){}
    std::shared_ptr<const detail::CylindricalMLMaterialTopologyData> data_;
    friend struct detail::CylindricalMLAccess;
};

/// An end band that spans the full turn and the other coordinate, or an
/// entirely coarse-only or fine-only layout. The band may be axial or radial.
/// Pure, certified orthogonal RZ, and axisymmetric height support retain the
/// actual effective roots and exact finite common geometry.
/// An axial end band on uniform full-turn hosts also admits angular material
/// openings at the shared middle cap of two complete two-slab hosts. A tilted
/// height plane can cut a diameter or an offset chord. A centered
/// single-coordinate quadratic height can cut two parallel chords.
/// Offset and paired chords use at least three uniform sectors per host
/// with an integer azimuthal refinement ratio.
Result<CylindricalMLMaterialTopology> build_ml_material_topology(
    const CheckedDefinition&,const CylindricalGridView& coarse,const CylindricalGridView& fine,
    const CylindricalMLCoverageView&,const MaterialTopologyOptions&);
Result<CylindricalMLMaterialTopology> build_ml_material_topology(
    const CheckedDefinition&,const CylindricalBinaryGridView& coarse,const CylindricalBinaryGridView& fine,
    const CylindricalMLCoverageView&,const MaterialTopologyOptions&);

struct CylindricalMLHierarchySide {
    HierarchyFragmentAddress active;
    CylindricalMLInterfaceSide original;
};
struct CylindricalMLHierarchyPiece {
    std::array<CylindricalMLHierarchySide,2> sides; ///< Actual active ends in order of host layer.
    FaceRole role;
    GeometricFaceRef geometry;
    FiniteFaceDirectionRef direction;
    std::optional<CylindricalMLIntermediateSource> intermediate;
    Result<OutwardNormalQuery> outward_normals(std::size_t side,const ExactPhysicalPoint&,NormalQueryRequest={})const;
};
/// Owned formal layers and one list of the physical interfaces in the active domain.
class CylindricalMLHierarchy {
public:
    Result<const HierarchyLevel*> level(unsigned ml)const;
    /// One original active window. A layer with multiple windows reports CYLINDRICAL_ML_MULTIPLE_ACTIVE_SOURCES.
    Result<const ImplicitTopologySnapshot*> active_source(unsigned ml)const;
    /// Owned original active snapshots. A band is ordered along its axis.
    /// A material block may have one coarse snapshot containing only its active cells.
    /// A known layer with no active region returns an empty vector.
    Result<std::vector<ImplicitTopologySnapshot>> active_sources(unsigned ml)const;
    const std::vector<CylindricalMLHierarchyPiece>& interface_pieces()const noexcept;
    /// Owned intermediate evidence in coarse-to-fine order. Adjacent active layers return an empty list.
    Result<std::vector<HierarchyIntermediateSource>> intermediate_sources(std::size_t piece_row)const;
    Result<HierarchyFragmentAddress> opposite(std::size_t piece,const HierarchyFragmentId&)const;
    const AnalysisConsumption& consumption()const noexcept;
private:
    explicit CylindricalMLHierarchy(std::shared_ptr<const detail::CylindricalMLHierarchyData> data):data_(std::move(data)){}
    std::shared_ptr<const detail::CylindricalMLHierarchyData> data_;
    friend struct detail::CylindricalMLAccess;
};
/// Actual hosts in increasing physical layer order and one effective inventory per adjacent pair.
/// Two hosts admit full-turn bands along one radial or axial direction, including separated and interior bands.
/// Two full-turn hosts also admit a block bounded in both r and z with certified
/// single-material, orthogonal RZ, or axisymmetric height support, including interfaces inside host cells.
/// This block may touch the axis or a physical end of the host.
/// Two-host radial and axial end bands also admit certified axisymmetric height surfaces.
/// On uniform full-turn hosts, a two-host axial end band also admits material
/// openings that vary with azimuth at the shared middle cap of two complete
/// two-slab hosts. Openings may follow a certified diameter, an offset
/// chord, or paired chords of a centered single-coordinate quadratic height.
/// Offset and paired chords use at least three uniform sectors per host
/// with an integer azimuthal refinement ratio.
/// Three hosts admit full-turn interior, separated and end bands along one common radial or axial axis.
/// Three full-turn hosts also admit nested rectangular r-z blocks with certified single-material,
/// orthogonal RZ, or axisymmetric height support. Each contact links the actual active fragments at its two ends.
/// When an intermediate block has no direct cells at a shared end, its finite source remains queryable.
/// Two nested end bands can instead change between the radial and axial axes, with one actual window per layer.
/// A longer stack admits nested end bands along one common radial or axial axis, with at most one actual window per host.
/// Each finer band covers complete tangential sections of its actual parent layer.
/// Coincident transitions connect the actual active layers and retain the immediately finer formal sources.
/// Longer-stack interfaces use certified pure or orthogonal RZ support.
Result<CylindricalMLHierarchy> build_ml_material_topology(const CheckedDefinition&,
    const std::vector<CylindricalGridView>&,const std::vector<CylindricalMLCoverageView>&,const MaterialTopologyOptions&);
Result<CylindricalMLHierarchy> build_ml_material_topology(const CheckedDefinition&,
    const std::vector<CylindricalBinaryGridView>&,const std::vector<CylindricalMLCoverageView>&,const MaterialTopologyOptions&);

}

// 2026-12-03 11:23 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-03 11:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 12:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 16:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:16 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 18:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
