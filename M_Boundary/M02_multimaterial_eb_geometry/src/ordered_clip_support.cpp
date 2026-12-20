// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_clip_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
    namespace {
        using geometry_internal::P3;
        bool in_box(const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,const P3& p,geometry_internal::Work& w,bool& boundary){
            boundary=false;
            for(unsigned a=0;a<3;++a){
                auto lo=geometry_internal::decimal_number(lower[a],w),hi=geometry_internal::decimal_number(upper[a],w);
                w.comparison();
                if(p[a]<lo||p[a]>hi)return false;
                boundary|=p[a]==lo||p[a]==hi;
            }
            return true;
        }
        Sign point_sign(const FiniteSourceQuery& q,geometry_internal::Work& w){
            if(q.domain!=Domain::Valid)return Sign::Unresolved;
            if(q.exact_value){
                auto value=w.derived(*q.exact_value);
                return value<0?Sign::Negative:value>0?Sign::Positive:Sign::Zero;
            }
            return Sign::Unresolved;
        }
        AlgebraicPointQuery plane_point(const OrderedPlane& plane,const P3& p,AnalysisWork& work,geometry_internal::Work& w){
            if(p[plane.chart.normal_axis]!=geometry_internal::decimal_number(plane.chart.fixed,w)){
                AlgebraicPointQuery out;
                out.state=StratifiedPointState::Outside;
                return out;
            }
            return algebraic_query(*AlgebraicAccess::owned(plane.partition),{
                w.text(p[plane.chart.axes[0]]),w.text(p[plane.chart.axes[1]])
            },work);
        }
        bool occurrence_hit(const OrderedClipContext& c,const OrderedOccurrence& occurrence,const P3& p,AnalysisWork& work,geometry_internal::Work& w){
            const auto& plane=c.planes[occurrence.plane];
            auto q=plane_point(plane,p,work,w);
            if(q.state==StratifiedPointState::Unresolved){
                if(!q.diagnostics.empty()){
                    const auto& d=q.diagnostics.front();
                    fail(d.code,d.message,d.location);
                }
                fail("ORDERED_CLIP_BOUNDARY_QUERY","original boundary query unresolved","ordered clip");
            }
            if(!q.stratum)return false;
            for(auto raw:occurrence.strata){
                if(raw==*q.stratum)return true;
                for(auto endpoint:plane.partition.strata()[raw].boundary)if(endpoint==*q.stratum)return true;
            }
            return false;
        }
    }
    BoundaryPosition clipped_physical_position(const FaceChart& chart,AlgebraicPosition local,geometry_internal::Work& w){
        BoundaryPosition out;
        out.target_reached=local.target_reached;
        std::array<RationalInterval,3> bounds;
        auto fixed=geometry_internal::decimal_number(chart.fixed,w);
        auto fixed_text=w.text(fixed);
        std::size_t size=w.sum(3,w.product(2,fixed_text.size()));
        for(unsigned a=0;a<2;++a)size=w.sum(size,w.sum(local.lower[a].size(),local.upper[a].size()));
        w.record(size); // Prepay the complete exact-bounds payload before allocation.
        bounds[chart.normal_axis]={fixed_text,fixed_text};
        for(unsigned a=0;a<2;++a)bounds[chart.axes[a]]={
            std::move(local.lower[a]),std::move(local.upper[a])
        };
        for(unsigned a=0;a<3;++a){
            auto lo=w.derived(bounds[a].lower),hi=w.derived(bounds[a].upper);
            if(lo==hi)out.exact[a]=w.text(lo);
            Rational l,h;
            mpq_set(l.get_mp(),lo.mpq());
            mpq_set(h.get_mp(),hi.mpq());
            out.enclosure[a]=outward(l,h);
        }
        out.exact_bounds=std::move(bounds);
        out.diagnostics=std::move(local.diagnostics);
        return out;
    }
    Result<FragmentPointQuery> clipped_volume_query(const ClipVolumeAddress& ref,const P3& p,AnalysisWork& work){
        auto before=work.used;
        FragmentPointQuery out;
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<FragmentPointQuery>(work,before));
        try{
            AnalysisScope scope(work);
            geometry_internal::Ledger ledger(work);
            auto& w=ledger.w;
            const auto& c=*ref.owner;
            const auto& component=c.components[ref.component];
            const auto& cell=c.cells[component.cell];
            bool boundary=false;
            if(!in_box(cell.lower,cell.upper,p,w,boundary))out.state=FragmentPointState::Outside;
            else{
                bool outside=false,unresolved=false;
                for(unsigned s=0;s<2;++s){
                    auto q=clip_accept(finite_internal::original_point_with_work(c.definition,c.proof->sources[s].id,p,work));
                    auto sign=point_sign(q,w);
                    unresolved|=sign==Sign::Unresolved;
                    outside|=sign!=Sign::Unresolved&&sign!=Sign::Zero&&sign!=c.proof->layers[component.layer].signs[s];
                    boundary|=sign==Sign::Zero;
                }
                if(outside)out.state=FragmentPointState::Outside;
                else if(unresolved)out.state=FragmentPointState::Unresolved;
                else{
                    auto hit=clip_accept(finite_internal::area_exact(component.projection.area,{
                        p[c.proof->axes[0]],p[c.proof->axes[1]]
                    },work));
                    if(hit.state==AreaPointState::Unresolved){
                        out.state=FragmentPointState::Unresolved;
                        out.diagnostics=std::move(hit.diagnostics);
                    }
                    else if(hit.state==AreaPointState::Outside)out.state=FragmentPointState::Outside;
                    else out.state=boundary||hit.state==AreaPointState::Boundary?FragmentPointState::Boundary:FragmentPointState::Interior;
                }
            }
            if(geometry_internal::stopped(work))return success(finite_internal::stopped<FragmentPointQuery>(work,before));
        }
        catch(const Failure& e){
            rethrow_numeric_environment_failure({
                e.diagnostic
            });
            if(!work.failure)return failure<FragmentPointQuery>(e);
            out=finite_internal::stopped<FragmentPointQuery>(work,before);
        }
        out.consumption=difference(work.used,before);
        return success(std::move(out));
    }
    Result<FiniteFaceQuery> clipped_face_query(const FiniteFaceSupportRef& support,const ClipFaceAddress& ref,const P3& p,AnalysisWork& work){
        auto before=work.used;
        FiniteFaceQuery out;
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
        try{
            AnalysisScope scope(work);
            geometry_internal::Ledger ledger(work);
            auto& w=ledger.w;
            const auto& c=*ref.owner;
            const auto& face=c.faces[ref.piece];
            const auto& f=face.finite;
            bool edge=false;
            out.state=GeometryQueryState::Complete;
            out.location=FacePointState::Outside; // Proved negative branches retain an explicit miss.
            out.boundary_provenance=FiniteCapability::Complete;
            if(!in_box(f.lower,f.upper,p,w,edge)){
                out.location=FacePointState::Outside;
                out.outside_scope=true;
            }
            else{
                std::optional<AreaPointQuery> hit;
                if(face.projection){
                    auto q=clip_accept(finite_internal::original_point_with_work(c.definition,c.proof->sources[*f.source].id,p,work));
                    auto sign=point_sign(q,w);
                    if(sign==Sign::Unresolved){
                        out.state=GeometryQueryState::Unresolved;
                        out.location.reset();
                        out.diagnostics=std::move(q.diagnostics);
                    }
                    else if(sign==Sign::Zero)hit=clip_accept(finite_internal::area_exact(face.projection->area,{
                        p[c.proof->axes[0]],p[c.proof->axes[1]]
                    },work));
                }
                else{
                    const auto& plane=c.planes[*f.plane];
                    if(p[plane.chart.normal_axis]==geometry_internal::decimal_number(plane.chart.fixed,w))hit=clip_accept(finite_internal::area_exact(*f.area,{
                        p[plane.chart.axes[0]],p[plane.chart.axes[1]]
                    },work));
                }
                if(hit){
                    if(hit->state==AreaPointState::Unresolved){
                        out.state=GeometryQueryState::Unresolved;
                        out.location.reset();
                        out.diagnostics=std::move(hit->diagnostics);
                    }
                    else{
                        out.location=hit->state==AreaPointState::Outside?FacePointState::Outside:hit->state==AreaPointState::Boundary?FacePointState::Boundary:FacePointState::Interior;
                        out.boundary=hit->state==AreaPointState::Boundary;
                        out.lowest_atom_dimension=hit->dimension;
                    }
                }
            }
            if(out.state==GeometryQueryState::Complete&&out.location&&out.location!=FacePointState::Outside){
                auto piece=support.piece(0);
                w.record(2+piece.source_count());
                std::vector<SourceSupportRef> sources;
                for(std::size_t s=0;s<piece.source_count();++s)sources.push_back(piece.source(s));
                out.pieces.push_back({
                    piece,out.boundary?SupportRelation::ClosureOnly:SupportRelation::RelativeDomain,std::move(sources)
                });
                for(std::size_t cy=0;cy<f.cycles.size();++cy)for(std::size_t ui=0;ui<f.cycles[cy].size();++ui)if(occurrence_hit(c,c.occurrences[f.cycles[cy][ui]],p,work,w)){
                    w.record();
                    out.boundary_occurrences.push_back(support.cycle_use(cy,ui));
                }
                for(std::size_t i=0;i<f.original_occurrences.size();++i)if(occurrence_hit(c,c.occurrences[f.original_occurrences[i]],p,work,w)){
                    w.record();
                    out.boundary_occurrences.push_back(support.original_boundary(i));
                }
            }
            if(geometry_internal::stopped(work))return success(finite_internal::stopped<FiniteFaceQuery>(work,before));
            w.record();
            out.owner=support;
        }
        catch(const Failure& e){
            rethrow_numeric_environment_failure({
                e.diagnostic
            });
            if(!work.failure)return failure<FiniteFaceQuery>(e);
            out=finite_internal::stopped<FiniteFaceQuery>(work,before);
        }
        out.consumption=difference(work.used,before);
        return success(std::move(out));
    }
    Result<PiecewiseFeatureQuery> clipped_feature_query(const ClipFeatureAddress& ref,const P3& p,AnalysisWork& work){
        auto before=work.used;
        PiecewiseFeatureQuery out;
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
        try{
            AnalysisScope scope(work);
            geometry_internal::Ledger ledger(work);
            auto& w=ledger.w;
            const auto& c=*ref.owner;
            const auto& feature=c.features[ref.feature];
            out.state=GeometryQueryState::Complete;
            for(const auto& point:feature.finite.points){
                auto q=plane_point(c.planes[point.plane],p,work,w);
                if(q.state==StratifiedPointState::Unresolved){
                    out.state=GeometryQueryState::Unresolved;
                    out.diagnostics=q.diagnostics;
                }
                out.hit|=q.stratum&&*q.stratum==point.stratum;
            }
            for(const auto& arc:feature.finite.arcs){
                auto q=plane_point(c.planes[arc.plane],p,work,w);
                if(q.state==StratifiedPointState::Unresolved){
                    out.state=GeometryQueryState::Unresolved;
                    out.diagnostics=q.diagnostics;
                }
                if(q.stratum){
                    const auto& raw=*c.planes[arc.plane].partition.supports()[arc.stratum].arc;
                    out.hit|=*q.stratum==arc.stratum||*q.stratum==raw.endpoints[0]||*q.stratum==raw.endpoints[1];
                }
            }
            if(out.hit){
                for(auto end:feature.finite.endpoints){
                    auto q=clip_accept(clipped_feature_query({
                        ref.owner,end
                    },p,work));
                    out.boundary|=q.hit;
                    if(q.state!=GeometryQueryState::Complete){
                        out.state=q.state;
                        out.diagnostics=std::move(q.diagnostics);
                    }
                }
                w.record(10);
                out.position.exact=geometry_internal::point(p,w);
                std::array<RationalInterval,3> bounds;
                for(unsigned a=0;a<3;++a)bounds[a]={
                    w.text(p[a]),w.text(p[a])
                };
                out.position.bounds=std::move(bounds);
                out.position.target_reached=true;
            }
            if(geometry_internal::stopped(work))return success(finite_internal::stopped<PiecewiseFeatureQuery>(work,before));
        }
        catch(const Failure& e){
            rethrow_numeric_environment_failure({
                e.diagnostic
            });
            if(!work.failure)return failure<PiecewiseFeatureQuery>(e);
            out=finite_internal::stopped<PiecewiseFeatureQuery>(work,before);
        }
        out.consumption=difference(work.used,before);
        return success(std::move(out));
    }
    Result<BoundaryPosition> clipped_point_position(const ClipFeatureAddress& ref,const std::string& width,AnalysisWork& work){
        auto before=work.used;
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<BoundaryPosition>(work,before));
        try{
            AnalysisScope scope(work);
            geometry_internal::Ledger ledger(work);
            const auto& c=*ref.owner;
            const auto& feature=c.features[ref.feature].finite;
            support_internal::require(feature.dimension==0&&!feature.points.empty(),"ORDERED_CLIP_POINT","actual owning native or formal point required");
            const auto& origin=feature.points[0];
            const auto& plane=c.planes[origin.plane];
            auto local=algebraic_locate(*AlgebraicAccess::owned(plane.partition),origin.stratum,{
            },width,work);
            if(local.lower[0].empty()){
                BoundaryPosition out;
                out.diagnostics=std::move(local.diagnostics);
                out.consumption=difference(work.used,before);
                return success(std::move(out));
            }
            auto out=clipped_physical_position(plane.chart,std::move(local),ledger.w);
            out.consumption=difference(work.used,before);
            return success(std::move(out));
        }
        catch(const Failure& e){
            if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<BoundaryPosition>(e);
            return success(finite_internal::stopped<BoundaryPosition>(work,before));
        }
    }
    Result<BoundaryCurveLocation> clipped_curve_position(const ClipFeatureAddress& ref,std::size_t chart,const std::string& parameter,const std::string& width,AnalysisWork& work){
        auto before=work.used;
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<BoundaryCurveLocation>(work,before));
        try{
            AnalysisScope scope(work);
            geometry_internal::Ledger ledger(work);
            auto& w=ledger.w;
            const auto& c=*ref.owner;
            const auto& feature=c.features[ref.feature];
            support_internal::require(feature.finite.dimension==1&&chart<feature.ordered_charts.size(),"ORDERED_CLIP_CHART","actual complete chart index required");
            const auto& origin=feature.ordered_charts[chart];
            const auto& plane=c.planes[origin.plane];
            const auto& raw=*plane.partition.supports()[origin.stratum].arc;
            auto q=geometry_internal::decimal_number(parameter,w);
            auto text=w.text(q);
            w.record(8);
            AlgebraicRootAddress value{
                {
                    w.text(-geometry_internal::Q(q.numerator())),w.text(geometry_internal::Q(q.denominator()))
                },text,text
            };
            AlgebraicJointWorkspace kernel(work,plane.partition.request());
            const auto& first=*plane.partition.supports()[raw.endpoints[0]].point;
            const auto& second=*plane.partition.supports()[raw.endpoints[1]].point;
            auto axis=raw.vertical?1:0;
            int a=clip_accept(kernel.compare_coordinate_to_root(first,axis,value)),z=clip_accept(kernel.compare_coordinate_to_root(second,axis,value));
            BoundaryCurveLocation out;
            out.chart=chart;
            out.backing_piece=chart;
            if((a<0&&z<0)||(a>0&&z>0)){
                out.membership=CurveMembership::Outside;
                out.state=BoundaryCurveState::Outside;
                out.consumption=difference(work.used,before);
                return success(std::move(out));
            }
            std::optional<unsigned> endpoint;
            std::optional<AlgebraicPointSupport> point;
            if(!a||!z){
                endpoint=!a?0u:1u;
                w.record(16+first.carrier.terms.size()+second.carrier.terms.size());
                point=*endpoint==0?first:second;
            }
            else{
                w.record(16+raw.carrier.terms.size()+first.carrier.terms.size()+second.carrier.terms.size());
                point=clip_accept(kernel.point_on_arc_at_parameter({
                    raw.carrier,{
                        first,second
                    },raw.vertical,raw.interior_branch,raw.endpoint_branches
                },text));
            }
            auto local=clip_accept(kernel.locate_point(*point,width));
            if(!local.lower[0].empty())out.position=clipped_physical_position(plane.chart,std::move(local),w);
            bool formal_endpoint=false;
            if(endpoint&&!feature.closed){
                support_internal::require(feature.finite.endpoints.size()==2&&(origin.parameter_direction==1||origin.parameter_direction==-1),"ORDERED_CLIP_CURVE_ENDS","actual open traversal and its two endpoint occurrences required");
                const unsigned first_end=origin.parameter_direction>0?0u:1u;
                if(chart==0&&*endpoint==first_end)out.endpoint=0;
                else if(chart+1==feature.ordered_charts.size()&&*endpoint==1-first_end)out.endpoint=1;
                formal_endpoint=out.endpoint.has_value();
                if(formal_endpoint)support_internal::require(feature.finite.endpoints[*out.endpoint]==origin.endpoints[*endpoint],"ORDERED_CLIP_CURVE_ENDS","native chart end must map to its actual canonical end occurrence");
            }
            out.membership=formal_endpoint?CurveMembership::Endpoint:CurveMembership::Interior;
            out.state=out.position&&out.position->target_reached?(formal_endpoint?BoundaryCurveState::Endpoint:BoundaryCurveState::Interior):BoundaryCurveState::Unresolved;
            out.consumption=difference(work.used,before);
            return success(std::move(out));
        }
        catch(const Failure& e){
            if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<BoundaryCurveLocation>(e);
            return success(finite_internal::stopped<BoundaryCurveLocation>(work,before));
        }
    }
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
