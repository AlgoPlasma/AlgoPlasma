// SPDX-License-Identifier: GPL-3.0-only
#include "oblique_affine_support.hpp"
#include "hierarchy_ml_detail.hpp"
#include "cylindrical_grid_detail.hpp"
#include "cylindrical_public_detail.hpp"
#include "ordered_root_support_detail.hpp"
#include "scoped_mpfr_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
LayerKey HierarchyLevelData::physical_layer() const noexcept {
    return cylindrical?cylindrical->request.layer:grid.layer;
}

namespace {
using geometry_internal::P3;
using geometry_internal::Work;
constexpr const char* location="hierarchy level query";

template<class T>T checked(Result<T> result) {
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}

FragmentPointQuery child_query(const FragmentVolumeRef& support,const P3& point,Coordinates coordinates,Work& w) {
    const auto& data=ImplicitTopologyAccess::get(support);
    if(data.oblique)return checked(oblique_internal::volume_at(data,point,w.work));
    const auto& original=ImplicitTopologyAccess::get(support).support;
    if(const auto* volume=std::get_if<CylindricalVolumeRef>(&original))
        return checked(cylindrical_volume_at(*volume,point,coordinates,w.work));
    if(const auto* volume=std::get_if<PiecewiseVolumeSupportRef>(&original)){
        auto p=checked(geometry_internal::volume_query_with_work(*volume,point,w.work));
        return {static_cast<FragmentPointState>(p.state),p.consumption,std::move(p.diagnostics)};
    }
    if(const auto* volume=std::get_if<OrderedVolumeRef>(&original))
        return checked(ordered_volume_query(*volume,point,w.work));
    PhysicalPoint decimal;
    for(std::size_t a=0;a<3;++a){
        auto token=finite_internal::exact_decimal(point[a],w);
        if(!token)return {FragmentPointState::Unresolved,{},{{"ML_VOLUME_EXACT_UNSUPPORTED",
            "legacy child requires a representable exact decimal point",location}}};
        decimal.values[a]=std::move(*token);
    }
    return checked(fragment_query_with_work(support,decimal,w.work));
}

bool contains(const FragmentCellScope& scope,const P3& point,Work& w) {
    for(std::size_t a=0;a<3;++a){
        const auto knot=[&](const std::string& token){
            if(token.find('/')!=std::string::npos)return w.derived(token);
            charge_record(token.size()+1);
            const auto value=original_rational(token,4096);
            geometry_internal::Q exact;
            mpq_set(exact.mpq(),value.get_mp());
            return exact;
        };
        w.comparison();
        if(point[a]<knot(scope.lower[a])||point[a]>knot(scope.upper[a]))return false;
    }
    return true;
}

template<class Children,class Locate,class Retained,class Internal>
FragmentPointQuery joined_volume(const Children& children,Locate locate,Retained retained,Internal internal,
    const P3& point,Coordinates coordinates,Work& w) {
    FragmentPointQuery result;
    bool closure=false,unresolved=false;
    auto finish=[&](FragmentPointState state){
        result.state=state;
        if(state!=FragmentPointState::Unresolved)result.diagnostics.clear();
        return std::move(result);
    };
    for(const auto& child:children){
        charge_node();
        auto hit=locate(child);
        if(hit.state==FragmentPointState::Interior)return finish(FragmentPointState::Interior);
        closure|=hit.state==FragmentPointState::Boundary;
        if(hit.state==FragmentPointState::Unresolved){
            unresolved=true;
            if(result.diagnostics.empty())result.diagnostics=std::move(hit.diagnostics);
        }
    }
    if(!closure)return finish(unresolved?FragmentPointState::Unresolved:FragmentPointState::Outside);
    // A child closure can become interior exactly on proof of a deleted
    // ordinary opening, after excluding the retained physical boundary.
    const auto hit=[&](const GeometricFaceRef& face){
        const auto geometry=face.finite_support();
        const auto* cylinder=cylindrical_face(face);
        auto value=checked(cylinder?cylindrical_face_query(geometry,*cylinder,point,coordinates,w.work):
            finite_internal::query_with_work(geometry,point,w.work));
        if(value.state==GeometryQueryState::Complete)
            return value.location&&value.location!=FacePointState::Outside;
        unresolved=true;
        if(result.diagnostics.empty())result.diagnostics=std::move(value.diagnostics);
        return false;
    };
    if(retained(hit))return finish(FragmentPointState::Boundary);
    const auto interior=internal(hit);
    if(unresolved)return finish(FragmentPointState::Unresolved);
    return finish(interior?FragmentPointState::Interior:FragmentPointState::Boundary);
}

template<class FaceVisitor,class Faces>
bool any_face(const std::vector<std::size_t>& ids,const Faces& faces,const FaceVisitor& hit) {
    for(const auto i:ids){
        charge_node();
        if(hit(faces[i].geometry))return true;
    }
    return false;
}

bool periodic_self_face(const HierarchyLevelData& level,const ::algoplasma::geometry::implicit::HierarchyFaceRecord& face) {
    return level.cylindrical&&level.cylindrical->shape[1]==1&&face.role==FaceRole::OrdinaryChannel&&
        face.sides[0].fragment&&face.sides[0].fragment==face.sides[1].fragment;
}

FragmentPointQuery level_point(const HierarchyLevelData& level,std::size_t fragment,const P3& point,Coordinates coordinates,Work& w) {
    const auto& body=level.fragments.at(fragment);
    if(body.children.empty())return child_query(body.roots.front().volume,point,coordinates,w);
    if(const auto inherited=level.inherited.find(fragment);inherited!=level.inherited.end()){
        const auto& ref=inherited->second;
        const auto& pieces=ref.parent->fragments.at(ref.local);
        const auto locate=[&](const HierarchyVolumePiece& child){
            return contains(child.volume.scope(),point,w)?child_query(child.volume,point,coordinates,w):
                FragmentPointQuery{FragmentPointState::Outside,{},{}};
        };
        return joined_volume(pieces.pieces,locate,
            [&](const auto& hit){return any_face(pieces.retained_faces,ref.parent->faces,hit);},
            [&](const auto& hit){return any_face(pieces.internalized_faces,ref.parent->faces,hit);},point,coordinates,w);
    }
    const auto& source=HierarchyTopologyAccess::data(*level.source);
    const auto owned=level.internalized_by_fragment.find(fragment);
    const auto face_hit=[&](bool self,const auto& hit){
        for(const auto row:body.faces){
            charge_node();
            const auto& face=level.faces[row];
            if(periodic_self_face(level,face)==self&&hit(face.geometry))return true;
        }
        return false;
    };
    return joined_volume(body.children,[&](const auto& child){
            return level_point(source,child.fragment.ordinal(),point,coordinates,w);
        },[&](const auto& hit){return face_hit(false,hit);},[&](const auto& hit){
            return (level.cylindrical&&face_hit(true,hit))||
                (owned!=level.internalized_by_fragment.end()&&any_face(owned->second,source.faces,hit));
        },point,coordinates,w);
}

Result<FragmentPointQuery> level_query(const HierarchyLevelData& level,std::size_t fragment,const ExactPhysicalPoint& p,
    const AnalysisBudget& budget) {
    AnalysisWork work{budget,{}};
    try{
        NumericExecutionScope execution;
        ScopedMpfrEnvironment numeric(location,"hierarchy geometry requires verifiable thread-local MPFR state");
        AnalysisScope scope(work);
        geometry_internal::Ledger ledger(work);
        const auto point=level.cylindrical?geometry_internal::parse_physical_coordinates(p,ledger.w):
            geometry_internal::parse_point(p,ledger.w);
        auto result=level_point(level,fragment,point,p.coordinates,ledger.w);
        if(result.state==FragmentPointState::Interior&&level.cylindrical&&point[0]==0&&
            (p.coordinates!=Coordinates::XYZ||point[1]==0)){
            // Internalizing the angular openings fills artificial seams.
            // A source zero on the axis has no positive-area face to retain.
            // All roots of a nodal MG component own the same complete RZ
            // carrier, including the physical heights removed by coarsening.
            const auto& root=level.fragments.at(fragment).roots.front();
            const auto& support=ImplicitTopologyAccess::get(root.volume).support;
            const auto* native=std::get_if<CylindricalVolumeRef>(&support);
            if(level.cylindrical_material_axis||
               (native&&cylindrical_nodal_axis_zero(*native->owner,point,p.coordinates,work)))
                result.state=FragmentPointState::Boundary;
        }
        result.consumption=work.used;
        return success(std::move(result));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FragmentPointQuery>(e);
        return success(finite_internal::stopped<FragmentPointQuery>(work,{}));
    }
}

const HierarchyLevel* active_layer(const MLMaterialTopology& graph,LayerKey layer) noexcept {
    if(ml_same_layer(graph.coarse().layer(),layer))return &graph.coarse();
    if(ml_same_layer(graph.fine().layer(),layer))return &graph.fine();
    return nullptr;
}
}
}

