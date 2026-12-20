// SPDX-License-Identifier: GPL-3.0-only
#include "area_support_detail.hpp"
#include "stratified_selection_detail.hpp"
#include "adaptive_curve_restrictions_detail.hpp"
#include "local_cell_analysis_detail.hpp"
#include "planar_algebraic_detail.hpp"
#include <algorithm>
#include <map>
#include <tuple>

namespace algoplasma::geometry::implicit::detail::adaptive_curve_internal {
std::vector<JointArcTransport> split_native_curve_projection(JointArcSupport arc,AlgebraicJointWorkspace& kernel,JointMetrics& metrics){
    const int native=arc.vertical?1:0;
    const auto direction=[&](const JointArcSupport& piece,int axis){
        return -require_joint(kernel.compare_coordinates(piece.endpoints[0],axis,piece.endpoints[1],axis),metrics);
    };
    const auto equal=[&](const auto& a,const auto& b){
        return require_joint(kernel.compare_points(a,b),metrics)==0;
    };
    std::vector<JointArcTransport> result;
    std::vector<JointArcSupport> pending;
    charge_record();pending.push_back(std::move(arc));
    while(!pending.empty()){
        charge_node();
        auto current=std::move(pending.back());pending.pop_back();
        auto changed=require_joint(kernel.swap_arc(current),metrics);
        if(auto* transport=std::get_if<JointArcTransport>(&changed)){
            const int axis=transport->swapped.vertical?0:1;
            const auto sign=direction(current,1-native);
            require((transport->direction==1||transport->direction==-1)&&
                    (axis==native?sign==0:sign==transport->direction),
                "ADAPTIVE_CURVE_AXIS","the alternate projection must keep the actual transport direction or be constant");
            charge_record();result.push_back(std::move(*transport));
            continue;
        }
        const AlgebraicPointSupport* cut=nullptr;
        for(const auto& event:std::get<JointNeedsSubdivision>(changed).events){
            charge_node();
            if(event.evidence==JointCriticalEvidence::OriginalArcInterior&&event.original_point){
                cut=&*event.original_point;break;
            }
        }
        require(cut,"ADAPTIVE_CURVE_AXIS","a subdivision needs an exact interior point of the actual original arc");
        auto halves=require_joint(kernel.split(current,*cut),metrics);
        require(halves.kind==JointSplitKind::Interior&&halves.pieces.size()==2,
            "ADAPTIVE_CURVE_AXIS","the certified original event must cut the actual finite arc in two");
        auto& lo=halves.pieces[0];auto& hi=halves.pieces[1];
        require(lo.vertical==current.vertical&&hi.vertical==current.vertical&&
                equal(lo.endpoints[0],current.endpoints[0])&&equal(lo.endpoints[1],*cut)&&
                equal(hi.endpoints[0],*cut)&&equal(hi.endpoints[1],current.endpoints[1])&&
                direction(lo,native)==1&&direction(hi,native)==1,
            "ADAPTIVE_CURVE_AXIS","the two positive-length children must cover the original arc in native parameter order");
        charge_record(2);pending.push_back(std::move(hi));pending.push_back(std::move(lo));
    }
    return result;
}
}

namespace algoplasma::geometry::implicit::detail {
namespace {
using namespace adaptive_curve_internal;
constexpr const char* face_trace="adaptive_face_zero";

Sign sign(const StratifiedCell& cell,const TraceKey& key){
    for(const auto& value:cell.signs){charge_node();if(value.trace==key)return value.sign;}
    return Sign::Unresolved;
}

TraceKey original_trace(const AreaBoundaryRef& boundary){
    if(const auto* p=boundary.algebraic_partition())return p->planes().front().spec.key;
    if(const auto* p=boundary.affine_partition())return p->planes().front().spec.key;
    return boundary.product_partition()->planes().front().spec.key;
}

bool original_zero(const AreaBoundaryRef& boundary){
    if(boundary.ordinary_curve())return true;
    if(const auto* point=boundary.ordinary_point())return point->source_sign==Sign::Zero;
    if(const auto* interval=boundary.ordinary_interval()){
        for(const auto& source:interval->signs){charge_node();if(source.sign==Sign::Zero)return true;}
        return false;
    }
    if(const auto* cell=boundary.stratum())return sign(*cell,original_trace(boundary))==Sign::Zero;
    return false;
}

struct CoveredSegment {
    std::array<AlgebraicRootAddress,2> interval;
    std::size_t piece;
};

struct AreaCandidate {
    AdaptiveCurveAreaUse use;
    OriginalDomain domain;
    std::vector<CoveredSegment> covered;
};

struct RootCandidate {
    AdaptiveCurveRootUse use;
    OriginalDomain domain;
};

struct RootPiece {
    const RootCandidate* root;
    JointArcSupport arc;
};

struct RootCoverage {
    OriginalDomain domain;
    std::vector<CoveredSegment> intervals;
};

struct OccurrenceOrder {
    template<class T> bool operator()(const T& first,const T& second) const{charge_comparison();return first<second;}
};

class Restrictions {
public:
    Restrictions(const AdaptiveLeafFacesOutcome& source,const AdaptiveCurveLimits& limits,AnalysisWork& work,AdaptiveCurveOutcome& out,
            const CartesianGrid3* grid)
        :source_(source),grid_(grid),limits_(limits),work_(work),out_(out),kernel_(work,JointLimits{}){}

