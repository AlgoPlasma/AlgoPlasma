// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_shared_topology.hpp"
#include "adaptive_shared_curve_overlap.hpp"
#include "adaptive_curve_restrictions_detail.hpp"
#include "adaptive_mother_geometry.hpp"
#include "physical_joint_detail.hpp"
#include "planar_support_detail.hpp"
#include <algorithm>
#include <map>

namespace algoplasma::geometry::implicit::detail {
namespace {
using namespace adaptive_curve_internal;
using Interval=std::array<AlgebraicRootAddress,2>;

Interval parameter_bounds(const AdaptiveSharedArcChart& chart,AlgebraicJointWorkspace& kernel,JointMetrics& metrics){
    const auto axis=chart.arc.vertical?1:0;
    Interval ends{require_joint(kernel.coordinate_address(chart.ends[0],axis),metrics),
                  require_joint(kernel.coordinate_address(chart.ends[1],axis),metrics)};
    require(order_roots(ends[0],ends[1],kernel,metrics)<0,"ADAPTIVE_SHARED_CURVE_TRIM",
        "each actual native chart must have a strictly increasing original parameter domain");
    return ends;
}

JointArcSupport trim(const AdaptiveSharedArcChart& chart,AlgebraicJointWorkspace& kernel,JointMetrics& metrics){
    auto lower=require_joint(kernel.split(chart.arc,chart.ends[0]),metrics);
    require(lower.kind!=JointSplitKind::Outside,"ADAPTIVE_SHARED_CURVE_TRIM",
        "the original chart lower endpoint must belong to the finite native arc");
    auto upper=require_joint(kernel.split(lower.pieces.back(),chart.ends[1]),metrics);
    require(upper.kind!=JointSplitKind::Outside,"ADAPTIVE_SHARED_CURVE_TRIM",
        "the original chart upper endpoint must belong to the finite native arc");
    auto arc=std::move(upper.pieces.front());
    for(std::size_t i=0;i<2;++i)require(require_joint(kernel.compare_points(arc.endpoints[i],chart.ends[i]),metrics)==0,
        "ADAPTIVE_SHARED_CURVE_TRIM","the selected native arc must end at both actual chart endpoints");
    return arc;
}

std::vector<JointArcSupport> in_axes(JointArcSupport source,bool exchange,AlgebraicJointWorkspace& kernel,JointMetrics& metrics){
    charge_record();
    std::vector<JointArcSupport> pending,result;
    if(!exchange){result.push_back(std::move(source));return result;}
    pending.push_back(std::move(source));
    while(!pending.empty()){
        charge_node();auto original=std::move(pending.back());pending.pop_back();
        auto swapped=require_joint(kernel.swap_arc(original),metrics);
        if(auto* transport=std::get_if<JointArcTransport>(&swapped)){
            charge_record();result.push_back(std::move(transport->swapped));continue;
        }
        const auto& events=std::get<JointNeedsSubdivision>(swapped).events;
        const JointCriticalEvent* interior=nullptr;
        for(const auto& event:events){
            charge_node();
            if(event.evidence==JointCriticalEvidence::OriginalArcInterior&&event.original_point){interior=&event;break;}
        }
        require(interior!=nullptr,"ADAPTIVE_SHARED_CURVE_AXIS","chart transport requires a proved original interior subdivision point");
        auto split=require_joint(kernel.split(original,*interior->original_point),metrics);
        require(split.kind==JointSplitKind::Interior&&split.pieces.size()==2,"ADAPTIVE_SHARED_CURVE_AXIS",
            "the exact transport event must divide the actual arc into two finite pieces");
        charge_record(2);pending.push_back(std::move(split.pieces[1]));pending.push_back(std::move(split.pieces[0]));
    }
    return result;
}

const MotherFeatureAddress& address(const ImplicitFeatureRecord& feature){
    const auto* ordered=std::get_if<OrderedFeatureRef>(&ImplicitTopologyAccess::get(feature.geometry).support);
    require(ordered&&ordered->mother(),"ADAPTIVE_SHARED_FEATURE_SUPPORT","a common feature needs both actual shell occurrences");
    return *ordered->mother();
}

using Membership=std::map<std::size_t,std::vector<std::size_t>>;
Membership boundary_membership(const ImplicitTopologySnapshot& graph,const AdaptiveSharedFace& match,std::size_t side,
    AdaptiveSharedFeatureLocation& location){
    location={side,{}};
    Membership incidence;
    for(std::size_t mouth=0;mouth<match.openings.size();++mouth){
        const auto membership=[&](std::size_t feature){
            location.features[side]=feature;
            charge_node();charge_record();auto& entries=incidence[feature];
            if(entries.empty()||entries.back()!=mouth){charge_record();entries.push_back(mouth);}
        };
        const auto& face=graph.faces().at(match.openings[mouth].sides[side].face.ordinal());
        for(const auto& id:face.edge_uses){
            const auto feature=graph.edge_uses().at(id.ordinal()).feature.ordinal();
            membership(feature);
            for(const auto& point:graph.features().at(feature).boundary_features)membership(point.ordinal());
        }
        for(const auto& id:face.point_uses)membership(graph.point_uses().at(id.ordinal()).feature.ordinal());
    }
    return incidence;
}

class CommonBoundary {
public:
    CommonBoundary(const AdaptiveSharedFace& shared,AdaptiveSharedFeatureLocation& location,AnalysisWork& work)
        :shared_(shared),location_(location),work_(work),kernel_(work,JointLimits{}),roots_(comparison_,work,262144){}

