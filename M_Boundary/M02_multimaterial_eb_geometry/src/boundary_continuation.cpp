// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_star_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
int parity(const FaceChart& c){return ((c.axes[0]+1)%3==c.axes[1]&&(c.axes[1]+1)%3==c.normal_axis)?1:-1;}
std::size_t end_index(JointArcEnd end){return end==JointArcEnd::Lower?0:1;}
struct TransportBuilder {
    const PointStarRef& star;const JointLimits& operation;RefinementExecution& execution;
    std::shared_ptr<UseTransportData> data;
    struct FanKey {std::size_t input,original,index;};std::vector<FanKey> keys;
    TransportBuilder(const PointStarRef& s,const JointLimits& l,RefinementExecution& e):star(s),operation(l),execution(e),data(std::make_shared<UseTransportData>(UseTransportData{s,{},{},{},{},true,UseContinuationState::NotApplicable,{}})){}
    void issue(const char* code,std::optional<std::size_t> id={}){execution.check();charge_record();data->complete=false;data->issues.push_back({code,id});}
    std::optional<std::size_t> fan(const RefinementUseOccurrence& occurrence,const FaceChart& physical_chart,const JointLimits& limits){
        for(const auto& key:keys){charge_node();if(key.input==occurrence.input&&key.original==occurrence.original)return key.index;}
        const auto& original=occurrence.owner;const auto* partition=original.algebraic_partition();if(!partition)fail("STAR_RAW_OWNER","missing actual original algebraic owner","use transport");
        auto point=point_in_chart_with_work(star.point(),physical_chart,limits,execution);
        // The original D chart is a parameter projection, not an assertion that
        // the entire raw D domain lies in the physical target plane.
        const auto& axes=partition->request().axes;
        if(axes!=physical_chart.axes){if(axes[0]!=physical_chart.axes[1]||axes[1]!=physical_chart.axes[0]){issue("STAR_RAW_PROJECTION_UNSUPPORTED");return {};}
            AlgebraicJointWorkspace kernel(execution.work(),limits);point=execution.invoke([&]{return kernel.swap_point(point);}).swapped;}
        auto result=selected_fan_worker(original,point,limits,execution);
        if(!result.fan){for(auto& value:result.issues){charge_record();data->issues.push_back(std::move(value));}data->complete=false;return {};}
        execution.reserve(RefinementCapacity::PointUses);execution.reserve(RefinementCapacity::Candidates);const auto index=data->fans.size();data->fans.push_back(std::move(*result.fan));keys.push_back({occurrence.input,occurrence.original,index});return index;
    }
    void ports(){const auto& ref=star.refinement();
        for(std::size_t germ_id=0;germ_id<star.germs().size();++germ_id){const auto& germ=star.germs()[germ_id];const auto& micro=ref.micros().at(germ.micro);
            for(const auto& backing:micro.backings()){execution.reserve(RefinementCapacity::Candidates);const auto& source=ref.sources().at(backing.source_ordinal);
                auto limits=intersect_limits(operation,source.context()->limits);limits=intersect_limits(limits,joint_geometry(star.point()).context->limits);
                auto q=point_in_chart_with_work(star.point(),backing.fragment.chart(),limits,execution);AlgebraicJointWorkspace kernel(execution.work(),limits);
                execution.reserve(RefinementCapacity::Candidates);if(execution.invoke([&]{return kernel.compare_points(q,backing.fragment.support().endpoints[end_index(germ.end)]);})!=0)fail("STAR_BACKING_END","backing end is not the actual geometric micro end","use transport");
                if(backing.parameter_direction!=backing.fragment.parameter_direction())fail("STAR_PARAMETER_DIRECTION","backing and fragment directions disagree","use transport");
                for(std::size_t occurrence_id=0;occurrence_id<source.occurrences().size();++occurrence_id){execution.reserve(RefinementCapacity::Candidates);const auto& occurrence=source.occurrences()[occurrence_id];
                    if(occurrence.isolated)fail("STAR_ARC_OCCURRENCE","arc backing contains an isolated occurrence","use transport");
                    auto index=fan(occurrence,source.chart(),limits);if(!index)continue;const auto& raw=data->fans[*index];
                    const int g=germ.end==JointArcEnd::Lower?1:-1,p=backing.parameter_direction,w=occurrence.direction,direction=p*g,q_use=w*direction;
                    std::optional<std::size_t> branch,raw_occurrence;
                    for(std::size_t j=0;j<raw.branches().size();++j){execution.reserve(RefinementCapacity::Candidates);if(raw.branches()[j].arc==source.stratum()&&raw.branches()[j].direction==direction){if(branch)fail("STAR_RAW_BRANCH","ambiguous original endpoint occurrence","use transport");branch=j;}}
                    for(std::size_t j=0;j<raw.occurrences().size();++j){execution.reserve(RefinementCapacity::Candidates);const auto& use=raw.occurrences()[j];if(!use.isolated&&use.ancestor==occurrence.ancestor&&use.walk==occurrence.walk&&use.use==occurrence.use){if(raw_occurrence)fail("STAR_RAW_OCCURRENCE","ambiguous original use address","use transport");raw_occurrence=j;}}
                    if(!branch||!raw_occurrence){issue("STAR_TARGET_MAPPING_UNPROVED",backing.source_ordinal);continue;}
                    const auto& use=raw.occurrences()[*raw_occurrence];const auto sector=q_use==1?*branch:(*branch+raw.branches().size()-1)%raw.branches().size();const auto& selected=raw.sectors().at(sector);
                    if(use.stratum!=source.stratum()||use.direction!=w||!selected.selected||selected.face!=use.source_face||!selected.fan){issue("STAR_TARGET_SECTOR_UNPROVED",backing.source_ordinal);continue;}
                    execution.reserve(RefinementCapacity::Uses);data->ports.push_back({germ_id,backing.source_ordinal,occurrence_id,*index,*branch,*raw_occurrence,sector,*selected.fan,w,p,g,q_use,parity(source.chart()),source.embedding_direction(),source.kind()==RefinementSourceKind::InteriorBacking});
                }
            }
        }
        for(std::size_t i=0;i<star.germs().size();++i)if(star.germs()[i].active){
            std::size_t count=0;for(const auto& port:data->ports){execution.reserve(RefinementCapacity::Candidates);count+=port.germ==i&&!port.auxiliary;}
            if(!count)issue("STAR_ACTIVE_USE_END_UNPROVED",i);
        }
    }
    void coverage(){const auto& ref=star.refinement();
        // Reverse coverage is independent of the backing enumeration above.
        // Every actual source-piece endpoint at this point requires every use.
        for(std::size_t source_id=0;source_id<ref.coverage().size();++source_id){const auto& coverage=ref.coverage()[source_id];if(coverage.pieces.size()!=coverage.micros.size())fail("STAR_SOURCE_COVERAGE","source coverage arrays differ","use transport");
            for(std::size_t piece=0;piece<coverage.pieces.size();++piece){const auto& fragment=coverage.pieces[piece];auto limits=intersect_limits(operation,fragment.source().context()->limits);auto q=point_in_chart_with_work(star.point(),fragment.chart(),limits,execution);AlgebraicJointWorkspace kernel(execution.work(),limits);
                for(std::size_t end=0;end<2;++end){execution.reserve(RefinementCapacity::Candidates);if(execution.invoke([&]{return kernel.compare_points(q,fragment.support().endpoints[end]);})!=0)continue;
                    for(std::size_t occurrence=0;occurrence<coverage.source.occurrences().size();++occurrence){std::size_t count=0;
                        for(const auto& port:data->ports){execution.reserve(RefinementCapacity::Candidates);const auto& germ=star.germs()[port.germ];if(port.source==source_id&&port.occurrence==occurrence&&germ.micro==coverage.micros[piece]&&end_index(germ.end)==end)++count;}
                        if(count!=1)issue("STAR_REVERSE_COVERAGE_UNPROVED",source_id);}
                }
            }
        }
    }
    void inventory(){const auto& ref=star.refinement();const auto rows=ref.inventory().entries().size();
        const auto& origins=ref.points().at(star.point_index()).inventory;
        bool membership_ready=false;std::vector<bool> members;
        auto isolated_member=[&](std::size_t row){
            if(!membership_ready){bool has_isolated=false;
                for(auto origin:origins){charge_node();if(origin>=rows)fail("STAR_INVENTORY_ID","point origin has an invalid inventory index","use transport");has_isolated|=ref.inventory().entries()[origin].kind==RefinementInventoryKind::IsolatedUse;}
                // No isolated obligation at this point: keep an empty index.
                if(has_isolated){execution.reserve(RefinementCapacity::Candidates,rows);for(std::size_t i=0;i<rows;++i)charge_node();members.assign(rows,false);
                    for(auto origin:origins){charge_node();members[origin]=true;}}
                membership_ready=true;
            }
            charge_node();return !members.empty()&&members[row];
        };
        for(std::size_t row=0;row<rows;++row){charge_node();const auto& entry=ref.inventory().entries()[row];if(entry.kind!=RefinementInventoryKind::WalkUse&&entry.kind!=RefinementInventoryKind::IsolatedUse)continue;
            execution.reserve(RefinementCapacity::Uses);SourceOccurrenceAudit audit{row,{},"NonincidentOriginalUse"};
            for(std::size_t i=0;i<data->ports.size();++i){execution.reserve(RefinementCapacity::Candidates);const auto& port=data->ports[i];const auto& occurrence=ref.sources()[port.source].occurrences()[port.occurrence];
                if(entry.input==occurrence.input&&entry.original==occurrence.original&&entry.ancestor==occurrence.ancestor&&entry.walk==occurrence.walk&&entry.use==occurrence.use){const char* role=port.auxiliary?"TargetInteriorBacking":"TargetBoundaryEnd";
                    if(!audit.ports.empty()&&audit.disposition!=role)fail("STAR_INVENTORY_ROLE","one original occurrence has contradictory target roles","use transport");
                    execution.reserve(RefinementCapacity::Uses);audit.ports.push_back({star.point_index(),i});audit.disposition=role;}}
            if(entry.kind==RefinementInventoryKind::IsolatedUse&&isolated_member(row)){
                if(!entry.original||!entry.ancestor||!entry.use)fail("STAR_ISOLATED_ADDRESS","isolated use lacks actual original address","use transport");
                const auto& original=ref.inventory().inputs()[entry.input].original_boundaries().at(*entry.original);
                const auto& occurrence=original.ancestors().at(*entry.ancestor).isolated_points.at(*entry.use);const auto view=joint_geometry(star.point());RefinementUseOccurrence address{entry.input,*entry.original,*entry.ancestor,0,*entry.use,original,0,true};
                if(!audit.ports.empty())fail("STAR_INVENTORY_ROLE","isolated occurrence also has target curve ports","use transport");
                (void)fan(address,*view.chart,intersect_limits(operation,view.context->limits));audit.disposition=occurrence.role==OriginalUseRole::InteriorBacking?"AuxiliaryIsolated":"ActiveZeroDimensional";
            }
            data->audit.push_back(std::move(audit));
        }
    }
    void pairing(){if(star.active_germs()!=2)return;data->continuation=UseContinuationState::Unresolved;if(!data->complete)return;
        auto paired=pair_target_ports_with_work(data->ports,execution);
        data->continuation=paired.state;data->pairs=std::move(paired.pairs);
        for(auto& issue:paired.issues){charge_record();data->issues.push_back(std::move(issue));}
    }
};
}
TargetPortPairing pair_target_ports_with_work(const std::vector<UseEndOccurrence>& ports,RefinementExecution& execution){
    execution.check();TargetPortPairing result;
    execution.reserve(RefinementCapacity::Candidates,ports.size());std::vector<bool> paired(ports.size(),false);
    for(std::size_t i=0;i<ports.size();++i){const auto& a=ports[i];if(paired[i])continue;
        if((a.w!=1&&a.w!=-1)||(a.p!=1&&a.p!=-1)||(a.g!=1&&a.g!=-1)||a.outgoing!=a.w*a.p*a.g)
            fail("STAR_PORT_DIRECTION","target port directions are inconsistent","use pairing");
        std::optional<std::size_t> partner;
        for(std::size_t j=i+1;j<ports.size();++j){execution.reserve(RefinementCapacity::Candidates);const auto& b=ports[j];if(paired[j]||a.germ==b.germ)continue;
            if(a.raw_fan==b.raw_fan&&a.fan==b.fan&&a.auxiliary==b.auxiliary&&a.outgoing==-b.outgoing&&a.embedding_direction==b.embedding_direction){partner=j;break;}}
        if(!partner){charge_record();result.issues.push_back({"STAR_USE_CONTINUATION_UNPROVED",i});return result;}
        const auto& b=ports[*partner];if((b.w!=1&&b.w!=-1)||(b.p!=1&&b.p!=-1)||(b.g!=1&&b.g!=-1)||b.outgoing!=b.w*b.p*b.g)
            fail("STAR_PORT_DIRECTION","target port directions are inconsistent","use pairing");
        execution.reserve(RefinementCapacity::Uses,2);execution.reserve(RefinementCapacity::Proofs);result.pairs.push_back({i,*partner});paired[i]=paired[*partner]=true;
    }
    // Every input target occurrence, including actual InteriorBacking ports,
    // is consumed once. The selected raw fan proves the allowed local side.
    for(bool value:paired){charge_node();if(!value)fail("STAR_USE_BIJECTION","target port escaped the complete pairing","use pairing");}
    execution.reserve(RefinementCapacity::Proofs);result.state=UseContinuationState::Certified;return result;
}
UseTransportProofRef transport_star_uses(const PointStarRef& star,const JointLimits& operation,RefinementExecution& execution){execution.check();charge_record();TransportBuilder builder(star,operation,execution);builder.ports();builder.coverage();builder.inventory();builder.pairing();execution.reserve(RefinementCapacity::Proofs);return StarsAccess::transport(std::move(builder.data));}
void decide_star(PointStarAnalysis& analysis,const JointLimits& limits,RefinementExecution& execution){const auto& star=*analysis.geometry;
    if(analysis.roles.active_zero_dimensional||star.active_germs()>2){analysis.decision=JunctionDecision::Mandatory;return;}
    if(!star.active_germs())return;
    analysis.decision=JunctionDecision::Unresolved;
    if(star.active_germs()!=2){charge_record();analysis.issues.push_back({"STAR_TERMINATION_UNPROVED",{}});return;}
    if(!analysis.transport||!analysis.transport->complete()||analysis.transport->continuation_state()!=UseContinuationState::Certified)return;
    std::array<std::size_t,2> germs{};std::size_t count=0;for(std::size_t i=0;i<star.germs().size();++i)if(star.germs()[i].active)germs[count++]=i;
    const auto& a=star.germs()[germs[0]];const auto& b=star.germs()[germs[1]];const auto& ref=star.refinement();auto gate=intersect_limits(limits,ref.atlas().context()->limits);gate=intersect_limits(gate,joint_geometry(star.point()).context->limits);
    for(const auto* germ:{&a,&b})for(const auto& backing:ref.micros()[germ->micro].backings()){charge_node();gate=intersect_limits(gate,backing.fragment.source().context()->limits);}
    auto point=point_in_chart_with_work(star.point(),ref.atlas().chart(),gate,execution);AlgebraicJointWorkspace kernel(execution.work(),gate);execution.reserve(RefinementCapacity::Candidates);execution.reserve(RefinementCapacity::Proofs);
    auto proof=execution.invoke([&]{return kernel.certify_common_regular_carrier(ref.micros()[a.micro].atlas_fragment().support(),a.end,ref.micros()[b.micro].atlas_fragment().support(),b.end,point);});
    if(proof.state!=JointRegularityState::ProvenRegular){charge_record();analysis.issues.push_back({"STAR_REGULARITY_UNPROVED",{}});return;}
    execution.reserve(RefinementCapacity::Proofs);charge_record();analysis.seam=StarsAccess::seam(std::make_shared<SeamData>(SeamData{star,*analysis.transport,std::move(proof),germs}));analysis.decision=JunctionDecision::CertifiedSeam;
}
#define GET(C,R,M) R C::M()const noexcept{return data_->M;}
GET(UseTransportProofRef,const PointStarRef&,star)
const std::vector<RawSelectedFanRef>& UseTransportProofRef::raw_fans()const noexcept{return data_->fans;}
GET(UseTransportProofRef,const std::vector<UseEndOccurrence>&,ports)
GET(UseTransportProofRef,const std::vector<UsePair>&,pairs)
GET(UseTransportProofRef,const std::vector<SourceOccurrenceAudit>&,audit)
GET(UseTransportProofRef,bool,complete)
UseContinuationState UseTransportProofRef::continuation_state()const noexcept{return data_->continuation;}
GET(UseTransportProofRef,const std::vector<StarIssue>&,issues)
GET(SeamCertificateRef,const PointStarRef&,star)
GET(SeamCertificateRef,const UseTransportProofRef&,transport)
GET(SeamCertificateRef,const JointRegularityProof&,regularity)
const std::array<std::size_t,2>& SeamCertificateRef::germs()const noexcept{return data_->germs;}
#undef GET
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
