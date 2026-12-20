// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_mother_geometry.hpp"
#include "curved_rim_topology.hpp"
#include "adaptive_curve_restrictions_detail.hpp"
#include "curve_view_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
using namespace adaptive_curve_internal;
const AdaptiveLeafCoverRef& cover(const AdaptiveMotherGeometry& data){return data.faces.regions.cover();}

bool inside(const AdaptiveMotherGeometry::Box& box,const MotherP3& point){
    for(int axis=0;axis<3;++axis){
        charge_comparison();if(point[axis]<box.lower[axis]||point[axis]>box.upper[axis])return false;
    }
    return true;
}

Sign source_sign(const FiniteSourceQuery& original){
    if(original.state!=GeometryQueryState::Complete||original.domain!=Domain::Valid)return Sign::Unresolved;
    if(original.exact_value){
        const Rational value(*original.exact_value);
        return value<0?Sign::Negative:value>0?Sign::Positive:Sign::Zero;
    }
    if(original.value){
        const auto& p=*original.value;
        if(p.lower>0)return Sign::Positive;
        if(p.upper<0)return Sign::Negative;
        if(p.lower==0&&p.upper==0)return Sign::Zero;
    }
    return Sign::Unresolved;
}

BoundaryPosition location(const AdaptiveCurvePosition& point,std::vector<Diagnostic> diagnostics){
    BoundaryPosition out;out.target_reached=point.target_reached;out.diagnostics=std::move(diagnostics);
    std::array<RationalInterval,3> bounds;
    for(int axis=0;axis<3;++axis){
        const auto& lo=point.lower[axis];const auto& hi=point.upper[axis];
        charge_record(3);bounds[axis]={lo,hi};out.enclosure[axis]=outward(Rational(lo),Rational(hi));
        if(Rational(lo)==Rational(hi))out.exact[axis]=lo;
    }
    out.exact_bounds=std::move(bounds);
    return out;
}

BoundaryPosition line_location(const AdaptiveMotherLinePoint& point,const std::string& width,AnalysisWork& work){
    const auto scalar=own_scalar_analysis(point.analysis);
    const auto axis=scalar.binding().axis;
    AdaptiveCurvePosition out;out.target_reached=true;
    for(int a=0;a<3;++a)if(a!=axis)out.lower[a]=out.upper[a]=scalar.exact_fixed()[a];
    if(point.endpoint.kind!=EndpointKind::Root){
        out.lower[axis]=out.upper[axis]=point.endpoint.kind==EndpointKind::RequestLower?scalar.exact_lower():scalar.exact_upper();
        return location(out,{});
    }
    auto root=actual_root(scalar,point.endpoint.root);
    auto located=curve_view_internal::accept(scalar_root_locate_with_work(root,width,work));
    auto at=located.location;
    require(at.has_value(),"ADAPTIVE_MOTHER_LINE_LOCATION","one typed original edge root requires reliable finite bounds");
    out.lower[axis]=at->lower;out.upper[axis]=at->upper;out.target_reached=at->target_reached;
    auto result=location(out,located.diagnostics);result.original_roots[axis]=std::move(root);
    result.bindings[axis]=scalar.binding();result.locations[axis]=std::move(at);
    return result;
}

BoundaryPosition original_point_location(const AdaptiveMotherPoint& point,const std::string& width,AnalysisWork& work){
    for(const auto& origin:point.origins)if(const auto* line=std::get_if<AdaptiveMotherLinePoint>(&origin)){
        charge_node();return line_location(*line,width,work);
    }
    const auto& joint=std::get<AdaptiveCurvePoint>(point.origins.front());
    AlgebraicJointWorkspace kernel(work,JointLimits{});JointMetrics metrics;
    auto observation=kernel.locate_point(joint.point,width);
    auto at=require_joint(observation,metrics);
    AdaptiveCurvePosition physical;physical.target_reached=at.target_reached;
    const auto& chart=joint.plane->chart;
    physical.lower[chart.normal_axis]=physical.upper[chart.normal_axis]=original_coordinate(chart.fixed);
    for(int axis=0;axis<2;++axis){physical.lower[chart.axes[axis]]=std::move(at.lower[axis]);physical.upper[chart.axes[axis]]=std::move(at.upper[axis]);}
    return location(physical,std::move(observation.diagnostics));
}

