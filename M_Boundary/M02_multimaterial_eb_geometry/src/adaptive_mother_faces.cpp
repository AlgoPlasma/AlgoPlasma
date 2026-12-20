// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_mother_faces.hpp"
#include "adaptive_mother_edge_star.hpp"
#include "adaptive_curve_restrictions_detail.hpp"
#include "local_cell_analysis_detail.hpp"
#include <algorithm>
#include <map>

namespace algoplasma::geometry::implicit::detail {
namespace {
using adaptive_curve_internal::OriginalDomain;
using adaptive_curve_internal::projection_domain;
using adaptive_curve_internal::order_roots;
void require(bool ok,const char* code,const char* message){
    if(!ok)fail(code,message,"adaptive mother faces");
}

Sign boundary_sign(const AreaBoundaryRef& boundary,const SourceId& source,const TraceKey& trace){
    if(const auto* interval=boundary.ordinary_interval()){
        for(const auto& s:interval->signs){charge_node();if(s.source==source)return s.sign;}
    }
    if(const auto* stratum=boundary.stratum()){
        for(const auto& s:stratum->signs){charge_node();if(s.trace==trace)return s.sign;}
    }
    return Sign::Unresolved;
}

class Faces {
public:
    Faces(const AdaptiveLeafFacesOutcome& source,const AdaptiveCurveOutcome& curves,const MotherTopologyRequest& request,
          AnalysisWork& work,AdaptiveMotherFacesOutcome& out)
        :source_(source),curves_(curves),limits_(request.limits),work_(work),out_(out),kernel_(work,JointLimits{}){}

    void build(const MotherTopologyRequest& request){
        check_leaf_source_work(work_);
        require(request.purpose==MotherPurpose::CompleteSourceRoot&&!request.version.empty()&&request.version.size()<=256,
            "MOTHER_PURPOSE","adaptive mother faces require complete original root and bounded version");
        validate_adaptive_leaf_face_inventory_with_work(source_,work_);
        require(out_.regions.finite_inventory()==source_.finite_inventory()&&source_.finite_inventory()==curves_.finite_inventory&&
                &source_.cover.nodes()==&curves_.cover.nodes(),
            "ADAPTIVE_MOTHER_COHORT","regions, finite faces and curves must retain the same actual root support");
        if(!curves_.complete&&!curves_.diagnostics.empty()){
            const auto& cause=curves_.diagnostics.front();fail(cause.code,cause.message,cause.location);
        }
        require(curves_.complete,"ADAPTIVE_MOTHER_CURVES","requires complete finite original curve coverage");
        validate_adaptive_curve_inventory_with_work(curves_,work_);
        require(out_.regions.components().size()<=limits_.fragments,"MOTHER_FRAGMENT_BUDGET","real region components exceed capacity");
        inventory();
        join_eb();
        adaptive_mother_edge_stars(source_,curves_,out_,limits_,work_);
        for(const auto& star:out_.edge_stars){
            out_.failed_edge_star=star.edge;
            out_.failed_face=curves_.pieces[star.rays.front()].face;
            std::array<std::size_t,2> halves;
            std::size_t used=0;
            for(const auto patch:star.halves)if(patch)halves[used++]=*patch;
            relate();connect(halves[0],halves[1]);
            out_.failed_edge_star.reset();out_.failed_face.reset();
        }
        join_exterior();
        out_.failed_face.reset();
        collect();
        check_leaf_source_work(work_);
        out_.complete=true;
    }

private:
    const AdaptiveLeafFacesOutcome& source_;
    const AdaptiveCurveOutcome& curves_;
    const MotherTopologyLimits& limits_;
    AnalysisWork& work_;
    AdaptiveMotherFacesOutcome& out_;
    AlgebraicJointWorkspace kernel_;
    JointMetrics metrics_;
    std::vector<std::size_t> representative_;
    std::vector<std::array<std::optional<std::size_t>,6>> leaf_exterior_;
    std::size_t relations_=0;

    const AdaptiveLeafCoverRef& cover() const{return source_.cover;}

    void relate(){
        require(relations_<limits_.relations,"MOTHER_RELATION_BUDGET","real incidence and seam relation capacity exhausted");
        charge_record();++relations_;
    }

    std::size_t patch(AdaptiveMotherPatch value){
        require(out_.patches.size()<limits_.pieces,"MOTHER_PIECE_BUDGET","real EB and physical area patches exceed capacity");
        charge_record(2);
        const auto result=out_.patches.size();
        representative_.push_back(result);out_.patches.push_back(std::move(value));
        return result;
    }

    std::size_t find(std::size_t index){
        while(index!=representative_[index]){
            charge_node();auto& parent=representative_[index];parent=representative_[parent];index=parent;
        }
        return index;
    }

