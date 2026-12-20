// SPDX-License-Identifier: GPL-3.0-only
#include "curved_rim_topology.hpp"
#include "coupled_section_transport.hpp"
#include "independent_section_queries.hpp"
#include "section_sweep_detail.hpp"
#include "mother_geometry_detail.hpp"
#include "implicit_detail.hpp"
#include "scoped_mpfr_detail.hpp"
#include <cmath>
#include <limits>

namespace algoplasma::geometry::implicit::detail {
namespace {
using namespace finite_internal;

template<class T>T take(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){const auto& first=result.diagnostics.front();fail(first.code,first.message,first.location);}
    return std::move(*result.value);
}

template<class Proof>bool inside(const Proof& proof,const P3& p,Work& w,bool& boundary,
    Q (*parse)(const std::string&,Work&)=geometry_internal::decimal_number){
    for(int a=0;a<3;++a){
        w.comparison();const auto lo=parse(proof.lower[a],w);
        const auto hi=parse(proof.upper[a],w);
        if(p[a]<lo||p[a]>hi)return false;
        boundary=boundary||p[a]==lo||p[a]==hi;
    }
    return true;
}

Q evaluate_section(const RootRelationPolynomial& section,const P3& p,Work& w,int derivative=-1){
    Q value=0;
    for(const auto& [powers,token]:section){
        w.node();auto term=w.derived(token);auto degree=powers;
        if(derivative>=0){
            if(!degree[derivative])continue;
            term=w.mul(term,degree[derivative]--);
        }
        for(int a=0;a<3;++a)for(unsigned i=0;i<degree[a];++i)term=w.mul(term,p[a]);
        value=w.add(value,term);
    }
    return value;
}

struct ZeroBranches {bool cap=false,side=false;};
ZeroBranches zeros(const RimSignProof& proof,const P3& p,Work& w){
    const auto z=geometry_internal::decimal_number(proof.cut,w);
    const auto value=evaluate_section(proof.section,p,w);
    const int sign=value<0?-proof.radial_sign:value>0?proof.radial_sign:0;
    const int pure=proof.pure_sign==Sign::Positive?1:-1;
    const bool mixed=p[proof.axis]==z||(p[proof.axis]<z)==proof.mixed_low;
    return {p[proof.axis]==z&&sign!=pure,mixed&&sign==0};
}

Bounds exact_bounds(const Q& q){
    Rational value;mpq_set(value.get_mp(),q.mpq());return outward(value,value);
}
struct BranchGradient {
    // Positive multiplication leaves the direction unchanged. The exact ray
    // retains the original amplitude whenever the original multiplier is exact.
    P3 ray{};
    std::optional<std::array<Bounds,3>> enclosure;
    bool exact=false;
};
BranchGradient gradient(const RimSignProof& proof,const P3& p,bool cap,bool boundary,Work& w){
    BranchGradient out;
    NumericExecutionScope numeric;
    Box box;for(int a=0;a<3;++a)box[a]=exact_bounds(p[a]);
    w.record(w.product(16,proof.prepared->definition->nodes.size()));
    Workspace workspace(proof.prepared);
    if(boundary){
        // Branch evidence is relative to the closed box. An actual ambient
        // gradient or its one-sided crease limits also need an open domain.
        auto halo=box;const auto infinity=std::numeric_limits<double>::infinity();
        for(auto& axis:halo){
            axis={std::nextafter(axis.lower,-infinity),std::nextafter(axis.upper,infinity)};
            if(!std::isfinite(axis.lower)||!std::isfinite(axis.upper))return out;
        }
        charge_evaluation();workspace.evaluate(halo);
        if(workspace.values[proof.root].domain!=Domain::Valid)return out;
    }
    auto scale=w.derived(proof.factor_scale);
    if(cap)out.ray[proof.axis]=w.mul(scale,w.derived(proof.axis_slope));
    else{
        scale=w.mul(scale,w.derived(proof.radial_slope));
        if(proof.radical_root)scale=w.div(scale,w.mul(2,w.derived(*proof.radical_root)));
        for(int a=0;a<3;++a)if(a!=proof.axis)out.ray[a]=w.mul(scale,evaluate_section(proof.section,p,w,a));
    }

    ibex::Interval magnitude(1);
    auto exact=proof.multiplier?original_exact_node_value(proof.definition,*proof.multiplier,p,w):std::optional<Q>(Q(1));
    if(exact){
        support_internal::require((proof.multiplier_sign>0?*exact:-*exact)>0,"CURVED_RIM_SOURCE_SCOPE",
            "the actual multiplier must retain its certified box sign at a proved zero");
        out.exact=true;for(auto& value:out.ray)value=w.mul(value,*exact);
    }else{
        charge_evaluation();workspace.evaluate(box);
        const auto& h=workspace.values.at(*proof.multiplier);
        magnitude=proof.multiplier_sign>0?h.value:-h.value;
        if(h.domain!=Domain::Valid||magnitude.lb()<=0||!finite(magnitude))return out;
        if(proof.multiplier_sign<0)for(auto& value:out.ray)value=-value;
    }
    auto& bounds=out.enclosure.emplace();
    for(int a=0;a<3;++a){
        const auto coefficient=exact_bounds(out.ray[a]);
        const auto component=magnitude*ibex::Interval(coefficient.lower,coefficient.upper);
        if(!finite(component)){out.enclosure.reset();return out;}
        bounds[a]={component.lb(),component.ub()};
    }
    return out;
}

BranchGradient section_gradient(const SeparableSectionProof& proof,const SectionZeroBranch* branch,const SectionCapFactor* cap,
    const P3& p,bool boundary,Work& w){
    BranchGradient out;
    NumericExecutionScope numeric;
    Box box;for(int a=0;a<3;++a)box[a]=exact_bounds(p[a]);
    w.record(w.product(16,proof.prepared->definition->nodes.size()));
    Workspace workspace(proof.prepared);
    if(boundary){
        // At a closed-box edge first prove original ambient domain. The
        // strict inactive factor and branch inequalities persist locally.
        auto halo=box;const auto infinity=std::numeric_limits<double>::infinity();
        for(auto& axis:halo){
            axis={std::nextafter(axis.lower,-infinity),std::nextafter(axis.upper,infinity)};
            if(!std::isfinite(axis.lower)||!std::isfinite(axis.upper))return out;
        }
        charge_evaluation();workspace.evaluate(halo);
        if(workspace.values[proof.root].domain!=Domain::Valid)return out;
    }

    const auto factor=branch?branch->factor:cap->factor;
    auto scale=w.mul(w.derived(proof.outer_scale),w.derived(branch?branch->derivative_scale:cap->slope));
    if(branch&&branch->radical_root)scale=w.div(scale,w.mul(2,w.derived(*branch->radical_root)));
    ibex::Interval nonexact(1);
    bool evaluated=false;
    const auto actual_factors=finite_internal::original_exact_node_values(proof.definition,proof.factors,p,w);
    for(std::size_t f=0;f<proof.factors.size();++f){
        w.node();if(f==factor)continue;
        const auto node=proof.factors[f];const auto& actual=actual_factors[f];
        if(actual){scale=w.mul(scale,*actual);continue;}
        if(!evaluated){charge_evaluation();workspace.evaluate(box);evaluated=true;}
        const auto& h=workspace.values[node];
        if(h.domain!=Domain::Valid||!finite(h.value))return out;
        nonexact*=h.value;
    }
    auto& bounds=out.enclosure.emplace();out.exact=!evaluated;
    for(int a=0;a<3;++a){
        out.ray[a]=branch?w.mul(scale,evaluate_section(branch->polynomial,p,w,a)):
            a==proof.axis?scale:Q(0);
        const auto coefficient=exact_bounds(out.ray[a]);
        const auto value=nonexact*ibex::Interval(coefficient.lower,coefficient.upper);
        if(!finite(value)){out.enclosure.reset();return out;}
        bounds[a]={value.lb(),value.ub()};
    }
    return out;
}

Diagnostic ambient_unresolved(){
    return {"CURVED_RIM_AMBIENT_DOMAIN_UNRESOLVED",
        "the original finite zero is proved, but an ambient source gradient is unproved","curved rim"};
}
}

