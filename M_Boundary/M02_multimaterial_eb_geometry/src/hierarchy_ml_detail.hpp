// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "hierarchy_aggregation_detail.hpp"
#include "finite_geometry_detail.hpp"
#include <algoplasma/geometry/hierarchy_topology.hpp>
#include <map>
#include <set>

namespace algoplasma::geometry::implicit::detail {

using HierarchyIndex=std::array<std::int64_t,3>;

struct MLGrid {
    const CartesianGrid3* declaration;
    GridCellRange range;
    std::array<std::vector<geometry_internal::Q>,3> exact_edges;
    const geometry_internal::Q& edge(std::size_t axis,std::int64_t index)const;
    CartesianGrid3 native_block(const GridCellRange&) const;
};

struct MLLayout {
    MLGrid coarse,fine;
    std::map<HierarchyIndex,HierarchyIndex> covered; // Coarse cell to its first effective fine child.
    std::map<HierarchyIndex,HierarchyIndex> fine_parent;
    std::set<HierarchyIndex> direct;
    GridCellRange fine_bounds; // Smallest host index window containing the effective fine set.
};

MLLayout validate_ml_layout(const StaticMLLayoutView&,const MaterialTopologyLimits&,geometry_internal::Work&);
/// Select the active rectangular window of each host without renaming physical indices.
CartesianGrid3 cartesian_ml_crop(const CartesianGrid3&,const GridCellRange&,geometry_internal::Work&);
struct CartesianMLStackPlan {
    struct Band {GridCellRange covered;std::optional<GridCellRange> direct;};
    unsigned axis;
    bool fine_high;
    std::vector<CartesianGrid3> effective;
    std::vector<MLLayout> adjacent;
    std::vector<Band> bands; ///< One per non-finest host, in layer order.
    std::optional<MLLayout> blocks; ///< Two hosts with coverage outside the rectangular end-band path.
    bool nested_blocks=false;
};
CartesianMLStackPlan validate_cartesian_ml_stack(const std::vector<CartesianGrid3>&,
    const std::vector<CartesianMLCoverageView>&,const MaterialTopologyLimits&,geometry_internal::Work&);
std::string hierarchy_cell_location(const CartesianGrid3&,const HierarchyIndex&);
bool ml_contains(const GridCellRange&,const HierarchyIndex&) noexcept;
bool ml_same_layer(LayerKey,LayerKey) noexcept;

struct HierarchyFaceSupportAccess {
    static HierarchyFaceSupport polygon(int axis,std::vector<ExactPhysicalPoint> vertices,std::string area){
        return HierarchyFaceSupport({HierarchyFaceSupport::Polygon{axis,std::move(vertices),std::move(area)},std::nullopt});
    }
    static HierarchyFaceSupport native(GeometricFaceRef face){return HierarchyFaceSupport({std::nullopt,std::move(face)});}
    static void attach_native(HierarchyFaceSupport& support,GeometricFaceRef face){
        std::get<HierarchyFaceSupport::Data>(support.data_).native=std::move(face);
    }
    static auto share(HierarchyFaceSupport& support){
        using Shared=HierarchyFaceSupport::Shared;
        if(const auto* shared=std::get_if<Shared>(&support.data_))return *shared;
        auto owned=std::make_shared<const HierarchyFaceSupport>(std::move(support));
        support.data_=owned;
        return owned;
    }
};

struct MLInterfaceDonor {
    MLInterfaceSide side;
    MaterialId material;
    const FragmentVolumeRef* original_volume=nullptr; // Borrowed from the current native snapshot.
};

using MLInterfaceRectangle=std::array<std::array<geometry_internal::Q,2>,2>;
struct MLInterfaceJoin {
    int axis;
    geometry_internal::Q plane;
    MLInterfaceRectangle rectangle; ///< Tangential lower and upper corners.
    std::string location;
    std::vector<MLInterfaceDonor> coarse,fine;
};

// Absent affine coefficients require a verified full strict rectangle.
HierarchyFaceSupport ml_regular_polygon_support(const MLInterfaceJoin&,const GeometricFaceRef&,
    const std::array<std::array<geometry_internal::Q,2>,2>& rectangle,
    const std::optional<std::array<geometry_internal::Q,3>>& coefficients,bool positive,geometry_internal::Work&);
bool has_regular_ml_donors(const MLInterfaceJoin&)noexcept;
std::vector<MLInterfacePiece> join_regular_ml_interface(const CheckedDefinition&,const MLInterfaceJoin&,const MLGrid& fine,
    std::size_t maximum_pieces,geometry_internal::Work&,const MLInterfaceRectangle* fine_rectangle=nullptr);
std::vector<MLInterfacePiece> join_ml_interface(const MLInterfaceJoin&,geometry_internal::Work&,bool defer_material_to_proof=false,
    const MLInterfaceRectangle* fine_rectangle=nullptr);
/// One physical fine-cell boundary window; original donors in spatial order.
Result<SharedFaceOutcome> build_shared_face_window_with_work(const CheckedDefinition&,
    const std::array<SharedFaceCellOwner,2>&,const SharedFaceRequest&,unsigned fine_side,AnalysisWork&);
struct MLTileInput {
    MLInterfacePiece* piece;
    std::array<FragmentVolumeRef,2> volumes;
};
/// Certify exactly one actual fine tile, including mixed groups, against both donors.
void prove_ml_tile(const CheckedDefinition&,const MLInterfaceJoin&,const std::vector<MLTileInput>&,const CartesianGrid3&,
    const MaterialTopologyOptions&,std::size_t& source_bindings,geometry_internal::Work&);
bool ml_shares_edge(const MLInterfacePiece&,const MLInterfacePiece&,const MLInterfaceJoin&,geometry_internal::Work&);
bool ml_contains_patch(const MLInterfaceJoin&,const MLInterfacePiece& outer,const MLInterfacePiece& inner,geometry_internal::Work&);
GeometricFaceRef ml_coarse_support(const MLInterfaceJoin&,const std::vector<const MLInterfacePiece*>&,
    std::size_t maximum_key,geometry_internal::Work&);
/// Convert a candidate to a real EB only after replaying the original paired donor proof.
void prove_ml_eb_piece(const CheckedDefinition&,const MLInterfaceJoin&,MLInterfacePiece&,
    const std::array<FragmentVolumeRef,2>&,const CartesianGrid3&,const MaterialTopologyOptions&,
    std::size_t& source_bindings,geometry_internal::Work&);

template<class F>
void visit_ml_cells(const GridCellRange& scope,F&& apply) {
    for(auto x=scope.lower[0];x<scope.upper[0];++x)
        for(auto y=scope.lower[1];y<scope.upper[1];++y)
            for(auto z=scope.lower[2];z<scope.upper[2];++z){
                charge_node();
                apply(HierarchyIndex{x,y,z});
            }
}

struct HierarchyInheritedBody {
    std::shared_ptr<const HierarchyAggregation> parent;
    std::size_t local;
};

struct CylindricalGrid;
struct HierarchyLevelData {
    CartesianGrid3 grid;
    std::shared_ptr<const std::string> identity;
    std::optional<HierarchyLevel> source;
    std::vector<HierarchyCellRecord> cells;
    std::vector<HierarchyFragmentRecord> fragments;
    std::vector<::algoplasma::geometry::implicit::HierarchyFaceRecord> faces;
    std::map<std::size_t,std::vector<HierarchyImmediateFaceSource>> immediate_face_sources;
    std::map<HierarchyIndex,std::size_t> cell_rows;
    std::map<std::size_t,HierarchyInheritedBody> inherited;
    std::vector<std::size_t> internalized_source_faces;
    std::map<std::size_t,std::vector<std::size_t>> internalized_by_fragment;
    AnalysisConsumption used;
    std::shared_ptr<const CylindricalGrid> cylindrical;
    std::shared_ptr<const CylindricalGrid> cylindrical_root;
    bool cylindrical_material_axis=false;
    LayerKey physical_layer() const noexcept;
};

struct CartesianMLParentDraft {
    std::shared_ptr<HierarchyLevelData> level;
    std::vector<HierarchyFragmentId> parents; ///< Formal immediate owner by child fragment ordinal.
};
std::shared_ptr<HierarchyLevelData> register_cartesian_ml_window_with_work(const ImplicitTopologySnapshot&,
    const CartesianGrid3& physical,const MaterialTopologyLimits&,geometry_internal::Work&,bool sparse=false);
CartesianMLParentDraft aggregate_cartesian_ml_window_with_work(const HierarchyLevel&,const CartesianGrid3& covered,
    const MGCoarseningOptions&,geometry_internal::Work&,std::string_view whole_host={},
    const std::set<std::size_t>* retired=nullptr);
ImplicitTopologySnapshot build_cartesian_ml_block(const CheckedDefinition&,CartesianGrid3,
    const MaterialTopologyOptions&,AnalysisWork&,const std::vector<HierarchyIndex>* effective=nullptr);
inline void add_immediate_face_source(HierarchyLevelData& level,std::size_t row,HierarchyImmediateFaceSource source){
    auto it=level.immediate_face_sources.find(row);
    if(it==level.immediate_face_sources.end()){
        charge_record();
        it=level.immediate_face_sources.try_emplace(row).first;
    }
    charge_record();
    it->second.push_back(std::move(source));
}
inline int immediate_face_sign(const ::algoplasma::geometry::implicit::HierarchyFaceRecord& coarse,
    const ::algoplasma::geometry::implicit::HierarchyFaceRecord& fine,const HierarchyFragmentId& same_side){
    const auto sign=[&](const auto& face){
        for(const auto& side:face.sides)if(side.fragment==same_side&&(side.sigma==1||side.sigma==-1))return side.sigma;
        fail("HIERARCHY_FACE_SOURCE","finer and coarser faces must share an oriented physical side",face.geometry.key());
    };
    return sign(coarse)*sign(fine);
}

inline Result<std::vector<HierarchyIntermediateSource>> read_intermediate_sources(std::size_t row,std::size_t size,
    const HierarchyIntermediateSource* source=nullptr){
    if(row>=size)return {std::nullopt,{{"HIERARCHY_INTERFACE_ADDRESS","piece row is outside the active hierarchy interface",
        "piece/"+std::to_string(row)}}};
    std::vector<HierarchyIntermediateSource> sources;
    if(source)sources.push_back(*source);
    return success(std::move(sources));
}

struct MLMaterialTopologyData {
    HierarchyLevel coarse,fine;
    std::vector<MLInterfacePiece> interfaces;
    std::array<std::vector<std::vector<std::size_t>>,2> interface_incidence;
    AnalysisConsumption used;
};

using MLPairSources=std::array<std::vector<ImplicitTopologySnapshot>,2>;
MLMaterialTopologyData publish_cartesian_ml_pair(const CheckedDefinition&,const MLLayout&,
    const std::array<std::size_t,3>& ratio,const MaterialTopologyOptions&,geometry_internal::Work&,
    const GridCellRange* dense_fine=nullptr,MLPairSources* sources=nullptr);

struct HierarchyTopologyAccess {
    static HierarchyLevel level(std::shared_ptr<const HierarchyLevelData> p){return HierarchyLevel(std::move(p));}
    static const HierarchyLevelData& data(const HierarchyLevel& level){return *level.data_;}
    static MLMaterialTopology ml(std::shared_ptr<const MLMaterialTopologyData> p){return MLMaterialTopology(std::move(p));}
};

}

// 2026-12-02 21:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 20:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 15:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