    void build(){
        validate_adaptive_leaf_face_inventory_with_work(source_,work_);
        charge_record();out_.finite_inventory=source_.finite_inventory();
        for(const auto& face:source_.faces){
            out_.failed_face=face.id;
            check_leaf_source_work(work_);charge_node();
            build_face(face);
        }
        out_.failed_face.reset();
        for(auto& [key,coverage]:root_coverage_){
            const auto [leaf,surface,boundary,normal]=key;
            const AdaptiveCurveRootAddress address{leaf,surface,boundary,normal};
            out_.failed_root=address;
            verify_intervals(coverage.intervals,coverage.domain,"ADAPTIVE_CURVE_ROOT_COVERAGE");
            charge_record();
            out_.root_tracks.push_back({address,coverage.domain.axis,piece_order(coverage.intervals)});
        }
        out_.failed_root.reset();
        check_leaf_source_work(work_);
        AdaptiveCurveInventoryAccess::seal(out_);
        out_.complete=true;
    }

private:
    const AdaptiveLeafFacesOutcome& source_;
    const CartesianGrid3* grid_;
    const AdaptiveCurveLimits& limits_;
    AnalysisWork& work_;
    AdaptiveCurveOutcome& out_;
    AlgebraicJointWorkspace kernel_;
    JointMetrics metrics_;
    // A curve on a box edge may be incident on two different finite planes.
    std::map<std::tuple<std::size_t,std::size_t,std::size_t,int>,RootCoverage,OccurrenceOrder> root_coverage_;

    std::vector<std::size_t> piece_order(const std::vector<CoveredSegment>& coverage){
        charge_record(coverage.size());
        std::vector<std::size_t> pieces;pieces.reserve(coverage.size());
        for(const auto& interval:coverage){charge_node();pieces.push_back(interval.piece);}
        return pieces;
    }

    AlgebraicRootAddress axis_at(const JointArcSupport& arc,const FaceChart& chart,std::size_t end,int physical){
        const int local=chart.axes[0]==physical?0:1;
        require(chart.axes[local]==physical,"ADAPTIVE_CURVE_PARAMETER","curve parameter must be tangent to its actual plane");
        return require_joint(kernel_.coordinate_address(arc.endpoints[end],local),metrics_);
    }

    std::pair<int,std::array<AlgebraicRootAddress,2>> projected(const JointArcSupport& arc,const FaceChart& chart,int axis){
        std::array<AlgebraicRootAddress,2> range{axis_at(arc,chart,0,axis),axis_at(arc,chart,1,axis)};
        const auto order=order_roots(range[0],range[1],kernel_,metrics_);
        if(order>0)std::swap(range[0],range[1]);
        return {-order,std::move(range)};
    }

    void verify_intervals(std::vector<CoveredSegment>& coverage,const OriginalDomain& domain,const char* code){
        require(!coverage.empty(),code,"actual positive-length shared restrictions must cover the bound original occurrence");
        std::sort(coverage.begin(),coverage.end(),[&](const auto& a,const auto& b){
            return order_roots(a.interval[0],b.interval[0],kernel_,metrics_)<0;
        });
        const auto* next=&domain.limits[0];
        for(const auto& segment:coverage){
            charge_node();
            const auto& interval=segment.interval;
            require(order_roots(*next,interval[0],kernel_,metrics_)==0&&order_roots(interval[0],interval[1],kernel_,metrics_)<0,
                code,"restricted occurrences must meet at exact ends and cannot overlap or leave gaps");
            next=&interval[1];
        }
        require(order_roots(*next,domain.limits[1],kernel_,metrics_)==0,code,"shared restrictions must reach the original upper endpoint");
    }

    std::vector<JointIntersection> intersect(const JointArcSupport& a,const JointArcSupport& b){
        require(out_.intersections<limits_.maximum_intersections,"ADAPTIVE_CURVE_INTERSECTION_BUDGET","finite intersection count exceeds capacity");
        ++out_.intersections;
        return require_joint(kernel_.intersect(a,b),metrics_);
    }

    std::vector<AreaCandidate> area_candidates(const AdaptiveLeafFace& face){
        std::vector<AreaCandidate> out;
        for(std::size_t patch=0;patch<face.patches.size();++patch){
            const auto& support=face.patches[patch].support;
            const auto& boundary=support.area().boundary();
            for(std::size_t i=0;i<boundary.size();++i){
                charge_node();const auto& original=boundary[i];
                if(original.dimension()!=1||!original_zero(original))continue;
                auto domain=projection_domain(original,face.chart.axes,kernel_,work_,metrics_);
                charge_record();
                out.push_back({{patch,i,support,original,domain.axis,0},std::move(domain),{}});
            }
        }
        return out;
    }

