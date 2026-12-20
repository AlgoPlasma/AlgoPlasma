// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_preparation_detail.hpp"
#include "algebraic_joint.hpp"
#include "physical_joint_detail.hpp"
#include "regular_cell_section.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
void require_origin(const AlgebraicPlanarJointView& view){
    const auto* actual=view.origin.algebraic_partition();
    if(!actual||AlgebraicAccess::owned(*actual).get()!=AlgebraicAccess::owned(view.partition).get()||view.partition.completeness()!=LineCompleteness::Complete)
        fail("BOUNDARY_JOINT_OWNER","joint point requires its actual complete algebraic owner","joint point");
    const auto& p=view.partition;auto id=view.point_stratum;
    if(id>=p.strata().size()||p.strata()[id].dimension!=0||id>=p.supports().size()||!p.supports()[id].point)
        fail("BOUNDARY_JOINT_STRATUM","joint point must reference an actual original point stratum","joint point");
    const auto* origin=view.origin.stratum();if(!origin)fail("BOUNDARY_JOINT_ORIGIN","joint point requires an original stratum occurrence","joint point");
    if(origin->dimension==0){if(origin->id!=id)fail("BOUNDARY_JOINT_CLOSURE","point origin is a different original point","joint point");}
    else if(origin->dimension==1){const auto& arc=p.supports().at(origin->id).arc;if(!arc||(arc->endpoints[0]!=id&&arc->endpoints[1]!=id))fail("BOUNDARY_JOINT_CLOSURE","point is not an actual original arc endpoint","joint point");}
    else fail("BOUNDARY_JOINT_ORIGIN","joint origin is neither the point nor its original arc","joint point");
    const auto& request=p.request();const auto& chart=view.chart;
    if(chart.normal_axis<0||chart.normal_axis>2||chart.axes!=request.axes||chart.axes[0]==chart.axes[1]||chart.normal_axis==chart.axes[0]||chart.normal_axis==chart.axes[1])
        fail("BOUNDARY_JOINT_CHART","joint point axes disagree with the physical plane","joint point");
    for(int a=0;a<2;++a)if(!same_coordinate(chart.lower[a],request.lower[a])||!same_coordinate(chart.upper[a],request.upper[a]))
        fail("BOUNDARY_JOINT_RANGE","joint point must retain the actual full physical rectangle","joint point");
    bool found=false;for(const auto& plane:p.planes()){
        if(view.endpoint_trace&&plane.spec.key!=*view.endpoint_trace)continue;
        if(!same_coordinate(plane.spec.fixed,chart.fixed))continue;
        if(view.endpoint_trace){auto zero=std::find_if(p.strata()[id].signs.begin(),p.strata()[id].signs.end(),[&](const auto& sign){return sign.trace==*view.endpoint_trace&&sign.sign==Sign::Zero;});if(zero==p.strata()[id].signs.end())fail("BOUNDARY_JOINT_ENDPOINT","endpoint role must vanish at the original point","joint point");}
        found=true;
    }
    if(!found)fail("BOUNDARY_JOINT_BINDING","joint point lacks its actual fixed-plane role","joint point");
}
std::array<int,2> boundary_sides(const AlgebraicPlanarJointView& view){
    std::array<int,2> sides{-1,-1};for(auto edge:view.partition.supports().at(view.point_stratum).request_edges){auto [axis,upper]=edge_coordinate(edge);if(sides[axis]>=0&&sides[axis]!=static_cast<int>(upper))fail("BOUNDARY_JOINT_EDGE","point has inconsistent original rectangle edges","joint carrier");sides[axis]=upper?1:0;}return sides;
}
}
void validate_original_joint_origin(const AlgebraicPlanarJointView& view){require_origin(view);}
void BoundaryBuilder::point_room()const{
    const auto limit=request().maximum_points;
    if(out.points.size()>=limit||out.joints.size()>=limit-out.points.size())fail("BOUNDARY_POINT_BUDGET","point occurrences and joint owners exceed their shared storage quota","point");
}
JointPointRef BoundaryBuilder::adopt_joint(const AreaBoundaryRef& origin,std::size_t id,const FaceChart& chart,std::optional<TraceKey> trace){
    auto owner=origin.algebraic_partition();if(!owner)fail("BOUNDARY_JOINT_OWNER","original algebraic owner is missing","joint registry");
    AlgebraicPlanarJointView view{*owner,id,origin,chart,trace};require_origin(view);
    auto key=std::make_tuple(static_cast<const void*>(AlgebraicAccess::owned(*owner).get()),id,chart.normal_axis,chart.axes,original_coordinate(chart.fixed),trace?trace->value:std::string{});
    auto found=joint_cache.find(key);if(found!=joint_cache.end()){record_cache_hit(work);return out.joints.at(found->second);}
    point_room();auto context=original_joint_context(out.input,chart,joint_limits(owner->request()));charge_record(3);auto ref=BoundaryAccess::joint(std::make_shared<const JointPointData>(JointPointData{std::move(context),std::move(view)}));joint_cache.emplace(std::move(key),out.joints.size());out.joints.push_back(ref);return ref;
}
std::array<BoundaryCoordinate,3> BoundaryBuilder::joint_coordinates(const JointPointRef& point){
    const auto* original=point.algebraic_planar();if(!original)fail("BOUNDARY_JOINT_ORIGINAL","original preparation cannot invent a derived point occurrence","joint coordinates");const auto& view=*original;auto sides=boundary_sides(view);std::array<BoundaryCoordinate,3> out;
    out[view.chart.normal_axis]=rational(original_coordinate(view.chart.fixed));
    for(int a=0;a<2;++a){const int axis=view.chart.axes[a];if(sides[a]>=0)out[axis]=rational(original_coordinate(sides[a]?view.chart.upper[a]:view.chart.lower[a]));else out[axis]=BoundaryAccess::coordinate(JointCoordinateView{point,axis});}
    return out;
}
BoundaryCarrier joint_carrier(const PhysicalRectangle& rectangle,const JointPointRef& point){
    const auto* original=point.algebraic_planar();if(!original)fail("BOUNDARY_JOINT_ORIGINAL","original carrier requires an actual original point","joint carrier");const auto& view=*original;if(view.chart.normal_axis!=rectangle.chart.normal_axis||view.chart.axes!=rectangle.chart.axes||!same_coordinate(view.chart.fixed,rectangle.chart.fixed))fail("BOUNDARY_JOINT_PLANE","joint carrier requires the actual physical plane","joint carrier");
    for(int a=0;a<2;++a)if(!same_coordinate(view.chart.lower[a],rectangle.chart.lower[a])||!same_coordinate(view.chart.upper[a],rectangle.chart.upper[a]))fail("BOUNDARY_JOINT_RANGE","joint carrier rectangle differs from its original owner","joint carrier");
    auto sides=boundary_sides(view);
    if(sides[0]>=0&&sides[1]>=0){std::array<std::int64_t,3> index{};index[view.chart.normal_axis]=rectangle.key.fixed_index;for(int a=0;a<2;++a)index[view.chart.axes[a]]=rectangle.key.tangent_index[a]+sides[a];return GridVertexKey{rectangle.key.grid,rectangle.key.version,rectangle.key.layer,index};}
    for(int a=0;a<2;++a)if(sides[a]>=0)return rectangle_edge(rectangle,static_cast<RectangleEdge>(2*a+sides[a]));
    return rectangle.key;
}
void validate_joint_point(BoundaryBuilder& b,const BoundaryPointRef& point){
    const auto& evidence=point.evidence();if(!evidence.joint)fail("BOUNDARY_JOINT_EVIDENCE","algebraic point lacks its shared joint owner","boundary validation");
    const auto& joint=*evidence.joint;const auto* view=joint.algebraic_planar();if(!view)fail("BOUNDARY_JOINT_UNSUPPORTED","joint provenance is not supported by this constructor","boundary validation");require_origin(*view);
    if(!evidence.algebraic||!evidence.stratum||*evidence.stratum!=view->point_stratum||AlgebraicAccess::owned(*evidence.algebraic).get()!=AlgebraicAccess::owned(view->partition).get())fail("BOUNDARY_JOINT_EVIDENCE","joint owner and point occurrence disagree","boundary validation");
    if(&SupportAccess::definition(AlgebraicAccess::owned(view->partition)->definition)!=&SupportAccess::definition(b.definition()))fail("BOUNDARY_JOINT_DEFINITION","joint point belongs to a different original definition","boundary validation");
    auto sides=boundary_sides(*view);
    for(int axis=0;axis<3;++axis){const auto& coordinate=point.coordinates()[axis];if(auto projection=coordinate.joint()){
            if(projection->physical_axis!=axis||BoundaryAccess::joint_owner(projection->point)!=BoundaryAccess::joint_owner(joint))fail("BOUNDARY_JOINT_PROJECTION","all joint projections must share the same point and physical axis","boundary validation");
        }else{int local=axis==view->chart.axes[0]?0:axis==view->chart.axes[1]?1:-1;const auto* value=coordinate.rational();
            if(!value||(local>=0&&sides[local]<0))fail("BOUNDARY_JOINT_PROJECTION","an unproved joint coordinate was replaced by an independent scalar","boundary validation");
            const auto& expected=local<0?view->chart.fixed:(sides[local]?view->chart.upper[local]:view->chart.lower[local]);if(affine_coordinate(*value,b.request().maximum_coordinate_bits)!=original_rational(expected,b.request().maximum_coordinate_bits))fail("BOUNDARY_JOINT_PROJECTION","literal projection differs from original rectangle evidence","boundary validation");
        }}
}
Result<JointPointLocation> joint_position_with_work(const JointPointRef& point,const std::string& width,AnalysisWork& work,JointMetrics* metrics){
    const auto before=work.used;JointPointLocation result;
    try{if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);AnalysisScope scope(work);
        auto view=joint_geometry(point);AlgebraicJointWorkspace kernel(work,view.context->limits);auto located=kernel.locate_point(*view.point,width);
        if(metrics){metrics->native+=located.native_calls;metrics->reconstructions+=located.reconstructions;}
        rethrow_numeric_environment_failure(located.diagnostics);result.diagnostics=std::move(located.diagnostics);
        if(work.failure){if(result.diagnostics.empty())result.diagnostics.push_back(*work.failure);}
        else if(located.value&&!located.value->lower[0].empty()&&!located.value->lower[1].empty()){
            // Precharge all physical output storage before constructing it.
            // A failed parent must never incur mapping fees or a half-position.
            charge_record(7);JointPointBounds bounds;
            auto fixed=text(original_rational(view.chart->fixed,4096));bounds.lower[view.chart->normal_axis]=fixed;bounds.upper[view.chart->normal_axis]=fixed;
            for(int a=0;a<2;++a){bounds.lower[view.chart->axes[a]]=located.value->lower[a];bounds.upper[view.chart->axes[a]]=located.value->upper[a];}
            result.bounds=std::move(bounds);result.target_reached=located.value->target_reached;
        }
    }catch(const Failure& e){result.bounds.reset();result.target_reached=false;result.diagnostics.push_back(e.diagnostic);}
    result.consumption=difference(work.used,before);return success(std::move(result));
}
SideLiftEvidence side_evidence(BoundaryBuilder& b,const GeometricFaceRef& face,const AreaBoundaryRef& domain,const PhysicalRectangle& rectangle,int parameter,const std::array<BoundaryPointRef,2>& endpoints){
    if(b.canonical_faces.empty()){charge_record(b.out.input->assembly.faces().size());for(std::size_t i=0;i<b.out.input->assembly.faces().size();++i)b.canonical_faces.emplace(b.out.input->assembly.faces()[i].key,i);}
    auto found=b.canonical_faces.find(rectangle.key);if(found==b.canonical_faces.end())fail("BOUNDARY_SIDE_FACE","side root has no actual canonical physical face","D lift");
    const auto& canonical=b.out.input->assembly.faces().at(found->second);const auto& cell=*face.owning_cell();auto source=cell.request().source;
    if(canonical.analysis.source()!=source||canonical.chart.normal_axis!=rectangle.chart.normal_axis||canonical.chart.axes!=rectangle.chart.axes||canonical.chart.fixed!=rectangle.chart.fixed||canonical.chart.lower!=rectangle.chart.lower||canonical.chart.upper!=rectangle.chart.upper)
        fail("BOUNDARY_SIDE_SOURCE","side root must retain the same original source and exact physical rectangle","D lift");
    auto ordinary=canonical.analysis.ordinary_partition();if(!ordinary||ordinary->completeness()!=LineCompleteness::Complete||!ordinary->monotonicity()||ordinary->request().source!=source)fail("BOUNDARY_SIDE_BACKEND_UNSUPPORTED","side root requires the actual complete original B1 inventory","D lift");
    bool neighbor=false;for(std::size_t slot=0;slot<2;++slot)if(auto owner=canonical.analysis.neighbor(slot))neighbor|=CellAccess::get(*owner).context.get()==CellAccess::get(cell).context.get();
    if(!neighbor||!cell.monotonicity()||cell.monotonicity()->axis==canonical.chart.normal_axis)fail("BOUNDARY_SIDE_FIBER","side root lacks its actual neighboring cell strict tangent fiber","D lift");
    Sign lower=Sign::Unresolved,upper=Sign::Unresolved;
    if(auto stratum=domain.stratum()){
        for(const auto& s:stratum->signs){if(s.trace==TraceKey{"cell_min"})lower=s.sign;if(s.trace==TraceKey{"cell_max"})upper=s.sign;}
    }else{
        const auto& section=CellAccess::get(cell).context->ordinary;
        const auto* origin=domain.ordinary_partition();
        const auto* interval=domain.ordinary_interval();
        if(!section||!origin||!interval||PlanarAccess::owned(*origin)!=PlanarAccess::owned(section->caps[section->cut_end()]))
            fail("BOUNDARY_SIDE_DOMAIN","ordinary side requires its actual B1 cut-cap interval","D lift");
        const auto endpoint=regular_cell_endpoint_key(*cell.monotonicity(),section->cut_end()==1);
        const auto strict=interval->signs.front().sign;
        lower=endpoint==TraceKey{"cell_min"}?strict:section->pure_sign;
        upper=endpoint==TraceKey{"cell_max"}?strict:section->pure_sign;
    }
    if(lower!=Sign::Negative||upper!=Sign::Positive)fail("BOUNDARY_SIDE_SIGNS","whole original side domain needs ordered strict endpoint signs","D lift");
    charge_record(6);return {domain,*face.cell_root(),canonical.analysis,*cell.monotonicity(),parameter,1,{endpoints[0].coordinates()[parameter],endpoints[1].coordinates()[parameter]}};
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
const AlgebraicPlanarJointView* JointPointRef::algebraic_planar()const noexcept{return std::get_if<AlgebraicPlanarJointView>(&data_->provenance);}
Result<JointPointLocation> JointPointRef::locate(const std::string& width,const AnalysisBudget& budget)const{detail::AnalysisWork work{budget,{}};return detail::joint_position_with_work(*this,width,work);}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
