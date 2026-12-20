// SPDX-License-Identifier: GPL-3.0-only
#include "shared_geometry_detail.hpp"
#include "backend_failure_detail.hpp"
namespace algoplasma::geometry::implicit::detail::shared_geometry_internal {
Result<PublicSharedFaceQuery> query_with_work(const SharedFaceSupportRef& ref,const P3& p,AnalysisWork& work){
    auto before=work.used;PublicSharedFaceQuery out;if(geometry_internal::stopped(work)){out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& d=SharedGeometryAccess::get(ref);const auto& raw=d.owner->support;
        auto q=shared_face_query_with_work(raw.group(d.group),geometry_internal::point(p,w),work);if(!q)shared_internal::dependency(q.diagnostics);if(q.value->state!=SharedFaceState::Complete){out.diagnostics=q.value->diagnostics;out.consumption=difference(work.used,before);return success(std::move(out));}
        out.outside_rectangle=q.value->outside_rectangle;out.boundary=q.value->boundary;out.lowest_atom_dimension=q.value->atom_dimension;
        w.record(q.value->atoms.size()+q.value->edges.size()+q.value->vertices.size());
        for(auto pi:q.value->atoms){SharedPieceHit hit;hit.piece=pi;auto ci=raw.atoms()[pi].certificate;w.record(d.owner->facts[ci].size());for(std::size_t si=0;si<d.owner->facts[ci].size();++si)hit.source_facts.push_back(si);out.pieces.push_back(std::move(hit));}
        for(auto e:q.value->edges){out.overlay_halfedges.push_back(raw.edges().at(e).overlay_ordinal);}
        for(auto v:q.value->vertices)out.overlay_vertices.push_back(raw.vertices().at(v).overlay_ordinal);
        out.artificial_seam=!out.pieces.empty()&&!out.boundary&&out.lowest_atom_dimension<2;out.location=out.pieces.empty()?FacePointState::Outside:out.boundary?FacePointState::Boundary:FacePointState::Interior;w.record();out.owner=std::make_shared<const SharedFaceSupportRef>(ref);out.state=GeometryQueryState::Complete;
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=PublicSharedFaceQuery{};out.diagnostics.push_back(*work.failure);}out.consumption=difference(work.used,before);return success(std::move(out));
}
} // namespace algoplasma::geometry::implicit::detail::shared_geometry_internal
namespace algoplasma::geometry::implicit {
Result<SharedFaceQuery> SharedFaceSupportRef::query(const PhysicalPoint& p,const AnalysisBudget& b)const{return detail::shared_geometry_internal::public_query<SharedFaceQuery>(p,b,[&](const auto& q,auto& w){return detail::shared_geometry_internal::query_with_work(*this,q,w);});}
Result<SharedFaceQuery> SharedFaceSupportRef::query(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{return detail::shared_geometry_internal::public_query<SharedFaceQuery>(p,b,[&](const auto& q,auto& w){return detail::shared_geometry_internal::query_with_work(*this,q,w);});}
} // namespace algoplasma::geometry::implicit

namespace algoplasma::geometry::implicit::detail::shared_geometry_internal {
Result<SharedOriginalNormalQuery> normals_with_work(const SharedFaceSupportRef& ref,const P3& p,const NormalQueryRequest& request,AnalysisWork& work){
    const auto before=work.used;SharedOriginalNormalQuery out;if(geometry_internal::stopped(work)){out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;geometry_internal::validate_normal_request(request,w);auto query=query_with_work(ref,p,work);if(!query)return {std::nullopt,query.diagnostics};if(query.value->state!=GeometryQueryState::Complete){out.diagnostics=query.value->diagnostics;out.consumption=difference(work.used,before);return success(std::move(out));}out.state=GeometryQueryState::Complete;
        for(const auto& hit:query.value->pieces){const SharedFacePieceRef* piece=nullptr;for(const auto& x:ref.pieces()){w.comparison();if(x.ordinal()==hit.piece)piece=&x;}support_internal::require(piece,"SHARED_NORMAL_OWNER","selected piece absent from complete group");
            for(auto si:hit.source_facts){const auto& fact=piece->source_facts().at(si).record();if(!fact.effective)continue;w.record(fact.source.value.size()+fact.positive_ray_keys.size()+1);SharedOriginalNormal n;n.piece=hit.piece;n.source=si;n.original_source=fact.source;n.differentiability=fact.differentiability;
                for(const auto& ray:fact.positive_ray_keys){P3 g;for(unsigned a=0;a<3;++a)g[a]=w.derived(ray[a]);auto normal=geometry_internal::normalize(g,request,w);if(!normal.target_reached)out.state=GeometryQueryState::Unresolved;n.normals.push_back(std::move(normal));}w.record();out.pieces.push_back(std::move(n));}
        }w.record();out.owner=std::make_shared<const SharedFaceSupportRef>(ref);
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=SharedOriginalNormalQuery{};out.diagnostics.push_back(*work.failure);}out.consumption=difference(work.used,before);return success(std::move(out));
}
} // namespace algoplasma::geometry::implicit::detail::shared_geometry_internal
namespace algoplasma::geometry::implicit {
Result<SharedOriginalNormalQuery> SharedFaceSupportRef::effective_normals(const ExactPhysicalPoint& p,NormalQueryRequest r)const{return detail::shared_geometry_internal::public_query<SharedOriginalNormalQuery>(p,r.budget,[&](const auto& q,auto& w){return detail::shared_geometry_internal::normals_with_work(*this,q,r,w);});}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