std::optional<Sign> strict_section_sign(const SeparableSectionProof& proof,const P3& p,Work& w){
    bool boundary=false;
    if(!inside(proof,p,w,boundary))return {};
    const auto value=evaluate_section(proof.section,p,w);
    return value<0?Sign::Negative:value>0?Sign::Positive:Sign::Zero;
}

Result<FiniteSourceQuery> independent_section_source_with_work(const MotherGeometryContext& owner,
    const SourceId& source,const P3& point,AnalysisWork& work){
    return independent_section_source_with_work(*owner.section_sweep,owner.grid,source,point,work);
}
Result<FiniteSourceQuery> independent_section_source_with_work(const SectionSweepGeometry& section,
    const ExactGridDescriptor& grid,const SourceId& source,const P3& point,AnalysisWork& work){
    const auto before=work.used;
    if(geometry_internal::stopped(work))return success(stopped<FiniteSourceQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        const auto& axial=*section.independent;
        const auto& proof=*section.proof;
        for(int a=0;a<3;++a){
            const auto& knots=grid.exact_edges[a];
            w.comparison();w.comparison();
            if(point[a]<w.derived(knots.front())||point[a]>w.derived(knots.back())){
                auto result=original_point_with_work(proof.definition,source,point,work);
                if(result)result.value->consumption=difference(work.used,before);
                return result;
            }
        }
        // On the certified box, evaluate each full original polynomial with
        // its original derivative magnitude and sign.
        Q value;P3 ray{};
        if(source==axial.source){
            ray[proof.axis]=w.derived(axial.slope);
            value=w.mul(ray[proof.axis],w.add(point[proof.axis],-w.derived(axial.cut)));
        }else{
            support_internal::require(source==proof.source,"INDEPENDENT_SECTION_SOURCE","finite piece must bind its own original function");
            if(section.coupled){
                auto jet=coupled_section_source_jet(*section.coupled,point,w);
                value=std::move(jet.value);ray=std::move(jet.gradient);
            }else{
                value=evaluate_section(proof.section,point,w);
                for(int a=0;a<3;++a)ray[a]=evaluate_section(proof.section,point,w,a);
            }
        }
        w.record(7);
        NumericExecutionScope numeric;
        ScopedMpfrEnvironment environment("independent source","source enclosure requires verifiable thread-local MPFR state");
        FiniteSourceQuery out;
        out.state=GeometryQueryState::Complete;out.domain=Domain::Valid;out.smoothness=Smoothness::Smooth;
        out.exact_value=w.text(value);out.value=exact_bounds(value);out.exact_gradient=w.codec(ray);
        out.gradient=std::array<Bounds,3>{exact_bounds(ray[0]),exact_bounds(ray[1]),exact_bounds(ray[2])};
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteSourceQuery>(e);
        return success(stopped<FiniteSourceQuery>(work,before));
    }
}