    std::vector<RootCandidate> root_candidates(const AdaptiveLeafFace& face,std::size_t slot){
        std::vector<RootCandidate> out;
        if(!face.leaves[slot])return out;
        const auto index=*face.leaves[slot];
        const auto& leaf=source_.cover.leaves()[index].donor.partition;
        const auto& req=leaf.request();
        const auto& chart=face.chart;
        require(same_coordinate(chart.fixed,slot==0?req.upper[chart.normal_axis]:req.lower[chart.normal_axis]),
            "ADAPTIVE_CURVE_CARRIER","leaf occurrence must be on this exact physical plane");
        for(std::size_t t=0;t<2;++t){
            const auto axis=chart.axes[t];
            require(original_rational(req.lower[axis],4096)<=original_rational(chart.lower[t],4096)&&
                    original_rational(chart.upper[t],4096)<=original_rational(req.upper[axis],4096),
                "ADAPTIVE_CURVE_CARRIER","tile must be contained in the real leaf face");
        }
        const auto& axes=leaf.projection_axes();
        for(const auto& surface:leaf.root_surfaces()){
            charge_node();
            const auto& mono=*leaf.monotonicity();
            require(mono.derivative.lower>0||mono.derivative.upper<0,
                "ADAPTIVE_CURVE_FIBER","original leaf closure requires a strict closed fiber");
            const bool endpoint=mono.axis==chart.normal_axis;
            const TraceKey trace{(slot==0)==mono.increasing?"cell_max":"cell_min"};
            const int edge_axis=axes[0]==chart.normal_axis?0:1;
            const auto edge=static_cast<RectangleEdge>(2*edge_axis+(slot==0?1:0));
            const auto& boundaries=surface.support.projection_boundary();
            for(std::size_t i=0;i<boundaries.size();++i){
                charge_node();
                const auto& boundary=boundaries[i];const auto* s=boundary.stratum();
                if(boundary.dimension()!=1||!s)continue;
                if(endpoint){
                    if(sign(*s,trace)!=Sign::Zero)continue;
                    require(axes==chart.axes,"ADAPTIVE_CURVE_CARRIER","endpoint curve must resolve the same projected physical axes");
                    const auto check_trace=[&](const auto& owner){
                        for(const auto& p:owner.planes()){
                            charge_node();
                            if(p.spec.key==trace)return p.spec.source==source_.cover.request().faces.source&&
                                same_coordinate(p.spec.fixed,chart.fixed);
                        }
                        return false;
                    };
                    const bool actual=boundary.algebraic_partition()?check_trace(*boundary.algebraic_partition()):
                        boundary.product_partition()?check_trace(*boundary.product_partition()):check_trace(*boundary.affine_partition());
                    require(actual,"ADAPTIVE_CURVE_CARRIER","endpoint-zero evidence must be the original source on this exact plane");
                }else{
                    if(boundary.request_edges().size()!=1||boundary.request_edges().front()!=edge)continue;
                }
                auto domain=projection_domain(boundary,axes,kernel_,work_,metrics_);
                if(!endpoint)require(domain.axis==chart.axes[0]||domain.axis==chart.axes[1],
                    "ADAPTIVE_CURVE_CARRIER","side lift parameter must be tangent to the common physical plane");
                charge_record();
                out.push_back({{index,surface.id,i,{surface.negative_region,surface.positive_region},surface.support,boundary,
                    endpoint?AdaptiveCurveLift::Endpoint:AdaptiveCurveLift::Side,domain.axis,0},std::move(domain)});
                const auto address=std::make_tuple(index,surface.id,i,chart.normal_axis);
                if(root_coverage_.find(address)==root_coverage_.end()){
                    charge_record(3);root_coverage_.emplace(address,RootCoverage{out.back().domain,{}});
                }
            }
        }
        return out;
    }

    enum class DomainRelation { Disjoint, Included, Overlap };
    DomainRelation relation(const std::array<AlgebraicRootAddress,2>& range,const OriginalDomain& original){
        if(order_roots(range[1],original.limits[0],kernel_,metrics_)<=0||
           order_roots(range[0],original.limits[1],kernel_,metrics_)>=0)return DomainRelation::Disjoint;
        const bool included=order_roots(range[0],original.limits[0],kernel_,metrics_)>=0&&
            order_roots(range[1],original.limits[1],kernel_,metrics_)<=0;
        return included?DomainRelation::Included:DomainRelation::Overlap;
    }

    JointArcSupport straight(const AreaBoundaryRef& boundary,const OriginalDomain& domain,const FaceChart& chart){
        const auto& source=*boundary.stratum();
        require(source.boundary.size()==2,"ADAPTIVE_CURVE_ENDPOINT","straight arc must have its original endpoint occurrences");
        auto first=embedded_coordinates(boundary,source.boundary[0],kernel_,work_,metrics_);
        auto last=embedded_coordinates(boundary,source.boundary[1],kernel_,work_,metrics_);
        const int axis=chart.axes[0]==domain.axis?0:1;
        if(order_roots(first[axis],last[axis],kernel_,metrics_)>0)std::swap(first,last);
        auto a=encode_point(first,work_),b=encode_point(last,work_);
        AlgebraicPolynomial carrier;
        int branch=0;
        if(boundary.product_partition()){
            const auto& fixed=first[1-axis];
            require(order_roots(fixed,last[1-axis],kernel_,metrics_)==0,
                "ADAPTIVE_CURVE_FACTOR","actual product edge must have one exact constant coordinate");
            charge_record(fixed.polynomial.size());
            for(std::size_t power=0;power<fixed.polynomial.size();++power){
                charge_node();
                if(Integer(fixed.polynomial[power])==0)continue;
                const auto p=static_cast<unsigned>(power);
                carrier.terms.push_back({axis==1?p:0u,axis==0?p:0u,fixed.polynomial[power]});
            }
            branch=static_cast<int>(a.fiber_ordinal);
        }else{
            const Rational x(first[0].lower),y(first[1].lower),dx=Rational(last[0].lower)-x,dy=Rational(last[1].lower)-y;
            require(dx!=0||dy!=0,"ADAPTIVE_CURVE_LENGTH","actual affine arc needs positive extent");
            const Rational constant=dx*y-dy*x;
            charge_record(3);
            if(constant!=0)carrier.terms.push_back({0,0,text(constant)});
            if(dx!=0)carrier.terms.push_back({0,1,text(Rational(-dx))});
            if(dy!=0)carrier.terms.push_back({1,0,text(dy)});
        }
        if(axis==1)branch=-1;
        charge_record();
        return {std::move(carrier),{std::move(a),std::move(b)},axis==1,branch,{branch,branch}};
    }

