// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_mother_edge_star.hpp"
#include "adaptive_curve_restrictions_detail.hpp"
#include "local_cell_analysis_detail.hpp"
#include <algorithm>
#include <map>
#include <tuple>

namespace algoplasma::geometry::implicit::detail {
namespace {
using namespace adaptive_curve_internal;
using Interval=std::array<AlgebraicRootAddress,2>;
using Carrier=std::tuple<int,std::array<std::string,3>>;
using Rays=std::array<const AdaptiveCurvePiece*,4>;

std::array<int,2> transverse(int axis){return axis==0?std::array<int,2>{1,2}:axis==1?std::array<int,2>{0,2}:std::array<int,2>{0,1};}

struct Occurrence {
    const AdaptiveCurvePiece* piece;
    Interval domain;
    std::size_t ray;
};

struct CarrierOrder {
    bool operator()(const Carrier& first,const Carrier& second) const{charge_comparison();return first<second;}
};

class EdgeStars {
public:
    EdgeStars(const AdaptiveLeafFacesOutcome& faces,const AdaptiveCurveOutcome& curves,
              AdaptiveMotherFacesOutcome& out,const MotherTopologyLimits& limits,AnalysisWork& work)
        :faces_(faces),curves_(curves),out_(out),limits_(limits),kernel_(work,JointLimits{}){}

    void build(){
        for(const auto& curve:curves_.pieces){
            out_.failed_face=curve.face;
            charge_node();
            if(curve.whole_zero_line)add(curve);
        }
        for(const auto& [carrier,occurrences]:carriers_)scan(carrier,occurrences);
        out_.failed_edge_star.reset();out_.failed_face.reset();
    }

private:
    const AdaptiveLeafFacesOutcome& faces_;
    const AdaptiveCurveOutcome& curves_;
    AdaptiveMotherFacesOutcome& out_;
    const MotherTopologyLimits& limits_;
    AlgebraicJointWorkspace kernel_;
    JointMetrics metrics_;
    std::map<Carrier,std::vector<Occurrence>,CarrierOrder> carriers_;
    std::size_t queued_=0;

    void queue(std::size_t n){
        require(n<=limits_.queue-queued_,"MOTHER_QUEUE_BUDGET","adaptive edge-star interval index exceeds queue capacity");
        charge_record(n);queued_+=n;
    }

    AlgebraicRootAddress physical(const AdaptiveCurvePoint& endpoint,int axis){
        const auto& chart=endpoint.plane->chart;
        if(axis==chart.normal_axis)return rational_root(original_coordinate(chart.fixed));
        return require_joint(kernel_.coordinate_address(endpoint.point,chart.axes[0]==axis?0:1),metrics_);
    }

    bool equals(const AlgebraicRootAddress& point,const std::string& fixed){
        return order_roots(point,rational_root(fixed),kernel_,metrics_)==0;
    }

    std::optional<std::size_t> wall(int axis,const std::array<std::string,3>& fixed){
        std::optional<std::size_t> result;
        for(auto a:transverse(axis)){
            const auto& bounds=faces_.cover.physical_grid().exact_edges[a];
            for(std::size_t side=0;side<2;++side)if(fixed[a]==(side?bounds.back():bounds.front())){
                require(!result,"ADAPTIVE_MOTHER_LINE_ZERO","a zero line along a true box edge needs its own incidence proof");
                result=2*a+side;
            }
        }
        return result;
    }

    void add(const AdaptiveCurvePiece& piece){
        const auto& face=faces_.faces[piece.face];
        const int axis=piece.parameter_axis;
        const auto axes=transverse(axis);
        const auto normal=face.chart.normal_axis;
        require(normal!=axis,"ADAPTIVE_MOTHER_EDGE_STAR_CARRIER","finite edge parameter must be tangent to its actual donor");
        const int ni=normal==axes[0]?0:1;
        const auto second=axes[1-ni];
        const auto local=face.chart.axes[0]==second?0:1;
        auto lo=original_coordinate(face.chart.lower[local]),hi=original_coordinate(face.chart.upper[local]);
        const auto left=physical(piece.endpoints[0],second),right=physical(piece.endpoints[1],second);
        const bool extends_high=equals(left,lo)&&equals(right,lo);
        const bool extends_low=equals(left,hi)&&equals(right,hi);
        require(extends_high!=extends_low,"ADAPTIVE_MOTHER_EDGE_STAR_CARRIER","zero line requires both endpoints on the same exact finite tile edge");
        std::array<std::string,3> fixed;
        fixed[normal]=original_coordinate(face.chart.fixed);
        fixed[second]=extends_high?std::move(lo):std::move(hi);
        Interval domain{physical(piece.endpoints[0],axis),physical(piece.endpoints[1],axis)};
        require(order_roots(domain[0],domain[1],kernel_,metrics_)<0,"ADAPTIVE_MOTHER_EDGE_STAR_LENGTH","zero-line occurrence must have positive exact extent");
        queue(2);
        auto& list=carriers_[{axis,std::move(fixed)}];
        list.push_back({&piece,std::move(domain),std::size_t(2*ni+(extends_high?1:0))});
    }