std::array<AlgebraicRootAddress,3> point_addresses(const MotherP3& point,geometry_internal::Work& w){
    return {rational_root(w.text(point[0])),rational_root(w.text(point[1])),rational_root(w.text(point[2]))};
}

bool same_point(const std::array<AlgebraicRootAddress,3>& point,const AdaptiveMotherPoint& value,
                AlgebraicJointWorkspace& kernel,JointMetrics& metrics){
    for(int axis=0;axis<3;++axis)
        if(order_roots(point[axis],value.coordinates[axis],kernel,metrics)!=0)return false;
    return true;
}

bool actual_chart_hit(const AdaptiveMotherGeometry& a,const AdaptiveMotherChart& chart,
                      const std::array<AlgebraicRootAddress,3>& point,AlgebraicJointWorkspace& kernel,JointMetrics& metrics,
                      AnalysisWork& work){
    const auto p=chart.axis;
    const auto& hull=a.skeleton.points;
    if(order_roots(point[p],hull[chart.points[0]].coordinates[p],kernel,metrics)<0||
       order_roots(point[p],hull[chart.points[1]].coordinates[p],kernel,metrics)>0)return false;
    if(const auto* line=std::get_if<AdaptiveMotherLineChart>(&chart.source)){
        for(int axis=0;axis<3;++axis)if(axis!=p){
            const auto fixed=original_coordinate(line->analysis.request().binding.fixed[axis]);
            if(Rational(fixed)!=Rational(point[axis].lower))return false;
        }
        return true;
    }
    const auto& original=a.restrictions.pieces[std::get<std::size_t>(chart.source)];
    const auto& carrier=original.plane->chart;
    if(original_coordinate(carrier.fixed)!=point[carrier.normal_axis].lower)return false;
    auto axes=carrier.axes;
    if(original.swapped)std::swap(axes[0],axes[1]);
    auto witness=encode_point({point[axes[0]],point[axes[1]]},work);
    return require_joint(kernel.classify_point(original.arc,witness),metrics)!=JointContainment::Outside;
}
}

std::vector<std::size_t> adaptive_incident_leaves(const AdaptiveMotherGeometry& a,const MotherP3& point,AnalysisWork& work){
    std::vector<std::size_t> result,pending;
    check_leaf_source_work(work);charge_record();pending.push_back(0);
    const auto& nodes=cover(a).nodes();
    while(!pending.empty()){
        charge_node();const auto n=pending.back();pending.pop_back();
        if(!inside(a.boxes[n],point))continue;
        const auto& node=nodes[n];
        if(node.leaf){charge_record();result.push_back(*node.leaf);continue;}
        require(node.first_child.has_value(),"ADAPTIVE_MOTHER_QUERY_COVER","actual closed dyadic neighborhood needs its complete original child slots");
        charge_record(8);
        for(std::size_t i=8;i>0;--i)pending.push_back(*node.first_child+i-1);
    }
    return result;
}