    JointArcSupport request_line(const AreaBoundaryRef& boundary,const OriginalDomain& domain,const FaceChart& chart){
        const auto& trace=*boundary.ordinary_trace();
        const auto& binding=trace.partition.request().binding;
        const auto edge=static_cast<int>(trace.edge);
        const int fixed=edge/2,free=1-fixed;
        const auto& token=edge%2==0?chart.lower[fixed]:chart.upper[fixed];
        require(binding.axis==domain.axis&&chart.axes[free]==domain.axis&&
                same_coordinate(binding.fixed[chart.normal_axis],chart.fixed)&&
                same_coordinate(binding.fixed[chart.axes[fixed]],token),
            "ADAPTIVE_CURVE_LINE_CARRIER","whole-zero line must be the actual original finite rectangle edge");
        const auto value=rational_root(original_coordinate(token));
        AlgebraicPolynomial polynomial;
        charge_record(2);
        if(Integer(value.polynomial[0])!=0)polynomial.terms.push_back({0,0,value.polynomial[0]});
        polynomial.terms.push_back({fixed==0?1u:0u,fixed==1?1u:0u,value.polynomial[1]});
        const auto end=[&](std::size_t i){
            return encode_point(fixed==0?std::array<AlgebraicRootAddress,2>{value,domain.limits[i]}:
                std::array<AlgebraicRootAddress,2>{domain.limits[i],value},work_);
        };
        const int branch=free==1?-1:0;
        return {std::move(polynomial),{end(0),end(1)},free==1,branch,{branch,branch}};
    }

    JointArcSupport embedded_arc(const AreaBoundaryRef& boundary,const OriginalDomain& domain,const FaceChart& chart){
        if(const auto* p=boundary.algebraic_partition())return original_arc(*p,boundary.entity());
        if(boundary.ordinary_interval())return request_line(boundary,domain,chart);
        return straight(boundary,domain,chart);
    }

    std::vector<RootPiece> restrict_root(const JointArcSupport& arc,const FaceChart& chart,
                                        const std::vector<RootCandidate>& candidates,bool exterior){
        std::vector<RootPiece> out;
        if(exterior){charge_record();out.push_back({nullptr,arc});return out;}
        for(const auto& candidate:candidates){
            charge_node();
            if(candidate.use.lift==AdaptiveCurveLift::Side){
                const auto [direction,range]=projected(arc,chart,candidate.domain.axis);
                if(!direction)continue;
                const auto common=relation(range,candidate.domain);
                if(common==DomainRelation::Disjoint)continue;
                require(common==DomainRelation::Included,"ADAPTIVE_CURVE_SIDE_TRIM",
                    "actual lifted side restriction needs an exact inserted original trim event");
                // Same original source on the closed leaf face. Its strict
                // fiber allows at most one root at each retained parameter.
                // The actual projected open edge certifies precisely that root.
                charge_record();out.push_back({&candidate,arc});
            }else{
                const auto original=embedded_arc(candidate.use.occurrence,candidate.domain,chart);
                for(auto& contact:intersect(arc,original))if(auto* overlap=std::get_if<JointArcSupport>(&contact)){
                    charge_record();out.push_back({&candidate,std::move(*overlap)});
                }
            }
        }
        return out;
    }

    std::vector<AdaptiveCurveAreaUse> bind_areas(const JointArcSupport& arc,const FaceChart& chart,
                                                std::vector<AreaCandidate>& candidates){
        std::vector<AdaptiveCurveAreaUse> out;
        for(auto& candidate:candidates){
            charge_node();
            const auto [direction,range]=projected(arc,chart,candidate.domain.axis);
            if(!direction||relation(range,candidate.domain)==DomainRelation::Disjoint)continue;
            if(candidate.use.occurrence.ordinary_curve()){
                const auto& p=*candidate.use.occurrence.ordinary_partition();
                const auto& monotone=*p.monotonicity();
                require(monotone.derivative.lower>0||monotone.derivative.upper<0,
                    "ADAPTIVE_CURVE_FIBER","ordinary face zero requires its actual strict fiber");
                require(relation(range,candidate.domain)==DomainRelation::Included,"ADAPTIVE_CURVE_AREA_TRIM",
                    "original strict region boundary only covers part of the retained native curve");
            }else{
                const auto original=embedded_arc(candidate.use.occurrence,candidate.domain,chart);
                std::vector<CoveredSegment> intervals;
                for(const auto& contact:intersect(arc,original))if(const auto* overlap=std::get_if<JointArcSupport>(&contact)){
                    const auto axis=chart.axes[arc.vertical?1:0];
                    charge_record();intervals.push_back({projected(*overlap,chart,axis).second,0});
                }
                if(intervals.empty())continue;
                const auto axis=chart.axes[arc.vertical?1:0];
                verify_intervals(intervals,{axis,projected(arc,chart,axis).second},"ADAPTIVE_CURVE_AREA_TRIM");
            }
            charge_record(2);
            candidate.covered.push_back({range,out_.pieces.size()});
            auto use=candidate.use;use.direction=direction;out.push_back(std::move(use));
        }
        return out;
    }

    void record_root(const FaceChart& chart,const JointArcSupport& arc,const RootCandidate& candidate,int orientation,
                     std::optional<AdaptiveCurveRootUse>& target){
        auto [direction,interval]=projected(arc,chart,candidate.domain.axis);
        require(direction!=0,"ADAPTIVE_CURVE_ROOT_DIRECTION","positive-length original root trim cannot have constant parameter");
        charge_record(2);
        target=candidate.use;
        target->direction=direction*orientation;
        const auto address=std::make_tuple(target->leaf,target->surface,target->boundary,chart.normal_axis);
        root_coverage_.at(address).intervals.push_back({std::move(interval),out_.pieces.size()});
    }