    struct Event {const Occurrence* occurrence;bool start;};
    const AlgebraicRootAddress& coordinate(const Event& e) const{return e.occurrence->domain[e.start?0:1];}

    void scan(const Carrier& carrier,const std::vector<Occurrence>& occurrences){
        out_.failed_edge_star.reset();
        out_.failed_face=occurrences.front().piece->face;
        const auto root_wall=wall(std::get<0>(carrier),std::get<1>(carrier));
        queue(occurrences.size());queue(occurrences.size());
        std::vector<Event> events;
        for(const auto& occurrence:occurrences){events.push_back({&occurrence,true});events.push_back({&occurrence,false});}
        std::sort(events.begin(),events.end(),[&](const auto& a,const auto& b){
            out_.failed_face=a.occurrence->piece->face;
            const auto order=order_roots(coordinate(a),coordinate(b),kernel_,metrics_);
            return order<0||(order==0&&!a.start&&b.start);
        });
        Rays active{};
        for(std::size_t i=0;i<events.size();){
            std::size_t j=i;
            const auto& at=coordinate(events[i]);
            do{
                const auto& e=events[j];auto& ray=active[e.occurrence->ray];
                out_.failed_face=e.occurrence->piece->face;
                charge_node();
                require(e.start?!ray:ray==e.occurrence->piece,
                    "ADAPTIVE_MOTHER_EDGE_STAR_RAY","one open transverse ray must own exactly one real finite occurrence");
                ray=e.start?e.occurrence->piece:nullptr;
                ++j;
                if(j==events.size())break;
                out_.failed_face=events[j].occurrence->piece->face;
                if(order_roots(at,coordinate(events[j]),kernel_,metrics_)!=0)break;
            }while(true);
            if(j<events.size()&&std::any_of(active.begin(),active.end(),[](auto p){return p!=nullptr;})){
                AdaptiveMotherEdgeAddress address{std::get<0>(carrier),std::get<1>(carrier),{at,coordinate(events[j])}};
                if(root_wall)certify_wall(std::move(address),active,*root_wall);
                else certify(std::move(address),active);
            }
            i=j;
        }
    }

    const CellPartition& leaf(std::size_t index) const{return faces_.cover.leaves()[index].donor.partition;}

    template<std::size_t N>
    std::array<Bounds,2> derivatives(const AdaptiveMotherEdgeAddress& edge,const std::array<std::size_t,N>& cells){
        const auto axes=transverse(edge.axis);
        for(auto cell:cells){
            charge_node();const auto& r=leaf(cell).source_range();
            require(r&&r->domain==Domain::Valid&&r->smoothness==Smoothness::Smooth&&r->derivative,
                "ADAPTIVE_MOTHER_EDGE_STAR_REGULARITY","each genuine sector requires original closed smoothness evidence");
        }
        Box box;
        for(int axis=0;axis<3;++axis)box[axis]=axis==edge.axis?
            outward(Rational(edge.limits[0].lower),Rational(edge.limits[1].upper)):
            outward(Rational(edge.fixed[axis]),Rational(edge.fixed[axis]));
        const auto context=CellAccess::get(leaf(cells[0])).context;
        require(context->prepared.has_value(),"ADAPTIVE_MOTHER_EDGE_STAR_REGULARITY","actual sector must retain its original prepared source");
        charge_evaluation();auto workspace=context->prepared->make_workspace();
        const auto result=workspace.evaluate(context->request.source,box);
        if(!result){
            rethrow_numeric_environment_failure(result.diagnostics);
            if(!result.diagnostics.empty()){
                const auto& cause=result.diagnostics.front();fail(cause.code,cause.message,cause.location);
            }
            fail("ADAPTIVE_MOTHER_EDGE_STAR_REGULARITY","original transverse range returned no evidence","adaptive edge star");
        }
        const auto& r=*result.value;
        require(r.domain==Domain::Valid&&r.smoothness==Smoothness::Smooth&&r.derivative,
            "ADAPTIVE_MOTHER_EDGE_STAR_REGULARITY","finite edge requires smooth original range on its exact enclosure");
        std::array<Bounds,2> result_derivatives{(*r.derivative)[axes[0]],(*r.derivative)[axes[1]]};
        for(const auto& value:result_derivatives)
            require(value.lower>0||value.upper<0,"ADAPTIVE_MOTHER_EDGE_STAR_REGULARITY","both original transverse derivatives must be strictly separated from zero");
        return result_derivatives;
    }