Result<FiniteSourceQuery> section_source_with_work(const SeparableSectionProof& proof,const P3& p,AnalysisWork& work){
    const auto before=work.used;
    if(geometry_internal::stopped(work))return success(stopped<FiniteSourceQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;bool boundary=false;
        if(inside(proof,p,w,boundary))for(const auto& branch:proof.zero_branches){
            w.node();if(evaluate_section(branch.polynomial,p,w)!=0)continue;
            FiniteSourceQuery out;out.state=GeometryQueryState::Complete;out.domain=Domain::Valid;
            out.exact_value="0";out.value=Bounds{0,0};w.record(5);
            const auto gradient=section_gradient(proof,&branch,nullptr,p,boundary,w);
            if(gradient.enclosure){
                out.smoothness=Smoothness::Smooth;out.gradient=gradient.enclosure;
                if(gradient.exact)out.exact_gradient=w.codec(gradient.ray);
            }else{w.record();out.diagnostics.push_back(ambient_unresolved());}
            out.consumption=difference(work.used,before);return success(std::move(out));
        }
        auto result=original_point_with_work(proof.definition,proof.source,p,work);
        if(result)result.value->consumption=difference(work.used,before);
        return result;
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteSourceQuery>(e);
        return success(stopped<FiniteSourceQuery>(work,before));
    }
}