    void connect(std::size_t a,std::size_t b){
        a=find(a);b=find(b);if(a!=b)representative_[std::max(a,b)]=std::min(a,b);
    }

    std::size_t volume(std::size_t leaf,std::size_t region){
        return out_.regions.regions()[out_.regions.region_at(leaf,region)].component;
    }

    void inventory_eb(){
        charge_record(cover().leaves().size());out_.eb_source.resize(cover().leaves().size());
        for(std::size_t i=0;i<cover().leaves().size();++i){
            charge_node();const auto& leaf=cover().leaves()[i].donor.partition;
            for(const auto& root:leaf.root_surfaces()){
                charge_node();
                const auto negative=volume(i,root.negative_region),positive=volume(i,root.positive_region);
                require(negative!=positive&&root.support.gradient_source()==cover().request().faces.source,
                    "ADAPTIVE_MOTHER_EB_SOURCE","original EB patch needs its distinct signed physical regions");
                const auto& range=leaf.source_range();const auto& monotone=leaf.monotonicity();
                require(range&&range->domain==Domain::Valid&&range->smoothness==Smoothness::Smooth&&range->derivative&&
                        monotone&&(monotone->derivative.lower>0||monotone->derivative.upper<0),
                    "ADAPTIVE_MOTHER_EB_REGULARITY","actual EB leaf must carry its regular original source evidence");
                relate();
                out_.eb_source[i].push_back(patch({i,root.id,{},{},{negative,positive},root.support}));
            }
        }
    }

    void inventory_shell_boundaries(const AdaptiveLeafFace& face,const AdaptiveLeafFacePatch& patch,std::size_t index){
        const auto& boundary=patch.support.area().boundary();
        const auto& traces=patch.support.area().traces();
        const auto& source=cover().request().faces.source;
        require(traces.size()==1&&traces.front().source==source,"ADAPTIVE_MOTHER_PLANE_SOURCE","actual shell area uses the same original source");
        for(std::size_t i=0;i<boundary.size();++i){
            charge_node();const auto& occurrence=boundary[i];
            if(occurrence.dimension()!=1||occurrence.request_edges().size()!=1||
               boundary_sign(occurrence,source,traces.front().key)!=patch.support.sign())continue;
            auto projected=projection_domain(occurrence,face.chart.axes,kernel_,work_,metrics_);
            const int edge=static_cast<int>(occurrence.request_edges().front());
            const auto fixed=original_coordinate(edge%2?face.chart.upper[edge/2]:face.chart.lower[edge/2]);
            require(order_roots(projected.limits[0],projected.limits[1],kernel_,metrics_)<0,
                "ADAPTIVE_MOTHER_SHELL_TRIM","original strict exterior boundary must have positive extent");
            relate();local_cell_internal::account_text(fixed);
            out_.shell_boundaries[face.id].push_back({index,i,face.chart.axes[edge/2],projected.axis,fixed,std::move(projected.limits)});
        }
    }

    void inventory(){
        inventory_eb();
        charge_record(source_.faces.size());out_.exterior_source.resize(source_.faces.size());
        charge_record(source_.faces.size());out_.shell_boundaries.resize(source_.faces.size());
        charge_record(cover().leaves().size());leaf_exterior_.resize(cover().leaves().size());
        const auto& original=cover().physical_grid().original;
        for(const auto& face:source_.faces){
            out_.failed_face=face.id;charge_node();
            require(face.state==AdaptiveLeafFaceState::Strict,"ADAPTIVE_MOTHER_WHOLE_ZERO","whole-zero finite faces need additional mother incidence evidence");
            if(face.leaves[0]&&face.leaves[1])continue;
            const int slot=face.leaves[0]?0:1;
            const int axis=face.chart.normal_axis;
            const auto plane=static_cast<std::size_t>(2*axis+(slot==0?1:0));
            require(same_coordinate(face.chart.fixed,original.edges[axis][plane%2]),"ADAPTIVE_MOTHER_SHELL","exterior original area must have the exact root plane");
            const auto leaf=*face.leaves[slot];
            auto& index=leaf_exterior_[leaf][plane];
            require(!index,"ADAPTIVE_MOTHER_SHELL","one actual leaf cannot duplicate a physical outside face");
            index=face.id;
            for(std::size_t i=0;i<face.patches.size();++i){
                charge_node();const auto& area=face.patches[i];const auto& side=area.support.sides()[slot];
                require(side.region&&side.volume,"ADAPTIVE_MOTHER_SHELL_REGION","true external area must name its owning leaf region");
                std::array<std::optional<std::size_t>,2> volumes;
                volumes[slot]=volume(leaf,*side.region);relate();
                const auto id=patch({leaf,i,face.id,plane,volumes,area.support});
                out_.exterior_source[face.id].push_back(id);
                inventory_shell_boundaries(face,area,id);
            }
        }
    }