    struct Quadrant {std::optional<std::size_t> leaf,half,boundary;std::size_t uses=0,root_uses=0;};

    void bind_quadrant(Quadrant& row,std::size_t index,const std::optional<AdaptiveCurveRootUse>& root){
        if(row.leaf)require(row.leaf==index,"ADAPTIVE_MOTHER_EDGE_STAR_SECTOR","the two rays must identify the same actual leaf in their common quadrant");
        row.leaf=index;++row.uses;
        if(!root)return;
        require(root->leaf==index&&root->surface<out_.eb_source[index].size(),
            "ADAPTIVE_MOTHER_EDGE_STAR_HALF","EB half must resolve its actual local surface and leaf");
        const auto patch=out_.eb_source[index][root->surface];
        const auto& support=std::get<RootSurfaceSupport>(out_.patches[patch].support);
        require(support.id()==root->surface_support.id()&&CellAccess::owned(support)==CellAccess::owned(root->surface_support),
            "ADAPTIVE_MOTHER_EDGE_STAR_HALF","actual original root port must belong to this EB support");
        if(row.half)require(*row.half==patch&&row.boundary==root->boundary,
            "ADAPTIVE_MOTHER_EDGE_STAR_HALF","the two original rays must lift the same EB half occurrence");
        row.half=patch;row.boundary=root->boundary;++row.root_uses;
    }

    void require_box(const AdaptiveMotherEdgeAddress& edge,std::size_t quadrant,std::size_t index){
        const auto axes=transverse(edge.axis);
        const auto& box=leaf(index).request();
        for(std::size_t a=0;a<2;++a){
            const bool high=quadrant&(2u>>a);
            const auto& boundary=high?box.lower[axes[a]]:box.upper[axes[a]];
            require(original_coordinate(boundary)==edge.fixed[axes[a]],
                "ADAPTIVE_MOTHER_EDGE_STAR_SECTOR","each actual leaf must occupy its own finite transverse quadrant");
        }
        auto lo=rational_root(original_coordinate(box.lower[edge.axis]));
        auto hi=rational_root(original_coordinate(box.upper[edge.axis]));
        require(order_roots(lo,edge.limits[0],kernel_,metrics_)<=0&&order_roots(hi,edge.limits[1],kernel_,metrics_)>=0,
            "ADAPTIVE_MOTHER_EDGE_STAR_LENGTH","every original quadrant must cover the same full positive-length subinterval");
    }

    std::size_t original_piece(const AdaptiveCurvePiece& piece) const{
        return static_cast<std::size_t>(&piece-curves_.pieces.data());
    }

    void proof_slot(){
        require(out_.edge_stars.size()+out_.wall_lines.size()<limits_.proofs,
            "MOTHER_PROOF_BUDGET","adaptive original edge proof capacity exhausted");
    }

    void certify_area(const AdaptiveCurvePiece& curve,const std::array<std::optional<std::size_t>,2>& volumes,bool positive){
        require(curve.areas.size()==1,"ADAPTIVE_MOTHER_EDGE_STAR_AREA","one open regular ray needs one original strict area occurrence");
        const auto& patch=curve.areas.front().patch_support;
        require(patch.sign()==(positive?Sign::Positive:Sign::Negative),"ADAPTIVE_MOTHER_EDGE_STAR_AREA",
            "original strict area sign must agree with the proved transverse ray direction");
        const auto& actual=faces_.faces[curve.face];
        for(std::size_t side=0;side<2;++side){
            const auto& region=patch.sides()[side];
            if(!actual.leaves[side]){
                require(region.kind==FaceSideKind::Exterior,"ADAPTIVE_MOTHER_EDGE_STAR_AREA","true wall ray has an exterior slot");
                continue;
            }
            require(region.region&&region.volume,"ADAPTIVE_MOTHER_EDGE_STAR_AREA","a true ray needs the actual area-side region support");
            const auto id=out_.regions.region_at(*actual.leaves[side],*region.region);
            const auto& owner=out_.regions.regions()[id];
            require(owner.component==volumes[positive?1:0]&&owner.support.id()==region.volume->id()&&
                    CellAccess::owned(owner.support)==CellAccess::owned(*region.volume),
                "ADAPTIVE_MOTHER_EDGE_STAR_AREA","real ray must link authentic closures of the same signed body");
        }
    }