    std::vector<AdaptiveSharedFeatureMatch> match(const std::array<ImplicitTopologySnapshot,2>& graphs){
        for(const auto& graph:graphs){
            if(graph.faces().empty())continue;
            const auto* face=ordered_face(graph.faces().front().geometry);
            if(face&&face->mother()&&face->mother()->owner->source){
                tensor_=face->mother()->owner.get();
                const auto& prep=tensor_->source->preparation();
                comparison_.definition=tensor_->definition_identity;
                comparison_.geometry_version=prep.request().faces.geometry_version;
                source_=&prep.request().faces.source;
                break;
            }
        }
        const auto a=boundary_membership(graphs[0],shared_,0,location_);
        const auto b=boundary_membership(graphs[1],shared_,1,location_);
        location_={};
        require(a.size()==b.size(),"ADAPTIVE_SHARED_FEATURE_COVERAGE","both shell restrictions must expose the same physical boundary inventory");
        std::vector<AdaptiveSharedFeatureMatch> result;
        std::map<std::size_t,std::size_t> points;
        std::vector<bool> used;
        charge_record(graphs[1].features().size());used.resize(graphs[1].features().size());
        for(int dimension=0;dimension<=1;++dimension)for(const auto& [i,openings]:a){
            location_={0,{i,{}}};
            charge_node();const auto& first=graphs[0].features()[i];
            if(first.dimension!=dimension)continue;
            std::optional<std::pair<std::size_t,int>> mate;
            bool unproved=false;
            for(const auto& [j,other]:b){
                location_={std::nullopt,{i,j}};
                charge_node();const auto& second=graphs[1].features()[j];
                if(second.dimension!=dimension||other!=openings)continue;
                std::optional<int> orient;
                if(dimension==0){if(same_point(address(first),address(second)))orient=1;}
                else orient=curve_match(first,second,points,unproved);
                if(!orient)continue;
                require(!mate,"ADAPTIVE_SHARED_FEATURE_BIJECTION","two distinct opposite occurrences cannot represent one physical feature");
                mate={{j,*orient}};
            }
            location_={0,{i,mate?std::optional<std::size_t>(mate->first):std::nullopt}};
            require(mate||!unproved,"ADAPTIVE_SHARED_CURVE_UNRESOLVED",
                "the actual ends agree but the complete original curves lack a common finite support proof");
            require(mate&&!used[mate->first],"ADAPTIVE_SHARED_FEATURE_BIJECTION",
                "every physical point and positive-length boundary curve needs just one opposite occurrence");
            used[mate->first]=true;
            if(!dimension){charge_record();points.emplace(i,mate->first);}
            charge_record();result.push_back({{i,mate->first},mate->second});
        }
        require(result.size()==b.size(),"ADAPTIVE_SHARED_FEATURE_COVERAGE","an actual opposite boundary feature was not covered");
        return result;
    }

private:
    const AdaptiveSharedFace& shared_;
    AdaptiveSharedFeatureLocation& location_;
    AnalysisWork& work_;
    AlgebraicJointWorkspace kernel_;
    JointMetrics metrics_;
    ComparisonGeometry comparison_;
    RootEquivalence roots_;
    const MotherGeometryContext* tensor_=nullptr;
    const SourceId* source_=nullptr;
    std::optional<::algoplasma::geometry::implicit::Prepared> prepared_;