namespace algoplasma::geometry::implicit {
LayerKey HierarchyLevel::layer()const noexcept{return data_->physical_layer();}
const CartesianGrid3* HierarchyLevel::cartesian_grid()const noexcept{return data_->cylindrical?nullptr:&data_->grid;}
const std::string& HierarchyLevel::identity_key()const noexcept{return *data_->identity;}
const std::vector<HierarchyCellRecord>& HierarchyLevel::cells()const noexcept{return data_->cells;}
const std::vector<HierarchyFragmentRecord>& HierarchyLevel::fragments()const noexcept{return data_->fragments;}
const std::vector<HierarchyFaceRecord>& HierarchyLevel::faces()const noexcept{return data_->faces;}
Result<std::vector<HierarchyImmediateFaceSource>> HierarchyLevel::immediate_face_sources(std::size_t row)const {
    using Sources=std::vector<HierarchyImmediateFaceSource>;
    if(row>=data_->faces.size())return {std::nullopt,{{"HIERARCHY_FACE_ADDRESS","face row is outside the owning physical layer",
        "ML"+std::to_string(layer().ml)+"/MG"+std::to_string(layer().mg)+"/face/"+std::to_string(row)}}};
    const auto& face=data_->faces[row];
    const auto* finer=source();
    const auto found=data_->immediate_face_sources.find(row);
    if(found!=data_->immediate_face_sources.end()){
        if(finer&&std::all_of(found->second.begin(),found->second.end(),[&](const auto& contribution){
            return contribution.face_row<finer->faces().size();
        }))return detail::success(found->second);
    }else if(face.source_face){
        if(finer&&*face.source_face<finer->faces().size()&&face.geometry.finite_support().same_owner(
            finer->faces()[*face.source_face].geometry.finite_support()))
            return detail::success(Sources{{*face.source_face,face.geometry,1}});
    }else if(!face.ml_interface||!face.sides[0].layer||!face.sides[1].layer||
        !detail::ml_same_layer(*face.sides[0].layer,layer())||!detail::ml_same_layer(*face.sides[1].layer,layer())){
        return detail::success(Sources{});
    }
    return {std::nullopt,{{"HIERARCHY_FACE_SOURCE","formal face lacks its registered immediate finer support",face.geometry.key()}}};
}
const std::vector<std::size_t>& HierarchyLevel::internalized_source_faces()const noexcept{return data_->internalized_source_faces;}
const AnalysisConsumption& HierarchyLevel::consumption()const noexcept{return data_->used;}
const HierarchyLevel* HierarchyLevel::source()const noexcept{return data_->source?&*data_->source:nullptr;}

Result<const HierarchyFragmentRecord*> HierarchyLevel::fragment(HierarchyFragmentId id)const {
    if(!id.namespace_key()||*id.namespace_key()!=*data_->identity)
        return {std::nullopt,{{"HIERARCHY_FRAGMENT_FOREIGN","fragment does not belong to the owning physical layer","layer lookup"}}};
    if(id.ordinal()>=data_->fragments.size())
        return {std::nullopt,{{"HIERARCHY_FRAGMENT_ADDRESS","fragment is outside the owning physical layer","layer lookup"}}};
    return detail::success(&data_->fragments[id.ordinal()]);
}
Result<FragmentPointQuery> HierarchyLevel::query(HierarchyFragmentId id,const ExactPhysicalPoint& point,const AnalysisBudget& budget)const {
    auto f=fragment(id);
    if(!f)return {std::nullopt,f.diagnostics};
    return detail::level_query(*data_,id.ordinal(),point,budget);
}

const HierarchyLevel& MLMaterialTopology::coarse()const noexcept{return data_->coarse;}
const HierarchyLevel& MLMaterialTopology::fine()const noexcept{return data_->fine;}
const std::vector<MLInterfacePiece>& MLMaterialTopology::interface_pieces()const noexcept{return data_->interfaces;}
const AnalysisConsumption& MLMaterialTopology::consumption()const noexcept{return data_->used;}

Result<std::vector<HierarchyIntermediateSource>> MLMaterialTopology::intermediate_sources(std::size_t row)const{
    return detail::read_intermediate_sources(row,data_->interfaces.size());
}
Result<std::vector<std::size_t>> MLMaterialTopology::interface_pieces(const HierarchyFragmentAddress& address)const {
    const auto* layer=detail::active_layer(*this,address.layer);
    if(!layer)return {std::nullopt,{{"ML_ACTIVE_LAYER","interface lookup requires an actual ML layer","static ML interface"}}};
    auto fragment=layer->fragment(address.fragment);
    if(!fragment)return {std::nullopt,fragment.diagnostics};
    const auto& body=**fragment.value;
    if(layer->cells()[body.cell].covered)
        return {std::nullopt,{{"ML_COVERED_FRAGMENT","covered parent fragment is a provenance target","static ML interface"}}};
    const auto side=layer==&data_->coarse?0u:1u;
    return detail::success(data_->interface_incidence[side].at(address.fragment.ordinal()));
}
Result<HierarchyFragmentAddress> MLMaterialTopology::opposite(std::size_t piece,const HierarchyFragmentAddress& address)const {
    if(piece>=data_->interfaces.size())
        return {std::nullopt,{{"ML_INTERFACE_ADDRESS","piece lies outside the published common supports","static ML interface"}}};
    const auto& support=data_->interfaces[piece];
    for(std::size_t side=0;side<2;++side){
        const auto& candidate=support.sides[side].active;
        if(detail::ml_same_layer(candidate.layer,address.layer)&&candidate.fragment==address.fragment)
            return detail::success(support.sides[1-side].active);
    }
    return {std::nullopt,{{"ML_INTERFACE_INCIDENCE","piece is not incident to the given active fragment","static ML interface"}}};
}
Result<const HierarchyFaceRecord*> MLMaterialTopology::formal_face(std::size_t piece,unsigned side)const {
    if(piece>=data_->interfaces.size()||side>=2)
        return {std::nullopt,{{"ML_INTERFACE_ADDRESS","published piece and coarse or fine side required","static ML interface"}}};
    const auto row=data_->interfaces[piece].formal_faces[side];
    const auto& level=side==0?coarse():fine();
    if(!row||*row>=level.faces().size())
        return {std::nullopt,{{"ML_INTERFACE_FORMAL_FACE","common support lacks its actual formal face","static ML interface"}}};
    return detail::success(&level.faces()[*row]);
}
}

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