Result<FragmentPointQuery> adaptive_mother_volume_query(const MotherVolumeAddress& field,const MotherP3& point,AnalysisWork& work){
    const auto before=work.used;FragmentPointQuery out;
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        const auto& a=*field.owner->adaptive;
        const auto touching=adaptive_incident_leaves(a,point,work);
        const auto& grid=a.boxes.front();bool boundary=false,hit=false,other=false;
        for(int axis=0;axis<3;++axis)boundary|=point[axis]==grid.lower[axis]||point[axis]==grid.upper[axis];
        std::optional<Sign> sign;
        for(auto leaf:touching){
            const auto& local=cover(a).leaves()[leaf].donor.partition;
            const bool pure=local.route()==CellRoute::Pure;
            if(!pure&&!sign){
                if(field.owner->strict_section){
                    geometry_internal::Ledger ledger(work);
                    sign=strict_section_sign(*field.owner->strict_section,point,ledger.w);
                    require(sign.has_value(),"ADAPTIVE_MOTHER_VOLUME_SCOPE","exact source comparison must cover this actual closed leaf");
                }else{
                    auto original=finite_internal::original_point_with_work(field.owner->definition,cover(a).request().faces.source,point,work);
                    if(!original)return {std::nullopt,original.diagnostics};
                    sign=source_sign(*original.value);
                    if(*sign==Sign::Unresolved){
                        out.diagnostics=std::move(original.value->diagnostics);
                        if(out.diagnostics.empty())out.diagnostics.push_back({"ADAPTIVE_MOTHER_VOLUME_SIGN","actual original source sign remains unresolved","adaptive mother volume"});
                        out.consumption=difference(work.used,before);return success(std::move(out));
                    }
                }
            }
            bool piece_hit=false;
            for(const auto& region:local.regions()){
                charge_node();
                if(!pure&&*sign!=Sign::Zero&&region.sign!=*sign)continue;
                if(const auto* projection=region.support.projection()){
                    const auto& axes=projection->axes();
                    auto q=finite_internal::area_exact(*projection,{point[axes[0]],point[axes[1]]},work);
                    if(!q)return {std::nullopt,q.diagnostics};
                    if(q.value->state==AreaPointState::Outside)continue;
                    if(q.value->state==AreaPointState::Unresolved){
                        out.diagnostics=std::move(q.value->diagnostics);
                        out.consumption=difference(work.used,before);return success(std::move(out));
                    }
                }
                piece_hit=true;
                const auto value=a.faces.regions.region_at(leaf,region.id);
                const auto parent=a.faces.regions.regions()[value].component;
                hit|=parent==field.volume;other|=parent!=field.volume;
            }
            require(piece_hit,"ADAPTIVE_MOTHER_QUERY_COVER","actual bounded leaf has no source-region coverage for this closed point");
        }
        check_leaf_source_work(work);
        out.state=!hit?FragmentPointState::Outside:boundary||other?FragmentPointState::Boundary:FragmentPointState::Interior;
    }catch(const Failure& error){
        if(is_numeric_environment_failure(error.diagnostic)||!work.failure)return failure<FragmentPointQuery>(error);
        out=finite_internal::stopped<FragmentPointQuery>(work,before);
    }
    out.consumption=difference(work.used,before);return success(std::move(out));
}

const AdaptiveMotherCurve& adaptive_mother_curve(const MotherFeatureAddress& ref){
    const auto& data=*ref.owner->adaptive;
    return data.skeleton.curves.at(ref.feature-data.skeleton.points.size());
}

Result<PiecewiseFeatureQuery> adaptive_mother_feature_query(const MotherFeatureAddress& address,const MotherP3& point,AnalysisWork& work){
    const auto before=work.used;PiecewiseFeatureQuery out;
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        geometry_internal::Ledger ledger(work);
        auto& w=ledger.w;
        const auto& a=*address.owner->adaptive;
        const auto candidate=point_addresses(point,w);
        AlgebraicJointWorkspace kernel(work,JointLimits{});JointMetrics metrics;
        if(address.owner->features.at(address.feature).finite.dimension==0){
            out.hit=same_point(candidate,a.skeleton.points[address.feature],kernel,metrics);
        }else{
            const auto& curve=adaptive_mother_curve(address);
            for(std::size_t i=0;i<curve.charts.size();++i){
                charge_node();
                if(actual_chart_hit(a,curve.charts[i],candidate,kernel,metrics,work)){
                    out.hit=true;charge_record();out.segments.push_back(i);
                }
            }
            if(out.hit)for(auto end:curve.ends)if(same_point(candidate,a.skeleton.points[end],kernel,metrics))out.boundary=true;
        }
        out.state=GeometryQueryState::Complete;
        if(out.hit){
            out.position.exact=geometry_internal::point(point,w);out.position.target_reached=true;
        }
    }catch(const Failure& error){
        if(is_numeric_environment_failure(error.diagnostic))return failure<PiecewiseFeatureQuery>(error);
        out.state=work.failure?GeometryQueryState::Stopped:GeometryQueryState::Unresolved;
        out.diagnostics.push_back(work.failure?*work.failure:error.diagnostic);
    }
    out.consumption=difference(work.used,before);return success(std::move(out));
}