    int order(const AlgebraicRootAddress& a,const AlgebraicRootAddress& b){
        return order_roots(a,b,kernel_,metrics_);
    }

    bool same_point(const MotherFeatureAddress& a,const MotherFeatureAddress& b){
        if(!a.owner->adaptive||!b.owner->adaptive){
            for(const auto* endpoint:{&a,&b})if(endpoint->owner->adaptive&&
                endpoint->owner->adaptive->skeleton.points.at(endpoint->feature).role!=AdaptivePointRole::Ordinary)return false;
            return same_finite_point(a,b);
        }
        const auto& x=a.owner->adaptive->skeleton.points.at(a.feature).coordinates;
        const auto& y=b.owner->adaptive->skeleton.points.at(b.feature).coordinates;
        const auto n=shared_.chart.normal_axis;
        const auto fixed=rational_root(original_coordinate(shared_.chart.fixed));
        if(order(x[n],fixed)||order(y[n],fixed))return false;
        for(int axis=0;axis<3;++axis)if(order(x[axis],y[axis]))return false;
        const auto left=a.owner->adaptive->skeleton.points.at(a.feature).role;
        const auto right=b.owner->adaptive->skeleton.points.at(b.feature).role;
        if(left==AdaptivePointRole::Ordinary&&right==AdaptivePointRole::Ordinary)return true;
        // Both shells have the identical point on the same matched opening.
        // Exactly one shell must also own the tangent EB surface.
        return (left==AdaptivePointRole::WallOnly&&right==AdaptivePointRole::WallAndSurface)||
               (right==AdaptivePointRole::WallOnly&&left==AdaptivePointRole::WallAndSurface);
    }

    bool same_scalar(const BoundaryCoordinate& a,const BoundaryCoordinate& b){
        if(a.root()&&b.root()){
            const auto x=a.root()->analysis(),y=b.root()->analysis();
            const auto& xs=a.root()->support().uniqueness_scope();
            const auto& ys=b.root()->support().uniqueness_scope();
            charge_comparison();
            if(xs.certified&&ys.certified&&xs.sources.size()==1&&xs.sources==ys.sources&&
               *x.key().definition==*y.key().definition&&x.key().geometry_version==y.key().geometry_version&&
               x.binding().axis==y.binding().axis&&x.exact_fixed()==y.exact_fixed()){
                const auto& u=x.partition().roots().at(a.root()->ordinal()).location;
                const auto& v=y.partition().roots().at(b.root()->ordinal()).location;
                const auto contains=[](const RootScope& scope,const RootLocation& loc){
                    charge_comparison();charge_comparison();
                    return Rational(scope.lower)<=Rational(loc.lower)&&Rational(loc.upper)<=Rational(scope.upper);
                };
                // One original uniqueness scope containing the other actual
                // root is sufficient, even when the source intervals differ.
                if(contains(xs,v)||contains(ys,u))return true;
            }
        }
        const auto relation=roots_.compare(a,b);
        require(relation!=RootOrder::Unresolved,"ADAPTIVE_SHARED_POINT_UNRESOLVED","the exact original shared endpoints could not be compared");
        return relation==RootOrder::Equal;
    }