Result<FiniteSourceQuery> sweep_branch_with_work(const SeparableSectionProof& proof,bool planar,std::size_t branch,const P3& p,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;bool boundary=false;
        const auto* cap=planar?&proof.cut->caps.at(branch):nullptr;
        const auto* side=planar?nullptr:&proof.zero_branches.at(branch);
        // These decimals have already passed the closed-box input check.
        // Use their actual bit lengths instead of reserving the input cap.
        bool zero=inside(proof,p,w,boundary,native_decimal);
        if(cap){
            const auto height=native_decimal(proof.cut->coordinate,w);
            const auto sign=evaluate_section(cap->projected,p,w);
            const auto pure=cap->pure_sign==Sign::Positive?1:-1;
            zero=zero&&p[proof.axis]==height&&(sign==0||(sign>0?1:-1)!=pure);
        }else{
            if(proof.cut){
                const auto height=native_decimal(proof.cut->coordinate,w);
                zero=zero&&(p[proof.axis]==height||(p[proof.axis]<height)==proof.cut->mixed_low);
            }
            zero=zero&&evaluate_section(side->polynomial,p,w)==0;
        }
        support_internal::require(zero,"SECTION_SWEEP_BRANCH_SCOPE","selected source derivative needs its actual finite original zero branch");
        FiniteSourceQuery out;out.state=GeometryQueryState::Complete;out.domain=Domain::Valid;
        out.exact_value="0";out.value=Bounds{0,0};w.record(5);
        const auto actual=section_gradient(proof,side,cap,p,boundary,w);
        if(actual.enclosure){
            out.smoothness=Smoothness::Smooth;out.gradient=actual.enclosure;
            if(actual.exact)out.exact_gradient=w.codec(actual.ray);
        }else{w.record();out.diagnostics.push_back(ambient_unresolved());}
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteSourceQuery>(e);
        return success(stopped<FiniteSourceQuery>(work,before));
    }
}

Result<FiniteSourceQuery> sweep_source_with_work(const SeparableSectionProof& proof,const P3& p,AnalysisWork& work){
    if(!proof.cut)return section_source_with_work(proof,p,work);
    const auto before=work.used;
    if(geometry_internal::stopped(work))return success(stopped<FiniteSourceQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;bool boundary=false;
        if(inside(proof,p,w,boundary)){
            const auto height=geometry_internal::decimal_number(proof.cut->coordinate,w);
            if(p[proof.axis]!=height){
                if((p[proof.axis]<height)==proof.cut->mixed_low){
                    auto result=section_source_with_work(proof,p,work);
                    if(result)result.value->consumption=difference(work.used,before);
                    return result;
                }
            }else{
                std::optional<std::size_t> cap;std::size_t active=0;bool tie=false;
                for(std::size_t i=0;i<proof.cut->caps.size();++i){
                    w.node();const auto& comparison=proof.cut->caps[i];
                    const auto sign=evaluate_section(comparison.projected,p,w);
                    if(sign!=0&&(sign>0)==(comparison.pure_sign==Sign::Positive))continue;
                    ++active;cap=i;tie|=sign==0;
                }
                if(active==1&&!tie){
                    auto result=sweep_branch_with_work(proof,true,*cap,p,work);
                    if(result)result.value->consumption=difference(work.used,before);
                    return result;
                }
                if(active){
                    FiniteSourceQuery out;out.state=GeometryQueryState::Complete;out.domain=Domain::Valid;w.record(5);
                    out.value=Bounds{0,0};out.exact_value="0";
                    out.smoothness=active==1?Smoothness::NonsmoothCandidate:Smoothness::DerivativeUnavailable;
                    out.consumption=difference(work.used,before);return success(std::move(out));
                }
            }
        }
        auto result=original_point_with_work(proof.definition,proof.source,p,work);
        if(result)result.value->consumption=difference(work.used,before);
        return result;
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteSourceQuery>(e);
        return success(stopped<FiniteSourceQuery>(work,before));
    }
}