    // A smooth source strictly monotone across both closed boxes has
    // at most one root per normal fibre. Two different end-cap patches
    // can reach the same zero arc from the cut side. On the other side
    // a single strict volume must own both area occurrences.
    std::shared_ptr<const AdaptiveCapSeam> cap_seam(
            std::size_t face,std::size_t cut,const std::vector<AdaptiveCurveAreaUse>& areas,
            std::array<std::optional<AdaptiveCurveRootUse>,2>& roots){
        const auto& tile=source_.faces.at(face);
        const auto& leaves=source_.cover.leaves();
        const auto& a=leaves.at(*tile.leaves[cut]).donor.partition;
        const auto& b=leaves.at(*tile.leaves[1-cut]).donor.partition;
        const auto& first=*roots[0];
        const auto& second=*roots[1];
        require(areas.size()==2&&areas[0].patch!=areas[1].patch&&
                first.leaf==*tile.leaves[cut]&&second.leaf==first.leaf&&
                first.lift==AdaptiveCurveLift::Endpoint&&second.lift==AdaptiveCurveLift::Endpoint&&
                first.surface!=second.surface&&b.regions().size()==1&&b.root_surfaces().empty(),
            "ADAPTIVE_CAP_BRANCHES","two actual end-cap branches must face one uncut volume");
        const auto& outer=b.regions().front();
        const auto sign=outer.sign;
        const std::size_t side=sign==Sign::Positive;
        require((sign==Sign::Negative||sign==Sign::Positive)&&
                first.regions[side]!=second.regions[side]&&first.regions[1-side]==second.regions[1-side],
            "ADAPTIVE_CAP_REGIONS","the two actual banks need separate local volumes and a common opposite volume");
        const auto axis=tile.chart.normal_axis;
        for(const auto* leaf:{&a,&b}){
            charge_node();
            const auto& r=leaf->source_range();
            require(r&&r->domain==Domain::Valid&&r->smoothness==Smoothness::Smooth&&r->derivative,
                "ADAPTIVE_CAP_REGULARITY","the original function must be smooth on both leaves");
            const auto d=(*r->derivative)[axis];
            require((cut==0)==(sign==Sign::Positive)?d.lower>0:d.upper<0,
                "ADAPTIVE_CAP_REGULARITY","the normal derivative must point to the certified uncut sign");
        }
        for(std::size_t i=0;i<2;++i){
            charge_node();
            const auto& patch=areas[i].patch_support;
            const auto& near=patch.sides()[cut];
            const auto& far=patch.sides()[1-cut];
            if(i==0&&near.region!=first.regions[side])std::swap(roots[0],roots[1]);
            const auto& bank=*roots[i];
            require(patch.sign()==sign&&near.sign==sign&&far.sign==sign&&
                    near.region==bank.regions[side]&&far.region==outer.id&&near.volume&&far.volume&&
                    CellAccess::owned(*near.volume)==CellAccess::owned(bank.surface_support)&&
                    CellAccess::owned(*far.volume)==CellAccess::owned(outer.support),
                "ADAPTIVE_CAP_OWNER","each actual area needs its own root bank and the common uncut owner");
        }
        charge_record();
        auto result=std::make_shared<const AdaptiveCapSeam>(AdaptiveCapSeam{cut,{std::move(*roots[0]),std::move(*roots[1])}});
        roots={};
        return result;
    }

    // The native occurrence is directed with the selected face on its left.
    // Use the actual selection. Both geometric wings have the same sign.
    int bank_direction(const PlanarAreaSupport& area,const AreaBoundaryRef& edge,int transport,int normal){
        const auto* part=edge.algebraic_partition();
        const auto data=AreaAccess::owned(area);
        const auto* selection=std::get_if<std::shared_ptr<const SelectionData>>(&data->owner);
        const auto& axes=area.axes();
        require(part&&selection&&*selection&&edge.dimension()==1&&
                axes[0]!=normal&&axes[1]!=normal&&axes[0]!=axes[1]&&(transport==1||transport==-1),
            "ADAPTIVE_WALL_BANK_NATIVE","need a planar occurrence with an oriented original component");
        const auto& members=(*selection)->membership;
        int direction=0;
        for(const auto& st:part->supports()){
            charge_node();
            if(!st.face||members.at(st.stratum)!=area.component())continue;
            for(const auto& walk:st.face->walks)for(const auto& use:walk){
                charge_node();
                if(use.stratum!=edge.entity())continue;
                require(!direction&&(use.direction==1||use.direction==-1),
                    "ADAPTIVE_WALL_BANK_NATIVE","the bank needs exactly one oriented incidence");
                direction=use.direction;
            }
        }
        require(direction!=0,"ADAPTIVE_WALL_BANK_NATIVE","selected bank has no directed boundary at the zero arc");
        return direction*transport*((axes[0]+1)%3==axes[1]?1:-1);
    }