    bool same_finite_point(const MotherFeatureAddress& a,const MotherFeatureAddress& b){
        const auto& first=a.owner->adaptive?b:a;
        const auto& second=a.owner->adaptive?a:b;
        const auto& x=first.owner->features.at(first.feature).point->coordinates();
        const auto normal=shared_.chart.normal_axis;
        const auto fixed=original_coordinate(shared_.chart.fixed);
        if(!same_scalar(x[normal],BoundaryAccess::rational(fixed)))return false;
        if(!second.owner->adaptive){
            const auto& y=second.owner->features.at(second.feature).point->coordinates();
            for(int axis=0;axis<3;++axis)if(!same_scalar(x[axis],y[axis]))return false;
            return true;
        }
        const auto& y=second.owner->adaptive->skeleton.points.at(second.feature).coordinates;
        if(order(y[normal],rational_root(fixed)))return false;
        for(const auto axis:shared_.chart.axes){
            if(x[axis].rational()){
                if(order(rational_root(*x[axis].rational()),y[axis]))return false;
            }else if(x[axis].root()){
                if(order(require_joint(scalar_address_with_work(*x[axis].root(),JointLimits{},work_),metrics_),y[axis]))return false;
            }else{
                const auto actual=joint_geometry(x[axis].joint()->point);
                if(actual.chart->normal_axis==axis){
                    if(order(rational_root(original_coordinate(actual.chart->fixed)),y[axis]))return false;
                }else if(order(require_joint(kernel_.coordinate_address(*actual.point,actual.chart->axes[0]==axis?0:1),metrics_),y[axis]))return false;
            }
        }
        return true;
    }

    FunctionRange range(const FaceChart& box){
        if(!prepared_){
            auto original=prepare(tensor_->definition);
            rethrow_numeric_environment_failure(original.diagnostics);
            if(!original){const auto& reason=original.diagnostics.front();fail(reason.code,reason.message,reason.location);}
            prepared_=std::move(*original.value);
        }
        std::array<std::string,3> lo,hi;
        lo[box.normal_axis]=hi[box.normal_axis]=box.fixed;
        for(std::size_t t=0;t<2;++t){lo[box.axes[t]]=box.lower[t];hi[box.axes[t]]=box.upper[t];}
        return cell_range(*prepared_,*source_,lo,hi);
    }

    bool on_plane(const FaceChart& box){
        charge_comparison();
        return box.normal_axis==shared_.chart.normal_axis&&compare_parameters(box.fixed,shared_.chart.fixed)==0;
    }

    bool strict_on_plane(const FaceChart& box){
        if(!on_plane(box))return false;
        const auto proof=range(box);
        if(proof.domain!=Domain::Valid||proof.smoothness!=Smoothness::Smooth||!proof.derivative)return false;
        for(const auto axis:shared_.chart.axes){
            const auto& bound=(*proof.derivative)[axis];
            if(bound.lower>0||bound.upper<0)return true;
        }
        return false;
    }

    struct CurveProof {std::optional<int> line_axis;bool regular=false;};