Result<FiniteSourceQuery> curved_rim_source_with_work(const RimSignProof& proof,const P3& p,AnalysisWork& work){
    const auto before=work.used;
    if(geometry_internal::stopped(work))return success(stopped<FiniteSourceQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;bool boundary=false;
        const auto branch=inside(proof,p,w,boundary)?zeros(proof,p,w):ZeroBranches{};
        if(!branch.cap&&!branch.side){
            auto result=original_point_with_work(proof.definition,proof.source,p,work);
            if(result)result.value->consumption=difference(work.used,before);
            return result;
        }
        FiniteSourceQuery out;out.state=GeometryQueryState::Complete;out.domain=Domain::Valid;
        out.exact_value="0";out.value=Bounds{0,0};w.record(5);
        if(branch.cap&&branch.side)out.smoothness=Smoothness::NonsmoothCandidate;
        else{
            const auto actual=gradient(proof,p,branch.cap,boundary,w);
            if(actual.enclosure){
                out.smoothness=Smoothness::Smooth;out.gradient=actual.enclosure;
                if(actual.exact)out.exact_gradient=w.codec(actual.ray);
            }else{w.record();out.diagnostics.push_back(ambient_unresolved());}
        }
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteSourceQuery>(e);
        return success(stopped<FiniteSourceQuery>(work,before));
    }
}

Result<FiniteFaceQuery> curved_rim_face_with_work(const FiniteFaceSupportRef& support,const MotherFaceAddress& address,
    const P3& p,AnalysisWork& work){
    const auto before=work.used;
    if(geometry_internal::stopped(work))return success(stopped<FiniteFaceQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*address.owner;
        const auto& face=c.faces.at(address.face);FiniteFaceQuery out;
        out.state=GeometryQueryState::Complete;out.location=FacePointState::Outside;out.boundary_provenance=FiniteCapability::Complete;
        bool box_boundary=false;
        if(inside(*c.curved_rim,p,w,box_boundary)){
            for(std::size_t i=0;i<face.children.size();++i){
                w.node();const auto raw=c.source_faces[face.children[i]].finite_support();
                auto hit=take(query_with_work(raw,p,work));
                if(hit.state==GeometryQueryState::Stopped)return success(stopped<FiniteFaceQuery>(work,before));
                if(hit.state==GeometryQueryState::Unresolved){out.state=hit.state;out.diagnostics=std::move(hit.diagnostics);continue;}
                if(hit.pieces.empty())continue;
                const auto piece=support.piece(i);w.record(2);
                out.pieces.push_back({piece,hit.pieces.front().relation,{piece.source(0)}});
            }
            const auto include=[&](std::size_t feature){
                w.node();auto hit=take(mother_feature_query(MotherFeatureAddress{address.owner,feature},p,work));
                if(hit.state!=GeometryQueryState::Complete){out.state=hit.state;out.diagnostics=std::move(hit.diagnostics);}
                if(hit.hit)out.lowest_atom_dimension=std::min(out.lowest_atom_dimension,c.features[feature].finite.dimension-(hit.boundary?1:0));
                return hit.hit;
            };
            if(!out.pieces.empty()){
                out.lowest_atom_dimension=2;
                for(std::size_t i=0;i<face.internal.size();++i)if(include(face.internal[i])){
                    w.record();out.internal_features.push_back(support.internal_feature(i));
                }
                out.crease=!out.internal_features.empty();
                for(std::size_t i=0;i<face.finite.cycles.size();++i){
                    const auto& cycle=face.finite.cycles[i];for(std::size_t j=0;j<cycle.size();++j)
                        if(include(c.occurrences[cycle[j]].feature)){w.record();out.boundary_occurrences.push_back(support.cycle_use(i,j));}
                }
                out.boundary=!out.boundary_occurrences.empty();
                out.artificial_seam=!out.boundary&&!out.crease&&out.pieces.size()>1;
                out.location=out.boundary?FacePointState::Boundary:FacePointState::Interior;
            }
        }else out.outside_scope=true;
        if(geometry_internal::stopped(work))return success(stopped<FiniteFaceQuery>(work,before));
        w.record();out.owner=support;out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteFaceQuery>(e);
        return success(stopped<FiniteFaceQuery>(work,before));
    }
}

