// SPDX-License-Identifier: GPL-3.0-only
#include "cartesian_faces_detail.hpp"
#include "single_source_material_quota.hpp"
#include "cartesian_backend_detail.hpp"
#include "regular_cell_section.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
StrictSelector atom(Sign s){return {{{SelectorOp::Atom,{"canonical_face"},s,0,0}},0};}
void require_complete(LineCompleteness complete,const std::vector<Diagnostic>& diagnostics,AnalysisWork& work){
    cartesian_propagate_failure(work,diagnostics);
    if(complete==LineCompleteness::Complete)return;
    if(backend_resource_failure(diagnostics))fail("FACE_ANALYSIS_BUDGET","face analysis exhausted an active quota","face analysis");
    fail("FACE_ANALYSIS_PARTIAL","canonical face analysis remains incomplete","face analysis");
}
void rectangle(FaceContext& c){
    const auto& chart=c.seed.chart;
    // Four literal edge supports and four corner supports. Their owning source
    // proof is the accepted original backend, not a replacement zero function.
    for(int a=0;a<2;++a)for(int upper=0;upper<2;++upper){
        auto edge=static_cast<RectangleEdge>(2*a+upper);auto p=chart.lower;auto q=chart.upper;p[a]=q[a]=upper?chart.upper[a]:chart.lower[a];
        charge_record(4);c.rectangle.push_back({c.rectangle.size(),1,{edge},{lift_face(chart,p),lift_face(chart,q)}});
    }
    for(int i=0;i<2;++i)for(int j=0;j<2;++j){auto p=std::array<std::string,2>{i?chart.upper[0]:chart.lower[0],j?chart.upper[1]:chart.lower[1]};charge_record(4);c.rectangle.push_back({c.rectangle.size(),0,{static_cast<RectangleEdge>(i),static_cast<RectangleEdge>(2+j)},{lift_face(chart,p)}});}
}
template<class Factory>auto original_face_piece(AnalysisWork& work,SingleSourceMaterialQuota* quota,
    SingleSourceMaterialQuota* public_pieces,Factory&& factory){
    auto outer=[&]{return public_pieces?public_pieces->create_piece(work,factory):factory();};
    return quota?quota->create_piece(work,outer):outer();
}
void materialized_face_piece(SingleSourceMaterialQuota* quota,SingleSourceMaterialQuota* public_pieces){
    if(quota)quota->materialize_piece();
    if(public_pieces)public_pieces->materialize_piece();
}
void ordinary(FaceContext& c,int axis,const PlanarPartition* paid,AnalysisWork& work,SingleSourceMaterialQuota* quota,SingleSourceMaterialQuota* public_pieces){
    c.backend=AreaBackend::Ordinary;
    charge_record();
    if(paid){
        record_cache_hit(work);c.ordinary=*paid;
    }else{
        PlanarRequest request;request.source=c.input->request.source;request.axes=c.seed.chart.axes;request.fixed=c.seed.chart.fixed;request.lower=c.seed.chart.lower;request.upper=c.seed.chart.upper;request.budget=work.budget;
        if(axis>=0)request.preferred_fiber=request.axes[0]==axis?0:1;
        auto before=work.used;auto p=planar_with_work(c.input->definition,std::move(request),work);
        if(!p){c.attempts.push_back({AreaBackend::Ordinary,axis,LineCompleteness::Partial,difference(work.used,before),p.diagnostics});rethrow_numeric_environment_failure(p.diagnostics);fail(p.diagnostics.front().code,p.diagnostics.front().message,"face ordinary");}
        c.ordinary=std::move(*p.value);c.attempts.push_back({c.backend,c.ordinary->monotonicity()?c.ordinary->monotonicity()->source_axis:-1,c.ordinary->completeness(),difference(work.used,before),c.ordinary->diagnostics()});
    }
    require_complete(c.ordinary->completeness(),c.ordinary->diagnostics(),work);
    if(!c.ordinary->zero_layers().empty()){charge_record();c.zero=WholeZeroEvidence{c.input->request.source,c.backend,c.ordinary->zero_layers().front().id,"complete original-source B1 whole rectangle zero layer"};return;}
    for(const auto& region:c.ordinary->regions()){
        auto create=[&]{return area_with_work(*c.ordinary,region.id,work);};
        auto a=original_face_piece(work,quota,public_pieces,create);
        if(!a){rethrow_numeric_environment_failure(a.diagnostics);fail(a.diagnostics.front().code,a.diagnostics.front().message,"face area");}
        charge_record();c.areas.emplace_back(region.sign,std::move(*a.value));
        materialized_face_piece(quota,public_pieces);
    }
}
void stratified(FaceContext& c,AnalysisWork& work,SingleSourceMaterialQuota* quota,SingleSourceMaterialQuota* public_pieces){
    const auto& chart=c.seed.chart;ProductRequest request;request.axes=chart.axes;request.lower=chart.lower;request.upper=chart.upper;request.planes={{{"canonical_face"},c.input->request.source,chart.fixed,"physical grid face"}};request.budget=work.budget;
    charge_record(2);auto before=work.used;auto p=product_with_work(c.input->definition,request,work);
    if(!p){c.attempts.push_back({AreaBackend::Product,-1,LineCompleteness::Partial,difference(work.used,before),p.diagnostics});rethrow_numeric_environment_failure(p.diagnostics);fail(p.diagnostics.front().code,p.diagnostics.front().message,"face product");}
    c.product=std::move(*p.value);c.attempts.push_back({AreaBackend::Product,-1,c.product->completeness(),difference(work.used,before),c.product->diagnostics()});
    if(c.product->completeness()==LineCompleteness::Complete)c.backend=AreaBackend::Product;
    else {
        rethrow_numeric_environment_failure(c.product->diagnostics());
        if(work.failure)fail(work.failure->code,work.failure->message,"face product");
        if(backend_resource_failure(c.product->diagnostics()))fail("FACE_ANALYSIS_BUDGET","product exhausted an active quota; no retry","face product");
        if(!backend_capability_failure(c.product->diagnostics()))fail("FACE_ANALYSIS_FAILURE","unclassified product failure cannot renew a backend","face product");
        AffineRequest affine;affine.axes=request.axes;affine.lower=request.lower;affine.upper=request.upper;affine.planes=request.planes;affine.budget=work.budget;
        charge_record(2);before=work.used;auto a=affine_with_work(c.input->definition,std::move(affine),work);
        if(!a){c.attempts.push_back({AreaBackend::Affine,-1,LineCompleteness::Partial,difference(work.used,before),a.diagnostics});rethrow_numeric_environment_failure(a.diagnostics);fail(a.diagnostics.front().code,a.diagnostics.front().message,"face affine");}
        c.affine=std::move(*a.value);c.attempts.push_back({AreaBackend::Affine,-1,c.affine->completeness(),difference(work.used,before),c.affine->diagnostics()});
        if(c.affine->completeness()==LineCompleteness::Complete)c.backend=AreaBackend::Affine;
        else {
            rethrow_numeric_environment_failure(c.affine->diagnostics());
            if(work.failure)fail(work.failure->code,work.failure->message,"face affine");
            if(backend_resource_failure(c.affine->diagnostics()))fail("FACE_ANALYSIS_BUDGET","affine exhausted an active quota; no retry","face affine");
            if(!backend_capability_failure(c.affine->diagnostics()))fail("FACE_ANALYSIS_FAILURE","unclassified affine failure cannot renew a backend","face affine");
            AlgebraicRequest algebraic;algebraic.axes=request.axes;algebraic.lower=request.lower;algebraic.upper=request.upper;algebraic.planes=request.planes;algebraic.budget=work.budget;
            charge_record(2);before=work.used;auto result=algebraic_with_work(c.input->definition,std::move(algebraic),work);
            if(!result){c.attempts.push_back({AreaBackend::Algebraic,-1,LineCompleteness::Partial,difference(work.used,before),result.diagnostics});rethrow_numeric_environment_failure(result.diagnostics);fail(result.diagnostics.front().code,result.diagnostics.front().message,"face algebraic");}
            c.algebraic=std::move(*result.value);c.attempts.push_back({AreaBackend::Algebraic,-1,c.algebraic->completeness(),difference(work.used,before),c.algebraic->diagnostics()});
            require_complete(c.algebraic->completeness(),c.algebraic->diagnostics(),work);c.backend=AreaBackend::Algebraic;c.affine.reset();
        }
        c.product.reset();
    }
    if(c.product&&!c.product->zero_layers().empty()){charge_record();c.zero=WholeZeroEvidence{c.input->request.source,c.backend,0,"complete original-source B2 WholeZero plane"};return;}
    if(c.affine&&!c.affine->zero_layers().empty()){charge_record();c.zero=WholeZeroEvidence{c.input->request.source,c.backend,0,"complete original-source B3 WholeZero plane"};return;}
    if(c.algebraic&&!c.algebraic->zero_layers().empty()){charge_record();c.zero=WholeZeroEvidence{c.input->request.source,c.backend,0,"complete original-source algebraic WholeZero plane"};return;}
    for(int s=0;s<2;++s){auto sign=s?Sign::Positive:Sign::Negative;auto selected=cartesian_select(c,c.backend,atom(sign),work);
        if(!selected){rethrow_numeric_environment_failure(selected.diagnostics);fail(selected.diagnostics.front().code,selected.diagnostics.front().message,"face selection");}
        require_complete(selected.value->completeness(),selected.value->diagnostics(),work);
        charge_record();c.selections[s]=std::move(*selected.value);
        for(const auto& component:c.selections[s]->components()){
            auto create=[&]{return cartesian_area(c,c.backend,*c.selections[s],component.id,work);};
            auto area=original_face_piece(work,quota,public_pieces,create);
            if(!area){rethrow_numeric_environment_failure(area.diagnostics);fail(area.diagnostics.front().code,area.diagnostics.front().message,"face area");}
            charge_record();c.areas.emplace_back(sign,std::move(*area.value));
            materialized_face_piece(quota,public_pieces);
        }
    }
}
}
std::array<std::string,3> lift_face(const FaceChart& chart,const std::array<std::string,2>& p){std::array<std::string,3> out;out[chart.normal_axis]=chart.fixed;out[chart.axes[0]]=p[0];out[chart.axes[1]]=p[1];return out;}
void analyze_face(FaceContext& c,AnalysisWork& work,SingleSourceMaterialQuota* quota,SingleSourceMaterialQuota* public_pieces){
    int tangent=3;bool all_pure=true;
    const PlanarPartition* paid=nullptr;
    for(const auto& neighbor:c.neighbors)if(neighbor){
        const auto& cell=neighbor->partition;all_pure&=cell.route()==CellRoute::Pure;
        if(cell.monotonicity()&&cell.monotonicity()->axis!=c.seed.chart.normal_axis)tangent=std::min(tangent,cell.monotonicity()->axis);
        const auto& context=*CellAccess::get(cell).context;
        if(!paid&&context.ordinary)
            paid=matching_regular_cell_cap(*context.ordinary,c.input->definition,c.input->request.source,c.seed.chart,work);
    }
    if(paid||tangent<3||all_pure)ordinary(c,tangent<3?tangent:-1,paid,work,quota,public_pieces);
    else stratified(c,work,quota,public_pieces);
    if(c.zero){
        if(!c.areas.empty())fail("FACE_ZERO_COVERAGE","whole zero face cannot contain strict regions","face");
        auto create=[&]{rectangle(c);};
        original_face_piece(work,quota,public_pieces,create);
        materialized_face_piece(quota,public_pieces);
    }
    else if(c.areas.empty())fail("FACE_STRICT_COVERAGE","nonzero complete face has no strict component","face");
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