    CurveProof finite_curve(const MotherFeatureAddress& owner){
        std::optional<int> line;
        int line_direction=0;
        bool all_lines=true,all_regular=true;
        const auto check=[&](int axis,int direction,bool straight,bool regular){
            if(!line){line=axis;line_direction=direction;}
            all_lines=all_lines&&straight&&axis==*line&&direction==line_direction;
            all_regular=all_regular&&regular;
        };
        const auto normal=shared_.chart.normal_axis;
        const auto fixed=original_coordinate(shared_.chart.fixed);
        if(owner.owner->adaptive){
            const auto& data=*owner.owner->adaptive;
            for(const auto& chart:adaptive_mother_curve(owner).charts){
                charge_node();
                if(const auto* edge=std::get_if<AdaptiveMotherLineChart>(&chart.source)){
                    check(chart.axis,chart.direction,chart.axis!=normal&&
                        original_coordinate(edge->analysis.request().binding.fixed[normal])==fixed,false);
                }else{
                    const auto& piece=data.restrictions.pieces.at(std::get<std::size_t>(chart.source));
                    check(chart.axis,chart.direction,false,strict_on_plane(piece.plane->chart));
                }
            }
        }else for(const auto& span:owner.owner->features.at(owner.feature).spans){
            for(const auto& chart:owner.owner->source->curves().at(span.source_curve).charts()){
                charge_node();const auto& raw=ComplexAccess::get(chart).query;
                const auto axis=chart.parameter_axis();
                const auto direction=span.direction*chart.direction();
                if(raw.kind==CurveQueryKind::GridEdge){
                    check(axis,direction,axis!=normal&&raw.edge->analysis.exact_fixed()[normal]==fixed,false);
                }else if(raw.kind==CurveQueryKind::Ordinary){
                    const auto& proof=*PlanarAccess::get(*raw.ordinary).context;
                    const auto* derivative=proof.monotone?&proof.monotone->derivative:nullptr;
                    check(axis,direction,false,on_plane(raw.chart)&&proof.request.source==*source_&&derivative&&
                        (derivative->lower>0||derivative->upper<0));
                }else{
                    bool straight=raw.kind==CurveQueryKind::Product&&on_plane(raw.chart);
                    check(axis,direction,straight,raw.face&&raw.face->source()==*source_&&strict_on_plane(raw.chart));
                }
            }
        }
        return {all_lines?line:std::nullopt,all_regular};
    }


    Interval domain(const MotherFeatureAddress& root,const AdaptiveMotherChart& c) const{
        const auto& points=root.owner->adaptive->skeleton.points;
        return {points.at(c.points[0]).coordinates[c.axis],points.at(c.points[1]).coordinates[c.axis]};
    }

    bool carries(const AdaptiveCurvePiece& piece) const{
        const auto& chart=piece.plane->chart;
        if(chart.normal_axis!=shared_.chart.normal_axis||chart.axes!=shared_.chart.axes)return false;
        charge_comparison();return compare_parameters(chart.fixed,shared_.chart.fixed)==0;
    }

    AdaptiveSharedArcChart native_chart(const MotherFeatureAddress& owner,const AdaptiveMotherChart& chart){
        const auto& data=*owner.owner->adaptive;
        const auto& source=data.restrictions.pieces.at(std::get<std::size_t>(chart.source));
        require(carries(source),"ADAPTIVE_SHARED_CURVE_PLANE","the genuine native restriction must lie on the same physical plane");
        const auto axes=source.swapped?std::array<int,2>{shared_.chart.axes[1],shared_.chart.axes[0]}:shared_.chart.axes;
        require(axes[source.arc.vertical?1:0]==chart.axis&&source.parameter_axis==chart.axis,
            "ADAPTIVE_SHARED_CURVE_PARAMETER","the finite original chart must use its proved native parameter");
        const auto fixed=rational_root(original_coordinate(shared_.chart.fixed));
        const auto endpoint=[&](std::size_t point){
            const auto& xyz=data.skeleton.points.at(point).coordinates;
            require(order(xyz[shared_.chart.normal_axis],fixed)==0,"ADAPTIVE_SHARED_CURVE_PLANE",
                "each actual native chart endpoint must lie on the shared plane");
            return encode_point({xyz[axes[0]],xyz[axes[1]]},work_);
        };
        return {source.arc,axes,{endpoint(chart.points[0]),endpoint(chart.points[1])}};
    }

