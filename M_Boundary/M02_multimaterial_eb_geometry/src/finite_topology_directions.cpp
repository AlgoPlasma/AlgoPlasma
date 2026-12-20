// SPDX-License-Identifier: GPL-3.0-only
#include "finite_geometry_detail.hpp"
#include "finite_direction_query_detail.hpp"
#include "coupled_fiber_queries.hpp"
#include <algoplasma/geometry/hierarchy_topology.hpp>
#include "material_topology_detail.hpp"
#include "ordered_root_support_detail.hpp"
#include "transverse_union_detail.hpp"
#include "mother_geometry_detail.hpp"
#include "cylindrical_public_detail.hpp"
#include <type_traits>
namespace algoplasma::geometry::implicit::detail {
struct FiniteDirectionData {
    FiniteFaceSupportRef geometry;
    ImplicitDirectionKind kind;std::optional<int> axis;
    std::optional<SourceSupportRef> source;
    std::optional<PiecewiseFaceDirectionRef> piecewise;
    std::optional<SharedFaceDirectionRef> shared;
    FaceRole role;
    std::shared_ptr<const std::vector<HierarchyPairedFaceEvidence>> paired{};
};
struct FiniteDirectionAccess {
    static const FiniteDirectionData& get(const FiniteFaceDirectionRef& r){return *r.data_;}
    static FiniteFaceDirectionRef ref(std::shared_ptr<const FiniteDirectionData> p){return FiniteFaceDirectionRef(std::move(p));}
};
namespace {
using finite_internal::P3;using finite_internal::Work;
template<class Face>
FiniteFaceDirectionRef direction(const Face& face){
    FiniteDirectionData data{face.geometry.finite_support(),face.direction.kind,face.direction.axis,{},face.direction.piecewise,face.direction.shared,face.role};
    if constexpr(std::is_same_v<Face,HierarchyFaceRecord>)data.paired=face.paired;
    if(face.direction.kind==ImplicitDirectionKind::SourceGradient&&!data.piecewise&&!data.shared&&!data.paired){
        auto source=data.geometry.piece(0).source(0);
        support_internal::require(face.direction.source&&source.source()==*face.direction.source,"FINITE_DIRECTION_SOURCE","actual legacy source annotation required");
        data.source=std::move(source); // Own original geometry, never copy a SourceId string.
    }
    return FiniteDirectionAccess::ref(std::make_shared<const FiniteDirectionData>(std::move(data)));
}
const SharedFaceSupportRef& paired_support(const HierarchyPairedFaceEvidence& tile){
    const auto* support=tile.geometry.shared_support();
    support_internal::require(support&&support->same_owner(tile.direction.geometry()),
        "FINITE_DIRECTION_PAIRED_OWNER","paired geometry and direction must retain the same true shared support");
    return *support;
}
Result<FiniteDirectionBindings> bindings_with_work(const FiniteFaceDirectionRef& ref,AnalysisWork& work){
    const auto before=work.used;if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteDirectionBindings>(work,before));FiniteDirectionBindings out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& data=FiniteDirectionAccess::get(ref);auto geometry=data.geometry;
        auto add=[&](const FiniteFaceSupportRef& support,std::size_t ordinal,std::size_t source,int tau,std::array<unsigned,2> sides){auto piece=support.piece(finite_internal::piece_position(support,ordinal,w));support_internal::require((tau==1||tau==-1)&&sides[0]!=sides[1]&&sides[0]<2&&sides[1]<2,"FINITE_DIRECTION_SIDES","source requires actual bijective face side mapping");w.record();out.sources.push_back({piece,piece.source(source),tau,sides});};
        if(data.kind!=ImplicitDirectionKind::GridAxis){
            if(data.paired){
                for(const auto& tile:*data.paired){
                    w.node();
                    (void)paired_support(tile);
                    const auto support=tile.geometry.finite_support();
                    for(const auto& b:tile.direction.bindings())add(support,b.piece,b.source,b.source_to_face_sign,b.source_sides);
                }
            }else if(const auto* cylinder=cylindrical_face(geometry.original_geometry())){
                for(std::size_t i=0;i<geometry.piece_count();++i){
                    w.node();
                    const auto piece=geometry.piece(i);
                    const auto source=piece.source(0);
                    const auto tau=cylindrical_source_to_face(*cylinder,i);
                    support_internal::require(source.effective()&&(data.kind==ImplicitDirectionKind::Piecewise||
                        (tau==1&&data.source&&source.source()==data.source->source())),
                        "FINITE_DIRECTION_SOURCE","cylindrical direction must retain each actual finite source occurrence");
                    w.record();
                    out.sources.push_back({piece,source,tau,tau>0?std::array<unsigned,2>{0,1}:std::array<unsigned,2>{1,0}});
                }
            }else if(data.piecewise)for(const auto& b:data.piecewise->bindings())add(geometry,b.piece,b.source,b.source_to_face_sign,b.source_sides);
            else if(data.shared)for(const auto& b:data.shared->bindings())add(geometry,b.piece,b.source,b.source_to_face_sign,b.source_sides);
            else if(const auto* ordered=ordered_face(geometry.original_geometry());ordered&&ordered->mother()){
                support_internal::require(data.kind==ImplicitDirectionKind::SourceGradient&&data.source.has_value(),"FINITE_DIRECTION_SOURCE","actual original mother source direction required");
                for(std::size_t i=0;i<geometry.piece_count();++i){auto piece=geometry.piece(i);for(std::size_t slot=0;slot<piece.source_count();++slot){auto source=piece.source(slot);if(!source.effective())continue;support_internal::require(source.source()==data.source->source(),"FINITE_DIRECTION_SOURCE","all genuine mother source occurrences retain the original carrier");w.record();out.sources.push_back({piece,source,1,{0,1}});}}
            }
            else if(const auto* ordered=ordered_face(geometry.original_geometry());ordered&&ordered->material_union()){
                const auto& address=*ordered->material_union();
                for(std::size_t i=0;i<geometry.piece_count();++i){auto piece=geometry.piece(i);const auto tau=transverse_union_tau(address,i);
                    for(std::size_t slot=0;slot<piece.source_count();++slot){auto source=piece.source(slot);if(!source.effective())continue;w.record();out.sources.push_back({piece,source,tau,tau>0?std::array<unsigned,2>{0,1}:std::array<unsigned,2>{1,0}});}
                }
            }
            else if(const auto* ordered=ordered_face(geometry.original_geometry());ordered&&(ordered->clipped()||ordered->transverse())){
                support_internal::require(data.kind==ImplicitDirectionKind::SourceGradient&&data.source.has_value(),"FINITE_DIRECTION_SOURCE","actual clipped source direction required");
                auto piece=geometry.piece(0);
                support_internal::require(piece.source(0).same_object(*data.source),"FINITE_DIRECTION_SOURCE","clipped direction anchor must own its original source");
                for(std::size_t slot=0;slot<piece.source_count();++slot){
                    auto source=piece.source(slot);
                    if(!source.effective())continue;
                    support_internal::require(&ordered_source(*ordered,slot)==&ordered_source(*ordered,0),"FINITE_DIRECTION_SOURCE","clipped effective donor must retain the actual anchor carrier");
                    w.record();
                    out.sources.push_back({piece,source,1,{0,1}});
                }
            }
            else{
                support_internal::require(data.kind==ImplicitDirectionKind::SourceGradient&&data.source.has_value(),"FINITE_DIRECTION_SOURCE","actual original source direction required");
                auto piece=geometry.piece(0);auto source=piece.source(0);support_internal::require(source.effective()&&source.same_object(*data.source),"FINITE_DIRECTION_SOURCE","legacy direction disagrees with its actual source");w.record();out.sources.push_back({piece,source,1,{0,1}});
            }
        }
        w.record();out.owner=ref;out.state=GeometryQueryState::Complete;
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=finite_internal::stopped<FiniteDirectionBindings>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<FaceNormalQuery> reference_with_work(const FiniteFaceDirectionRef& ref,const P3& point,const NormalQueryRequest& request,AnalysisWork& work,AnalysisConsumption* raw_cost=nullptr,Coordinates coordinates=Coordinates::XYZ,int fiber_sigma=1){
    if(auto cylinder=cylindrical_face(ref.geometry().original_geometry()))
        return cylindrical_reference_normals(ref,*cylinder,point,coordinates,request,work);
    auto before=work.used;if(geometry_internal::stopped(work))return success(finite_internal::stopped<FaceNormalQuery>(work,before));FaceNormalQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& data=FiniteDirectionAccess::get(ref);auto geometry=data.geometry;
        AnalysisConsumption view_before=before;
        if(data.paired){
            // Tile-local ordinals stay attached to their actual finite handles.
            // Normalize each distinct physical ray once, even at a tile seam.
            geometry_internal::validate_normal_request(request,w);
            out.state=GeometryQueryState::Complete;
            std::map<geometry_internal::P3,std::size_t> emitted;
            for(const auto& tile:*data.paired){
                w.node();
                const auto& paired_geometry=paired_support(tile);
                const auto& selected=SharedGeometryAccess::get(paired_geometry);
                const auto& paired=selected.owner->support;
                const bool one_full_atom=paired.atoms().size()==1;
                std::optional<::algoplasma::geometry::implicit::SharedFaceQuery> overlay;
                if(one_full_atom){
                    // G.B validated a complete rectangle and exactly one
                    // atom in exactly one group. Its own closed chart box
                    // gives both interior and boundary normal incidence.
                    if(support_internal::outside_box(SharedFaceAccess::get(paired).geometry,point,w))continue;
                }else{
                    auto found=shared_geometry_internal::query_with_work(paired_geometry,point,work);
                    if(!found)return {std::nullopt,found.diagnostics};
                    if(raw_cost)add_consumption(*raw_cost,found.value->consumption);
                    if(found.value->state==GeometryQueryState::Stopped){
                        auto stopped=finite_internal::stopped<FaceNormalQuery>(work,before);
                        if(stopped.diagnostics.empty())stopped.diagnostics=std::move(found.value->diagnostics);
                        return success(std::move(stopped));
                    }
                    if(found.value->state!=GeometryQueryState::Complete)out.state=found.value->state;
                    for(auto& diagnostic:found.value->diagnostics){w.record();out.diagnostics.push_back(std::move(diagnostic));}
                    overlay=std::move(*found.value);
                }
                const auto support=tile.geometry.finite_support();
                for(const auto& binding:tile.direction.bindings()){
                    w.node();
                    if(overlay){
                        const auto matches=[&](const auto& hit){
                            w.comparison();
                            if(hit.piece!=binding.piece)return false;
                            const auto applies=[&](auto source){w.comparison();return source==binding.source;};
                            return std::any_of(hit.source_facts.begin(),hit.source_facts.end(),applies);
                        };
                        if(!std::any_of(overlay->pieces.begin(),overlay->pieces.end(),matches))continue;
                    }
                    const auto piece=support.piece(finite_internal::piece_position(support,binding.piece,w));
                    const auto native=piece.shared_piece();
                    support_internal::require(native.has_value(),"FINITE_DIRECTION_PAIRED_OWNER","paired hit requires its original shared piece");
                    const auto& source=native->source_facts().at(binding.source).record();
                    support_internal::require(source.effective&&source.source==binding.original_source,
                        "FINITE_DIRECTION_PAIRED_SOURCE","original effective source must match its paired reference");
                    for(const auto& exact:source.positive_ray_keys){
                        geometry_internal::P3 ray;
                        for(unsigned k=0;k<3;++k){
                            ray[k]=w.derived(exact[k]);
                            if(binding.source_to_face_sign<0)ray[k]=-ray[k];
                        }
                        w.comparison();auto pos=emitted.find(ray);
                        if(pos==emitted.end()){
                            w.record(2);
                            pos=emitted.emplace(ray,out.normals.size()).first;
                            FacePieceNormal n;n.normal=geometry_internal::normalize(ray,request,w);
                            if(!n.normal.target_reached)out.state=GeometryQueryState::Unresolved;
                            out.normals.push_back(std::move(n));
                        }
                        w.record();
                        const auto& normal=out.normals[pos->second].normal;
                        out.finite_normals.push_back({piece,piece.source(binding.source),binding.source_to_face_sign,finite_internal::normal_value(normal,w)});
                    }
                }
            }
        }else if(data.piecewise||data.shared){
            // Existing helpers first test the complete finite face, then compute
            // the original raw normal result. Preserve all old index domains.
            auto r=data.shared?reference_normals_with_work(*data.shared,point,request,work):reference_normals_with_work(*data.piecewise,point,request,work);
            if(!r)return r;
            if(raw_cost)add_consumption(*raw_cost,r.value->consumption);
            out=std::move(*r.value);
            if(out.state==GeometryQueryState::Stopped)return success(std::move(out));
            view_before=work.used;
            for(const auto& n:out.normals){
                if(data.kind==ImplicitDirectionKind::GridAxis){
                    const auto& pieces=data.shared?n.shared_pieces:n.pieces;
                    for(auto ordinal:pieces){w.record();out.finite_normals.push_back({geometry.piece(finite_internal::piece_position(geometry,ordinal,w)),{},{},finite_internal::normal_value(n.normal,w)});}
                }else if(data.shared){for(const auto& b:n.shared_bindings){auto piece=geometry.piece(finite_internal::piece_position(geometry,b.piece,w));w.record();out.finite_normals.push_back({piece,piece.source(b.source),b.source_to_face_sign,finite_internal::normal_value(n.normal,w)});}}
                else for(const auto& b:n.bindings){auto piece=geometry.piece(finite_internal::piece_position(geometry,b.piece,w));w.record();out.finite_normals.push_back({piece,piece.source(b.source),b.source_to_face_sign,finite_internal::normal_value(n.normal,w)});}
            }
        }else if(data.kind==ImplicitDirectionKind::GridAxis){
            geometry_internal::validate_normal_request(request,w);auto hit=finite_internal::query_with_work(geometry,point,work);if(!hit)return {std::nullopt,hit.diagnostics};
            if(hit.value->state==GeometryQueryState::Stopped)return success(finite_internal::stopped<FaceNormalQuery>(work,before));
            out.state=hit.value->state;
            out.diagnostics=std::move(hit.value->diagnostics);
            support_internal::require(data.axis&&*data.axis>=0&&*data.axis<3,"FINITE_GRID_DIRECTION","actual grid-axis direction required");
            if(out.state==GeometryQueryState::Complete&&!hit.value->pieces.empty()){
                // A Cartesian grid axis is already an exact unit vector.
                const auto axis=static_cast<unsigned>(*data.axis);
                w.record(13);
                ExactVector3 ray{"0","0","0"};ray[axis]="1";
                std::array<RationalInterval,3> unit{{{"0","0"},{"0","0"},{"0","0"}}};
                unit[axis]={"1","1"};
                const CertifiedNormal normal{CertifiedNormalState::Certified,std::move(ray),std::move(unit),{},true};
                for(const auto& h:hit.value->pieces){
                    w.record();out.finite_normals.push_back({h.piece,{},{},finite_internal::normal_value(normal,w)});
                }
            }
        }else{
            const auto* ordered=ordered_face(geometry.original_geometry());
            if(fiber_sigma<0)support_internal::require(ordered&&ordered->mother()&&ordered->mother()->owner->coupled_fiber,
                "FINITE_SOURCE_DIRECTION","direct exact outward orientation requires the actual coupled fiber carrier");
            auto original=fiber_sigma<0?fiber_original_normals(geometry,*ordered->mother(),point,request,fiber_sigma,work):
                finite_internal::normals_with_work(geometry,point,request,work);
            if(!original)return {std::nullopt,original.diagnostics};
            if(original.value->state==GeometryQueryState::Stopped)return success(finite_internal::stopped<FaceNormalQuery>(work,before));
            out.state=original.value->state;
            out.diagnostics=std::move(original.value->diagnostics);
            if(ordered&&ordered->mother()){
                for(auto& n:original.value->uses){support_internal::require(data.source&&n.source.source()==data.source->source()&&n.source.effective()&&n.piece.face().same_owner(geometry)&&n.source.piece().same_object(n.piece),"FINITE_SOURCE_DIRECTION","mother normal must retain its actual piece and owning original source");w.record();out.finite_normals.push_back({n.piece,n.source,1,std::move(n.normal)});}
            }else if(ordered&&ordered->material_union()){
                const auto& address=*ordered->material_union();
                for(auto& n:original.value->uses){
                    support_internal::require(n.piece.face().same_owner(geometry)&&n.source.effective()&&n.source.piece().same_object(n.piece),"FINITE_SOURCE_DIRECTION","union normal must retain its actual original finite piece and source occurrence");
                    const auto tau=transverse_union_tau(address,n.piece.index());
                    if(tau<0){
                        if(n.normal.exact_ray)for(auto& x:*n.normal.exact_ray)x=w.text(-w.derived(x));
                        if(n.normal.unit_components)for(auto& x:*n.normal.unit_components){auto lower=w.derived(x.lower),upper=w.derived(x.upper);x.lower=w.text(-upper);x.upper=w.text(-lower);}
                        if(n.normal.binary64_enclosure)for(auto& x:*n.normal.binary64_enclosure){auto lower=x.lower;x.lower=-x.upper;x.upper=-lower;}
                    }
                    w.record();out.finite_normals.push_back({n.piece,n.source,tau,std::move(n.normal)});
                }
            }else if(ordered&&(ordered->clipped()||ordered->transverse())){
                auto piece=geometry.piece(0);
                support_internal::require(data.source&&piece.source(0).same_object(*data.source),"FINITE_SOURCE_DIRECTION","clipped reference anchor must own the actual carrier");
                for(auto& n:original.value->uses){
                    support_internal::require(n.piece.same_object(piece)&&n.source.index()<piece.source_count()&&n.source.same_object(piece.source(n.source.index()))&&n.source.effective()&& &ordered_source(*ordered,n.source.index())==&ordered_source(*ordered,0),"FINITE_SOURCE_DIRECTION","clipped normal must retain its actual effective owning occurrence");
                    w.record();
                    out.finite_normals.push_back({n.piece,n.source,1,std::move(n.normal)});
                }
            }else{
            for(auto& n:original.value->uses){support_internal::require(data.source&&n.source.same_object(*data.source),"FINITE_SOURCE_DIRECTION","original normal belongs to a different source");w.record();out.finite_normals.push_back({n.piece,n.source,1,std::move(n.normal)});}
            }
        }
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<FaceNormalQuery>(work,before));
        w.record();
        out.finite_owner=ref;
        out.finite_consumption=difference(work.used,view_before);
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=finite_internal::stopped<FaceNormalQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
std::string flip(const std::string& s,Work& w){
    support_internal::require(!s.empty()&&s.size()<=w.product(2,w.limits.derived_bits/3+3),"FINITE_NORMAL_TEXT","bounded internally emitted normal required");w.record(s.size()+1);if(s=="0")return s;return s.front()=='-'?s.substr(1):"-"+s;
}
template<class N>void reverse_normal(N& n,Work& w){
    if(n.unit_components)for(auto& b:*n.unit_components){auto lo=flip(b.upper,w),hi=flip(b.lower,w);b.lower=std::move(lo);b.upper=std::move(hi);}
    if(n.binary64_enclosure)for(auto& b:*n.binary64_enclosure){auto lo=b.lower;b.lower=-b.upper;b.upper=-lo;}
}
}
namespace {
template<class Out,class Function>Result<Out> public_direction_query(const ExactPhysicalPoint& p,const AnalysisBudget& budget,bool cylindrical,Function&& function){
    AnalysisWork work{budget,{}};const auto before=work.used;AnalysisConsumption raw_cost;
    auto finish=[&](Out out){out.consumption=difference(work.used,before);out.finite_consumption=difference(out.consumption,raw_cost);return success(std::move(out));};
    try{
        if(geometry_internal::stopped(work))return finish(finite_internal::stopped<Out>(work,before));
        std::optional<NumericExecutionScope> numeric;
        if(cylindrical)numeric.emplace();
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);
        auto point=cylindrical?geometry_internal::parse_physical_coordinates(p,ledger.w):geometry_internal::parse_point(p,ledger.w);
        auto result=function(point,work,raw_cost);if(!result)return result;return finish(std::move(*result.value));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<Out>(e);return finish(finite_internal::stopped<Out>(work,before));}
}
}
Result<FaceNormalQuery> finite_reference_normals(const ImplicitFaceRecord& face,const ExactPhysicalPoint& p,NormalQueryRequest r){
    return public_direction_query<FaceNormalQuery>(p,r.budget,cylindrical_face(face.geometry)!=nullptr,[&](const auto& q,auto& work,auto& raw){charge_record(4);return reference_with_work(direction(face),q,r,work,&raw,p.coordinates);});
}
template<class Direction>
Result<OutwardNormalQuery> outward_query(bool cylindrical,Direction direction,int sigma,const ExactPhysicalPoint& p,NormalQueryRequest r){
    return public_direction_query<OutwardNormalQuery>(p,r.budget,cylindrical,[&](const auto& q,auto& work,auto& raw)->Result<OutwardNormalQuery>{
        geometry_internal::Ledger ledger(work);auto& w=ledger.w;w.record(4);
        const auto ref=direction();
        const auto& data=FiniteDirectionAccess::get(ref);
        const auto original_geometry=ref.geometry().original_geometry();
        const auto* ordered=ordered_face(original_geometry);
        const bool fiber_reversed=sigma==-1&&!data.paired&&!data.piecewise&&!data.shared&&ref.kind()==ImplicitDirectionKind::SourceGradient&&
            ordered&&ordered->mother()&&ordered->mother()->owner->coupled_fiber;
        auto result=reference_with_work(ref,q,r,work,&raw,p.coordinates,fiber_reversed?-1:1);
        if(!result)return {std::nullopt,result.diagnostics};
        OutwardNormalQuery out;static_cast<FaceNormalQuery&>(out)=std::move(*result.value);
        if(out.state!=GeometryQueryState::Stopped){support_internal::require(sigma==1||sigma==-1,"FINITE_INCIDENCE_SIGMA","actual +/-1 incidence required");out.sigma=sigma;
            if(sigma<0&&!fiber_reversed){
                for(auto& n:out.normals){for(auto& s:n.normal.exact_ray)s=flip(s,w);reverse_normal(n.normal,w);}
                for(auto& n:out.finite_normals){if(n.normal.exact_ray)for(auto& s:*n.normal.exact_ray)s=flip(s,w);reverse_normal(n.normal,w);}
            }
        }return success(std::move(out));
    });
}

