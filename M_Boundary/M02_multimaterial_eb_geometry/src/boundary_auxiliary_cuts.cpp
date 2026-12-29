// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_atlas_detail.hpp"
#include <algorithm>
#include <limits>
#include <map>
namespace algoplasma::geometry::implicit::detail {
namespace {
void canonical_chart(const FaceChart& chart,const FaceChart& atlas){
    if(atlas.normal_axis<0||atlas.normal_axis>2)fail("AUX_CUT_CHART","invalid actual physical normal axis","auxiliary cuts");
    std::array<int,2> axes{};int n=0;for(int a=0;a<3;++a){charge_node();if(a!=atlas.normal_axis)axes[n++]=a;}
    if(atlas.axes!=axes||chart.axes!=axes||chart.normal_axis!=atlas.normal_axis||!same_coordinate(chart.fixed,atlas.fixed))
        fail("AUX_CUT_CHART","auxiliary cuts require the complete ascending physical atlas chart","auxiliary cuts");
    for(int a=0;a<2;++a){charge_node();if(!same_coordinate(chart.lower[a],atlas.lower[a])||!same_coordinate(chart.upper[a],atlas.upper[a]))
        fail("AUX_CUT_CHART","micro chart differs from its complete actual atlas rectangle","auxiliary cuts");}
}
struct DataLess {
    bool operator()(const QualifiedArcFragmentData* a,const QualifiedArcFragmentData* b)const{
        charge_node();return std::less<const QualifiedArcFragmentData*>{}(a,b);
    }
};
struct ChildLink {QualifiedArcFragmentRef fragment;std::size_t micro,backing,source;bool claimed=false;};
}
FaceRefinementRef AtlasBuilder::auxiliary(const FaceRefinementRef& input,const std::vector<ActualMicroCut>& requests){
    execution_.check();const auto& atlas=input.atlas();canonical_chart(atlas.chart(),atlas.chart());
    active_=intersect_limits(operation_,atlas.context()->limits);
    for(const auto& source:input.sources()){charge_node();active_=intersect_limits(active_,source.context()->limits);}
    auto collect=[&](const QualifiedArcFragmentRef& f){
        canonical_chart(f.chart(),atlas.chart());active_=intersect_limits(active_,f.source().context()->limits);
        for(const auto& point:f.endpoints()){charge_node();active_=intersect_limits(active_,joint_geometry(point).context->limits);}
    };
    for(const auto& micro:input.micros()){charge_node();collect(micro.atlas_fragment());
        for(const auto& backing:micro.backings()){charge_node();collect(backing.fragment);}}
    const auto count=input.micros().size();
    execution_.reserve(RefinementCapacity::Candidates,count);std::vector<std::vector<std::size_t>> cut_points(count);
    execution_.reserve(RefinementCapacity::Candidates,count);std::vector<std::vector<std::size_t>> old_to_new(count);
    // Copy point records and all original inventory associations before adding
    // purely auxiliary points. Handles refer only to immutable predecessors.
    for(const auto& point:input.points()){charge_node();execution_.reserve(RefinementCapacity::PointUses);
        execution_.reserve(RefinementCapacity::PointUses,point.inventory.size());points_.push_back(point);}
    AlgebraicJointWorkspace kernel(execution_.work(),active_);
    for(const auto& request:requests){
        execution_.reserve(RefinementCapacity::Candidates);charge_node();
        if(request.micro>=count)fail("AUX_CUT_INDEX","micro ordinal is outside the supplied immutable snapshot","auxiliary cuts");
        const auto& micro=input.micros()[request.micro];
        if(!micro.active())fail("AUX_CUT_INACTIVE","only actual active geometric micros may be cut","auxiliary cuts");
        (void)original_rational(request.parameter,4096);
        auto point=execution_.invoke([&]{auto result=kernel.point_on_arc_at_parameter(micro.atlas_fragment().support(),request.parameter);
            if(!result.value&&!result.diagnostics.empty()&&result.diagnostics.front().code=="JOINT_PARAMETER_DOMAIN")
                result.diagnostics.front()={"AUX_CUT_NOT_INTERIOR","parameter must be strictly inside the input micro trim","auxiliary cuts"};
            return result;});
        auto owned=associated_point(micro.atlas_fragment(),point,atlas.chart());
        owned=execution_.invoke([&]{return restrict_joint_with_work(owned,active_,execution_.work());});
        const auto old_size=points_.size();const auto index=point_class(owned,atlas.chart());
        if(index<old_size){
            // Preserve a real original point's provenance/roles if it coincides;
            // only restrict its context, never replace it by an auxiliary role.
            auto bounded=execution_.invoke([&]{return restrict_joint_with_work(points_[index].point,active_,execution_.work());});
            execution_.reserve(RefinementCapacity::PointUses);points_[index].point=std::move(bounded);
        }
        bool duplicate=false;for(auto id:cut_points[request.micro]){charge_node();execution_.reserve(RefinementCapacity::Candidates);duplicate|=id==index;}
        if(!duplicate){execution_.reserve(RefinementCapacity::Candidates);cut_points[request.micro].push_back(index);}
    }
    std::map<const QualifiedArcFragmentData*,std::vector<ChildLink>,DataLess> links;
    std::vector<GeometricMicroRef> micros;
    auto key=[](const QualifiedArcFragmentRef& f){return &RefinementAccess::get(f);};
    auto register_backing=[&](const RefinementBacking& backing){
        execution_.reserve(RefinementCapacity::Candidates);auto inserted=links.emplace(key(backing.fragment),std::vector<ChildLink>{});
        if(!inserted.second)fail("AUX_CUT_BACKING_INDEX","one prior backing occurs more than once in the actual micro inventory","auxiliary cuts");
    };
    auto add_link=[&](const QualifiedArcFragmentRef& previous,const QualifiedArcFragmentRef& child,std::size_t m,std::size_t b,std::size_t s){
        auto found=links.find(key(previous));if(found==links.end())fail("AUX_CUT_BACKING_INDEX","missing actual predecessor backing index","auxiliary cuts");
        execution_.reserve(RefinementCapacity::Candidates);found->second.push_back({child,m,b,s,false});
    };
    auto partition=[&](const QualifiedArcFragmentRef& prior,const std::vector<std::size_t>& cuts){
        execution_.reserve(RefinementCapacity::Candidates);std::vector<QualifiedArcFragmentRef> pieces{prior};
        for(auto index:cuts){charge_node();std::vector<QualifiedArcFragmentRef> next;
            for(const auto& piece:pieces){charge_node();auto children=split(piece,points_.at(index).point);
                execution_.reserve(RefinementCapacity::Candidates,children.size());for(auto& child:children)next.push_back(std::move(child));}
            pieces=std::move(next);
        }return pieces;
    };
    for(std::size_t previous=0;previous<count;++previous){charge_node();const auto& old=input.micros()[previous];
        for(const auto& backing:old.backings()){charge_node();register_backing(backing);}
        if(cut_points[previous].empty()){
            charge_record();const auto index=micros.size();micros.push_back(old);
            execution_.reserve(RefinementCapacity::Candidates);old_to_new[previous].push_back(index);
            for(std::size_t b=0;b<old.backings().size();++b){charge_node();const auto& backing=old.backings()[b];add_link(backing.fragment,backing.fragment,index,b,backing.source_ordinal);}
            continue;
        }
        auto atlas_children=partition(old.atlas_fragment(),cut_points[previous]);
        if(cut_points[previous].size()==std::numeric_limits<std::size_t>::max()||atlas_children.size()!=cut_points[previous].size()+1)
            fail("AUX_CUT_PARTITION","unique strict cuts did not create exactly one additional child each","auxiliary cuts");
        execution_.reserve(RefinementCapacity::Candidates,old.backings().size());
        std::vector<std::vector<QualifiedArcFragmentRef>> back_children;
        for(const auto& backing:old.backings()){charge_node();back_children.push_back(partition(backing.fragment,cut_points[previous]));}
        for(const auto& child:atlas_children){charge_node();std::vector<RefinementBacking> backings;
            const auto index=micros.size();
            for(std::size_t b=0;b<old.backings().size();++b){charge_node();const auto& old_backing=old.backings()[b];std::optional<QualifiedArcFragmentRef> match;
                for(const auto& candidate:back_children[b]){execution_.reserve(RefinementCapacity::Candidates);auto lo=execution_.invoke([&]{return kernel.compare_points(child.support().endpoints[0],candidate.support().endpoints[0]);});
                    auto hi=execution_.invoke([&]{return kernel.compare_points(child.support().endpoints[1],candidate.support().endpoints[1]);});
                    if(lo==0&&hi==0){if(match)fail("AUX_CUT_BACKING_AMBIGUOUS","multiple predecessor children have the same complete trim","auxiliary cuts");charge_record();match=candidate;}}
                if(!match)fail("AUX_CUT_BACKING_MISSING","a new atlas child lacks an actual split backing child","auxiliary cuts");
                // Endpoint equality above only selects a candidate. A fresh
                // native intersection provides the actual whole-overlap proof.
                auto intersections=execution_.invoke([&]{return kernel.intersect(child.support(),match->support());});
                std::optional<JointArcSupport> overlap;
                for(auto& value:intersections){charge_node();const auto* arc=std::get_if<JointArcSupport>(&value);if(!arc)continue;
                    execution_.reserve(RefinementCapacity::Candidates);auto lo=execution_.invoke([&]{return kernel.compare_points(arc->endpoints[0],child.support().endpoints[0]);});
                    auto hi=execution_.invoke([&]{return kernel.compare_points(arc->endpoints[1],child.support().endpoints[1]);});
                    if(lo==0&&hi==0){if(overlap)fail("AUX_CUT_OVERLAP","multiple full native overlaps for one actual child","auxiliary cuts");charge_record();overlap=std::move(*std::get_if<JointArcSupport>(&value));}}
                if(!overlap)fail("AUX_CUT_OVERLAP","native intersection does not cover the complete actual new micro","auxiliary cuts");
                proof();execution_.reserve(RefinementCapacity::Restrictions);backings.push_back({old_backing.source_ordinal,*match,std::move(*overlap),old_backing.parameter_direction});
                add_link(old_backing.fragment,*match,index,backings.size()-1,old_backing.source_ordinal);
            }
            execution_.reserve(RefinementCapacity::Charts);charge_record();micros.push_back(RefinementAccess::micro(
                std::make_shared<const GeometricMicroData>(GeometricMicroData{child,std::move(backings),old.active()})));
            execution_.reserve(RefinementCapacity::Candidates);old_to_new[previous].push_back(index);
        }
    }
    std::vector<RefinementSourceArcRef> sources;for(const auto& source:input.sources()){charge_node();charge_record();sources.push_back(source);}
    std::vector<RefinementSourceCoverage> coverage;
    if(input.coverage().size()!=sources.size())fail("AUX_CUT_SOURCE_INDEX","actual source and coverage counts differ","auxiliary cuts");
    for(std::size_t s=0;s<sources.size();++s){charge_node();charge_record(2);RefinementSourceCoverage covered{sources[s],{},{},{}};
        for(const auto& old_part:input.coverage()[s].pieces){charge_node();auto found=links.find(key(old_part));
            if(found==links.end())fail("AUX_CUT_SOURCE_INDEX","prior source piece has no actual micro/backing association","auxiliary cuts");
            auto append=[&](ChildLink& link){charge_node();
                if(link.claimed||link.source!=s||link.micro>=micros.size()||link.backing>=micros[link.micro].backings().size())fail("AUX_CUT_SOURCE_INDEX","invalid or repeated source child mapping","auxiliary cuts");
                const auto& backing=micros[link.micro].backings()[link.backing];
                if(backing.source_ordinal!=s||key(backing.fragment)!=key(link.fragment))fail("AUX_CUT_SOURCE_INDEX","source piece does not map to its actual new backing","auxiliary cuts");
                execution_.reserve(RefinementCapacity::PointUses);charge_record();covered.pieces.push_back(link.fragment);covered.micros.push_back(link.micro);link.claimed=true;
            };
            if(old_part.parameter_direction()>0){for(auto& link:found->second)append(link);}
            else {for(auto it=found->second.rbegin();it!=found->second.rend();++it)append(*it);}
        }
        if(covered.pieces.empty())fail("AUX_CUT_SOURCE_COVERAGE","source has no complete new partition","auxiliary cuts");
        const auto& source=sources[s];const int axis=source.support().vertical?1:0;
        const AlgebraicPointSupport* cursor=&source.support().endpoints[0];std::optional<AlgebraicPointSupport> owned_cursor;
        for(std::size_t p=0;p<covered.pieces.size();++p){charge_node();const auto& part=covered.pieces[p];
            auto lo=encoding(part.endpoints()[part.parameter_direction()>0?0:1],source.chart());
            auto hi=encoding(part.endpoints()[part.parameter_direction()>0?1:0],source.chart());
            proof();execution_.reserve(RefinementCapacity::Candidates,2);
            if(execution_.invoke([&]{return kernel.compare_points(*cursor,lo);})!=0||execution_.invoke([&]{return kernel.compare_coordinates(lo,axis,hi,axis);})>=0)
                fail("AUX_CUT_SOURCE_COVERAGE","new source chain has a gap, overlap or nonpositive original interval","auxiliary cuts");
            if(p){execution_.reserve(RefinementCapacity::PointUses);covered.cuts.push_back(part.endpoints()[part.parameter_direction()>0?0:1]);}
            owned_cursor=std::move(hi);cursor=&*owned_cursor;
        }
        proof();if(execution_.invoke([&]{return kernel.compare_points(*cursor,source.support().endpoints[1]);})!=0)
            fail("AUX_CUT_SOURCE_COVERAGE","new source chain misses its original upper endpoint","auxiliary cuts");
        charge_record();coverage.push_back(std::move(covered));
    }
    for(const auto& pair:links){charge_node();for(const auto& child:pair.second){charge_node();if(!child.claimed)fail("AUX_CUT_SOURCE_COVERAGE","actual new backing escaped reverse source coverage","auxiliary cuts");}}
    for(std::size_t m=0;m<count;++m){charge_node();if(old_to_new[m].size()!=cut_points[m].size()+1)fail("AUX_CUT_MICRO_INDEX","old-to-new micro index is incomplete","auxiliary cuts");}
    execution_.check();charge_record(2);
    return RefinementAccess::face(std::make_shared<const FaceRefinementData>(FaceRefinementData{
        input.inventory(),atlas,std::move(sources),std::move(points_),std::move(micros),std::move(coverage)}));
}
JointOperation<FaceRefinementRef> refine_auxiliary_cuts_with_work(const FaceRefinementRef& input,const std::vector<ActualMicroCut>& requests,
    const JointLimits& limits,RefinementExecution& execution){
    auto& work=execution.work();const auto before=work.used;const auto metrics=execution.metrics();JointOperation<FaceRefinementRef> out;
    try{execution.check();if(requests.empty()){out.value=input;return out;}
        AnalysisScope scope(work);AtlasBuilder builder(input.inventory().inputs(),input.atlas().key(),limits,execution);out.value=builder.auxiliary(input,requests);
    }catch(const Failure& failure){out.diagnostics.push_back(execution.retain_failure(failure.diagnostic));}
    catch(const std::exception& failure){out.diagnostics.push_back(execution.retain_failure({"AUX_CUT_EXCEPTION",failure.what(),"auxiliary cuts"}));}
    out.consumption=difference(work.used,before);out.native_calls=execution.metrics().native-metrics.native;out.reconstructions=execution.metrics().reconstructions-metrics.reconstructions;return out;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
