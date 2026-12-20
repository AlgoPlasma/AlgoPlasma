// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "implicit_topology_detail.hpp"
#include "piecewise_geometry_detail.hpp"
#include "shared_geometry_detail.hpp"
#include <chrono>
#include <functional>
namespace algoplasma::geometry::implicit::detail {
Result<FaceNormalQuery> finite_reference_normals(const ImplicitFaceRecord&,const ExactPhysicalPoint&,NormalQueryRequest);
Result<OutwardNormalQuery> finite_outward_normals(const ImplicitFaceRecord&,int,const ExactPhysicalPoint&,NormalQueryRequest);
struct PiecewiseDirectionData {
    PiecewiseFaceSupportRef geometry;
    std::vector<PieceSourceDirectionBinding> bindings;
    std::optional<unsigned> grid_axis;
};
struct SharedDirectionData {
    SharedFaceSupportRef geometry;std::vector<SharedSourceDirectionBinding> bindings;
    std::optional<unsigned> grid_axis;
};
ImplicitFaceDirection shared_material_direction(const SharedFaceSupportRef&,const std::array<unsigned,2>& spatial_to_face,bool opening,geometry_internal::Work&,std::size_t& source_bindings,std::size_t maximum_bindings);
Result<FaceNormalQuery> reference_normals_with_work(const SharedFaceDirectionRef&,const geometry_internal::P3&,const NormalQueryRequest&,AnalysisWork&);
struct MaterialCellBinding {
    std::size_t cell=0;
    std::array<std::optional<ComponentAddress>,2> sides;
    std::vector<SurfaceTag> tags;
    std::optional<GridFaceKey> grid_face;
    bool reverse_walk=false;
    std::string compatibility,piece_compatibility,key;
};
struct MaterialFaceGroup {
    std::vector<std::size_t> cells;
    std::array<std::optional<ComponentAddress>,2> sides;
    std::vector<SurfaceTag> tags;
    std::optional<GridFaceKey> grid_face;
    FaceRole role=FaceRole::MaterialInterface;
    std::size_t geometry_face=0;
};
struct MaterialGraphBuilder {
    const CheckedDefinition& definition;
    const MaterialTopologyRequest& request;
    AnalysisWork& work;
    geometry_internal::Ledger ledger;
    ExactGridDescriptor grid;CellKey cell;
    std::shared_ptr<const std::string> identity;
    std::shared_ptr<const std::string> definition_identity;
    std::shared_ptr<PiecewiseGeometryContext> geometry;
    std::vector<MaterialCellBinding> bindings;
    std::vector<MaterialFaceGroup> groups;
    std::map<std::pair<std::size_t,std::size_t>,std::size_t> fragments;
    std::size_t relations=0,source_bindings=0;
    // Empty for the original single-cell path. Multicell reserves each real
    // owning context/piece before construction, across all independent slots.
    std::function<void()> reserve_piece;
    MaterialTopologyProfile profile;
    std::chrono::steady_clock::time_point phase_started;
    AnalysisConsumption phase_before;
    MaterialGraphBuilder(const CheckedDefinition& d,const MaterialTopologyRequest& r,AnalysisWork& w)
        :definition(d),request(r),work(w),ledger(w){}
    geometry_internal::Work& w(){return ledger.w;}
    void limit(std::size_t used,std::size_t maximum,const char* code)const;
    void relation(std::size_t n=1);
    void phase_start(){phase_started=std::chrono::steady_clock::now();phase_before=work.used;}
    void phase_finish(std::size_t i){profile.seconds.at(i)=std::chrono::duration<double>(std::chrono::steady_clock::now()-phase_started).count();profile.consumption.at(i)=difference(work.used,phase_before);}
};
ExactGridDescriptor material_grid(const CheckedDefinition&,const MaterialTopologyRequest&,geometry_internal::Work&);
std::shared_ptr<const std::string> material_identity(const CheckedDefinition&,const MaterialTopologyRequest&,const ExactGridDescriptor&,geometry_internal::Work&,std::shared_ptr<const std::string>& definition_identity);
std::string material_entity_key(const MaterialGraphBuilder&,const std::string&,geometry_internal::Work&);
void material_groups(MaterialGraphBuilder&);
void material_publish(MaterialGraphBuilder&,ImplicitTopologyData&);
std::string material_component_key(const PiecewiseComponentsRef&,std::size_t,geometry_internal::Work&);
std::map<std::pair<std::size_t,std::size_t>,std::vector<RegionTag>> material_component_regions(MaterialGraphBuilder&);
ImplicitFaceDirection material_direction(MaterialGraphBuilder&,const MaterialFaceGroup&,const PiecewiseFaceSupportRef&);
Result<ImplicitTopologyOutcome> material_topology_with_work(const CheckedDefinition&,const MaterialTopologyRequest&,AnalysisWork&);
Result<FaceNormalQuery> reference_normals_with_work(const PiecewiseFaceDirectionRef&,const geometry_internal::P3&,const NormalQueryRequest&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