    std::shared_ptr<const AdaptiveWallBanks> wall_banks(
            std::size_t face,std::size_t slot,const std::vector<AdaptiveCurveAreaUse>& areas,
            std::array<std::optional<AdaptiveCurveRootUse>,2>& roots){
        const auto& tile=source_.faces.at(face);
        const auto& leaf=source_.cover.leaves().at(*tile.leaves.at(slot)).donor.partition;
        const auto axis=tile.chart.normal_axis;
        const auto& range=leaf.source_range();
        require(!tile.leaves[1-slot]&&areas.size()==2&&areas.front().patch!=areas.back().patch&&
                range&&range->domain==Domain::Valid&&range->smoothness==Smoothness::Smooth&&range->derivative,
            "ADAPTIVE_WALL_BANKS","need a smooth physical wall with two independent areas");
        const auto sign=areas.front().patch_support.sign();
        const bool cut=bool(roots[0]);
        const auto d=(*range->derivative)[axis];
        const int normal=d.lower>0?1:d.upper<0?-1:0;
        const std::size_t side=sign==Sign::Positive;
        require(normal!=0&&bool(roots[1])==cut&&(sign==Sign::Negative||sign==Sign::Positive)&&
                (cut==((normal>0)==((slot==0)==(sign==Sign::Positive)))),
            "ADAPTIVE_WALL_BANK_NORMAL","incompatible strict normal derivative or endpoint side");
        if(cut){
            const auto& a=*roots[0];
            const auto& b=*roots[1];
            require(a.leaf==*tile.leaves[slot]&&a.leaf==b.leaf&&a.surface!=b.surface&&
                    a.lift==AdaptiveCurveLift::Endpoint&&b.lift==AdaptiveCurveLift::Endpoint&&
                    a.regions[side]!=b.regions[side]&&a.regions[1-side]==b.regions[1-side],
                "ADAPTIVE_WALL_BANK_ROOTS","distinct endpoint banks need one common opposite region");
            if(areas.front().patch_support.sides()[slot].region!=a.regions[side])std::swap(roots[0],roots[1]);
        }else{
            require(leaf.regions().size()==1&&leaf.root_surfaces().empty()&&leaf.regions().front().sign==sign,
                "ADAPTIVE_WALL_BANK_OUTSIDE","outside a tangent cap need one genuine strict region without a wall");
        }
        std::array<int,2> directions{};
        for(std::size_t i=0;i<2;++i){
            charge_node();
            const auto& area=areas[i];
            const auto& patch=area.patch_support;
            const auto& here=patch.sides()[slot];
            require(here.sign==sign&&patch.sign()==sign&&here.volume&&here.region,
                "ADAPTIVE_WALL_BANK_OWNER","both area uses require a certified region of the same strict sign");
            const auto& support=patch.area();
            directions[i]=bank_direction(support,area.occurrence,area.direction,axis);
            if(cut){
                const auto& bank=*roots[i];
                require(here.region==bank.regions[side]&&CellAccess::owned(*here.volume)==CellAccess::owned(bank.surface_support),
                    "ADAPTIVE_WALL_BANK_OWNER","area and end-cap need the same original region");
                const auto projected=bank_direction(bank.surface_support.projection(),bank.occurrence,bank.direction,axis);
                require(projected==directions[i],"ADAPTIVE_WALL_BANK_PROJECT","end-cap projection must occupy the same geometric bank");
            }else{
                const auto& outer=leaf.regions().front();
                require(here.region==outer.id&&CellAccess::owned(*here.volume)==CellAccess::owned(outer.support),
                    "ADAPTIVE_WALL_BANK_OWNER","both openings need their unique actual outside owner");
            }
        }
        require(directions[0]==-directions[1],"ADAPTIVE_WALL_BANK_ORIENTATION","opening banks must face each other");
        charge_record();
        auto proof=std::make_shared<const AdaptiveWallBanks>(AdaptiveWallBanks{slot,normal,directions,std::move(roots)});
        roots={};
        return proof;
    }

    void append_piece(std::size_t face,const std::shared_ptr<const AdaptiveCurvePlane>& plane,JointArcSupport arc,
                      const std::array<const RootCandidate*,2>& candidates,std::vector<AreaCandidate>& area,
                      bool whole_zero_line,std::optional<std::size_t> cut_slot={},std::optional<std::size_t> wall_slot={}){
        require(out_.pieces.size()<limits_.maximum_pieces,"ADAPTIVE_CURVE_PIECE_BUDGET","actual curve trim count exceeds capacity");
        const auto& chart=plane->chart;
        auto areas=bind_areas(arc,chart,area);
        require(!areas.empty(),"ADAPTIVE_CURVE_AREA_COVERAGE","shared curve must have an actual finite original strict-area boundary");
        const auto original_axis=chart.axes[arc.vertical?1:0];
        const auto axis=areas.front().parameter_axis;
        int orientation=1;
        bool swapped=false;
        charge_record(4);
        std::array<AdaptiveCurvePoint,2> endpoints{{{plane,arc.endpoints[0]},{plane,arc.endpoints[1]}}};
        auto stored=arc;
        if(axis!=original_axis){
            auto change=require_joint(kernel_.swap_arc(arc),metrics_);
            const auto* transport=std::get_if<JointArcTransport>(&change);
            require(transport,"ADAPTIVE_CURVE_AXIS","the retained native trim needs additional exact critical points before chart change");
            require(transport->direction==1||transport->direction==-1,"ADAPTIVE_CURVE_AXIS","native chart change must retain direction");
            orientation=transport->direction;swapped=true;
            stored=transport->swapped;
            if(orientation<0)std::swap(endpoints[0],endpoints[1]);
            require(chart.axes[stored.vertical?0:1]==axis,"ADAPTIVE_CURVE_AXIS","swapped trim must use the actual target parameter axis");
        }
        for(auto& use:areas){charge_node();use.direction*=orientation;}
        std::array<std::optional<AdaptiveCurveRootUse>,2> roots;
        for(std::size_t slot=0;slot<2;++slot)if(candidates[slot])record_root(chart,arc,*candidates[slot],orientation,roots[slot]);
        std::shared_ptr<const AdaptiveCapSeam> cap;
        std::shared_ptr<const AdaptiveWallBanks> banks;
        if(wall_slot)banks=wall_banks(face,*wall_slot,areas,roots);
        if(cut_slot)cap=cap_seam(face,*cut_slot,areas,roots);
        for(const auto& use:areas)for(std::size_t slot=0;slot<2;++slot)if(roots[slot]){
            charge_node();const auto& root=*roots[slot];
            const auto& side=use.patch_support.sides()[slot];
            const auto s=use.patch_support.sign();
            require((s==Sign::Negative||s==Sign::Positive)&&side.region==root.regions[s==Sign::Positive?1:0]&&
                    side.volume&&CellAccess::owned(*side.volume)==CellAccess::owned(root.surface_support),
                "ADAPTIVE_CURVE_REGION","strict area side must identify the actual adjacent negative or positive root region");
        }
        charge_record();
        out_.pieces.push_back({face,plane,axis,swapped,std::move(stored),whole_zero_line,std::move(endpoints),std::move(areas),std::move(roots),std::move(cap),std::move(banks)});
    }