    void certify_wall(AdaptiveMotherEdgeAddress address,const Rays& rays,std::size_t plane){
        out_.failed_edge_star=address;
        for(const auto* piece:rays)if(piece){out_.failed_face=piece->face;break;}
        queue(1);
        const auto axes=transverse(address.axis);
        const auto w=axes[0]==int(plane/2)?0u:1u;
        const auto t=1-w;
        const bool inward=plane%2==0;
        const auto internal=2*t+inward;
        require(rays[2*w]&&rays[2*w+1]&&rays[internal]&&!rays[2*t+!inward],
            "ADAPTIVE_MOTHER_EDGE_STAR_WALL","finite wall line requires its two strict wall rays and the actual inward ray");
        const auto* inside=rays[internal];
        const auto& adjacent=faces_.faces[inside->face];
        require(adjacent.leaves[0]&&adjacent.leaves[1],"ADAPTIVE_MOTHER_EDGE_STAR_WALL","inward ray must use two actual adjacent leaves");
        std::array<std::size_t,2> leaves{*adjacent.leaves[0],*adjacent.leaves[1]};
        std::array<Quadrant,2> quadrants;
        const auto weight=w==0?2u:1u;
        for(std::size_t side=0;side<2;++side){
            charge_node();
            const auto& external=*rays[2*w+side];
            const auto& face=faces_.faces[external.face];
            require(face.leaves[inward]&&*face.leaves[inward]==leaves[side]&&!face.leaves[!inward]&&!external.roots[!inward],
                "ADAPTIVE_MOTHER_EDGE_STAR_WALL","true wall ray must preserve the same actual inward leaf and exterior");
            auto& quadrant=quadrants[side];
            bind_quadrant(quadrant,leaves[side],inside->roots[side]);
            bind_quadrant(quadrant,leaves[side],external.roots[inward]);
            require_box(address,inward*weight+side*(3u-weight),leaves[side]);
        }
        require(leaves[0]!=leaves[1],"ADAPTIVE_MOTHER_EDGE_STAR_WALL","genuine wall line needs two distinct interior leaf sectors");
        const auto gradient=derivatives(address,leaves);
        const auto s=(gradient[w].lower>0)==inward;
        const auto pure=static_cast<std::size_t>((gradient[t].lower>0)==s);
        const auto eb=1-pure;
        require(quadrants[eb].half&&quadrants[eb].root_uses==2&&!quadrants[pure].half,
            "ADAPTIVE_MOTHER_EDGE_STAR_WALL","two real wall sectors must match their one EB half and opposite pure leaf");
        const auto& single=leaf(leaves[pure]);
        require(single.root_surfaces().empty()&&single.regions().size()==1&&single.regions()[0].sign==(s?Sign::Positive:Sign::Negative),
            "ADAPTIVE_MOTHER_EDGE_STAR_WALL","original pure sector must retain its one proved material side");
        const auto& volumes=out_.patches[*quadrants[eb].half].volumes;
        require(volumes[0]&&volumes[1]&&volumes[0]!=volumes[1],
            "ADAPTIVE_MOTHER_EDGE_STAR_VOLUME","real wall EB half must retain both distinct body sides");
        for(std::size_t i=0;i<2;++i)
            certify_area(*rays[2*w+i],volumes,(gradient[t].lower>0)==bool(i));
        certify_area(*inside,volumes,s);
        proof_slot();charge_record(8);
        out_.wall_lines.push_back({std::move(address),plane,original_piece(*rays[2*w+eb]),original_piece(*inside),
            {original_piece(*rays[2*w]),original_piece(*rays[2*w+1])},leaves,gradient[t]});
        out_.failed_edge_star.reset();
    }