    bool regular_across(const std::array<std::size_t,2>& patches,const FaceChart& chart) const{
        auto tangent=[&](const FunctionRange& range){
            if(range.domain!=Domain::Valid||range.smoothness!=Smoothness::Smooth||!range.derivative)return false;
            for(int axis:chart.axes){
                charge_node();const auto& derivative=(*range.derivative)[axis];
                if(derivative.lower>0||derivative.upper<0)return true;
            }
            return false;
        };
        for(auto i:patches){
            charge_node();const auto& leaf=cover().leaves()[out_.patches[i].leaf].donor.partition;
            if(tangent(*leaf.source_range()))return true;
        }
        const auto& owner=cover().leaves()[out_.patches[patches[0]].leaf].donor.partition;
        const auto& prepared=*CellAccess::get(owner).context->prepared;
        auto bounds=decimal_box(lift_face(chart,chart.lower),lift_face(chart,chart.upper));
        if(!bounds){
            rethrow_numeric_environment_failure(bounds.diagnostics);
            const auto& d=bounds.diagnostics.front();fail(d.code,d.message,"cell range");
        }
        // A regular trace need not use the same nonzero partial on the entire
        // rectangle. Prove regularity on a closed cover of its original zero
        // set. These interval boxes never become leaves or topology entities.
        auto workspace=prepared.make_workspace();
        constexpr unsigned maximum_depth=20;
        unsigned remaining=2047;
        const auto certify=[&](auto&& self,Box box,unsigned depth)->bool{
            if(!remaining)return false;
            --remaining;charge_node();charge_evaluation();
            auto result=workspace.evaluate(owner.request().source,box);
            if(!result){
                rethrow_numeric_environment_failure(result.diagnostics);
                const auto& d=result.diagnostics.front();fail(d.code,d.message,"cell range");
            }
            const auto& range=*result.value;
            if(tangent(range))return true;
            if(range.domain!=Domain::Valid||range.smoothness!=Smoothness::Smooth||!range.value)return false;
            if(range.value->lower>0||range.value->upper<0)return depth!=0;
            if(depth==maximum_depth)return false;
            const int axis=chart.axes[depth%2];
            const auto edge=box[axis];
            // Any strictly interior representable cut works. The children
            // share the same endpoint, even if the midpoint was rounded.
            const double cut=0.5*edge.lower+0.5*edge.upper;
            if(!(edge.lower<cut&&cut<edge.upper))return false;
            auto low=box;low[axis].upper=cut;box[axis].lower=cut;
            return self(self,low,depth+1)&&self(self,box,depth+1);
        };
        return certify(certify,*bounds.value,0);
    }

    void join_eb(){
        std::optional<std::size_t> regular_face;
        for(std::size_t i=0;i<curves_.pieces.size();++i){
            const auto& piece=curves_.pieces[i];
            out_.failed_face=piece.face;
            charge_node();
            require(piece.plane&&piece.face<source_.faces.size()&& &piece.plane->original.chart()==&source_.faces[piece.face].analysis->chart(),
                "ADAPTIVE_MOTHER_CURVE_OWNER","actual common curve must belong to its original certified finite face");
            const auto& face=source_.faces[piece.face];
            if(!face.leaves[0]||!face.leaves[1])continue;
            if(piece.whole_zero_line)continue;
            const auto* cap=piece.cap_seam.get();
            require(cap?(!piece.roots[0]&&!piece.roots[1]&&cap->cut_slot<2):bool(piece.roots[0]&&piece.roots[1]),
                "ADAPTIVE_MOTHER_EB_SEAM","nonzero regular seam must have two actual EB boundary occurrences in its relative interior");
            std::array<std::size_t,2> patches{};
            for(std::size_t slot=0;slot<2;++slot){
                const auto& r=cap?cap->banks[slot]:*piece.roots[slot];
                require(r.leaf==*face.leaves[cap?cap->cut_slot:slot]&&r.surface<out_.eb_source[r.leaf].size(),
                    "ADAPTIVE_MOTHER_CURVE_OWNER","common finite arc must preserve both actual leaf surface addresses");
                const auto id=out_.eb_source[r.leaf][r.surface];
                require(CellAccess::owned(r.surface_support)==CellAccess::owned(std::get<RootSurfaceSupport>(out_.patches[id].support)),
                    "ADAPTIVE_MOTHER_CURVE_OWNER","restricted EB occurrence must retain the original leaf surface owner");
                patches[slot]=id;
            }
            require(out_.patches[patches[0]].volumes==out_.patches[patches[1]].volumes,
                "ADAPTIVE_MOTHER_EB_SIDES","strict common curve must join the same original negative/positive fragment pair");
            // All arcs of this finite face share the same original restriction.
            // Every incidence and both owning regions are still checked above.
            // A sealed cap proves normal monotonicity and both banks
            // instead of a transverse zero on this artificial plane.
            if(!cap&&regular_face!=piece.face){
                require(regular_across(patches,face.chart),"ADAPTIVE_MOTHER_EB_REGULARITY",
                    "common EB seam needs a nonzero original tangent derivative on its exact finite face");
                regular_face=piece.face;
            }
            relate();out_.seams.push_back({patches,i});connect(patches[0],patches[1]);
        }
    }