    std::vector<AdaptiveSharedArcOverlap> overlap(const MotherFeatureAddress& a,const AdaptiveMotherChart& first,
        const MotherFeatureAddress& b,const AdaptiveMotherChart& second){
        if(first.axis==shared_.chart.normal_axis||second.axis==shared_.chart.normal_axis)return {};
        std::optional<Interval> common_parameter;
        if(first.axis==second.axis){
            const auto x=domain(a,first),y=domain(b,second);
            const auto& lo=order(x[0],y[0])<0?y[0]:x[0];
            const auto& hi=order(x[1],y[1])<0?x[1]:y[1];
            if(order(lo,hi)>=0)return {};
            charge_record();common_parameter=Interval{lo,hi};
        }
        const auto* line=std::get_if<AdaptiveMotherLineChart>(&first.source);
        const auto* other_line=std::get_if<AdaptiveMotherLineChart>(&second.source);
        if(line||other_line){
            if(!line||!other_line||!common_parameter)return {};
            const auto normal=shared_.chart.normal_axis;
            charge_comparison();
            if(compare_parameters(line->analysis.request().binding.fixed[normal],shared_.chart.fixed)!=0)return {};
            for(int axis=0;axis<3;++axis)if(axis!=first.axis){
                charge_comparison();
                if(compare_parameters(line->analysis.request().binding.fixed[axis],
                                      other_line->analysis.request().binding.fixed[axis])!=0)return {};
            }
            charge_record();return {{{*common_parameter,*common_parameter},1}};
        }
        const auto x=native_chart(a,first),y=native_chart(b,second);
        return overlap_adaptive_shared_arcs(x,y,kernel_,metrics_);
    }

    bool covered(std::size_t side,std::size_t feature,const MotherFeatureAddress& owner,
                 const AdaptiveMotherCurve& curve,std::vector<std::vector<Interval>>& clips){
        location_={side,{}};location_.features[side]=feature;
        for(std::size_t i=0;i<curve.charts.size();++i){
            location_.charts[side]=i;
            charge_node();const auto bounds=domain(owner,curve.charts[i]);
            auto& sort=clips[i];
            std::sort(sort.begin(),sort.end(),[&](const auto& a,const auto& b){return order(a[0],b[0])<0;});
            const auto* previous=&bounds[0];
            for(const auto& interval:sort){charge_node();if(order(*previous,interval[0]))return false;previous=&interval[1];}
            if(order(*previous,bounds[1]))return false;
        }
        return true;
    }

