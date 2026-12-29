// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_preparation_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
ScalarAnalysisRef BoundaryBuilder::adopt(const LinePartition& p){
    if(p.completeness()!=LineCompleteness::Complete)fail("BOUNDARY_SCALAR_PARTIAL","required original scalar analysis is incomplete","scalar registry");
    auto key=scalar_address(p.request(),request().maximum_address_characters,request().maximum_coordinate_bits);auto found=scalar_cache.find(key);
    if(found!=scalar_cache.end()){record_cache_hit(work);return out.analyses[found->second];}
    if(out.analyses.size()>=request().maximum_analyses)fail("BOUNDARY_ANALYSIS_BUDGET","scalar registry exceeds its record quota","scalar registry");
    std::array<std::string,3> fixed;for(int a=0;a<3;++a)if(a!=p.request().binding.axis)fixed[a]=text(original_rational(p.request().binding.fixed[a],request().maximum_coordinate_bits));
    charge_record(3);auto data=std::make_shared<const ScalarAnalysisData>(ScalarAnalysisData{{out.input->identity,request().faces.geometry_version,key},p,std::move(fixed),text(original_rational(p.request().binding.lower,request().maximum_coordinate_bits)),text(original_rational(p.request().binding.upper,request().maximum_coordinate_bits))});auto ref=BoundaryAccess::analysis(std::move(data));scalar_cache.emplace(std::move(key),out.analyses.size());out.analyses.push_back(ref);return ref;
}
ScalarRootRef BoundaryBuilder::root(const ScalarAnalysisRef& analysis,std::size_t ordinal){
    const auto& p=analysis.partition();if(p.completeness()!=LineCompleteness::Complete||ordinal>=p.roots().size()||p.roots()[ordinal].id!=ordinal||!p.roots()[ordinal].support.uniqueness_scope().certified)fail("BOUNDARY_ROOT_IDENTITY","root requires an actual complete analysis, valid original ordinal and certified source scope","scalar registry");
    const auto& scope=p.roots()[ordinal].support.uniqueness_scope();if(affine_coordinate(scope.lower,request().maximum_coordinate_bits)>affine_coordinate(scope.upper,request().maximum_coordinate_bits))fail("BOUNDARY_ROOT_SCOPE","certified root scope has reversed exact bounds","scalar registry");
    for(const auto& source:p.roots()[ordinal].sources)if(std::find(scope.sources.begin(),scope.sources.end(),source.source)==scope.sources.end())fail("BOUNDARY_ROOT_SCOPE","root scope does not certify its original source contribution","scalar registry");
    return BoundaryAccess::root(BoundaryAccess::owned(analysis),ordinal);
}
BoundaryCoordinate BoundaryBuilder::rational(const std::string& token){return BoundaryAccess::rational(text(affine_coordinate(token,request().maximum_coordinate_bits)));}
BoundaryCoordinate BoundaryBuilder::coordinate(const ScalarRootRef& ref){
    auto analysis=ref.analysis();const auto& r=analysis.partition().roots()[ref.ordinal()];if(r.request_lower)return rational(original_coordinate(ref.analysis().binding().lower));if(r.request_upper)return rational(original_coordinate(ref.analysis().binding().upper));return BoundaryAccess::coordinate(ref);
}
BoundaryCoordinate BoundaryBuilder::endpoint(const ScalarAnalysisRef& a,EndpointRef ref){if(ref.kind!=EndpointKind::Root)return rational(original_coordinate(ref.kind==EndpointKind::RequestLower?a.binding().lower:a.binding().upper));return coordinate(root(a,ref.root));}
BoundaryCoordinate BoundaryBuilder::overlay_endpoint(const TraceOverlay& overlay,EndpointRef ref,const std::string& lower,const std::string& upper,BoundaryPointEvidence* evidence,const ProductPartition* product,int axis){
    if(ref.kind!=EndpointKind::Root)return rational(original_coordinate(ref.kind==EndpointKind::RequestLower?lower:upper));
    const auto& event=overlay.roots().at(ref.root);if(event.roots.empty())fail("BOUNDARY_OVERLAY_ROOT","overlay root event has no original scalar root address","scalar registry");
    const auto& original=event.roots.front();const TraceEntry* entry=nullptr;for(const auto& t:overlay.traces())if(t.spec.key==original.trace){entry=&t;break;}if(!entry)fail("BOUNDARY_OVERLAY_TRACE","original root trace is not owned by overlay","scalar registry");
    auto analysis=adopt(overlay.analyses().at(entry->analysis));auto root_ref=root(analysis,original.root.id);
    if(evidence){charge_record();evidence->roots.push_back(root_ref);}
    if(product&&evidence){
        std::optional<std::size_t> plane;for(std::size_t i=0;i<product->planes().size();++i)if(product->planes()[i].fibers[axis]&&*product->planes()[i].fibers[axis]==original.trace){plane=i;break;}
        if(!plane)fail("BOUNDARY_PRODUCT_FIBER","factor coordinate has no actual plane/fiber back-link","product transport");
        const auto& p=product->planes()[*plane];const auto& a=product->analyses().at(p.analysis);
        if(!a.witness||!a.fibers[axis]||(a.witness->sign!=Sign::Negative&&a.witness->sign!=Sign::Positive)||!same_coordinate(a.fixed,p.spec.fixed))fail("BOUNDARY_PRODUCT_WITNESS","transport requires accepted separation and nonzero original witness","product transport");
        if(a.route!=ProductRoute::SingleAxis&&a.route!=ProductRoute::Separated)fail("BOUNDARY_PRODUCT_ROUTE","factor coordinate lacks accepted separated-axis evidence","product transport");
        const auto& rectangle=product->request();
        const int active=rectangle.axes[axis],other=rectangle.axes[1-axis],normal=3-active-other;
        const auto& binding=analysis.binding();
        if(!(a.source==p.spec.source)||analysis.sources().size()!=1||!(analysis.sources().front()==p.spec.source)||
           binding.axis!=active||!same_coordinate(binding.fixed[normal],p.spec.fixed)||
           !same_coordinate(binding.fixed[other],a.witness->point[1-axis])||
           !same_coordinate(binding.lower,rectangle.lower[axis])||!same_coordinate(binding.upper,rectangle.upper[axis]))
            fail("BOUNDARY_PRODUCT_FIBER","actual scalar source and finite fiber must agree with the accepted plane and original witness","product transport");
        charge_record();evidence->transports.push_back({*product,*plane,p.analysis,axis,*a.witness,original.trace,entry->analysis,analysis.binding(),product->request().lower,product->request().upper});
    }
    return coordinate(root_ref);
}
std::array<BoundaryCoordinate,2> BoundaryBuilder::product_point(const ProductPartition& p,std::size_t entity,BoundaryPointEvidence& evidence){
    const auto& support=p.supports().at(entity);if(p.strata().at(entity).dimension!=0)fail("BOUNDARY_PRODUCT_POINT","point coordinate requires an original zero-dimensional product stratum","product point");
    std::array<BoundaryCoordinate,2> out;
    for(int a=0;a<2;++a){const auto& axis=p.axes()[a];const auto& part=axis.parts.at(support.axis_parts[a]);if(part.dimension!=0)fail("BOUNDARY_PRODUCT_POINT","point axis part is not zero-dimensional","product point");if(axis.overlay)out[a]=overlay_endpoint(*axis.overlay,part.lower,p.request().lower[a],p.request().upper[a],&evidence,&p,a);else out[a]=rational(original_coordinate(part.lower.kind==EndpointKind::RequestLower?p.request().lower[a]:p.request().upper[a]));}
    return out;
}
BoundaryPointRef BoundaryBuilder::point(const GeometricFaceRef& f,std::array<BoundaryCoordinate,3> p,BoundaryCarrier carrier,BoundaryPointEvidence evidence){
    point_room();
    charge_record(2);auto ref=BoundaryAccess::point(std::make_shared<const PreparationPointData>(PreparationPointData{{out.points.size()},f,std::move(p),std::move(carrier),std::move(evidence)}));out.points.push_back(ref);return ref;
}
void BoundaryBuilder::atom(PreparationAtomData p){if(out.atoms.size()>=request().maximum_atoms)fail("BOUNDARY_ATOM_BUDGET","original atom records exceed quota before append","atom");p.id={out.atoms.size()};p.original=location.original_boundary.value_or(0);charge_record(2);out.atoms.push_back(BoundaryAccess::atom(std::make_shared<const PreparationAtomData>(std::move(p))));}
void BoundaryBuilder::event(ImportedEdgeEvent p){if(out.events.size()>=request().maximum_events)fail("BOUNDARY_EVENT_BUDGET","imported edge events exceed quota before append","edge event");auto edge=edge_cache.find(edge_address(p.edge));if(edge==edge_cache.end())fail("BOUNDARY_EVENT_EDGE","event must own its actual registered canonical edge analysis","edge event");p.edge_analysis=out.edges.at(edge->second).analysis;p.id={out.events.size()};charge_record(2);out.events.push_back(std::move(p));}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
const ScalarAnalysisKey& ScalarAnalysisRef::key()const noexcept{return data_->key;}const LinePartition& ScalarAnalysisRef::partition()const noexcept{return data_->partition;}const LineBinding& ScalarAnalysisRef::binding()const noexcept{return data_->partition.request().binding;}const std::vector<SourceId>& ScalarAnalysisRef::sources()const noexcept{return data_->partition.request().sources;}const std::array<std::string,3>& ScalarAnalysisRef::exact_fixed()const noexcept{return data_->fixed;}const std::string& ScalarAnalysisRef::exact_lower()const noexcept{return data_->lower;}const std::string& ScalarAnalysisRef::exact_upper()const noexcept{return data_->upper;}
ScalarAnalysisRef ScalarRootRef::analysis()const{return detail::BoundaryAccess::analysis(data_);}std::size_t ScalarRootRef::ordinal()const noexcept{return ordinal_;}const RootSupport& ScalarRootRef::support()const noexcept{return data_->partition.roots()[ordinal_].support;}const std::vector<RootContribution>& ScalarRootRef::sources()const noexcept{return data_->partition.roots()[ordinal_].sources;}
Result<ScalarRootLocation> detail::scalar_root_locate_with_work(const ScalarRootRef& ref,const std::string& width,AnalysisWork& work){
    using namespace detail;const auto before=work.used;ScalarRootLocation out;const auto& s=ref.support().uniqueness_scope();out.location=RootLocation{s.enclosure,s.lower,s.upper,false,0,0,{}};
    try {AnalysisScope scope(work);auto allowance=root_location_allowance(ref.support(),before.evaluations,work);auto location=ref.support().locate(width,allowance.steps);rethrow_numeric_environment_failure(location.diagnostics);if(!location)fail(location.diagnostics.front().code,location.diagnostics.front().message,"boundary root");out.location=std::move(*location.value);out.diagnostics=out.location->diagnostics;if(!out.location->target_reached){if(allowance.line_evaluation_limited)out.diagnostics.push_back({"LINE_EVALUATION_BUDGET","remaining scalar query evaluations cannot support narrow refinement","boundary root"});if(allowance.parent_evaluation_limited)out.diagnostics.push_back({"ANALYSIS_EVALUATION_BUDGET","remaining parent evaluations cannot support narrow refinement","boundary root"});}}
    catch(const Failure& e){out.diagnostics.push_back(e.diagnostic);}out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<ScalarRootLocation> ScalarRootRef::locate(const std::string& width,const AnalysisBudget& budget)const{detail::AnalysisWork work{budget,{}};return detail::scalar_root_locate_with_work(*this,width,work);}

} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
