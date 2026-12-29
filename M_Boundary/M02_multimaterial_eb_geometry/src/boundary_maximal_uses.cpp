// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_maximal_detail.hpp"
#include <limits>
#include <map>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
namespace {
bool same_port(const PlanPortAddress&a,const PlanPortAddress&b){return a.face==b.face&&a.point==b.point&&a.port==b.port;}
using Key=std::tuple<std::size_t,int,std::size_t,std::optional<std::size_t>,std::optional<std::size_t>,std::optional<std::size_t>>;
Key key(const PlanOriginalAddress&a){return {a.input,int(a.kind),a.entity,a.ancestor,a.walk,a.use};}
struct KeyLess {bool operator()(const Key&a,const Key&b)const{charge_node();return a<b;}};
PlanOriginalAddress original(const RefinementInventoryEntry& e){switch(e.kind){
    case RefinementInventoryKind::Face:return {e.input,PlanOriginalKind::Face,*e.face,{},{},{}};
    case RefinementInventoryKind::Atom:return {e.input,PlanOriginalKind::Atom,*e.atom,{},{},{}};
    case RefinementInventoryKind::Point:return {e.input,PlanOriginalKind::Point,*e.point,{},{},{}};
    case RefinementInventoryKind::EdgeEvent:return {e.input,PlanOriginalKind::EdgeEvent,*e.edge_event,{},{},{}};
    case RefinementInventoryKind::WalkUse:return {e.input,PlanOriginalKind::WalkUse,*e.original,e.ancestor,e.walk,e.use};
    case RefinementInventoryKind::IsolatedUse:return {e.input,PlanOriginalKind::IsolatedUse,*e.original,e.ancestor,{},e.use};}
    fail("MAXIMAL_ORIGINAL_KIND","invalid original row kind","maximal use");}
}
std::optional<SelectedFiberMap> selected_fiber_with_work(const std::vector<UseEndOccurrence>& ports,const std::vector<UsePair>& pairs,const std::array<std::size_t,2>& germs,RefinementExecution&e){
    e.check();if(germs[0]==germs[1])return {};SelectedFiberMap result;
    e.reserve(RefinementCapacity::Candidates,ports.size());std::vector<std::optional<std::pair<std::size_t,std::size_t>>> partners(ports.size());
    for(std::size_t i=0;i<pairs.size();++i){charge_node();const auto& pair=pairs[i];if(pair.first>=ports.size()||pair.second>=ports.size()||pair.first==pair.second||partners[pair.first]||partners[pair.second])return {};partners[pair.first]={{pair.second,i}};partners[pair.second]={{pair.first,i}};}
    for(std::size_t p=0;p<ports.size();++p){charge_node();const auto& a=ports[p];if(a.germ!=germs[0]&&a.germ!=germs[1])continue;
        if(!partners[p])return {};
        if((a.w!=1&&a.w!=-1)||(a.p!=1&&a.p!=-1)||(a.g!=1&&a.g!=-1)||a.outgoing!=a.w*a.p*a.g)return {};
        const auto other=partners[p]->first;const auto& b=ports[other];if((b.w!=1&&b.w!=-1)||(b.p!=1&&b.p!=-1)||(b.g!=1&&b.g!=-1)||b.outgoing!=b.w*b.p*b.g)return {};if((b.germ!=germs[0]&&b.germ!=germs[1])||a.germ==b.germ||a.auxiliary!=b.auxiliary||a.raw_fan!=b.raw_fan||a.fan!=b.fan||a.embedding_direction!=b.embedding_direction||a.outgoing!=-b.outgoing)return {};
        e.reserve(RefinementCapacity::Uses,3);result.ports.push_back(p);result.partner.push_back(other);result.pair_ids.push_back(partners[p]->second);
    }
    if(result.ports.empty())return {};
    e.reserve(RefinementCapacity::Proofs);return result;
}
bool identity_permutation_with_work(const std::vector<std::size_t>& permutation,RefinementExecution&e){e.check();for(std::size_t i=0;i<permutation.size();++i){charge_node();if(permutation[i]!=i)return false;}e.reserve(RefinementCapacity::Proofs);return true;}
MaximalUseProof MaximalBuilder::prove_uses(const MaximalPathData& path){
    MaximalUseProof proof;const auto& visits=path.visits;
    if(visits.size()==std::numeric_limits<std::size_t>::max())fail("MAXIMAL_USE_BUDGET","visit prefix index overflows","maximal use");
    e_.reserve(RefinementCapacity::Candidates,visits.size()+1);std::vector<std::size_t> offsets;
    for(std::size_t v=0;v<visits.size();++v){charge_node();offsets.push_back(proof.claims.size());const auto& visit=visits[v];const auto& ref=scope_->faces()[visit.face].stars->refinement();
        const PlanEndAddress enter{visit.face,visit.micro,visit.direction>0?JointArcEnd::Lower:JointArcEnd::Upper},exit{visit.face,visit.micro,visit.direction>0?JointArcEnd::Upper:JointArcEnd::Lower};
        for(std::size_t b=0;b<ref.micros()[visit.micro].backings().size();++b){charge_node();const auto& backing=ref.micros()[visit.micro].backings()[b];const auto& source=ref.sources()[backing.source_ordinal];
            if(source.occurrences().empty())need(MaximalPlanState::NeedUseProof,"MAXIMAL_SOURCE_NO_OCCURRENCE",visit.face);
            for(std::size_t o=0;o<source.occurrences().size();++o){charge_node();auto lo=port(enter,backing.source_ordinal,o),hi=port(exit,backing.source_ordinal,o);const auto& a=transport(enter).ports()[lo.port];const auto& z=transport(exit).ports()[hi.port];
                if(a.w!=z.w||a.p!=z.p||a.auxiliary!=z.auxiliary||a.chart_parity!=z.chart_parity||a.embedding_direction!=z.embedding_direction||a.outgoing!=-z.outgoing)need(MaximalPlanState::NeedUseProof,"MAXIMAL_MICRO_TRANSPORT",visit.face);
                e_.reserve(RefinementCapacity::Uses);proof.claims.push_back({v,b,backing.source_ordinal,face_work_[visit.face].coverage_piece[visit.micro][b],o,{lo,hi},a.w,a.p,a.w*a.p*visit.direction,a.chart_parity,a.embedding_direction,a.auxiliary});
            }
        }
        if(offsets.back()==proof.claims.size())need(MaximalPlanState::NeedUseProof,"MAXIMAL_EMPTY_FIBER",visit.face);
    }
    offsets.push_back(proof.claims.size());const auto count=offsets[1]-offsets[0];
    e_.reserve(RefinementCapacity::Uses,count);for(std::size_t i=0;i<count;++i){charge_node();proof.start_fiber.push_back(proof.claims[i].ports[0]);}
    const auto steps=path.topology==MaximalCurveTopology::Closed?visits.size():visits.size()-1;
    for(std::size_t v=0;v<steps;++v){charge_node();const auto next=(v+1)%visits.size();const auto& visit=visits[v];PlanEndAddress exit{visit.face,visit.micro,visit.direction>0?JointArcEnd::Upper:JointArcEnd::Lower};const auto& point=analysis(exit);
        if(!point.seam)need(MaximalPlanState::NeedUseProof,"MAXIMAL_USE_SEAM",visit.face,point.point_index);
        const auto& transport=*point.transport;const auto n=offsets[v+1]-offsets[v],m=offsets[next+1]-offsets[next];if(n!=m)need(MaximalPlanState::NeedUseProof,"MAXIMAL_FIBER_SIZE",visit.face,point.point_index);
        e_.reserve(RefinementCapacity::Proofs);charge_record();PlanSeamUseStep step{v,point.point_index,*point.seam,{}, {}};
        e_.reserve(RefinementCapacity::Candidates,m);std::vector<bool> consumed(m,false);
        for(std::size_t i=0;i<n;++i){charge_node();const auto& claim=proof.claims[offsets[v]+i];const auto& port_out=claim.ports[1];std::optional<std::size_t> partner,pair_index;
            for(std::size_t p=0;p<transport.pairs().size();++p){charge_node();e_.reserve(RefinementCapacity::Candidates);const auto& pair=transport.pairs()[p];if(pair.first==port_out.port||pair.second==port_out.port){if(partner)need(MaximalPlanState::NeedUseProof,"MAXIMAL_SEAM_PAIR_DUPLICATE",visit.face,point.point_index);partner=pair.first==port_out.port?pair.second:pair.first;pair_index=p;}}
            if(!partner)need(MaximalPlanState::NeedSelectedFiberClosure,"MAXIMAL_SEAM_PAIR_MISSING",visit.face,point.point_index);
            std::optional<std::size_t> found;for(std::size_t j=0;j<m;++j){charge_node();e_.reserve(RefinementCapacity::Candidates);const auto& target=proof.claims[offsets[next]+j];if(!same_port(target.ports[0],{visit.face,point.point_index,*partner}))continue;
                if(found||consumed[j])need(MaximalPlanState::NeedUseProof,"MAXIMAL_SEAM_PAIR_DUPLICATE",visit.face,point.point_index);
                found=j;
                const auto& ref=scope_->faces()[visit.face].stars->refinement();const auto& a=ref.sources()[claim.source].occurrences()[claim.occurrence];const auto& b=ref.sources()[target.source].occurrences()[target.occurrence];
                if(a.input!=b.input||&a.owner.ancestors()!=&b.owner.ancestors()||claim.auxiliary!=target.auxiliary||claim.directed!=target.directed||claim.embedding_direction!=target.embedding_direction)need(MaximalPlanState::NeedUseProof,"MAXIMAL_SEAM_ROLE_DIRECTION",visit.face,point.point_index);
            }
            if(!found)need(MaximalPlanState::NeedSelectedFiberClosure,"MAXIMAL_SEAM_CROSSES_FIBER",visit.face,point.point_index);
            consumed[*found]=true;e_.reserve(RefinementCapacity::Uses,2);step.next.push_back(*found);step.pair_ids.push_back(*pair_index);
        }
        proof.seams.push_back(std::move(step));
    }
    e_.reserve(RefinementCapacity::Uses,count);for(std::size_t i=0;i<count;++i){charge_node();proof.permutation.push_back(i);}
    for(const auto& step:proof.seams)for(auto& value:proof.permutation){charge_node();if(value>=step.next.size())need(MaximalPlanState::NeedUseProof,"MAXIMAL_FIBER_COMPOSITION",path.start.face);value=step.next[value];}
    if(path.topology==MaximalCurveTopology::Closed){if(!identity_permutation_with_work(proof.permutation,e_))need(MaximalPlanState::NeedUseProof,"MAXIMAL_NONIDENTITY_MONODROMY",path.start.face);e_.reserve(RefinementCapacity::Uses,count);proof.end_fiber=proof.start_fiber;}
    else{const auto first=offsets[visits.size()-1],last=offsets.back();e_.reserve(RefinementCapacity::Uses,last-first);for(auto i=first;i<last;++i){charge_node();proof.end_fiber.push_back(proof.claims[i].ports[1]);}}
    e_.reserve(RefinementCapacity::Proofs);return proof;
}
std::vector<PlanOriginalCoverage> MaximalBuilder::prove_original(const std::vector<MaximalCurvePlanRef>& curves){
    std::vector<PlanOriginalCoverage> result;std::map<Key,std::size_t,KeyLess> index;
    struct Flags {bool target=false,point=false,legacy=false,owner=false;std::size_t legacy_owned=0;};std::vector<Flags> flags;
    auto append=[&](PlanOriginalAddress address){e_.reserve(RefinementCapacity::Uses);e_.reserve(RefinementCapacity::Candidates,2);const auto ordinal=result.size();if(!index.emplace(key(address),ordinal).second)fail("MAXIMAL_ORIGINAL_DUPLICATE","original occurrence enumerated twice","maximal original coverage");result.push_back({address,PlanOriginalDisposition::ProvenOutside,{},{},{}});flags.push_back({});};
    for(std::size_t i=0;i<inputs_.size();++i){const auto& p=inputs_[i];
        for(std::size_t n=0;n<p.faces().size();++n){charge_node();append({i,PlanOriginalKind::Face,n,{},{},{}});}
        for(std::size_t n=0;n<p.atoms().size();++n){charge_node();append({i,PlanOriginalKind::Atom,n,{},{},{}});}
        for(std::size_t n=0;n<p.points().size();++n){charge_node();append({i,PlanOriginalKind::Point,n,{},{},{}});}
        for(std::size_t n=0;n<p.edges().size();++n){charge_node();append({i,PlanOriginalKind::Edge,n,{},{},{}});flags.back().legacy=true;}
        for(std::size_t n=0;n<p.edge_events().size();++n){charge_node();append({i,PlanOriginalKind::EdgeEvent,n,{},{},{}});}
        for(std::size_t o=0;o<p.original_boundaries().size();++o)for(std::size_t a=0;a<p.original_boundaries()[o].ancestors().size();++a){const auto& ancestor=p.original_boundaries()[o].ancestors()[a];
            for(std::size_t w=0;w<ancestor.walks.size();++w)for(std::size_t u=0;u<ancestor.walks[w].uses.size();++u){charge_node();append({i,PlanOriginalKind::WalkUse,o,a,w,u});}
            for(std::size_t u=0;u<ancestor.isolated_points.size();++u){charge_node();append({i,PlanOriginalKind::IsolatedUse,o,a,{},u});}}
    }
    auto find=[&](const PlanOriginalAddress& a){auto found=index.find(key(a));if(found==index.end())fail("MAXIMAL_ORIGINAL_ADDRESS","reference is outside complete original input inventory","maximal original coverage");return found->second;};
    for(const auto& transfer:scope_->legacy()){charge_node();++flags[find(transfer.original)].legacy_owned;}
    for(std::size_t f=0;f<scope_->faces().size();++f){const auto& face=scope_->faces()[f];for(std::size_t row=0;row<face.inventory.entries().size();++row){charge_node();const auto& entry=face.inventory.entries()[row];const auto id=find(original(entry));auto& flag=flags[id];e_.reserve(RefinementCapacity::PointUses);result[id].scope_rows.push_back({f,row});
        switch(entry.disposition){case RefinementDisposition::RequiredArc:case RefinementDisposition::InteriorBacking:flag.target=true;break;case RefinementDisposition::RequiredPoint:flag.point=true;break;case RefinementDisposition::OwnedHandoff:flag.legacy=true;break;case RefinementDisposition::InventoryOnly:flag.owner=true;break;case RefinementDisposition::OtherCarrier:break;case RefinementDisposition::UnsupportedRequired:need(MaximalPlanState::UnsupportedInterior,"MAXIMAL_ORIGINAL_UNSUPPORTED",f);}}
    }
    e_.reserve(RefinementCapacity::Candidates,scope_->faces().size());std::vector<std::vector<std::vector<std::size_t>>> claimed(scope_->faces().size());
    for(std::size_t f=0;f<scope_->faces().size();++f)if(scope_->faces()[f].stars){const auto& ref=scope_->faces()[f].stars->refinement();e_.reserve(RefinementCapacity::Candidates,ref.sources().size());claimed[f].resize(ref.sources().size());
        for(std::size_t s=0;s<ref.sources().size();++s){charge_node();auto n=ref.coverage()[s].pieces.size(),m=ref.sources()[s].occurrences().size();if(m&&n>std::numeric_limits<std::size_t>::max()/m)fail("MAXIMAL_USE_BUDGET","source claim index overflows","maximal original coverage");e_.reserve(RefinementCapacity::Candidates,n*m);claimed[f][s].assign(n*m,0);}}
    for(std::size_t c=0;c<curves.size();++c)for(std::size_t k=0;k<curves[c].use_proof().claims.size();++k){charge_node();const auto& claim=curves[c].use_proof().claims[k];const auto& visit=curves[c].visits().at(claim.visit);const auto& ref=scope_->faces()[visit.face].stars->refinement();const auto& source=ref.sources().at(claim.source);const auto& occ=source.occurrences().at(claim.occurrence);auto& count=claimed[visit.face][claim.source].at(claim.coverage_piece*source.occurrences().size()+claim.occurrence);if(count++)fail("MAXIMAL_USE_DUPLICATE","actual source piece occurrence covered more than once","maximal original coverage");
        auto add=[&](PlanOriginalAddress a){const auto id=find(a);e_.reserve(RefinementCapacity::Uses);result[id].claims.push_back({c,k});};
        add({occ.input,PlanOriginalKind::WalkUse,occ.original,occ.ancestor,occ.walk,occ.use});if(source.atom())add({source.input_ordinal(),PlanOriginalKind::Atom,source.atom()->id().value,{},{},{}});
    }
    for(std::size_t f=0;f<scope_->faces().size();++f)if(scope_->faces()[f].stars){const auto& stars=*scope_->faces()[f].stars;const auto& ref=stars.refinement();
        for(const auto& p:stars.points())if(p.domain==PointDomain::Interior&&(p.roles.active_germs||p.roles.active_zero_dimensional))for(auto row:ref.points()[p.point_index].inventory){charge_node();const auto& entry=ref.inventory().entries()[row];if(entry.disposition==RefinementDisposition::RequiredPoint){const auto id=find(original(entry));e_.reserve(RefinementCapacity::PointUses);result[id].points.push_back({f,p.point_index});}}
        for(std::size_t s=0;s<ref.sources().size();++s){const auto& source=ref.sources()[s];const auto& coverage=ref.coverage()[s];if(coverage.cuts.size()==std::numeric_limits<std::size_t>::max()||coverage.cuts.size()+1!=coverage.pieces.size())fail("MAXIMAL_SOURCE_CUTS","source cuts do not separate every complete piece","maximal original coverage");
            const AlgebraicPointSupport* cursor=&source.support().endpoints[0];std::optional<AlgebraicPointSupport> owned;
            for(std::size_t p=0;p<coverage.pieces.size();++p){charge_node();const auto& piece=coverage.pieces[p];const auto m=coverage.micros[p];PlanEndAddress a{f,m,JointArcEnd::Lower};auto gate=intersect_limits(limits(a),source.context()->limits);for(const auto& point:piece.endpoints()){charge_node();gate=intersect_limits(gate,joint_geometry(point).context->limits);}if(p)gate=intersect_limits(gate,joint_geometry(coverage.cuts[p-1]).context->limits);
                auto lo=point_in_chart_with_work(piece.endpoints()[piece.parameter_direction()>0?0:1],source.chart(),gate,e_),hi=point_in_chart_with_work(piece.endpoints()[piece.parameter_direction()>0?1:0],source.chart(),gate,e_);AlgebraicJointWorkspace kernel(e_.work(),gate);e_.reserve(RefinementCapacity::Proofs);
                if(e_.invoke([&]{return kernel.compare_points(*cursor,lo);})!=0||e_.invoke([&]{return kernel.compare_coordinates(lo,source.support().vertical?1:0,hi,source.support().vertical?1:0);})>=0)need(MaximalPlanState::NeedUseProof,"MAXIMAL_SOURCE_GAP_OVERLAP",f);
                if(p){auto cut=point_in_chart_with_work(coverage.cuts[p-1],source.chart(),gate,e_);if(e_.invoke([&]{return kernel.compare_points(cut,lo);})!=0)need(MaximalPlanState::NeedUseProof,"MAXIMAL_SOURCE_CUT_POINT",f);}
                for(std::size_t o=0;o<source.occurrences().size();++o){charge_node();if(claimed[f][s][p*source.occurrences().size()+o]!=1)need(MaximalPlanState::NeedUseProof,"MAXIMAL_SOURCE_OCCURRENCE_GAP",f);}
                owned=std::move(hi);cursor=&*owned;
            }
            PlanEndAddress last{f,coverage.micros.back(),JointArcEnd::Upper};auto gate=intersect_limits(limits(last),source.context()->limits);for(const auto& piece:coverage.pieces)for(const auto& endpoint:piece.endpoints()){charge_node();gate=intersect_limits(gate,joint_geometry(endpoint).context->limits);}AlgebraicJointWorkspace kernel(e_.work(),gate);e_.reserve(RefinementCapacity::Proofs);if(e_.invoke([&]{return kernel.compare_points(*cursor,source.support().endpoints[1]);})!=0)need(MaximalPlanState::NeedUseProof,"MAXIMAL_SOURCE_UPPER_GAP",f);
        }
    }
    // Every original walk/use/isolated address is retained in vector order.
    // Target claims above prove its complete source interval, even when one raw
    // walk spans multiple maximal curves. Legacy rows remain owned obligations.
    for(std::size_t id=0;id<result.size();++id){charge_node();auto& row=result[id];const auto& flag=flags[id];
        if(flag.target){if(row.claims.empty())need(MaximalPlanState::NeedUseProof,"MAXIMAL_ORIGINAL_CURVE_GAP");row.disposition=PlanOriginalDisposition::TargetCurve;}
        else if(flag.point){if(row.points.empty())need(MaximalPlanState::NeedUseProof,"MAXIMAL_ORIGINAL_POINT_GAP");row.disposition=PlanOriginalDisposition::TargetPoint;}
        else if(flag.legacy)row.disposition=PlanOriginalDisposition::LegacyTransfer;
        else if(flag.owner)row.disposition=PlanOriginalDisposition::OwnerContext;
        else{if(row.scope_rows.empty())need(MaximalPlanState::NeedUseProof,"MAXIMAL_ORIGINAL_SCOPE_GAP");row.disposition=PlanOriginalDisposition::ProvenOutside;}
        if(flag.legacy){if(flag.legacy_owned!=1)fail("MAXIMAL_LEGACY_COVERAGE","legacy obligation lacks a unique owned transfer","maximal original coverage");}
        e_.reserve(RefinementCapacity::Proofs);
    }
    return result;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