Result<FiniteOriginalNormalQuery> curved_rim_normals_with_work(const FiniteFaceSupportRef& support,const MotherFaceAddress& address,
    const P3& p,const NormalQueryRequest& request,AnalysisWork& work){
    const auto before=work.used;FiniteOriginalNormalQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        auto hit=take(curved_rim_face_with_work(support,address,p,work));
        if(hit.state==GeometryQueryState::Stopped)return success(stopped<FiniteOriginalNormalQuery>(work,before));
        const auto& c=*address.owner;const auto& face=c.faces.at(address.face);
        out.state=hit.state;out.diagnostics=std::move(hit.diagnostics);
        if(hit.state==GeometryQueryState::Complete&&face.source_zero&&!hit.pieces.empty()){
            bool boundary=false;inside(*c.curved_rim,p,w,boundary);
            const auto branches=zeros(*c.curved_rim,p,w);
            for(const auto& h:hit.pieces){
                const bool cap=c.source_faces[face.children[h.piece.index()]].grid_patch()!=nullptr;
                support_internal::require(cap?branches.cap:branches.side,"CURVED_RIM_NORMAL_SCOPE","finite zero patch must belong to its certified original branch");
                const auto branch=gradient(*c.curved_rim,p,cap,boundary,w);
                FiniteNormalValue value;
                auto regular=PiecewiseDifferentiability::NotProven;
                if(branch.enclosure){
                    value=normal_value(geometry_internal::normalize(branch.ray,request,w),w);
                    regular=PiecewiseDifferentiability::Differentiable;
                }else{value.state=CertifiedNormalState::Unresolved;w.record();out.diagnostics.push_back(ambient_unresolved());}
                if(value.state!=CertifiedNormalState::Certified)out.state=GeometryQueryState::Unresolved;
                w.record();out.uses.push_back({h.piece,h.piece.source(0),std::move(value),regular});
            }
        }
        w.record();out.owner=support;out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FiniteOriginalNormalQuery>(e);
        return success(stopped<FiniteOriginalNormalQuery>(work,before));
    }
}

Result<FragmentPointQuery> curved_rim_volume_with_work(const MotherVolumeAddress& address,const P3& p,AnalysisWork& work){
    const auto before=work.used;FragmentPointQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        const auto& c=*address.owner;const auto& proof=*c.curved_rim;bool boundary=false;
        out.state=FragmentPointState::Outside;
        if(inside(proof,p,w,boundary)){
            const auto cut=geometry_internal::decimal_number(proof.cut,w);bool hit=false,other=false,unresolved=false;
            for(const auto& section:c.rim_volume_sections){
                w.node();if(section.lower_slab?p[proof.axis]>cut:p[proof.axis]<cut)continue;
                const auto& face=c.source_faces[section.face];const auto& patch=*face.grid_patch();
                const auto axes=patch.chart().axes;
                auto cap=p;cap[proof.axis]=geometry_internal::decimal_number(patch.chart().fixed,w);
                const auto source=face.finite_support().piece(0).source(0);
                auto q=take(area_exact(patch.area(),{p[axes[0]],p[axes[1]]},work,&source,&cap));
                if(q.state==AreaPointState::Unresolved){unresolved=true;out.diagnostics=std::move(q.diagnostics);}
                else if(q.state!=AreaPointState::Outside){if(section.body==address.volume)hit=true;else other=true;}
            }
            out.state=unresolved?FragmentPointState::Unresolved:!hit?FragmentPointState::Outside:
                boundary||other?FragmentPointState::Boundary:FragmentPointState::Interior;
        }
        if(geometry_internal::stopped(work))return success(stopped<FragmentPointQuery>(work,before));
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FragmentPointQuery>(e);
        return success(stopped<FragmentPointQuery>(work,before));
    }
}
}

// 2026-12-01 21:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)
