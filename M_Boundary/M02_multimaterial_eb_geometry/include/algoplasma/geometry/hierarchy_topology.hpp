// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <variant>
#include <algoplasma/geometry/implicit_topology.hpp>

namespace algoplasma::geometry::implicit {
namespace detail {
struct HierarchyLevelData;
struct MLMaterialTopologyData;
struct HierarchyTopologyAccess;
struct HierarchyFaceSupportAccess;
}

struct HierarchyFragmentTag;
using HierarchyFragmentId=ImplicitId<HierarchyFragmentTag>;

struct HierarchyFragmentAddress {
    LayerKey layer;
    HierarchyFragmentId fragment;
};

/// Owned original evidence through one intermediate physical layer of an active common piece.
/// The queried common piece bounds the part of this donor used for the connection.
struct CylindricalMLIntermediateSource {
    HierarchyFragmentAddress inherited;
    ImplicitTopologySnapshot proof;
    FiniteFacePieceRef donor;
    std::array<ImplicitIncidenceId,2> occurrences;
};
/// Coordinate-independent name for the existing owned source record.
using HierarchyIntermediateSource=CylindricalMLIntermediateSource;

/// Physical fine cells and optional ghost storage both belong to the host layout.
struct FineCellPresence {
    std::array<std::int64_t,3> index;
    bool effective=true;
};

/// Externally specified two-level tensor layout and its effective cells.
/// Without an inventory, every fine cell in the half-open valid window is effective.
/// With an inventory, its effective rows define the valid set within that window.
/// Coarse direct blocks partition the complement of complete covered parents.
struct StaticMLLayoutView {
    const CartesianGrid3& coarse;
    const CartesianGrid3& fine;
    GridCellRange fine_valid;
    std::array<std::size_t,3> refinement_ratio;
    const std::vector<std::array<std::int64_t,3>>& covered_parents;
    const std::vector<GridCellRange>& coarse_direct_blocks;
    /// Optional fine allocation rows. Ghost and unlisted cells contribute no coverage.
    const std::vector<FineCellPresence>* fine_inventory=nullptr;
};

struct HierarchyCellRecord {
    CellKey key;
    bool covered=false;
    std::vector<HierarchyFragmentId> fragments;
};

struct HierarchyOriginalFragment {
    ImplicitFragmentId fragment;
    FragmentVolumeRef volume;
};

struct HierarchyFragmentRecord {
    HierarchyFragmentId id;
    std::size_t cell=0;
    MaterialId material;
    std::vector<HierarchyFragmentAddress> children;
    std::vector<HierarchyOriginalFragment> roots;
    std::vector<std::size_t> faces;
};

struct HierarchyFaceSideRecord {
    std::optional<HierarchyFragmentId> fragment;
    int sigma=0;
    std::optional<LayerKey> layer;
};

/// True two-sided support at the size of an active fine tile.
struct HierarchyPairedFaceEvidence {
    GeometricFaceRef geometry;
    SharedFaceDirectionRef direction;
};

struct HierarchyFaceRecord {
    ImplicitFaceId original_face;
    GeometricFaceRef geometry;
    FaceRole role;
    ImplicitFaceDirection direction;
    std::array<HierarchyFaceSideRecord,2> sides;
    bool ml_interface=false;
    std::optional<std::size_t> source_face; ///< Retained face ordinal in the immediate MG source level.
    /// Owned paired evidence; several fine tiles can certify one logical coarse face.
    std::shared_ptr<const std::vector<HierarchyPairedFaceEvidence>> paired{};
    /// Owns the complete face. Bindings and normal uses retain their exact paired subface tokens.
    FiniteFaceDirectionRef finite_direction()const;
    Result<OutwardNormalQuery> outward_normals(std::size_t side,const ExactPhysicalPoint&,NormalQueryRequest={})const;
};

struct HierarchyImmediateFaceSource {
    std::size_t face_row; ///< Formal row in the layer returned by source().
    /// Exact finite contribution. Cartesian polygon vertices are in physical XYZ.
    std::variant<GeometricFaceRef,std::vector<ExactPhysicalPoint>> geometry;
    int source_to_face_sign; ///< Multiply the immediate face reference direction by this sign.
};

/// Immutable physical geometry at one logical layer.
class HierarchyLevel {
public:
    LayerKey layer()const noexcept;
    /// Present for an actual Cartesian layout.
    const CartesianGrid3* cartesian_grid()const noexcept;
    const std::string& identity_key()const noexcept;
    const std::vector<HierarchyCellRecord>& cells()const noexcept;
    const std::vector<HierarchyFragmentRecord>& fragments()const noexcept;
    const std::vector<HierarchyFaceRecord>& faces()const noexcept;
    /// Returns the owned contributions of the immediately finer formal faces.
    /// Direct native faces without a finer contribution return an empty vector.
    Result<std::vector<HierarchyImmediateFaceSource>> immediate_face_sources(std::size_t face_row)const;
    const std::vector<std::size_t>& internalized_source_faces()const noexcept;
    const AnalysisConsumption& consumption()const noexcept;
    /// The owner of directly inherited fragments, when present.
    const HierarchyLevel* source()const noexcept;
    Result<const HierarchyFragmentRecord*> fragment(HierarchyFragmentId)const;
    Result<FragmentPointQuery> query(HierarchyFragmentId,const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
private:
    explicit HierarchyLevel(std::shared_ptr<const detail::HierarchyLevelData> data):data_(std::move(data)){}
    std::shared_ptr<const detail::HierarchyLevelData> data_;
    friend struct detail::HierarchyTopologyAccess;
};

struct MLInterfaceSide {
    HierarchyFragmentAddress active;
    ImplicitFaceId original_face;
    FiniteFacePieceRef donor;
    int sigma; ///< Outward incidence against the physical face reference.
    int donor_grid_sigma=sigma; ///< Original one-sided donor incidence against the grid-positive axis.
};

/// Owns the certified finite range of a hierarchy face contribution.
class HierarchyFaceSupport {
public:
    Result<FiniteFaceQuery> query(const ExactPhysicalPoint&,const AnalysisBudget& = {})const;
    /// Present when the entire finite boundary has an exact polygon in physical XYZ.
    const std::vector<ExactPhysicalPoint>* exact_polygon()const noexcept;
    /// Area in square metres, present only with an exact polygon certificate.
    const std::string* exact_polygon_area()const noexcept;
    /// Native finite support for this exact range, when available.
    const GeometricFaceRef* native_support()const noexcept;
private:
    struct Polygon {
        int axis;
        std::vector<ExactPhysicalPoint> vertices;
        std::string area;
    };
    struct Data {
        std::optional<Polygon> polygon;
        std::optional<GeometricFaceRef> native;
    };
    using Shared=std::shared_ptr<const HierarchyFaceSupport>;
    explicit HierarchyFaceSupport(Data data):data_(std::move(data)){}
    const Data* local()const noexcept;
    std::variant<Data,Shared> data_;
    friend struct detail::HierarchyFaceSupportAccess;
};

struct MLInterfacePiece {
    std::array<MLInterfaceSide,2> sides; ///< Direct coarse side, then fine side.
    HierarchyFaceSupport geometry;
    FaceRole role=FaceRole::OrdinaryChannel;
    std::optional<HierarchyPairedFaceEvidence> paired{}; ///< Present for an original coincident EB.
    std::array<std::optional<std::size_t>,2> formal_faces{}; ///< Coarse then fine face rows, independent of the donor IDs.
};

class MLMaterialTopology {
public:
    const HierarchyLevel& coarse()const noexcept;
    const HierarchyLevel& fine()const noexcept;
    const std::vector<MLInterfacePiece>& interface_pieces()const noexcept;
    /// Owned intermediate evidence in coarse-to-fine order. Adjacent active layers return an empty list.
    Result<std::vector<HierarchyIntermediateSource>> intermediate_sources(std::size_t piece_row)const;
    const AnalysisConsumption& consumption()const noexcept;
    /// Shared pieces associated with this active fragment, in snapshot order.
    Result<std::vector<std::size_t>> interface_pieces(const HierarchyFragmentAddress&)const;
    Result<HierarchyFragmentAddress> opposite(std::size_t piece,const HierarchyFragmentAddress&)const;
    /// Select the formal coarse (0) or fine (1) face of this actual common piece.
    Result<const HierarchyFaceRecord*> formal_face(std::size_t piece,unsigned side)const;
private:
    explicit MLMaterialTopology(std::shared_ptr<const detail::MLMaterialTopologyData> data):data_(std::move(data)){}
    std::shared_ptr<const detail::MLMaterialTopologyData> data_;
    friend struct detail::HierarchyTopologyAccess;
};

Result<MLMaterialTopology> build_ml_material_topology(
    const CheckedDefinition&,const StaticMLLayoutView&,const MaterialTopologyOptions&);

/// Effective and ghost cells of one actual host, with the ratio to its immediate parent.
struct CartesianMLCoverageView {
    std::array<std::size_t,3> refinement_ratio;
    const std::vector<FineCellPresence>& fine_inventory;
};

/// An actual native incidence. The snapshot retains its original local namespace;
/// cell uses the caller's physical host key. Sigma is against the common reference.
struct CartesianMLOriginalFaceUse {
    ImplicitTopologySnapshot snapshot;
    ImplicitIncidenceId occurrence;
    FiniteFacePieceRef donor;
    CellKey cell;
    int sigma;
};

struct CartesianMLIntermediateSource {
    HierarchyFragmentAddress inherited;
    GeometricFaceRef geometry; ///< Common finite proof at this intermediate host.
    std::array<CartesianMLOriginalFaceUse,2> sides; ///< Order of the actual coarse and fine active endpoints.
    std::shared_ptr<const HierarchyFaceSupport> scope; ///< Owned finite range of the final common piece.
};

namespace detail {struct CartesianMLHierarchyData;struct CartesianMLHierarchyAccess;}
class CartesianMLHierarchy {
public:
    Result<const HierarchyLevel*> level(unsigned ml)const;
    /// Original active snapshots in physical window order. An inherited-only level has none.
    Result<std::vector<ImplicitTopologySnapshot>> active_sources(unsigned ml)const;
    const std::vector<MLInterfacePiece>& interface_pieces()const noexcept;
    Result<std::array<CartesianMLOriginalFaceUse,2>> interface_sources(std::size_t row)const;
    Result<std::vector<CartesianMLIntermediateSource>> intermediate_sources(std::size_t row)const;
    Result<HierarchyFragmentAddress> opposite(std::size_t row,const HierarchyFragmentAddress&)const;
    const AnalysisConsumption& consumption()const noexcept;
private:
    explicit CartesianMLHierarchy(std::shared_ptr<const detail::CartesianMLHierarchyData> data):data_(std::move(data)){}
    std::shared_ptr<const detail::CartesianMLHierarchyData> data_;
    friend struct detail::CartesianMLHierarchyAccess;
};

/// A Cartesian stack of actual adjacent MG0 hosts and their effective inventories.
/// Two hosts support unions of completely refined parent cells, including interior and disconnected blocks.
/// Longer stacks support complete nested rectangular blocks, including coincident or distinct same-end bands.
Result<CartesianMLHierarchy> build_ml_material_topology(const CheckedDefinition&,
    const std::vector<CartesianGrid3>&,const std::vector<CartesianMLCoverageView>&,const MaterialTopologyOptions&);

struct MGCoarseningOptions {
    std::array<std::size_t,3> ratio{};
    std::string version;
    AnalysisBudget budget;
    MaterialTopologyLimits limits;
};
struct CylindricalBinaryGridView;

/// Register one complete published physical layer at its actual MG0 identity.
Result<HierarchyLevel> make_mg_base(const ImplicitTopologySnapshot&,const AnalysisBudget& = {});
/// Build exactly the next MG level using the previous physical layer and explicit target layout.
Result<HierarchyLevel> coarsen_material_topology(const HierarchyLevel&,const CartesianGrid3&,const MGCoarseningOptions&);
/// Full-turn cylindrical target. Its borrowed edges are read during this call.
Result<HierarchyLevel> coarsen_material_topology(const HierarchyLevel&,const CylindricalGridView&,const MGCoarseningOptions&);
Result<HierarchyLevel> coarsen_material_topology(const HierarchyLevel&,const CylindricalBinaryGridView&,const MGCoarseningOptions&);

} // namespace algoplasma::geometry::implicit

// 2026-12-02 21:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:34 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 20:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 15:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