    void common_exterior(std::size_t a,std::size_t b,const AdaptiveLeafFace& common){
        const auto axis=common.chart.normal_axis;
        const auto coordinate=original_coordinate(common.chart.fixed);
        for(const auto& left:out_.shell_boundaries[a])if(left.normal==axis&&left.fixed==coordinate)
            for(const auto& right:out_.shell_boundaries[b]){
                charge_node();
                if(right.normal!=axis||right.fixed!=coordinate||left.parameter_axis!=right.parameter_axis)continue;
                if(out_.patches[left.patch].volumes!=out_.patches[right.patch].volumes)continue;
                const auto& l=left.limits;const auto& r=right.limits;
                const auto& lo=order_roots(l[0],r[0],kernel_,metrics_)<0?r[0]:l[0];
                const auto& hi=order_roots(l[1],r[1],kernel_,metrics_)>0?r[1]:l[1];
                if(order_roots(lo,hi,kernel_,metrics_)>=0)continue;
                relate();charge_record(2);
                out_.seams.push_back({{left.patch,right.patch},AdaptiveMotherExteriorSeam{
                    left.parameter_axis,{lo,hi},{left.occurrence,right.occurrence},common.id}});
                connect(left.patch,right.patch);
            }
    }

    void join_exterior(){
        for(const auto& face:source_.faces){
            out_.failed_face=face.id;
            charge_node();if(!face.leaves[0]||!face.leaves[1])continue;
            for(std::size_t plane=0;plane<6;++plane){
                charge_node();if(plane/2==static_cast<std::size_t>(face.chart.normal_axis))continue;
                const auto a=leaf_exterior_[*face.leaves[0]][plane],b=leaf_exterior_[*face.leaves[1]][plane];
                if(!a||!b)continue;
                const auto& root=source_.faces[*a].chart;
                const int fixed=face.chart.axes[0]==root.normal_axis?0:1;
                const auto& edge=plane%2?face.chart.upper[fixed]:face.chart.lower[fixed];
                require(same_coordinate(edge,root.fixed),"ADAPTIVE_MOTHER_SHELL_NEIGHBOR","the actual positive-area neighbor must reach the common outside plane");
                common_exterior(*a,*b,face);
            }
        }
    }

    void collect(){
        std::map<std::size_t,std::size_t> components;
        charge_record(out_.patches.size());out_.parent.resize(out_.patches.size());
        for(std::size_t i=0;i<out_.patches.size();++i){
            charge_node();const auto root=find(i);
            auto group=components.find(root);
            const auto& p=out_.patches[i];
            if(group==components.end()){
                require(out_.faces.size()<limits_.faces,"MOTHER_FACE_BUDGET","actual mother faces exceed capacity");
                relate();
                group=components.emplace(root,out_.faces.size()).first;
                out_.faces.push_back({p.physical_plane,p.volumes,{1,-1},{}});
            }
            const auto parent=group->second;
            require(out_.faces[parent].physical_plane==p.physical_plane&&out_.faces[parent].volumes==p.volumes,
                "ADAPTIVE_MOTHER_FACE_PARENT","a joined mother face must retain its common actual plane and volume sides");
            relate();out_.faces[parent].patches.push_back(i);out_.parent[i]=parent;
        }
    }
};
}

Result<AdaptiveMotherFacesOutcome> build_adaptive_mother_faces_with_work(
    const AdaptiveLeafFacesOutcome& source,const AdaptiveRegionPartitionRef& regions,const AdaptiveCurveOutcome& curves,
    const MotherTopologyRequest& request,AnalysisWork& work){
    const auto before=work.used;
    AdaptiveMotherFacesOutcome out(regions);
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        Faces(source,curves,request,work,out).build(request);
    }catch(const Failure& e){out.diagnostics.push_back(subblock_diagnostic(work,e.diagnostic));}
    out.consumption=difference(work.used,before);
    return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:10 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)