    std::optional<int> curve_match(const ImplicitFeatureRecord& a,const ImplicitFeatureRecord& b,
        const std::map<std::size_t,std::size_t>& points,bool& unproved){
        if(a.boundary_features.size()!=b.boundary_features.size())return {};
        std::optional<int> orientation;
        if(a.boundary_features.size()==2){
            const auto first=points.at(a.boundary_features.front().ordinal());
            const auto last=points.at(a.boundary_features.back().ordinal());
            const auto& target=b.boundary_features;
            if(first==target[0].ordinal()&&last==target[1].ordinal())orientation=1;
            else if(first==target[1].ordinal()&&last==target[0].ordinal())orientation=-1;
            else return {};
        }
        const auto& x=address(a);const auto& y=address(b);
        if(!x.owner->adaptive||!y.owner->adaptive){
            if(!orientation)return {};
            const auto first=finite_curve(x),second=finite_curve(y);
            // Two complete collinear open chains with the same true ends
            // cover the same finite segment. The source case allows different
            // proof subdivisions and different physical parameter axes.
            if(first.line_axis&&first.line_axis==second.line_axis)return orientation;
            // Orient the two axes by their weak derivative signs. On a line
            // of constant oriented coordinate difference, the source is
            // monotone. Two zeros there would force both directional
            // derivatives to vanish along the segment, contradicting a
            // strict tangential derivative at a certified chart point.
            // Each connected regular arc is therefore a graph over that
            // difference, on the interval determined by its true ends.
            if(first.regular&&second.regular&&shared_.oriented_tangents)return orientation;
            unproved=true;
            return {};
        }
        const auto& xc=adaptive_mother_curve(x);const auto& yc=adaptive_mother_curve(y);
        charge_record(mother_sum(xc.charts.size(),yc.charts.size()));
        std::vector<std::vector<Interval>> x_clip(xc.charts.size()),y_clip(yc.charts.size());
        for(std::size_t i=0;i<xc.charts.size();++i)for(std::size_t j=0;j<yc.charts.size();++j){
            location_.charts={i,j};
            charge_node();const auto& u=xc.charts[i];const auto& v=yc.charts[j];
            auto intervals=overlap(x,u,y,v);
            for(auto& interval:intervals){
                charge_node();const auto relative=u.direction*v.direction*interval.parameter_direction;
                if(orientation&&*orientation!=relative)return {};
                orientation=relative;
                charge_record(2);x_clip[i].push_back(std::move(interval.ranges[0]));y_clip[j].push_back(std::move(interval.ranges[1]));
            }
        }
        if(!orientation||!covered(0,a.id.ordinal(),x,xc,x_clip)||!covered(1,b.id.ordinal(),y,yc,y_clip))return {};
        check_leaf_source_work(work_);
        return orientation;
    }
};
}

std::vector<AdaptiveSharedArcOverlap> overlap_adaptive_shared_arcs(const AdaptiveSharedArcChart& first,
    const AdaptiveSharedArcChart& second,AlgebraicJointWorkspace& kernel,JointMetrics& metrics){
    const bool exchange=first.axes!=second.axes;
    require(first.axes[0]!=first.axes[1]&&(!exchange||(first.axes[0]==second.axes[1]&&first.axes[1]==second.axes[0])),
        "ADAPTIVE_SHARED_CURVE_AXIS","original curve charts must use the same two physical plane axes");
    const auto a_domain=parameter_bounds(first,kernel,metrics),b_domain=parameter_bounds(second,kernel,metrics);
    const auto a=trim(first,kernel,metrics);
    auto b=in_axes(trim(second,kernel,metrics),exchange,kernel,metrics);
    const auto second_axis=second.arc.vertical?1:0;
    const std::array<int,2> parameters{first.arc.vertical?1:0,exchange?1-second_axis:second_axis};
    std::vector<AdaptiveSharedArcOverlap> result;
    for(const auto& arc:b){
        const auto contacts=require_joint(kernel.intersect(a,arc),metrics);
        for(const auto& hit:contacts)if(const auto* overlap=std::get_if<JointArcSupport>(&hit)){
            charge_node();
            AdaptiveSharedArcOverlap item{{},1};
            for(std::size_t side=0;side<2;++side){
                auto& range=item.ranges[side];
                for(std::size_t end=0;end<2;++end)
                    range[end]=require_joint(kernel.coordinate_address(overlap->endpoints[end],parameters[side]),metrics);
                const auto order=order_roots(range[0],range[1],kernel,metrics);
                require(order!=0,"ADAPTIVE_SHARED_CURVE_PARAMETER","positive physical overlap must use a strictly monotone parameter on both actual charts");
                if(order>0){item.parameter_direction*=-1;std::swap(range[0],range[1]);}
                const auto& whole=side==0?a_domain:b_domain;
                require(order_roots(whole[0],range[0],kernel,metrics)<=0&&order_roots(range[1],whole[1],kernel,metrics)<=0,
                    "ADAPTIVE_SHARED_CURVE_TRIM","the positive physical overlap must be inside both original finite domains");
            }
            charge_record();result.push_back(std::move(item));
        }
    }
    return result;
}

std::vector<AdaptiveSharedFeatureMatch> match_adaptive_shared_features(
    const std::array<ImplicitTopologySnapshot,2>& graphs,const AdaptiveSharedFace& face,AdaptiveSharedFeatureLocation& location,AnalysisWork& work){
    check_leaf_source_work(work);AnalysisScope scope(work);
    auto result=CommonBoundary(face,location,work).match(graphs);
    location={};return result;
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)