    void contact_slot(){
        require(out_.contacts.size()<limits_.maximum_contacts,"ADAPTIVE_CURVE_CONTACT_BUDGET","actual finite zero events exceed capacity");
        charge_record();
    }

    void isolate(std::size_t id,const AdaptiveLeafFace& face,const std::shared_ptr<const AdaptiveCurvePlane>& plane){
        const auto& point=*plane->exact.supports().at(id).point;
        AdaptiveCurveContact contact{face.id,AdaptiveCurveContactKind::IsolatedPoint,AdaptiveCurvePoint{plane,point},{},{}};
        for(std::size_t patch=0;patch<face.patches.size();++patch){
            const auto& list=face.patches[patch].support.area().boundary();
            for(std::size_t i=0;i<list.size();++i){
                charge_node();
                if(list[i].dimension()!=0||!original_zero(list[i]))continue;
                auto coordinates=embedded_coordinates(list[i],list[i].entity(),kernel_,work_,metrics_);
                if(require_joint(kernel_.compare_coordinate_to_root(point,0,coordinates[0]),metrics_)!=0||
                   require_joint(kernel_.compare_coordinate_to_root(point,1,coordinates[1]),metrics_)!=0)continue;
                charge_record();contact.area_occurrences.push_back({patch,i,face.patches[patch].support,list[i]});
            }
        }
        require(!contact.area_occurrences.empty(),"ADAPTIVE_CURVE_POINT_COVERAGE","isolated zero point needs its actual original area occurrence");
        contact_slot();out_.contacts.push_back(std::move(contact));
    }

    // The tile is on a leaf boundary. A missing leaf alone does not
    // distinguish the host domain boundary from an internal grid face.
    bool shared_plane(const FaceChart& chart,std::size_t slot)const{
        if(!grid_)return false;
        const auto& root=source_.cover.request().root;
        const auto axis=chart.normal_axis;
        if(root.grid!=grid_->id||root.version!=grid_->version||
           root.layer.ml!=grid_->layer.ml||root.layer.mg!=grid_->layer.mg||
           root.index[axis]<grid_->first_cell[axis])return false;
        const auto offset=std::size_t(root.index[axis]-grid_->first_cell[axis]);
        const auto index=offset+(slot==0);
        const auto& edges=grid_->edges[axis];
        return index&&index+1<edges.size()&&same_coordinate(chart.fixed,edges[index]);
    }

    bool overlapping_banks(const RootPiece& a,const RootPiece& b,const FaceChart& chart,int axis){
        const auto left=projected(a.arc,chart,axis).second;
        const auto right=projected(b.arc,chart,axis).second;
        return order_roots(left[1],right[0],kernel_,metrics_)>0&&
               order_roots(right[1],left[0],kernel_,metrics_)>0;
    }

