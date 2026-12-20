// SPDX-License-Identifier: GPL-3.0-only
#include "mother_geometry_detail.hpp"
#include "curved_rim_topology.hpp"
#include "section_sweep_detail.hpp"
#include "coupled_fiber_queries.hpp"
namespace algoplasma::geometry::implicit::detail {
const MotherBoundaryOccurrence& mother_occurrence(const FiniteBoundaryOccurrenceRef& ref){
    const auto* address=ordered_face(FiniteAccess::geometry(ref.face()));mother_require(address&&address->mother(),"MOTHER_OCCURRENCE_OWNER","actual mother occurrence owner required");return address->mother()->owner->occurrences.at(ordered_occurrence_index(ref));
}
Result<FragmentPointQuery> mother_volume_query(const MotherVolumeAddress& address,const PhysicalPoint& point,AnalysisWork& work){
    const auto before=work.used;FragmentPointQuery out;if(geometry_internal::stopped(work))return success(finite_internal::stopped<FragmentPointQuery>(work,before));
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;const auto& c=*address.owner;bool root_boundary=false;
        if(c.coupled_fiber){
            if(point.coordinates!=Coordinates::XYZ)support_internal::reject("GEOMETRY_POINT_COORDINATES","XYZ physical point required");
            MotherP3 p;
            for(unsigned axis=0;axis<3;++axis){
                if(point.values[axis].find('/')!=std::string::npos)
                    support_internal::reject("LINE_NUMBER","requires a finite original decimal token");
                p[axis]=curve_view_internal::parameter(point.values[axis],w);
            }
            auto result=fiber_volume_query(address,p,work);
            if(result)result.value->consumption=difference(work.used,before);
            return result;
        }
        const auto p=geometry_internal::parse_point(point,w);
        if(c.section_sweep){auto result=sweep_volume_query(address,p,work);if(result)result.value->consumption=difference(work.used,before);return result;}
        if(c.curved_rim){auto result=curved_rim_volume_with_work(address,p,work);if(result)result.value->consumption=difference(work.used,before);return result;}
        if(c.adaptive){auto result=adaptive_mother_volume_query(address,p,work);if(result)result.value->consumption=difference(work.used,before);return result;}
        for(int a=0;a<3;++a){auto lo=geometry_internal::decimal_number(c.root.lower[a],w),hi=geometry_internal::decimal_number(c.root.upper[a],w);if(p[a]<lo||p[a]>hi){out.state=FragmentPointState::Outside;out.consumption=difference(work.used,before);return success(std::move(out));}root_boundary|=p[a]==lo||p[a]==hi;}
        bool hit=false,other=false,unresolved=false;
        // Exhaustive accepted leaf cover, including every incident closed leaf.
        // This owns only immutable cell geometry, never an aggregate/Snapshot.
        for(std::size_t body=0;body<c.volumes.size();++body)for(const auto& piece:c.volumes[body].pieces){
            auto q=volume_query_with_work(piece,point.values,work);if(!q){rethrow_numeric_environment_failure(q.diagnostics);return {std::nullopt,q.diagnostics};}
            rethrow_numeric_environment_failure(q.value->diagnostics);
            if(q.value->state==CellPointState::Unresolved){unresolved=true;out.diagnostics.insert(out.diagnostics.end(),q.value->diagnostics.begin(),q.value->diagnostics.end());}
            else if(q.value->state!=CellPointState::Outside){if(body==address.volume)hit=true;else other=true;}
        }
        out.state=unresolved?FragmentPointState::Unresolved:!hit?FragmentPointState::Outside:root_boundary||other?FragmentPointState::Boundary:FragmentPointState::Interior;
        if(geometry_internal::stopped(work))return success(finite_internal::stopped<FragmentPointQuery>(work,before));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FragmentPointQuery>(e);out=finite_internal::stopped<FragmentPointQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
FiniteFacePieceRef mother_piece(const MotherFaceAddress& address,std::size_t piece){
    const auto& c=*address.owner;return c.source_faces.at(c.faces.at(address.face).children.at(piece)).finite_support().piece(0);
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