    void certify(AdaptiveMotherEdgeAddress address,const Rays& rays){
        out_.failed_edge_star=address;
        for(const auto* piece:rays)if(piece){out_.failed_face=piece->face;break;}
        queue(1);
        for(const auto* piece:rays)require(piece,"ADAPTIVE_MOTHER_EDGE_STAR_RAY",
            "positive-length internal edge component needs all four actual transverse rays");
        std::array<Quadrant,4> quadrants;
        std::array<std::size_t,4> pieces;
        for(std::size_t i=0;i<4;++i){
            charge_node();const auto& piece=*rays[i];const auto& face=faces_.faces[piece.face];
            pieces[i]=original_piece(piece);
            const auto weight=i<2?2u:1u; // Face normal is first or second transverse axis.
            const auto fixed=(i%2)*(3u-weight);
            for(std::size_t side=0;side<2;++side)bind_quadrant(quadrants[fixed+side*weight],*face.leaves[side],piece.roots[side]);
        }
        std::array<std::size_t,4> leaves;
        for(std::size_t i=0;i<4;++i){
            charge_node();const auto& q=quadrants[i];
            require(q.leaf&&q.uses==2,"ADAPTIVE_MOTHER_EDGE_STAR_SECTOR","each genuine open quadrant needs its two incident original rays");
            leaves[i]=*q.leaf;require_box(address,i,leaves[i]);
            for(std::size_t previous=0;previous<i;++previous)
                require(leaves[previous]!=leaves[i],"ADAPTIVE_MOTHER_EDGE_STAR_SECTOR","four genuine quadrants must bind distinct original cells");
        }

        const auto proof=derivatives(address,leaves);
        std::array<std::optional<std::size_t>,4> halves;
        std::array<std::optional<std::size_t>,2> volumes;
        for(std::size_t i=0;i<4;++i){
            charge_node();const auto& row=quadrants[i];
            const auto s0=((i&2u)?1:-1)*(proof[0].lower>0?1:-1);
            const auto s1=((i&1u)?1:-1)*(proof[1].lower>0?1:-1);
            if(s0!=s1){
                require(row.half&&row.root_uses==2,"ADAPTIVE_MOTHER_EDGE_STAR_HALF",
                    "the original transverse slope needs an EB half bound to both rays of this quadrant");
                halves[i]=row.half;
                const auto& pair=out_.patches[*row.half].volumes;
                if(volumes[0])require(pair==volumes,"ADAPTIVE_MOTHER_EDGE_STAR_VOLUME","the two genuine EB halves must preserve the same signed volume pair");
                else volumes=pair;
                continue;
            }
            const auto& cell=leaf(leaves[i]);
            require(!row.half&&cell.root_surfaces().empty()&&cell.regions().size()==1&&
                    cell.regions()[0].sign==(s0>0?Sign::Positive:Sign::Negative),
                "ADAPTIVE_MOTHER_EDGE_STAR_SECTOR","strict original sector must have the predicted single signed region");
        }
        require(volumes[0]&&volumes[1]&&volumes[0]!=volumes[1],
            "ADAPTIVE_MOTHER_EDGE_STAR_VOLUME","positive-length half pair requires two distinct certified original volumes");
        for(std::size_t i=0;i<4;++i)if(!halves[i]){
            charge_node();
            const auto id=out_.regions.region_at(leaves[i],0);
            const auto& body=out_.regions.regions()[id];
            require(volumes[body.support.sign()==Sign::Positive?1:0]==body.component,
                "ADAPTIVE_MOTHER_EDGE_STAR_VOLUME","strict sector must belong to the corresponding actual signed volume");
        }
        for(std::size_t i=0;i<4;++i){
            charge_node();const auto& curve=*rays[i];
            const auto gradient=proof[i<2?1:0];
            certify_area(curve,volumes,(i%2==1)==(gradient.lower>0));
        }
        proof_slot();
        charge_record(8);
        out_.edge_stars.push_back({std::move(address),pieces,leaves,halves,proof});
        out_.failed_edge_star.reset();
    }
};
}

void adaptive_mother_edge_stars(const AdaptiveLeafFacesOutcome& faces,const AdaptiveCurveOutcome& curves,
                                AdaptiveMotherFacesOutcome& out,const MotherTopologyLimits& limits,AnalysisWork& work){
    EdgeStars(faces,curves,out,limits,work).build();
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