    void build_face(const AdaptiveLeafFace& face){
        if(face.state==AdaptiveLeafFaceState::WholeZero){
            contact_slot();out_.contacts.push_back({face.id,AdaptiveCurveContactKind::WholeZeroFace,{},{*face.zero},{}});
            return;
        }
        auto area=area_candidates(face);
        bool has_zero=!area.empty();
        if(!has_zero)for(const auto& patch:face.patches)for(const auto& boundary:patch.support.area().boundary()){
            charge_node();if(original_zero(boundary))has_zero=true;
        }
        if(!has_zero)return;
        const auto& chart=face.chart;
        AlgebraicRequest request;
        request.axes=chart.axes;request.lower=chart.lower;request.upper=chart.upper;request.budget=work_.budget;
        request.planes.push_back({{face_trace},source_.cover.request().faces.source,chart.fixed,"original adaptive finite face zero"});
        ++out_.original_planes;
        auto constrained=algebraic_with_work(source_.cover.definition(),std::move(request),work_);
        if(!constrained)throw local_cell_internal::ObservedFailure{std::move(constrained.diagnostics)};
        if(constrained.value->completeness()!=LineCompleteness::Complete)
            throw local_cell_internal::ObservedFailure{constrained.value->diagnostics()};
        require(constrained.value->zero_layers().empty(),"ADAPTIVE_CURVE_ZERO_LAYER","strict finite face cannot have an entire original zero layer");
        charge_record();
        const auto plane=std::make_shared<const AdaptiveCurvePlane>(AdaptiveCurvePlane{chart,*face.analysis,std::move(*constrained.value)});
        std::array<std::vector<RootCandidate>,2> roots{root_candidates(face,0),root_candidates(face,1)};
        std::array<bool,2> needed{};
        const auto parameter=[&](int axis){
            charge_node();
            require(axis==chart.axes[0]||axis==chart.axes[1],
                "ADAPTIVE_CURVE_PARAMETER","an actual bound occurrence must use a physical tangent axis");
            needed[axis==chart.axes[0]?0:1]=true;
        };
        for(const auto& candidate:area)parameter(candidate.domain.axis);
        for(const auto& side:roots)for(const auto& candidate:side)parameter(candidate.domain.axis);
        charge_record(plane->exact.strata().size());
        std::vector<bool> incident(plane->exact.strata().size());
        for(const auto& stratum:plane->exact.strata()){
            charge_node();
            if(stratum.dimension!=1||sign(stratum,{face_trace})!=Sign::Zero)continue;
            auto arc=original_arc(plane->exact,stratum.id);
            const auto& native=*plane->exact.supports().at(stratum.id).arc;
            for(auto end:native.endpoints)incident.at(end)=true;
            const bool line=plane->exact.supports().at(stratum.id).request_edges.size()==1;
            const auto axis=chart.axes[arc.vertical?1:0];
            const OriginalDomain whole{axis,projected(arc,chart,axis).second};
            std::vector<CoveredSegment> intervals;
            const auto restrict=[&](const JointArcSupport& part){
                auto left=restrict_root(part,chart,roots[0],!face.leaves[0]);
                auto right=restrict_root(part,chart,roots[1],!face.leaves[1]);
                if(!line&&bool(face.leaves[0])!=bool(face.leaves[1])){
                    const std::size_t slot=face.leaves[0]?0:1;
                    const auto& own=slot==0?left:right;
                    if(own.size()==2&&own[0].root&&own[1].root&&
                       own[0].root->use.lift==AdaptiveCurveLift::Endpoint&&
                       own[1].root->use.lift==AdaptiveCurveLift::Endpoint&&
                       own[0].root->use.surface!=own[1].root->use.surface&&
                       shared_plane(chart,slot)&&overlapping_banks(own[0],own[1],chart,axis)){
                        const auto before=intervals.size();
                        for(auto& hit:intersect(own[0].arc,own[1].arc)){
                            if(auto* common=std::get_if<JointArcSupport>(&hit)){
                                charge_record();
                                intervals.push_back({projected(*common,chart,axis).second,out_.pieces.size()});
                                append_piece(face.id,plane,std::move(*common),{own[0].root,own[1].root},area,false,{},slot);
                            }
                        }
                        if(intervals.size()!=before)return;
                    }
                    if(own.empty()&&roots[slot].empty()&&shared_plane(chart,slot)){
                        charge_record();
                        intervals.push_back({projected(part,chart,axis).second,out_.pieces.size()});
                        append_piece(face.id,plane,part,{nullptr,nullptr},area,false,{},slot);
                        return;
                    }
                }
                // A cap seam is internal to the physical cell. Intersect
                // the actual two bounded trims. The common coverage,
                // per-area and per-root coverage checks below still apply.
                if(!line&&face.leaves[0]&&face.leaves[1]&&
                   ((left.size()==2&&right.empty())||(right.size()==2&&left.empty()))){
                    const std::size_t cut=left.empty()?1:0;
                    const auto& bank=cut?right:left;
                    require(roots[1-cut].empty()&&bank[0].root&&bank[1].root,
                        "ADAPTIVE_CAP_BRANCHES","the opposite leaf must have no competing end-cap root");
                    for(auto& hit:intersect(bank[0].arc,bank[1].arc)){
                        if(auto* common=std::get_if<JointArcSupport>(&hit)){
                            charge_record();
                            intervals.push_back({projected(*common,chart,axis).second,out_.pieces.size()});
                            append_piece(face.id,plane,std::move(*common),{bank[0].root,bank[1].root},area,false,cut);
                        }
                    }
                    return;
                }
                if(line){
                    if(left.empty()){charge_record();left.push_back({nullptr,part});}
                    if(right.empty()){charge_record();right.push_back({nullptr,part});}
                }
                // Exact overlap of the already bounded native sections, retaining
                // each emitted piece's actual ordinal in every coverage account.
                for(const auto& a:left)for(const auto& b:right){
                    charge_node();
                    for(auto& contact:intersect(a.arc,b.arc))if(auto* overlap=std::get_if<JointArcSupport>(&contact)){
                        charge_record();intervals.push_back({projected(*overlap,chart,axis).second,out_.pieces.size()});
                        append_piece(face.id,plane,std::move(*overlap),{a.root,b.root},area,line);
                    }
                }
            };
            if(needed[arc.vertical?0:1]){
                for(const auto& transport:split_native_curve_projection(std::move(arc),kernel_,metrics_))restrict(transport.original);
            }else restrict(arc);
            verify_intervals(intervals,whole,"ADAPTIVE_CURVE_COMMON_COVERAGE");
        }
        for(const auto& stratum:plane->exact.strata()){
            charge_node();
            if(stratum.dimension==0&&!incident.at(stratum.id)&&sign(stratum,{face_trace})==Sign::Zero)
                isolate(stratum.id,face,plane);
        }
        for(auto& use:area){
            verify_intervals(use.covered,use.domain,"ADAPTIVE_CURVE_AREA_COVERAGE");
            charge_record();
            out_.area_tracks.push_back({face.id,use.use.patch,use.use.boundary,use.domain.axis,piece_order(use.covered)});
        }
    }
};
}

Result<AdaptiveCurveOutcome> build_adaptive_curve_restrictions_with_work(
    const AdaptiveLeafFacesOutcome& faces,const AdaptiveCurveLimits& limits,AnalysisWork& work,
    const CartesianGrid3* shared_grid){
    const auto before=work.used;
    AdaptiveCurveOutcome out(faces.cover);
    auto failure=[&](const Diagnostic& error){out.diagnostics.push_back(subblock_diagnostic(work,error));};
    try{
        check_leaf_source_work(work);
        AnalysisScope scope(work);
        Restrictions(faces,limits,work,out,shared_grid).build();
    }catch(const Failure& e){failure(e.diagnostic);}
    catch(const local_cell_internal::ObservedFailure& e){
        if(e.diagnostics.empty())failure({"ADAPTIVE_CURVE_ANALYSIS","original finite plane returned no complete evidence","adaptive finite curve"});
        else {
            failure(e.diagnostics.front());
            out.diagnostics.insert(out.diagnostics.end(),e.diagnostics.begin()+1,e.diagnostics.end());
        }
    }
    out.consumption=difference(work.used,before);
    return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)
