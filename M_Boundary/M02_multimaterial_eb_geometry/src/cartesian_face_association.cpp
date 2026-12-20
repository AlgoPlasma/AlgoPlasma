// SPDX-License-Identifier: GPL-3.0-only
#include "cartesian_faces_detail.hpp"
#include "cartesian_strict_owner.hpp"
#include "cartesian_backend_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
Sign opposite(Sign s){return s==Sign::Negative?Sign::Positive:s==Sign::Positive?Sign::Negative:Sign::Unresolved;}
FaceRegionSide side(const FaceAssemblyCell& cell,const CellRegion& region,int slot){return {FaceSideKind::Region,cell.key,region.id,region.support,region.sign,slot==0?1:-1};}
FaceRegionSide exterior(int slot){FaceRegionSide out;out.grid_sigma=slot==0?1:-1;return out;}
// Bind the strict face witness to the exact side of the same source
// before using uniqueness. A subface may be smaller than the leaf wall.
std::optional<std::size_t> unique_strict_owner(const FaceContext& c,const CellPartition& cell,
        Sign sign,int slot,const std::array<std::string,3>& point){
    // One strict area on an algebraic end cap may surround isolated
    // zero points. Keep its original projection and first-failure ledger.
    if(c.algebraic&&c.areas.size()==1&&cell.projection_axes()==c.seed.chart.axes)return {};
    const auto& context=*CellAccess::get(cell).context;
    if(!c.input||!(cell.request().source==c.input->request.source)||
       &SupportAccess::definition(context.definition)!=&SupportAccess::definition(c.input->definition))return {};
    const auto& chart=c.seed.chart;
    const auto normal=chart.normal_axis;
    if(!same_coordinate(point[normal],slot==0?cell.request().upper[normal]:cell.request().lower[normal]))return {};
    for(int axis:chart.axes){
        charge_node();
        if(compare_parameters(point[axis],cell.request().lower[axis])<=0||
           compare_parameters(point[axis],cell.request().upper[axis])>=0)return {};
    }
    return unique_strict_region(context,sign);
}
bool endpoint_zero(const CellPartition& cell,const FaceChart& chart,const std::string& role){
    if(cell.projection_axes()!=chart.axes)return false;
    for(int a=0;a<2;++a)if(compare_parameters(cell.request().lower[chart.axes[a]],chart.lower[a])||compare_parameters(cell.request().upper[chart.axes[a]],chart.upper[a]))return false;
    const TraceKey key{role};
    switch(cell.route()){
    case CellRoute::MonotoneProduct:return cell.product_partition()&&cartesian_endpoint_zero(*cell.product_partition(),key,cell.request().source,chart.fixed);
    case CellRoute::MonotoneAffine:return cell.affine_partition()&&cartesian_endpoint_zero(*cell.affine_partition(),key,cell.request().source,chart.fixed);
    case CellRoute::MonotoneAlgebraic:return cell.algebraic_partition()&&cartesian_endpoint_zero(*cell.algebraic_partition(),key,cell.request().source,chart.fixed);
    case CellRoute::MonotoneOrdinary:case CellRoute::Pure:case CellRoute::Unresolved:break;
    }
    return false;
}
}
std::shared_ptr<const FacePatchData> associate_patch(std::shared_ptr<const FaceContext> c,Sign sign,const PlanarAreaSupport& area,AnalysisWork& work){
    charge_node();AreaWitnessBudget budget;budget.work=work.budget;auto result=witness_with_work(area,budget,work);
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result)fail(result.diagnostics.front().code,result.diagnostics.front().message,"face witness");
    auto witness=std::move(*result.value);cartesian_propagate_failure(work,witness.diagnostics);if(!witness.certified){if(!witness.diagnostics.empty())fail(witness.diagnostics.front().code,witness.diagnostics.front().message,"face witness");fail("FACE_WITNESS_UNRESOLVED","no certified finite decimal relative-interior witness","face witness");}
    if(witness.signs.size()!=1||witness.signs.front().sign!=sign)fail("FACE_WITNESS_SIGN","single original face source witness must have the strict patch sign","face witness");
    auto point=lift_face(c->seed.chart,witness.point);std::array<FaceRegionSide,2> sides;
    for(int slot=0;slot<2;++slot){
        if(!c->neighbors[slot]){sides[slot]=exterior(slot);continue;}
        const auto& owner=*c->neighbors[slot];const auto& cell=owner.partition;std::optional<std::size_t> match;
        if(cell.route()==CellRoute::Pure){if(cell.regions().size()!=1||cell.regions().front().sign!=sign)fail("FACE_PURE_SIDE","original closed pure-cell proof disagrees with face sign","face association");match=cell.regions().front().id;}
        else if(auto unique=unique_strict_owner(*c,cell,sign,slot,point))match=*unique;
        else {
            auto axes=cell.projection_axes();std::array<std::string,2> projected{point[axes[0]],point[axes[1]]};
            for(const auto& region:cell.regions())if(region.sign==sign){
                if(!region.support.projection())fail("FACE_PROJECTION_MISSING","nonpure volume must own its actual A support","face association");
                auto query=area_query_with_work(*region.support.projection(),projected,work);rethrow_numeric_environment_failure(query.diagnostics);if(!query)fail(query.diagnostics.front().code,query.diagnostics.front().message,"face association");
                cartesian_propagate_failure(work,query.value->diagnostics);
                if(query.value->state==AreaPointState::Unresolved){if(!query.value->diagnostics.empty()){const auto& d=query.value->diagnostics.front();fail(d.code,d.message,d.location);}fail("FACE_SIDE_UNRESOLVED","required same-sign cell projection query is unresolved","face association");}
                if(query.value->state==AreaPointState::Interior||query.value->state==AreaPointState::Boundary){if(match)fail("FACE_SIDE_MULTIPLE","strict face witness lies in multiple same-sign region closures","face association");match=region.id;}
            }
        }
        if(!match)fail("FACE_SIDE_MISSING","strict face patch has no same-sign cell region closure","face association");
        charge_record();sides[slot]=side(owner,cell.regions().at(*match),slot);
    }
    charge_record(3);return std::make_shared<const FacePatchData>(FacePatchData{std::move(c),sign,area,std::move(witness),std::move(point),std::move(sides),"certified relative-interior original-source point; connected strict face patch and accepted continuous cell A components give the unique whole-patch closure owner"});
}
void associate_whole_zero(FaceContext& c,AnalysisWork& work){
    AnalysisScope scope(work);charge_node();if(!c.zero)fail("FACE_ZERO_PROOF","whole-zero association requires accepted original face proof","face zero");
    for(int slot=0;slot<2;++slot){
        if(!c.neighbors[slot]){c.zero_sides[slot]=exterior(slot);continue;}
        const auto& owner=*c.neighbors[slot];const auto& cell=owner.partition;const auto& mono=cell.monotonicity();
        if(cell.route()==CellRoute::Pure||!mono||mono->axis!=c.seed.chart.normal_axis||!(mono->derivative.lower>0||mono->derivative.upper<0))fail("FACE_ZERO_NORMAL","whole zero face requires a strictly signed original normal partial in each cell","face zero");
        bool lower=same_coordinate(cell.request().lower[mono->axis],c.seed.chart.fixed),upper=same_coordinate(cell.request().upper[mono->axis],c.seed.chart.fixed);
        if(lower==upper)fail("FACE_ZERO_ENDPOINT","zero face must match exactly one actual cell endpoint","face zero");
        const char* role=(lower==mono->increasing)?"cell_min":"cell_max";
        if(!endpoint_zero(cell,c.seed.chart,role))fail("FACE_ZERO_ENDPOINT_PROOF","accepted cell endpoint role lacks whole-zero proof on this exact physical rectangle","face zero");
        Sign derivative=mono->derivative.lower>0?Sign::Positive:Sign::Negative;Sign inside=lower?derivative:opposite(derivative);
        if(cell.regions().size()!=1||cell.regions().front().sign!=inside||!cell.root_surfaces().empty())fail("FACE_ZERO_REGION","normal-monotone whole-zero boundary requires exactly one interior strict volume","face zero");
        charge_record(2);c.zero_sides[slot]=side(owner,cell.regions().front(),slot);c.normal_derivatives[slot]=mono->derivative;
    }
    if(c.neighbors[0]&&c.neighbors[1]){
        auto a=*c.normal_derivatives[0],b=*c.normal_derivatives[1];if((a.lower>0)!=(b.lower>0)||c.zero_sides[0].sign!=opposite(c.zero_sides[1].sign))fail("FACE_ZERO_COMPATIBILITY","shared whole-zero face requires compatible normal derivatives and opposite source sides","face zero");
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 15:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 16:21 +0800 | Kunpeng Zhong | edit (Codex-assisted)
