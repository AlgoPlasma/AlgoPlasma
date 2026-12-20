// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_aggregation_detail.hpp"
#include "scoped_mpfr_detail.hpp"
#include "finite_geometry_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::P3;
using geometry_internal::Work;
constexpr const char* location="hierarchy volume query";
bool contains(const FragmentCellScope& scope,const P3& point,Work& w){
    for(std::size_t a=0;a<3;++a){
        charge_comparison();
        const auto coordinate=[&](const std::string& token){
            return token.find('/')==std::string::npos?geometry_internal::decimal_number(token,w):w.derived(token);
        };
        if(point[a]<coordinate(scope.lower[a])||point[a]>coordinate(scope.upper[a]))return false;
    }
    return true;
}
template<class T> T take(Result<T> out){
    if(!out){
        const auto& d=out.diagnostics.front();fail(d.code,d.message,d.location);
    }
    return std::move(*out.value);
}
}
Result<FragmentPointQuery> hierarchy_volume_query_with_work(
    const HierarchyAggregation& aggregate,std::size_t id,const PhysicalPoint& point,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        ScopedMpfrEnvironment mpfr(location,"hierarchy geometry requires verifiable thread-local MPFR state");
        charge_location();
        if(id>=aggregate.fragments.size())fail("HIERARCHY_FRAGMENT_ADDRESS","fragment is outside this owned parent",location);
        geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        const auto p=geometry_internal::parse_point(point,w);
        FragmentPointQuery out;
        const auto finish=[&](FragmentPointState state){
            if(state!=FragmentPointState::Unresolved)out.diagnostics.clear();
            out.state=state;out.consumption=difference(work.used,before);return success(std::move(out));
        };
        if(!contains(aggregate.parent,p,w))return finish(FragmentPointState::Outside);
        const auto& body=aggregate.fragments[id];
        bool closure=false,unresolved=false;
        for(const auto& piece:body.pieces){
            charge_node();
            if(!contains(piece.volume.scope(),p,w))continue;
            auto hit=take(fragment_query_with_work(piece.volume,point,work));
            if(hit.state==FragmentPointState::Interior)return finish(FragmentPointState::Interior);
            closure|=hit.state==FragmentPointState::Boundary;
            if(hit.state==FragmentPointState::Unresolved){
                unresolved=true;
                if(out.diagnostics.empty())out.diagnostics=std::move(hit.diagnostics);
            }
        }
        if(!closure){
            if(unresolved&&out.diagnostics.empty())out.diagnostics.push_back({"HIERARCHY_VOLUME_UNRESOLVED",
                "an actual child cannot certify the material support at this point",location});
            return finish(unresolved?FragmentPointState::Unresolved:FragmentPointState::Outside);
        }
        const auto lies_on=[&](const std::vector<std::size_t>& faces){
            for(const auto face:faces){
                charge_node();
                auto q=take(finite_internal::query_with_work(aggregate.faces[face].geometry.finite_support(),p,work));
                if(q.state==GeometryQueryState::Complete&&q.location&&*q.location!=FacePointState::Outside)
                    return true;
                if(q.state!=GeometryQueryState::Complete){
                    unresolved=true;
                    if(out.diagnostics.empty())out.diagnostics=std::move(q.diagnostics);
                }
            }
            return false;
        };
        if(lies_on(body.retained_faces))return finish(FragmentPointState::Boundary);
        const auto shared=lies_on(body.internalized_faces);
        // A resolved child closure becomes interior only at the verified
        // support of a deleted same-body opening, away from retained faces.
        if(unresolved){
            if(out.diagnostics.empty())out.diagnostics.push_back({"HIERARCHY_VOLUME_UNRESOLVED",
                "child closures do not settle all against the retained physical boundary",location});
            return finish(FragmentPointState::Unresolved);
        }
        return finish(shared?FragmentPointState::Interior:FragmentPointState::Boundary);
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){return failure<FragmentPointQuery>(e);}
}
}

// 2026-12-02 18:24 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
