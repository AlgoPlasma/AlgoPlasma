// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_geometry_detail.hpp"
#include "planar_chart_point_detail.hpp"
#include "backend_failure_detail.hpp"
namespace algoplasma::geometry::implicit::detail::geometry_internal {
namespace {
bool contains(const std::vector<std::size_t>& v,std::size_t x,Work& w){for(auto i:v){w.comparison();if(i==x)return true;}return false;}
template<class Out>Out stopped_out(AnalysisWork& w,const AnalysisConsumption& before){Out out;out.consumption=difference(w.used,before);if(w.failure)out.diagnostics.push_back(*w.failure);return out;}
bool feature_hit(const PiecewiseFeatureRecord& f,const P3& p,Work& w,bool& boundary){
    bool hit=false;boundary=false;for(const auto& x:f.points){w.node();auto q=derived_point(x,w);w.comparison();if(p==q){hit=true;boundary=true;}}
    for(const auto& s:f.segments){w.node();bool end=false;if(on_segment(p,derived_point(s.source,w),derived_point(s.target,w),w,&end)){hit=true;boundary|=end&&!f.closed;}}return hit;
}
void query_selection(const PiecewiseFaceSupportRef& ref,const P3& p,PiecewiseFaceQuery& out,Work& w){
    const auto& d=PiecewiseGeometryAccess::get(ref);
    const auto& c=*d.owner;
    const auto& scoped=PiecewiseSupportAccess::get(c.support).geometry;
    out.outside_box=support_internal::outside_box(scoped,p,w);
    out.location=FacePointState::Outside;
    if(out.outside_box)return;
    const auto& cells=d.record().cells;
    const auto chart_id=c.support.cells().at(cells.front()).face.chart;
    const auto& plane=scoped.planes.at(scoped.charts.at(chart_id).plane);
    if(support_internal::equation(plane.canonical,p,w)!=0)return;
    const auto projected=support_internal::project(plane,p,w);
    w.location(false);
    std::set<std::size_t> matched_cells;
    for(auto cell:cells){
        w.node();
        const auto address=c.support.cells().at(cell).face;
        if(const auto hit=support_internal::locate_simple_atom(scoped.charts.at(chart_id),chart_id,address.ordinal,projected,w)){
            w.record();
            matched_cells.insert(cell);
            if(out.lowest_atom_dimension<0||hit->dimension<out.lowest_atom_dimension)out.lowest_atom_dimension=hit->dimension;
        }
    }
    if(matched_cells.empty())return;
    const auto& piece=ref.pieces().front();
    PiecewisePieceHit hit;hit.piece=piece.ordinal();hit.relation=SupportRelation::RelativeDomain;
    std::set<std::size_t> features;
    for(const auto& cycle:ref.boundary_cycles())for(const auto& use:cycle.uses){
        w.node();
        const auto index=use.record().feature;
        const auto& feature=c.features.at(index);
        bool end=false;
        if(feature_hit(feature,p,w,end)){
            hit.relation=SupportRelation::ClosureOnly;
            out.boundary=true;
            if(features.insert(index).second){
                w.record(2);
                out.features.push_back(PiecewiseGeometryAccess::feature(d.owner,index));
            }
        }
    }
    for(std::size_t i=0;i<piece.source_facts().size();++i){
        w.node();
        if(!matched_cells.count(piece.source_facts()[i].record().surface_cell))continue;
        w.record();
        hit.source_facts.push_back(i);
    }
    w.record();
    out.pieces.push_back(std::move(hit));
    out.artificial_seam=matched_cells.size()>1&&!out.boundary;
    out.location=out.boundary?FacePointState::Boundary:FacePointState::Interior;
}
}
Result<PiecewiseFaceQuery> face_query_with_work(const PiecewiseFaceSupportRef& ref,const P3& p,AnalysisWork& work){
    const auto before=work.used;if(stopped(work))return success(stopped_out<PiecewiseFaceQuery>(work,before));PiecewiseFaceQuery out;
    try{
        AnalysisScope scope(work);Ledger ledger(work);auto& w=ledger.w;const auto& d=PiecewiseGeometryAccess::get(ref);const auto& c=*d.owner;
        if(d.selection){
            query_selection(ref,p,out,w);
            w.record();out.owner=std::make_shared<const PiecewiseFaceSupportRef>(ref);out.state=GeometryQueryState::Complete;
            out.consumption=difference(work.used,before);
            return success(std::move(out));
        }
        auto query=piecewise_support_query_with_work(c.support,p,work);if(!query){rethrow_numeric_environment_failure(query.diagnostics);fail("GEOMETRY_QUERY_INCOMPLETE","cached finite support query failed","piecewise face");}if(!query.value->complete){out.diagnostics=query.value->diagnostics;out.consumption=difference(work.used,before);return success(std::move(out));}const auto& q=*query.value;out.outside_box=q.outside_box;
        // Dimension belongs to THIS selected logical face's finite atoms. An
        // admitted artificial seam may be 0/1 without being its outer boundary;
        // another face's hit or an auxiliary owner-atlas hit is never admitted.
        const auto& selected_cells=d.record().cells;
        for(const auto& hit:q.finite_hits){w.node();bool admitted=false;int dimension=-1;
            if(hit.kind==FiniteHitKind::SurfaceCell){admitted=contains(selected_cells,hit.ordinal,w);dimension=2;}
            else{const auto& cells=hit.kind==FiniteHitKind::Edge?c.support.edges().at(hit.ordinal).incident_surface_cells:c.support.vertices().at(hit.ordinal).incident_surface_cells;for(auto ci:cells){w.node();if(contains(selected_cells,ci,w)){admitted=true;break;}}dimension=hit.kind==FiniteHitKind::Edge?1:0;}
            if(admitted&&(out.lowest_atom_dimension<0||dimension<out.lowest_atom_dimension))out.lowest_atom_dimension=dimension;
        }
        std::size_t domains=0;
        for(const auto& piece:d.pieces){w.node();const auto& pd=PiecewiseGeometryAccess::get(piece);const auto& pr=pd.record();PiecewisePieceHit hit;hit.piece=piece.ordinal();bool found=false;
            for(auto ci:pr.cells){w.node();if(contains(q.interface_cells,ci,w)||contains(q.box_cells,ci,w)){found=true;++domains;for(const auto& f:q.finite_hits){w.node();if(f.kind==FiniteHitKind::SurfaceCell&&f.ordinal==ci&&f.relation==FiniteRelation::RelativeDomain)hit.relation=SupportRelation::RelativeDomain;}}}
            if(!found)continue;
            // Membership in the merged relative domain uses its COMPLETE true
            // boundary, not the boundary of an individual proof subcell.
            hit.relation=SupportRelation::RelativeDomain;
            for(const auto& cy:piece.boundary_cycles())for(const auto& use:cy.uses){bool end=false;if(feature_hit(c.features.at(use.record().feature),p,w,end))hit.relation=SupportRelation::ClosureOnly;}
            for(const auto& use:piece.isolated_boundary_points()){bool end=false;if(feature_hit(c.features.at(use.occurrence.record().feature),p,w,end))hit.relation=SupportRelation::ClosureOnly;}
            for(std::size_t i=0;i<pd.facts.size();++i){w.node();auto ci=pd.facts[i].record().surface_cell;if(contains(q.interface_cells,ci,w)||contains(q.box_cells,ci,w)){w.record();hit.source_facts.push_back(i);}}w.record();out.pieces.push_back(std::move(hit));
        }
        std::set<std::size_t> features;
        auto add=[&](std::size_t fi,bool interior){w.node();bool boundary=false;if(feature_hit(c.features.at(fi),p,w,boundary)){if(!features.count(fi)){w.record(2);features.insert(fi);out.features.push_back(PiecewiseGeometryAccess::feature(d.owner,fi));}if(interior)out.crease=true;else out.boundary=true;}};
        for(const auto& cy:ref.boundary_cycles())for(const auto& use:cy.uses)add(use.record().feature,false);
        for(const auto& x:ref.isolated_boundary_points())add(x.occurrence.record().feature,false);
        for(const auto& f:ref.internal_features())add(f.ordinal(),true);
        out.artificial_seam=domains>1&&!out.boundary&&!out.crease;
        out.location=out.pieces.empty()?FacePointState::Outside:out.boundary?FacePointState::Boundary:FacePointState::Interior;
        if(out.pieces.empty())out.lowest_atom_dimension=-1;
        w.record();out.owner=std::make_shared<const PiecewiseFaceSupportRef>(ref);out.state=GeometryQueryState::Complete;
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=stopped_out<PiecewiseFaceQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<PiecewiseVolumeQuery> volume_query_with_work(const PiecewiseVolumeSupportRef& ref,const P3& p,AnalysisWork& work){
    const auto before=work.used;PiecewiseVolumeQuery out;if(stopped(work)){if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
    try{AnalysisScope scope(work);Ledger ledger(work);auto& w=ledger.w;const auto& d=PiecewiseGeometryAccess::get(ref);auto q=piecewise_component_query_with_work(d.component,w.codec(p),work);out.state=static_cast<PiecewiseVolumePointState>(q.state==PiecewiseComponentPointState::Interior?0:q.state==PiecewiseComponentPointState::Boundary?1:q.state==PiecewiseComponentPointState::Outside?2:3);out.outside_box=q.outside_box;out.diagnostics=std::move(q.diagnostics);}
    catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out.diagnostics.push_back(*work.failure);}out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<PiecewiseFeatureQuery> feature_query_with_work(const PiecewiseFeatureRef& ref,const P3& p,AnalysisWork& work){
    const auto before=work.used;if(stopped(work))return success(stopped_out<PiecewiseFeatureQuery>(work,before));PiecewiseFeatureQuery out;
    try{AnalysisScope scope(work);Ledger ledger(work);auto& w=ledger.w;const auto& f=ref.record();
        for(std::size_t i=0;i<f.segments.size();++i){w.node();const auto& s=f.segments[i];bool endpoint=false;if(on_segment(p,derived_point(s.source,w),derived_point(s.target,w),w,&endpoint)){w.record();out.segments.push_back(i);out.hit=true;}}
        for(std::size_t i=0;i<f.points.size();++i){w.node();auto q=derived_point(f.points[i],w);w.comparison();if(p==q){w.record();out.point_occurrences.push_back(i);out.hit=true;out.boundary=f.dimension==1&&!f.closed;}}
        if(out.hit){out.position.exact=point(p,w);out.position.target_reached=true;}out.state=GeometryQueryState::Complete;
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=stopped_out<PiecewiseFeatureQuery>(work,before);}out.consumption=difference(work.used,before);return success(std::move(out));
}
template<class Out,class Point,class Function>Result<Out> public_point_query(const Point& p,const AnalysisBudget& budget,Function&& f){
    AnalysisWork work{budget,{}};const auto before=work.used;
    try{if(stopped(work))return success(stopped_out<Out>(work,before));AnalysisScope scope(work);Ledger ledger(work);auto q=parse_point(p,ledger.w);auto out=f(q,work);if(out)out.value->consumption=difference(work.used,before);return out;}
    catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){if(!work.failure)return failure<Out>(e);auto out=stopped_out<Out>(work,before);return success(std::move(out));}
}
} // namespace algoplasma::geometry::implicit::detail::geometry_internal
namespace algoplasma::geometry::implicit {
Result<PiecewiseFaceQuery> PiecewiseFaceSupportRef::query(const PhysicalPoint& p,const AnalysisBudget& b)const{return detail::geometry_internal::public_point_query<PiecewiseFaceQuery>(p,b,[&](const auto& q,auto& w){return detail::geometry_internal::face_query_with_work(*this,q,w);});}
Result<PiecewiseFaceQuery> PiecewiseFaceSupportRef::query(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{return detail::geometry_internal::public_point_query<PiecewiseFaceQuery>(p,b,[&](const auto& q,auto& w){return detail::geometry_internal::face_query_with_work(*this,q,w);});}
Result<PiecewiseVolumeQuery> PiecewiseVolumeSupportRef::query(const PhysicalPoint& p,const AnalysisBudget& b)const{return detail::geometry_internal::public_point_query<PiecewiseVolumeQuery>(p,b,[&](const auto& q,auto& w){return detail::geometry_internal::volume_query_with_work(*this,q,w);});}
Result<PiecewiseVolumeQuery> PiecewiseVolumeSupportRef::query(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{return detail::geometry_internal::public_point_query<PiecewiseVolumeQuery>(p,b,[&](const auto& q,auto& w){return detail::geometry_internal::volume_query_with_work(*this,q,w);});}
Result<PiecewiseFeatureQuery> PiecewiseFeatureRef::query(const PhysicalPoint& p,const AnalysisBudget& b)const{return detail::geometry_internal::public_point_query<PiecewiseFeatureQuery>(p,b,[&](const auto& q,auto& w){return detail::geometry_internal::feature_query_with_work(*this,q,w);});}
Result<PiecewiseFeatureQuery> PiecewiseFeatureRef::query(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{return detail::geometry_internal::public_point_query<PiecewiseFeatureQuery>(p,b,[&](const auto& q,auto& w){return detail::geometry_internal::feature_query_with_work(*this,q,w);});}
Result<GeometryPosition> PiecewiseFeatureRef::position(std::size_t segment,const std::string& parameter,const AnalysisBudget& budget)const{
    detail::AnalysisWork work{budget,{}};
    try{if(detail::geometry_internal::stopped(work))return {std::nullopt,{*work.failure}};detail::AnalysisScope scope(work);detail::geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& r=record();if(segment>=r.segments.size())detail::support_internal::reject("GEOMETRY_SEGMENT_RANGE","actual complete segment index required");auto t=w.parse(parameter);if(t<0||t>1)detail::support_internal::reject("GEOMETRY_PARAMETER_RANGE","segment parameter must be in [0,1]");auto a=detail::geometry_internal::derived_point(r.segments[segment].source,w),b=detail::geometry_internal::derived_point(r.segments[segment].target,w);detail::geometry_internal::P3 q;for(unsigned i=0;i<3;++i)q[i]=w.add(a[i],w.mul(t,w.add(b[i],-a[i])));GeometryPosition out;out.exact=detail::geometry_internal::point(q,w);out.target_reached=true;return detail::success(std::move(out));}
    catch(const detail::support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const detail::Failure& e){return detail::failure<GeometryPosition>(e);}
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