template<class Face>
Result<OutwardNormalQuery> outward_normals(const Face& face,int sigma,const ExactPhysicalPoint& p,NormalQueryRequest r){
    return outward_query(cylindrical_face(face.geometry)!=nullptr,[&]{return direction(face);},sigma,p,std::move(r));
}

Result<FiniteDirectionBindings> finite_direction_bindings_with_work(const FiniteFaceDirectionRef& face,AnalysisWork& work){
    try{return bindings_with_work(face,work);}
    catch(const Failure& e){return failure<FiniteDirectionBindings>(e);}
}
Result<OutwardNormalQuery> finite_outward_normals(const FiniteFaceDirectionRef& ref,int sigma,
    const ExactPhysicalPoint& p,NormalQueryRequest r){
    return outward_query(cylindrical_face(ref.geometry().original_geometry())!=nullptr,[&]{return ref;},sigma,p,std::move(r));
}

Result<OutwardNormalQuery> finite_outward_normals(const ImplicitFaceRecord& face,int sigma,const ExactPhysicalPoint& p,NormalQueryRequest r){
    return outward_normals(face,sigma,p,std::move(r));
}
}
namespace algoplasma::geometry::implicit {
FiniteFaceDirectionRef HierarchyFaceRecord::finite_direction()const{return detail::direction(*this);}
Result<OutwardNormalQuery> HierarchyFaceRecord::outward_normals(std::size_t side,const ExactPhysicalPoint& p,NormalQueryRequest r)const{
    if(side>=sides.size()||!sides[side].fragment)
        return {std::nullopt,{{"FINITE_INCIDENCE_SIDE","hierarchy face side needs an actual fragment","hierarchy outward normal"}}};
    return detail::outward_normals(*this,sides[side].sigma,p,std::move(r));
}
FiniteFaceSupportRef FiniteFaceDirectionRef::geometry()const noexcept{return data_->geometry;}
ImplicitDirectionKind FiniteFaceDirectionRef::kind()const noexcept{return data_->kind;}
FaceRole FiniteFaceDirectionRef::role()const noexcept{return data_->role;}
bool FiniteFaceDirectionRef::same_owner(const FiniteFaceDirectionRef& p)const noexcept{return data_->geometry.same_owner(p.data_->geometry);}
std::weak_ptr<const void> FiniteFaceDirectionRef::lifetime()const noexcept{return data_;}
Result<FiniteDirectionBindings> FiniteFaceDirectionRef::bindings(const AnalysisBudget& budget)const{
    detail::AnalysisWork work{budget,{}};
    return detail::finite_direction_bindings_with_work(*this,work);
}
Result<FaceNormalQuery> FiniteFaceDirectionRef::reference_normals(const ExactPhysicalPoint& p,NormalQueryRequest r)const{return detail::public_direction_query<FaceNormalQuery>(p,r.budget,detail::cylindrical_face(geometry().original_geometry())!=nullptr,[&](const auto& q,auto& w,auto& raw){return detail::reference_with_work(*this,q,r,w,&raw,p.coordinates);});}
Result<FiniteFaceDirectionRef> ImplicitTopologySnapshot::finite_direction(ImplicitFaceId id)const{
    auto f=face(id);if(!f)return {std::nullopt,f.diagnostics};return detail::success(detail::direction(**f.value));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 11:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
