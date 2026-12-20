// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_mother_geometry.hpp"
#include "signed_factor_plane.hpp"
#include "curved_rim_topology.hpp"
#include "section_sweep_detail.hpp"
#include "coupled_fiber_queries.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
const SourceId& source_id(const MotherGeometryContext& c){
    if(c.adaptive)return c.adaptive->faces.regions.cover().request().faces.source;
    return c.source->preparation().request().faces.source;
}
bool complete_neighborhood(const MotherGeometryContext& c,const MotherP3& p,geometry_internal::Work& w){
    if(c.adaptive){
        const auto& actual=c.adaptive->faces.regions.cover();
        const auto leaves=adaptive_incident_leaves(*c.adaptive,p,w.work);
        for(auto leaf:leaves){
            w.node();const auto& accepted=actual.leaves()[leaf].donor.partition;
            const auto& range=accepted.source_range();
            if(accepted.completeness()!=LineCompleteness::Complete||!range||range->domain!=Domain::Valid||
               range->smoothness!=Smoothness::Smooth||!range->derivative)return false;
        }
        return !leaves.empty();
    }
    std::array<std::array<std::int64_t,2>,3> incident{};
    std::array<std::size_t,3> width{};
    for(int axis=0;axis<3;++axis){
        const auto& edges=c.grid.exact_edges[axis];
        for(std::size_t i=1;i<edges.size();++i){
            w.node();
            if(p[axis]<w.derived(edges[i-1])||p[axis]>w.derived(edges[i]))continue;
            if(width[axis]==2)return false;
            incident[axis][width[axis]++]=c.grid.original.first_cell[axis]+static_cast<std::int64_t>(i-1);
        }
        if(width[axis]==0)return false;
    }
    std::array<bool,8> covered{};
    std::size_t count=0;
    for(const auto& leaf:c.leaves){
        w.node();std::size_t slot=0;bool actual=true;
        for(int axis=0;axis<3;++axis){
            const auto begin=incident[axis].begin(),end=begin+static_cast<std::ptrdiff_t>(width[axis]);
            const auto hit=std::find(begin,end,leaf.cell.index[axis]);
            if(hit==end){actual=false;break;}
            slot=slot*width[axis]+static_cast<std::size_t>(hit-begin);
        }
        if(!actual)continue;
        const auto& range=leaf.partition.source_range();
        if(covered[slot]||leaf.partition.completeness()!=LineCompleteness::Complete||!range||
           range->domain!=Domain::Valid||range->smoothness!=Smoothness::Smooth||!range->derivative)return false;
        covered[slot]=true;++count;
    }
    return count==width[0]*width[1]*width[2];
}
Result<bool> owns_zero_neighborhood(const MotherFaceAddress& address,const MotherP3& p,
                                   geometry_internal::Work& w,AnalysisWork& work,std::vector<Diagnostic>& diagnostics,std::optional<std::size_t> partner){
    const auto& context=*address.owner;
    if(!complete_neighborhood(context,p,w))return success(false);
    mother_require(context.face_parent.size()==context.source_faces.size(),"MOTHER_NEIGHBORHOOD_OWNER",
        "every actual original face must retain its proven parent");
    // Another source zero patch meeting the same point would make this
    // incomplete as a single local face, even when this face has a real hit.
    bool other_hit=false;
    for(std::size_t i=0;i<context.source_faces.size();++i){
        w.node();const auto& face=context.source_faces[i];
        if(!face.cell_root()||context.face_parent[i]==address.face)continue;
        auto q=finite_internal::query_with_work(face.finite_support(),p,work);
        if(!q)return {std::nullopt,q.diagnostics};
        if(q.value->state!=GeometryQueryState::Complete){
            diagnostics=std::move(q.value->diagnostics);
            return success(false);
        }
        if(q.value->location!=FacePointState::Outside){
            if(!partner||context.face_parent[i]!=*partner||q.value->location!=FacePointState::Boundary)return success(false);
            other_hit=true;
        }
    }
    return success(other_hit==bool(partner));
}
}
Result<FiniteFaceQuery> mother_face_query(const FiniteFaceSupportRef& support,const MotherFaceAddress& address,const MotherP3& point,AnalysisWork& work){
    if(address.owner->section_sweep)return sweep_face_query(support,address,point,work);
    if(address.owner->coupled_fiber)return fiber_face_query(support,address,point,work);
    if(address.owner->curved_rim)return curved_rim_face_with_work(support,address,point,work);
    const auto before=work.used;FiniteFaceQuery out;
    if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*address.owner;const auto& face=c.faces.at(address.face);
        out.state=GeometryQueryState::Complete;out.location=FacePointState::Outside;out.boundary_provenance=FiniteCapability::Complete;
        bool outside=false;std::vector<int> active;mother_record(work,3);
        for(int a=0;a<3;++a){const auto lo=geometry_internal::decimal_number(c.root.lower[a],w),hi=geometry_internal::decimal_number(c.root.upper[a],w);outside|=point[a]<lo||point[a]>hi;if(point[a]==lo||point[a]==hi)active.push_back(a);}
        if(outside){w.record();out.owner=support;out.outside_scope=true;out.consumption=difference(work.used,before);return success(std::move(out));}
        bool hit=false,unresolved=false,original_boundary=false;
        mother_record(work,face.children.size());
        std::vector<std::pair<std::size_t,SupportRelation>> hits;
        for(std::size_t i=0;i<face.children.size();++i){
            const auto& child=c.source_faces.at(face.children[i]);auto result=finite_internal::query_with_work(child.finite_support(),point,work);
            if(!result){rethrow_numeric_environment_failure(result.diagnostics);return {std::nullopt,result.diagnostics};}const auto& q=*result.value;
            if(q.state==GeometryQueryState::Stopped)return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
            if(q.state!=GeometryQueryState::Complete){unresolved=true;out.diagnostics.insert(out.diagnostics.end(),q.diagnostics.begin(),q.diagnostics.end());}
            else if(q.location&&q.location!=FacePointState::Outside){
                hit=true;
                const auto relation=q.location==FacePointState::Boundary?SupportRelation::ClosureOnly:SupportRelation::RelativeDomain;
                hits.push_back({i,relation});original_boundary|=q.boundary;
                if(out.lowest_atom_dimension<0||q.lowest_atom_dimension<out.lowest_atom_dimension)out.lowest_atom_dimension=q.lowest_atom_dimension;
            }
        }
        if(unresolved){out.state=GeometryQueryState::Unresolved;out.location.reset();}
        else if(hit){
            bool tangent=false;
            if(face.source_zero&&original_boundary){
                std::optional<std::size_t> partner;
                // A shared wall bank must be certified by the publisher and
                // actually hit at this point, including each real endpoint.
                if(c.bank_index&&!active.empty()){
                    w.node();
                    const auto& entries=c.bank_index->faces;
                    auto it=entries.find(address.face);
                    if(it!=entries.end())for(const auto& entry:it->second){
                        w.node();
                        if(entry.point!=(active.size()>1))continue;
                        auto q=mother_feature_query({address.owner,entry.feature},point,work);
                        if(!q)return {std::nullopt,q.diagnostics};
                        const auto& result=*q.value;
                        if(result.state==GeometryQueryState::Stopped||geometry_internal::stopped(work))
                            return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
                        if(result.state!=GeometryQueryState::Complete){
                            out.state=GeometryQueryState::Unresolved;
                            out.location.reset();
                            out.diagnostics.insert(out.diagnostics.end(),result.diagnostics.begin(),result.diagnostics.end());
                            out.consumption=difference(work.used,before);
                            return success(std::move(out));
                        }
                        if(!result.hit||(!entry.point&&result.boundary))continue;
                        mother_require(!tangent,"MOTHER_TANGENT_MATE","point has multiple bank certificates on the same face");
                        tangent=true;
                        partner=entry.other;
                    }
                }
                const auto complete=owns_zero_neighborhood(address,point,w,work,out.diagnostics,partner);
                if(!complete){rethrow_numeric_environment_failure(complete.diagnostics);return {std::nullopt,complete.diagnostics};}
                if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
                if(!*complete.value){out.state=GeometryQueryState::Unresolved;out.location.reset();out.diagnostics.push_back({"MOTHER_NEIGHBORHOOD_UNRESOLVED","this face does not have a proved complete original tensor zero neighbourhood","mother finite face"});}
            }
            // At a certified interior grid-face tangency the two free
            // derivatives vanish. Only an exact hit on this finite face's own
            // isolated point replaces the transverse rank test. The original
            // child hit and the complete-neighbourhood check still apply.
            if(!tangent&&c.adaptive&&active.size()==1&&original_boundary&&out.state==GeometryQueryState::Complete){
                for(std::size_t i=0;i<face.finite.isolated.size();++i){
                    w.node();
                    const auto& occurrence=c.occurrences.at(face.finite.isolated[i]);
                    auto point_hit=mother_feature_query({address.owner,occurrence.feature},point,work);
                    if(!point_hit)return {std::nullopt,point_hit.diagnostics};
                    const auto& result=*point_hit.value;
                    if(result.state==GeometryQueryState::Stopped||geometry_internal::stopped(work))
                        return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
                    if(result.state!=GeometryQueryState::Complete){
                        out.state=GeometryQueryState::Unresolved;out.location.reset();
                        out.diagnostics=std::move(point_hit.value->diagnostics);break;
                    }
                    if(!result.hit)continue;
                    mother_require(!tangent&&occurrence.face==address.face,
                        "MOTHER_ISOLATED_POINT","an isolated point belongs to one occurrence on this face");
                    tangent=true;
                    w.record();out.boundary_occurrences.push_back(support.isolated(i));
                    out.lowest_atom_dimension=0;
                }
            }
            if(out.state==GeometryQueryState::Complete&&face.source_zero&&!active.empty()&&!tangent){
                if(active.size()>2){out.state=GeometryQueryState::Unresolved;out.location.reset();out.diagnostics.push_back({"MOTHER_RANK_UNRESOLVED","three active physical planes need additional original rank evidence","mother finite face"});}
                else{
                    bool regular=false;
                    if(c.signed_factor){
                        // Clipping rank here is a property of the proved
                        // closed-box zero set, even at an original domain edge.
                        for(int axis=0;axis<3;++axis)if(std::find(active.begin(),active.end(),axis)==active.end()){
                            regular|=w.derived(c.signed_factor->plane[axis])!=0;
                        }
                    }else{
                        const auto& shape=c.strict_section?c.adaptive->faces.regions.cover().definition():c.definition;
                        auto q=finite_internal::original_point_with_work(shape,source_id(c),point,work);
                        if(!q)return {std::nullopt,q.diagnostics};
                        const auto& original=*q.value;
                        if(original.state==GeometryQueryState::Complete&&original.domain==Domain::Valid&&original.smoothness==Smoothness::Smooth)
                            for(int axis=0;axis<3;++axis)if(std::find(active.begin(),active.end(),axis)==active.end()){
                                if(original.exact_gradient)regular|=w.derived((*original.exact_gradient)[axis])!=0;
                                else if(original.gradient){const auto& derivative=(*original.gradient)[axis];regular|=derivative.lower>0||derivative.upper<0;}
                            }
                    }
                    if(!regular){out.state=GeometryQueryState::Unresolved;out.location.reset();out.diagnostics.push_back({"MOTHER_RANK_UNRESOLVED","physical clipping requires a proved nonzero original free-gradient component at this point","mother finite face"});}
                }
            }
            if(out.state==GeometryQueryState::Complete){
                bool material_boundary=tangent;
                if(!face.source_zero&&original_boundary&&!tangent){
                    bool sign_patch=false;for(const auto& hit:hits)sign_patch|=c.source_faces[face.children[hit.first]].grid_patch()!=nullptr;
                    if(sign_patch&&c.signed_factor)material_boundary=signed_factor_plane_sign(*c.signed_factor,point,w)==Sign::Zero;
                    else if(sign_patch&&c.strict_section)material_boundary=strict_section_sign(*c.strict_section,point,w)==Sign::Zero;
                    else if(sign_patch){
                        auto evaluated=finite_internal::original_point_with_work(c.definition,source_id(c),point,work);if(!evaluated)return {std::nullopt,evaluated.diagnostics};const auto& q=*evaluated.value;
                        const bool valid=q.state==GeometryQueryState::Complete&&q.domain==Domain::Valid;
                        if(valid&&q.exact_value)material_boundary=w.derived(*q.exact_value)==0;
                        else if(valid&&q.value&&q.value->lower==0&&q.value->upper==0)material_boundary=true;
                        else if(valid&&q.value&&(q.value->lower>0||q.value->upper<0))material_boundary=false;
                        else{out.state=GeometryQueryState::Unresolved;out.location.reset();out.diagnostics=q.diagnostics;out.diagnostics.push_back({"MOTHER_SOURCE_BOUNDARY_UNRESOLVED","original sign on a physical planar material boundary is unproved","mother finite face"});}
                    }
                }
                if(out.state==GeometryQueryState::Complete){out.boundary=face.source_zero?!active.empty():active.size()>1||material_boundary;out.location=out.boundary?FacePointState::Boundary:FacePointState::Interior;out.artificial_seam=original_boundary&&!out.boundary;}

            }
        }
        if(out.state==GeometryQueryState::Complete&&out.location&&out.location!=FacePointState::Outside){
            for(const auto& [index,relation]:hits){
                auto piece=support.piece(index);
                w.record(w.sum(1,piece.source_count()));
                FinitePieceHit value{piece,relation,{}};
                for(std::size_t slot=0;slot<piece.source_count();++slot)value.sources.push_back(piece.source(slot));
                out.pieces.push_back(std::move(value));
            }
            if(out.boundary)for(std::size_t cycle=0;cycle<face.finite.cycles.size();++cycle)for(std::size_t use=0;use<face.finite.cycles[cycle].size();++use){
                const auto& occurrence=c.occurrences[face.finite.cycles[cycle][use]];
                auto q=mother_feature_query({address.owner,occurrence.feature},point,work);
                if(!q)return {std::nullopt,q.diagnostics};
                if(q.value->state==GeometryQueryState::Stopped||geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
                if(q.value->state==GeometryQueryState::Unresolved){
                    out.state=GeometryQueryState::Unresolved;
                    if(out.diagnostics.empty())out.diagnostics=std::move(q.value->diagnostics);
                }else if(q.value->hit){w.record();out.boundary_occurrences.push_back(support.cycle_use(cycle,use));}
            }
        }
        w.record();out.owner=support;
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});if(!work.failure)return failure<FiniteFaceQuery>(e);out=finite_internal::stopped<FiniteFaceQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