Result<BoundaryPosition> adaptive_mother_point_position(const MotherFeatureAddress& address,const std::string& width,AnalysisWork& work){
    const auto before=work.used;
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        curve_view_internal::Ledger ledger(work);curve_view_internal::positive_width(width,ledger.w);
        require(address.owner->features.at(address.feature).finite.dimension==0,
            "ADAPTIVE_MOTHER_POINT_ADDRESS","vertex query requires the actual original vertex");
        auto out=original_point_location(address.owner->adaptive->skeleton.points.at(address.feature),width,work);
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){return failure<BoundaryPosition>(e);}
}

Result<CurveChartLocation> adaptive_mother_chart_location(const MotherFeatureAddress& ref,std::size_t index,
    const std::string* parameter,ChartEnd end,const std::string& width,AnalysisWork& work){
    const auto before=work.used;CurveChartLocation out;
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        curve_view_internal::Ledger ledger(work);auto& w=ledger.w;
        curve_view_internal::positive_width(width,w);
        const auto& a=*ref.owner->adaptive;
        const auto& native=adaptive_mother_curve(ref).charts.at(index);
        if(parameter){
            const auto value=curve_view_internal::parameter(*parameter,w);
            const auto token=w.text(value);
            const auto q=rational_root(token);const auto& points=a.skeleton.points;
            AlgebraicJointWorkspace kernel(work,JointLimits{});JointMetrics metrics;
            const auto lo=order_roots(q,points[native.points[0]].coordinates[native.axis],kernel,metrics);
            const auto hi=order_roots(q,points[native.points[1]].coordinates[native.axis],kernel,metrics);
            if(lo<0||hi>0)out.membership=ChartMembership::Outside;
            else if(lo==0||hi==0){
                end=lo==0?ChartEnd::Lower:ChartEnd::Upper;
                parameter=nullptr;
            }else{
                out.membership=ChartMembership::Interior;out.backing_piece=0;
                if(const auto* l=std::get_if<AdaptiveMotherLineChart>(&native.source)){
                    const auto& binding=l->analysis.request().binding;
                    AdaptiveCurvePosition at;at.target_reached=true;
                    for(int axis=0;axis<3;++axis)
                        at.lower[axis]=at.upper[axis]=axis==binding.axis?token:original_coordinate(binding.fixed[axis]);
                    out.position=location(at,{});
                }else{
                    auto located=locate_adaptive_curve_with_work(a.restrictions.pieces[std::get<std::size_t>(native.source)],token,width,work);
                    if(located.value)out.position=location(*located.value,located.diagnostics);
                    out.diagnostics=std::move(located.diagnostics);
                }
            }
        }
        if(!parameter){
            const auto upper=end==ChartEnd::Upper?1u:0u;
            out.membership=upper?ChartMembership::UpperLimit:ChartMembership::LowerLimit;
            out.backing_piece=0;
            out.position=original_point_location(a.skeleton.points[native.points[upper]],width,work);
            out.diagnostics=out.position->diagnostics;
        }
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<CurveChartLocation>(e);out.diagnostics.push_back(*work.failure);}
    out.consumption=difference(work.used,before);if(out.position)out.position->consumption=out.consumption;
    return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:05 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
