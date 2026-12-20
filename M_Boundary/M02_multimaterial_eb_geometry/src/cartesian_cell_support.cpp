// SPDX-License-Identifier: GPL-3.0-only
#include "cartesian_cell_detail.hpp"
#include "cartesian_strict_owner.hpp"
#include "cartesian_backend_detail.hpp"
#include "regular_cell_section.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
// A stopped caller must be rejected before even classifying its position.
// Zero remaining capacity alone is healthy: outside/pure queries may not use it.
std::optional<Diagnostic> stopped_query(AnalysisWork& work) {
    if(work.failure)return work.failure;
    if(work.shared)try{(void)remaining_resource(work,AnalysisResource::Nodes);}
    catch(const Failure& error){work.failure=error.diagnostic;return work.failure;}
    return std::nullopt;
}
struct PointPosition {bool outside=false;std::array<bool,3> boundary{};};
PointPosition position(const CellContext& c,const std::array<std::string,3>& point) {
    PointPosition out;for(int a=0;a<3;++a){int lower=compare_parameters(point[a],c.request.lower[a]),upper=compare_parameters(point[a],c.request.upper[a]);out.outside|=lower<0||upper>0;out.boundary[a]=lower==0||upper==0;}return out;
}
bool contains(const std::vector<std::size_t>& list,std::size_t id){return std::find(list.begin(),list.end(),id)!=list.end();}
void append(std::vector<std::size_t>& list,std::size_t id){charge_record();list.push_back(id);}
std::array<std::string,2> projected(const CellContext& c,const std::array<std::string,3>& point){return {point[c.axes[0]],point[c.axes[1]]};}
AreaPointQuery area_point(const PlanarAreaSupport& area,const std::array<std::string,2>& point,AnalysisWork& work) {
    auto result=area_query_with_work(area,point,work);rethrow_numeric_environment_failure(result.diagnostics);if(!result)fail(result.diagnostics.front().code,result.diagnostics.front().message,"cell projection query");
    rethrow_numeric_environment_failure(result.value->diagnostics);
    if(result.value->state==AreaPointState::Unresolved&&work.failure)fail(work.failure->code,work.failure->message,"cell projection query");
    if(result.value->state==AreaPointState::Unresolved)fail("CELL_PROJECTION_QUERY_UNRESOLVED","complete target projection membership could not be established","cell query");
    return std::move(*result.value);
}
bool side_closure(Sign side,Sign sign){return sign==Sign::Zero||side==sign;}
}
Result<CellPointQuery> cell_query_with_work(const CellContext& c,const std::array<std::string,3>& point,AnalysisWork& work) {
    if(auto stopped=stopped_query(work)){
        CellPointQuery out;out.diagnostics.push_back(*stopped);return success(std::move(out));
    }
    try {
        auto pos=position(c,point);auto before=work.used;AnalysisScope scope(work);CellPointQuery out;
        try {
            if(pos.outside)out.state=CellPointState::Outside;
            else {
                if(c.completeness!=LineCompleteness::Complete)fail("CELL_QUERY_PARTIAL","cell partition is incomplete","cell query");
                bool boundary=std::any_of(pos.boundary.begin(),pos.boundary.end(),[](bool x){return x;});
                if(c.route==CellRoute::Pure) {
                    out.sign=c.regions.front().sign;append(boundary?out.boundary_regions:out.interior_regions,0);out.state=boundary?CellPointState::Boundary:CellPointState::Interior;
                } else {
                    out.sign=cell_sign(c,point,work);if(out.sign==Sign::Unresolved)fail("CELL_POINT_SIGN_UNRESOLVED","original source point sign/zero was not reliably proved","cell query");
                    auto parameter=projected(c,point);
                    if(auto owner=unique_strict_region(c,out.sign)){
                        append(boundary?out.boundary_regions:out.interior_regions,*owner);
                    }else for(std::size_t i=0;i<c.regions.size();++i)if(side_closure(c.regions[i].sign,out.sign)) {
                        auto q=area_point(*c.regions[i].area,parameter,work);if(q.state==AreaPointState::Outside)continue;
                        if(!boundary&&q.state==AreaPointState::Interior&&out.sign==c.regions[i].sign)append(out.interior_regions,i);else append(out.boundary_regions,i);
                    }
                    if(out.sign==Sign::Zero)for(std::size_t i=0;i<c.surfaces.size();++i) {
                        auto q=area_point(c.surfaces[i].area,parameter,work);if(q.state==AreaPointState::Interior)append(out.interior_surfaces,i);else if(q.state==AreaPointState::Boundary)append(out.boundary_surfaces,i);
                    }
                    if(out.interior_regions.empty()&&out.boundary_regions.empty())fail("CELL_POINT_COVERAGE","closed-cell point lacks a proved volume closure owner","cell query");
                    if(out.interior_regions.size()>1)fail("CELL_POINT_OVERLAP","strict cell point belongs to multiple volume interiors","cell query");
                    out.state=!boundary&&out.sign!=Sign::Zero?CellPointState::Interior:CellPointState::Boundary;
                }
            }
        }catch(const Failure& e){out.state=CellPointState::Unresolved;out.interior_regions.clear();out.boundary_regions.clear();out.interior_surfaces.clear();out.boundary_surfaces.clear();out.diagnostics.push_back(e.diagnostic);}
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){return failure<CellPointQuery>(e);}
}
namespace {
Result<CellSupportQuery> support_query(const CellContext& c,std::size_t id,bool surface,const std::array<std::string,3>& point,AnalysisWork& work) {
    if(auto stopped=stopped_query(work)){
        CellSupportQuery out;out.diagnostics.push_back(*stopped);return success(std::move(out));
    }
    try {
        auto before=work.used;AnalysisScope scope(work);CellSupportQuery out;
        try {
            auto aggregate=cell_query_with_work(c,point,work);rethrow_numeric_environment_failure(aggregate.diagnostics);if(!aggregate)fail(aggregate.diagnostics.front().code,aggregate.diagnostics.front().message,"cell support query");
            rethrow_numeric_environment_failure(aggregate.value->diagnostics);
            auto& q=*aggregate.value;out.sign=q.sign;out.diagnostics=std::move(q.diagnostics);
            if(q.state==CellPointState::Unresolved){out.consumption=difference(work.used,before);return success(std::move(out));}
            cartesian_propagate_failure(work,out.diagnostics);
            charge_record(q.interior_regions.size()+q.boundary_regions.size()+q.interior_surfaces.size()+q.boundary_surfaces.size());
            out.region_closures=q.interior_regions;out.region_closures.insert(out.region_closures.end(),q.boundary_regions.begin(),q.boundary_regions.end());out.surface_closures=q.interior_surfaces;out.surface_closures.insert(out.surface_closures.end(),q.boundary_surfaces.begin(),q.boundary_surfaces.end());
            if(contains(surface?q.interior_surfaces:q.interior_regions,id)){out.state=CellPointState::Interior;out.dimension=surface?2:3;}
            else if(contains(surface?q.boundary_surfaces:q.boundary_regions,id)) {
                out.state=CellPointState::Boundary;
                if(c.route==CellRoute::Pure){auto pos=position(c,point);out.dimension=3-static_cast<int>(std::count(pos.boundary.begin(),pos.boundary.end(),true));}
                else {
                    auto area=area_point(surface?c.surfaces[id].area:*c.regions[id].area,projected(c,point),work);
                    out.dimension=area.dimension;
                    if(!surface&&out.sign!=Sign::Zero){auto pos=position(c,point);out.dimension+=pos.boundary[c.monotone->axis]?0:1;}
                }
            } else out.state=CellPointState::Outside;
        }catch(const Failure& e){out.state=CellPointState::Unresolved;out.dimension=-1;out.region_closures.clear();out.surface_closures.clear();out.diagnostics.push_back(e.diagnostic);}
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){return failure<CellSupportQuery>(e);}
}
}
Result<CellSupportQuery> volume_query_with_work(const VolumeSupport& support,const std::array<std::string,3>& point,AnalysisWork& work){return support_query(*CellAccess::owned(support),support.id(),false,point,work);}
Result<CellSupportQuery> surface_query_with_work(const RootSurfaceSupport& support,const std::array<std::string,3>& point,AnalysisWork& work){return support_query(*CellAccess::owned(support),support.id(),true,point,work);}
Result<CellRootLocation> cell_locate_with_work(const RootSurfaceSupport& support,const std::array<std::string,2>& point,const std::string& width,AnalysisWork& work) {
    try {
        for(const auto& p:point)original_rational(p,4096);
        auto c=CellAccess::owned(support);auto before=work.used;AnalysisScope scope(work);CellRootLocation out;out.surface=support.id();out.source=c->request.source;
        try {
            if(c->completeness!=LineCompleteness::Complete)fail("CELL_ROOT_PARTIAL","root surface context is incomplete","cell root");
            auto area=area_point(c->surfaces[support.id()].area,point,work);
            if(area.state==AreaPointState::Outside)out.state=CellRootState::OutsideTrim;
            else {
                out.parameter_boundary=area.state==AreaPointState::Boundary;
                auto axis=c->monotone->axis;out.binding.axis=axis;out.binding.lower=c->request.lower[axis];out.binding.upper=c->request.upper[axis];for(int a=0;a<2;++a)out.binding.fixed[c->axes[a]]=point[a];
                const auto minimum_end=c->monotone->increasing?0:1,maximum_end=1-minimum_end;
                std::array<Sign,2> physical{Sign::Unresolved,Sign::Unresolved};
                if(c->ordinary)physical=regular_cell_endpoint_signs_with_work(*c->ordinary,point,work);
                else {
                    AreaBackend backend;
                    switch(c->route){case CellRoute::MonotoneProduct:backend=AreaBackend::Product;break;case CellRoute::MonotoneAffine:backend=AreaBackend::Affine;break;case CellRoute::MonotoneAlgebraic:backend=AreaBackend::Algebraic;break;default:fail("CELL_ROOT_BACKEND","root surface requires an accepted endpoint backend","cell root");}
                    auto evidence=with_cartesian_backend(*c,backend,[&](const auto& partition){return cartesian_query(partition,point,work);});
                    rethrow_numeric_environment_failure(evidence.diagnostics);
                    if(evidence.state==StratifiedPointState::Unresolved&&work.failure)fail(work.failure->code,work.failure->message,"cell root");
                    if(evidence.state==StratifiedPointState::Unresolved)fail("CELL_ROOT_ENDPOINTS","cannot read complete original endpoint evidence","cell root");
                    for(const auto& s:evidence.signs){if(s.trace==TraceKey{"cell_min"})physical[minimum_end]=s.sign;if(s.trace==TraceKey{"cell_max"})physical[maximum_end]=s.sign;}
                }
                const auto minimum=physical[minimum_end],maximum=physical[maximum_end];
                if((minimum!=Sign::Negative&&minimum!=Sign::Zero)||(maximum!=Sign::Positive&&maximum!=Sign::Zero)||(minimum==Sign::Zero&&maximum==Sign::Zero))fail("CELL_ROOT_ENDPOINT_INVARIANT","D closure does not have the certified ordered endpoint signs","cell root");
                // Projection and endpoint evidence belong to their own analyses;
                // the fiber's child allowance starts before its root construction.
                const auto fiber_evaluation_start=work.used.evaluations;
                out.root=cell_root(*c,out.binding,physical[0],physical[1],work);
                const auto& scope=out.root->uniqueness_scope();out.location=RootLocation{scope.enclosure,scope.lower,scope.upper,false,0,0,{}};
                auto allowance=root_location_allowance(*out.root,fiber_evaluation_start,work);
                auto location=out.root->locate(width,allowance.steps);
                rethrow_numeric_environment_failure(location.diagnostics);
                if(!location)fail(location.diagnostics.front().code,location.diagnostics.front().message,"cell root location");
                out.location=std::move(*location.value);out.diagnostics=out.location->diagnostics;
                if(!out.location->target_reached) {
                    if(allowance.line_evaluation_limited)out.diagnostics.push_back({"LINE_EVALUATION_BUDGET","remaining fiber evaluation allowance cannot support the requested general-root refinement","cell root"});
                    if(allowance.parent_evaluation_limited)out.diagnostics.push_back({"ANALYSIS_EVALUATION_BUDGET","remaining parent evaluation allowance cannot support the requested general-root refinement","cell root"});
                }
                if(out.location->target_reached)out.state=out.parameter_boundary?CellRootState::BoundaryParameter:CellRootState::InteriorRoot;
            }
        }catch(const Failure& e){out.state=CellRootState::Unresolved;out.diagnostics.push_back(e.diagnostic);}
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){return failure<CellRootLocation>(e);}
}
Result<CellGradient> cell_gradient_with_work(const RootSurfaceSupport& support,const std::array<std::string,3>& point,AnalysisWork& work) {
    try {
        auto c=CellAccess::owned(support);if(position(*c,point).outside)fail("CELL_GRADIENT_SCOPE","gradient point is outside original closed cell","cell gradient");
        auto before=work.used;AnalysisScope scope(work);auto range=cell_range(*c->prepared,c->request.source,point,point);return success(CellGradient{std::move(range),difference(work.used,before)});
    }catch(const Failure& e){return failure<CellGradient>(e);}
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
std::size_t VolumeSupport::id()const noexcept{return id_;}
Sign VolumeSupport::sign()const noexcept{return context_->regions[id_].sign;}
const CellRequest& VolumeSupport::request()const noexcept{return context_->request;}
const PlanarAreaSupport* VolumeSupport::projection()const noexcept{return context_->regions[id_].area?&*context_->regions[id_].area:nullptr;}
Result<CellSupportQuery> VolumeSupport::query(const std::array<std::string,3>& p,const AnalysisBudget& b)const{detail::AnalysisWork work{b,{}};return detail::volume_query_with_work(*this,p,work);}
std::size_t RootSurfaceSupport::id()const noexcept{return id_;}
const CellRequest& RootSurfaceSupport::request()const noexcept{return context_->request;}
const PlanarAreaSupport& RootSurfaceSupport::projection()const noexcept{return context_->surfaces[id_].area;}
const std::vector<AreaBoundaryRef>& RootSurfaceSupport::projection_boundary()const noexcept{return projection().boundary();}
const SourceId& RootSurfaceSupport::gradient_source()const noexcept{return context_->request.source;}
Result<CellSupportQuery> RootSurfaceSupport::query(const std::array<std::string,3>& p,const AnalysisBudget& b)const{detail::AnalysisWork work{b,{}};return detail::surface_query_with_work(*this,p,work);}
Result<CellRootLocation> RootSurfaceSupport::locate(const std::array<std::string,2>& p,const std::string& width,const AnalysisBudget& b)const{detail::AnalysisWork work{b,{}};return detail::cell_locate_with_work(*this,p,width,work);}
Result<CellGradient> RootSurfaceSupport::gradient(const std::array<std::string,3>& p,const AnalysisBudget& b)const{detail::AnalysisWork work{b,{}};return detail::cell_gradient_with_work(*this,p,work);}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 15:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)
