// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_maximal_detail.hpp"
#include "boundary_handoff_detail.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
namespace {
constexpr auto absent=std::numeric_limits<std::size_t>::max();
std::size_t slot(JointArcEnd end){if(end!=JointArcEnd::Lower&&end!=JointArcEnd::Upper)fail("MAXIMAL_END","invalid end occurrence","maximal graph");return end==JointArcEnd::Lower?0:1;}
PlanEndAddress end_address(std::size_t face,std::size_t index){return {face,index/2,index%2?JointArcEnd::Upper:JointArcEnd::Lower};}
int parity(const FaceChart& c){return ((c.axes[0]+1)%3==c.axes[1]&&(c.axes[1]+1)%3==c.normal_axis)?1:-1;}
}
const JointPointRef& MaximalBuilder::point(const PlanEndAddress& a)const{return scope_->faces().at(a.face).stars->refinement().micros().at(a.micro).atlas_fragment().endpoints()[slot(a.end)];}
const PointStarAnalysis& MaximalBuilder::analysis(const PlanEndAddress& a)const{const auto& row=face_work_.at(a.face).ends.at(2*a.micro+slot(a.end));if(!row.point)fail("MAXIMAL_END","end has no actual point class","maximal graph");return scope_->faces().at(a.face).stars->points().at(*row.point);}
const UseTransportProofRef& MaximalBuilder::transport(const PlanEndAddress& a)const{const auto& p=analysis(a);if(!p.transport)fail("MAXIMAL_USE_END","missing actual point transport","maximal graph");return *p.transport;}
JointLimits MaximalBuilder::limits(const PlanEndAddress& a,const PlanEndAddress* b)const{
    auto result=operation_;
    auto include=[&](const PlanEndAddress& q){const auto& ref=scope_->faces().at(q.face).stars->refinement();const auto& micro=ref.micros().at(q.micro);result=intersect_limits(result,ref.atlas().context()->limits);
        auto fragment=[&](const QualifiedArcFragmentRef& f){result=intersect_limits(result,f.source().context()->limits);for(const auto& p:f.endpoints()){charge_node();result=intersect_limits(result,joint_geometry(p).context->limits);}};
        if(q.face<face_work_.size()&&2*q.micro+1<face_work_[q.face].ends.size())for(std::size_t end=0;end<2;++end){charge_node();const auto id=face_work_[q.face].ends[2*q.micro+end].point;if(id)result=intersect_limits(result,joint_geometry(ref.points()[*id].point).context->limits);}
        fragment(micro.atlas_fragment());for(const auto& backing:micro.backings()){charge_node();fragment(backing.fragment);}};
    include(a);if(b)include(*b);return result;
}
int MaximalBuilder::compare_ends(const PlanEndAddress&a,const PlanEndAddress&b){
    if(a.face!=b.face)fail("MAXIMAL_COMPARE_FACE","geometric endpoint comparison requires the same actual face","maximal graph");
    const auto gate=limits(a,&b);const auto& chart=scope_->faces()[a.face].stars->refinement().atlas().chart();auto p=point_in_chart_with_work(point(a),chart,gate,e_),q=point_in_chart_with_work(point(b),chart,gate,e_);AlgebraicJointWorkspace kernel(e_.work(),gate);
    charge_node();e_.reserve(RefinementCapacity::Candidates);return e_.invoke([&]{return kernel.compare_points(p,q);});
}
int MaximalBuilder::preferred_germ(const PlanEndAddress&a,const PlanEndAddress&b){
    if(compare_ends(a,b)!=0)fail("MAXIMAL_GERM_POINT","germ ordering requires the complete same point","maximal graph");
    const auto& ref=scope_->faces()[a.face].stars->refinement();const auto& x=ref.micros()[a.micro].atlas_fragment().support();const auto& y=ref.micros()[b.micro].atlas_fragment().support();
    if(x.vertical||y.vertical)need(MaximalPlanState::NeedGermOrder,"MAXIMAL_GERM_VERTICAL",a.face);
    if(a.end!=b.end)return a.end==JointArcEnd::Lower?-1:1; // Right before Left; not angular order.
    const auto gate=limits(a,&b);auto p=point_in_chart_with_work(point(a),ref.atlas().chart(),gate,e_);AlgebraicJointWorkspace kernel(e_.work(),gate);
    charge_node();e_.reserve(RefinementCapacity::Candidates);const int order=e_.invoke([&]{return kernel.compare_same_side_germs(x,a.end,y,b.end,p,a.end==JointArcEnd::Lower?JointGermSide::Right:JointGermSide::Left);});
    if(!order)need(MaximalPlanState::NeedGermOrder,"MAXIMAL_GERM_EQUAL_UNPROVED",a.face);
    return -order; // Higher v is preferred.
}
void MaximalBuilder::validate_face(std::size_t face){
    const auto& stars=*scope_->faces()[face].stars;const auto& ref=stars.refinement();const auto& inventory=ref.inventory().entries();auto& work=face_work_[face];
    if(ref.micros().size()>absent/2)fail("MAXIMAL_END_BUDGET","end index size overflows","maximal graph");
    e_.reserve(RefinementCapacity::Candidates,2*ref.micros().size());work.ends.resize(2*ref.micros().size());
    if(stars.points().size()!=ref.points().size())fail("MAXIMAL_POINT_COVERAGE","P2b omitted a point class","maximal graph");
    e_.reserve(RefinementCapacity::Candidates,stars.points().size());std::vector<bool> point_seen(stars.points().size(),false);
    e_.reserve(RefinementCapacity::Candidates,stars.points().size());std::vector<std::vector<std::size_t>> port_rows(stars.points().size());
    for(const auto& p:stars.points()){charge_node();if(p.point_index>=point_seen.size()||point_seen[p.point_index]||&p.refinement.points()!=&ref.points())fail("MAXIMAL_POINT_OWNER","invalid, duplicate or foreign point analysis","maximal graph");point_seen[p.point_index]=true;
        if(p.domain==PointDomain::BoundaryHandoff){
            if(!p.roles.active_germs&&!p.roles.active_zero_dimensional)continue;
            if(!handoff_||!p.handoff||!p.handoff->get().semantic_stop||!p.geometry||
                &p.handoff->get().star.germs()!=&p.geometry->germs())
                need(MaximalPlanState::NeedBoundaryResolution,"MAXIMAL_ACTIVE_BOUNDARY_HANDOFF",face,p.point_index);
        }
        if(!p.location||!p.geometry)need(MaximalPlanState::NeedUseProof,"MAXIMAL_POINT_GEOMETRY",face,p.point_index);
        if(&p.geometry->refinement().points()!=&ref.points()||p.geometry->point_index()!=p.point_index)fail("MAXIMAL_POINT_OWNER","geometric star has a different owner","maximal graph");
        if(!p.transport||!p.transport->complete())need(MaximalPlanState::NeedUseProof,"MAXIMAL_POINT_TRANSPORT",face,p.point_index);
        const auto& t=*p.transport;if(&t.star().germs()!=&p.geometry->germs())fail("MAXIMAL_POINT_OWNER","transport belongs to another actual star","maximal graph");
        bool required_point=false,actual_zero=false;
        for(auto row:ref.points()[p.point_index].inventory){charge_node();const auto& entry=inventory.at(row);required_point|=entry.disposition==RefinementDisposition::RequiredPoint;
            if(entry.kind==RefinementInventoryKind::IsolatedUse&&entry.disposition==RefinementDisposition::RequiredPoint){const auto& original=inputs_.at(entry.input).original_boundaries().at(*entry.original);const auto& use=original.ancestors().at(*entry.ancestor).isolated_points.at(*entry.use);actual_zero|=use.role==OriginalUseRole::BoundaryAtom&&use.atom&&use.atom->dimension()==0;}}
        if(actual_zero!=p.roles.active_zero_dimensional)fail("MAXIMAL_ZERO_ROLE","independent zero-dimensional role differs from original occurrence","maximal graph");
        std::size_t active=0;
        for(std::size_t g=0;g<p.geometry->germs().size();++g){charge_node();const auto& germ=p.geometry->germs()[g];if(germ.micro>=ref.micros().size()||germ.active!=ref.micros()[germ.micro].active())fail("MAXIMAL_GERM","invalid actual germ","maximal graph");if(!germ.active)continue;++active;
            const auto index=2*germ.micro+slot(germ.end);if(work.ends[index].point)fail("MAXIMAL_END_COVERAGE","active endpoint occurs in more than one star","maximal graph");
            PlanEndAddress address{face,germ.micro,germ.end};auto gate=intersect_limits(limits(address),joint_geometry(ref.points()[p.point_index].point).context->limits);auto q=point_in_chart_with_work(ref.points()[p.point_index].point,ref.atlas().chart(),gate,e_);AlgebraicJointWorkspace kernel(e_.work(),gate);
            charge_node();e_.reserve(RefinementCapacity::Candidates);if(e_.invoke([&]{return kernel.compare_points(q,ref.micros()[germ.micro].atlas_fragment().support().endpoints[slot(germ.end)]);})!=0)fail("MAXIMAL_GERM_POINT","star point is not the complete actual micro endpoint","maximal graph");work.ends[index].point=p.point_index;work.ends[index].germ=g;
        }
        if(active!=p.geometry->active_germs()||bool(active)!=p.roles.active_germs)fail("MAXIMAL_GERM_ROLE","active germ inventory differs","maximal graph");
        if(required_point&&!active&&!actual_zero)need(MaximalPlanState::NeedUseProof,"MAXIMAL_REQUIRED_POINT_ROLE",face,p.point_index);
        if(active||actual_zero){if(!p.decision||*p.decision==JunctionDecision::Unresolved)need(MaximalPlanState::NeedUseProof,"MAXIMAL_POINT_DECISION",face,p.point_index);}
        const auto& ports=t.ports();e_.reserve(RefinementCapacity::Candidates,ports.size());port_rows[p.point_index].assign(ports.size(),absent);
        // Verify both directions of every actual germ/backing/occurrence port.
        for(std::size_t i=0;i<ports.size();++i){charge_node();const auto& port=ports[i];if(port.germ>=p.geometry->germs().size()||port.source>=ref.sources().size())fail("MAXIMAL_PORT","invalid target port address","maximal graph");const auto& germ=p.geometry->germs()[port.germ];const auto& source=ref.sources()[port.source];const auto& occ=source.occurrences().at(port.occurrence);
            std::size_t count=0;for(const auto& b:ref.micros()[germ.micro].backings()){charge_node();e_.reserve(RefinementCapacity::Candidates);count+=b.source_ordinal==port.source&&b.parameter_direction==port.p;}
            if(count!=1||occ.isolated||port.w!=occ.direction||port.g!=(germ.end==JointArcEnd::Lower?1:-1)||port.outgoing!=port.w*port.p*port.g||port.auxiliary!=(source.kind()==RefinementSourceKind::InteriorBacking)||port.embedding_direction!=source.embedding_direction()||port.chart_parity!=parity(source.chart()))fail("MAXIMAL_PORT","target port differs from its actual occurrence","maximal graph");
            const auto& fan=t.raw_fans().at(port.raw_fan);if(!fan.original()||&fan.original()->ancestors()!=&occ.owner.ancestors())fail("MAXIMAL_PORT_OWNER","raw selected fan is not the original occurrence owner","maximal graph");
        }
        for(std::size_t g=0;g<p.geometry->germs().size();++g)for(const auto& b:ref.micros()[p.geometry->germs()[g].micro].backings())for(std::size_t o=0;o<ref.sources()[b.source_ordinal].occurrences().size();++o){std::size_t found=0;for(const auto& port:ports){charge_node();e_.reserve(RefinementCapacity::Candidates);found+=port.germ==g&&port.source==b.source_ordinal&&port.occurrence==o;}if(found!=1)need(MaximalPlanState::NeedUseProof,"MAXIMAL_PORT_COVERAGE",face,p.point_index);}
        e_.reserve(RefinementCapacity::Candidates,inventory.size());std::vector<bool> local_rows(inventory.size(),false);
        for(const auto& audit:t.audit()){charge_node();if(audit.inventory>=inventory.size()||local_rows[audit.inventory])fail("MAXIMAL_AUDIT","duplicate or invalid local original row","maximal graph");local_rows[audit.inventory]=true;const auto& row=inventory[audit.inventory];
            for(const auto& address:audit.ports){charge_node();if(address.point!=p.point_index||address.port>=ports.size()||port_rows[p.point_index][address.port]!=absent)fail("MAXIMAL_AUDIT","invalid or duplicate local port claim","maximal graph");const auto& port=ports[address.port];const auto& occ=ref.sources()[port.source].occurrences()[port.occurrence];
                if(row.kind!=RefinementInventoryKind::WalkUse||row.input!=occ.input||row.original!=occ.original||row.ancestor!=occ.ancestor||row.walk!=occ.walk||row.use!=occ.use||audit.disposition!=(port.auxiliary?"TargetInteriorBacking":"TargetBoundaryEnd"))fail("MAXIMAL_AUDIT","local port is associated to the wrong original occurrence","maximal graph");
                port_rows[p.point_index][address.port]=audit.inventory;}
        }
        for(std::size_t row=0;row<inventory.size();++row){charge_node();if((inventory[row].kind==RefinementInventoryKind::WalkUse||inventory[row].kind==RefinementInventoryKind::IsolatedUse)&&!local_rows[row])need(MaximalPlanState::NeedUseProof,"MAXIMAL_LOCAL_AUDIT_COVERAGE",face,p.point_index);}
        for(auto row:port_rows[p.point_index]){charge_node();if(row==absent)need(MaximalPlanState::NeedUseProof,"MAXIMAL_LOCAL_PORT_COVERAGE",face,p.point_index);}
        if(actual_zero){e_.reserve(RefinementCapacity::PointUses);zero_.push_back({face,p.point_index});}
        if(!active)continue;
        if(p.decision==JunctionDecision::Mandatory){for(const auto& germ:p.geometry->germs())if(germ.active){charge_node();work.ends[2*germ.micro+slot(germ.end)].stop=true;}continue;}
        if(!p.seam||active!=2||p.transport->continuation_state()!=UseContinuationState::Certified||p.seam->regularity().state!=JointRegularityState::ProvenRegular)need(MaximalPlanState::NeedUseProof,"MAXIMAL_SEAM_PROOF",face,p.point_index);
        if(&p.seam->star().germs()!=&p.geometry->germs()||&p.seam->transport().ports()!=&ports)fail("MAXIMAL_SEAM_OWNER","seam has foreign geometry/transport","maximal graph");
        const auto selected=p.seam->germs();
        if(selected[0]==selected[1]||selected[0]>=p.geometry->germs().size()||selected[1]>=p.geometry->germs().size()||!p.geometry->germs()[selected[0]].active||!p.geometry->germs()[selected[1]].active)fail("MAXIMAL_SEAM_GERMS","seam does not select its two actual active germs","maximal graph");
        if(!selected_fiber_with_work(ports,t.pairs(),selected,e_))need(MaximalPlanState::NeedSelectedFiberClosure,"MAXIMAL_SELECTED_FIBER",face,p.point_index);
        const auto& a=p.geometry->germs()[selected[0]];const auto& b=p.geometry->germs()[selected[1]];const auto x=2*a.micro+slot(a.end),y=2*b.micro+slot(b.end);work.ends[x].partner=y;work.ends[y].partner=x;
    }
    if(stars.inventory().size()!=inventory.size())need(MaximalPlanState::NeedUseProof,"MAXIMAL_GLOBAL_AUDIT_COVERAGE",face);
    e_.reserve(RefinementCapacity::Candidates,inventory.size());std::vector<bool> global_rows(inventory.size(),false);
    for(const auto& audit:stars.inventory()){charge_node();if(audit.inventory>=inventory.size()||global_rows[audit.inventory])fail("MAXIMAL_AUDIT","invalid/duplicate global row","maximal graph");global_rows[audit.inventory]=true;
        for(const auto& a:audit.ports){charge_node();if(a.point>=port_rows.size()||a.port>=port_rows[a.point].size()||port_rows[a.point][a.port]!=audit.inventory)need(MaximalPlanState::NeedUseProof,"MAXIMAL_GLOBAL_PORT_COVERAGE",face);port_rows[a.point][a.port]=absent;}}
    for(const auto& row:port_rows)for(auto value:row){charge_node();if(value!=absent)need(MaximalPlanState::NeedUseProof,"MAXIMAL_GLOBAL_PORT_COVERAGE",face);}
    for(std::size_t m=0;m<ref.micros().size();++m)if(ref.micros()[m].active())for(int end=0;end<2;++end){charge_node();if(!work.ends[2*m+end].point||(!work.ends[2*m+end].stop&&!work.ends[2*m+end].partner))need(MaximalPlanState::NeedUseProof,"MAXIMAL_END_COVERAGE",face);}
    e_.reserve(RefinementCapacity::Candidates,ref.micros().size());work.coverage_piece.resize(ref.micros().size());
    for(std::size_t m=0;m<ref.micros().size();++m){charge_node();e_.reserve(RefinementCapacity::Candidates,ref.micros()[m].backings().size());work.coverage_piece[m].assign(ref.micros()[m].backings().size(),absent);}
    if(ref.coverage().size()!=ref.sources().size())fail("MAXIMAL_SOURCE_COVERAGE","source and coverage sizes differ","maximal graph");
    for(std::size_t s=0;s<ref.coverage().size();++s){const auto& coverage=ref.coverage()[s];if(&RefinementAccess::get(coverage.source)!=&RefinementAccess::get(ref.sources()[s])||coverage.pieces.size()!=coverage.micros.size()||coverage.pieces.empty())fail("MAXIMAL_SOURCE_COVERAGE","invalid complete original source coverage","maximal graph");
        for(std::size_t p=0;p<coverage.pieces.size();++p){charge_node();auto m=coverage.micros[p];if(m>=ref.micros().size())fail("MAXIMAL_SOURCE_COVERAGE","coverage points outside actual micro table","maximal graph");std::size_t count=0;
            for(std::size_t b=0;b<ref.micros()[m].backings().size();++b){charge_node();e_.reserve(RefinementCapacity::Candidates);const auto& backing=ref.micros()[m].backings()[b];if(backing.source_ordinal==s&&&RefinementAccess::get(backing.fragment)==&RefinementAccess::get(coverage.pieces[p])){if(work.coverage_piece[m][b]!=absent)fail("MAXIMAL_SOURCE_COVERAGE","duplicate source-piece claim","maximal graph");work.coverage_piece[m][b]=p;++count;}}
            if(count!=1)fail("MAXIMAL_SOURCE_COVERAGE","source piece has no unique actual backing","maximal graph");}}
    for(const auto& row:work.coverage_piece)for(auto value:row){charge_node();if(value==absent)fail("MAXIMAL_SOURCE_COVERAGE","backing omitted by reverse source coverage","maximal graph");}
}
void MaximalBuilder::build_paths(std::size_t face){
    const auto& ref=scope_->faces()[face].stars->refinement();auto& ends=face_work_[face].ends;e_.reserve(RefinementCapacity::Candidates,ref.micros().size());std::vector<bool> visited(ref.micros().size(),false);
    auto walk=[&](std::size_t start,bool closed){
        e_.reserve(RefinementCapacity::Charts);e_.reserve(RefinementCapacity::PointUses);charge_record();auto path=std::make_shared<MaximalPathData>(MaximalPathData{*scope_,closed?MaximalCurveTopology::Closed:MaximalCurveTopology::Open,point(end_address(face,start)),end_address(face,start),{}, {}});auto enter=start;std::size_t finish=absent;
        for(;;){charge_node();const auto micro=enter/2;if(micro>=ref.micros().size()||!ref.micros()[micro].active()||visited[micro])need(MaximalPlanState::NeedUseProof,"MAXIMAL_GEOMETRIC_WALK",face);visited[micro]=true;
            const auto address=end_address(face,enter);e_.check();auto query=e_.require(make_fragment_query_with_work(ref.micros()[micro].atlas_fragment(),ref.atlas(),limits(address),e_.work()));e_.reserve(RefinementCapacity::Charts,2);path->visits.push_back({face,micro,enter%2?-1:1,ref.micros()[micro].atlas_fragment(),std::move(query)});
            finish=enter^1;if(ends[finish].stop){if(closed)need(MaximalPlanState::NeedUseProof,"MAXIMAL_CLOSED_STOP",face);break;}
            if(!ends[finish].partner)need(MaximalPlanState::NeedUseProof,"MAXIMAL_WALK_PARTNER",face);
            enter=*ends[finish].partner;if(enter==start){if(!closed)need(MaximalPlanState::NeedUseProof,"MAXIMAL_OPEN_RETURN",face);break;}
        }
        if(!closed){e_.reserve(RefinementCapacity::PointUses,2);path->ends=std::array<PlanStopOccurrence,2>{{{end_address(face,start),*ends[start].point,path->visits.front().query.endpoints()[start%2]},{end_address(face,finish),*ends[finish].point,path->visits.back().query.endpoints()[finish%2]}}};}
        canonicalize(*path);charge_node();e_.reserve(RefinementCapacity::Candidates);paths_.push_back(std::move(path));
    };
    for(std::size_t end=0;end<ends.size();++end){charge_node();if(ends[end].stop&&!visited[end/2])walk(end,false);}
    for(std::size_t m=0;m<ref.micros().size();++m){charge_node();if(ref.micros()[m].active()&&!visited[m])walk(2*m,true);}
}
void MaximalBuilder::canonicalize(MaximalPathData& path){
    auto entry=[](const PlanVisit& v){return PlanEndAddress{v.face,v.micro,v.direction>0?JointArcEnd::Lower:JointArcEnd::Upper};};
    auto exit=[](const PlanVisit& v){return PlanEndAddress{v.face,v.micro,v.direction>0?JointArcEnd::Upper:JointArcEnd::Lower};};
    auto reverse=[&]{for(auto& visit:path.visits){charge_node();visit.direction=-visit.direction;}e_.reserve(RefinementCapacity::Candidates,path.visits.size());for(std::size_t i=0;i<path.visits.size();++i)charge_node();std::reverse(path.visits.begin(),path.visits.end());};
    PlanEndAddress start=entry(path.visits.front());
    if(path.topology==MaximalCurveTopology::Open){auto finish=exit(path.visits.back());auto order=compare_ends(start,finish);if(order>0||(!order&&preferred_germ(finish,start)<0)){reverse();std::swap((*path.ends)[0],(*path.ends)[1]);}start=entry(path.visits.front());}
    else{
        auto minimum=start;
        for(const auto& visit:path.visits){charge_node();auto a=entry(visit),b=exit(visit);if(compare_ends(a,minimum)<0)minimum=a;if(compare_ends(b,minimum)<0)minimum=b;}
        std::optional<PlanEndAddress> first,second;
        for(const auto& visit:path.visits)for(auto address:{entry(visit),exit(visit)}){charge_node();if(compare_ends(address,minimum)==0){if(!first)first=address;else if(!second)second=address;else need(MaximalPlanState::NeedGermOrder,"MAXIMAL_ANCHOR_MULTIPLE",address.face);}}
        if(!first||!second)need(MaximalPlanState::NeedGermOrder,"MAXIMAL_ANCHOR_ENDS",minimum.face);
        const auto& ref=scope_->faces()[minimum.face].stars->refinement();if(first->end!=JointArcEnd::Lower||second->end!=JointArcEnd::Lower||ref.micros()[first->micro].atlas_fragment().support().vertical||ref.micros()[second->micro].atlas_fragment().support().vertical)need(MaximalPlanState::NeedGermOrder,"MAXIMAL_CLOSED_ANCHOR_CONFIGURATION",minimum.face);
        start=preferred_germ(*first,*second)<0?*first:*second;
        auto match=[&](const PlanEndAddress&a){return a.micro==start.micro&&a.end==start.end;};bool is_entry=false;for(const auto& visit:path.visits){charge_node();is_entry|=match(entry(visit));}if(!is_entry)reverse();std::size_t index=0;while(index<path.visits.size()&&!match(entry(path.visits[index]))){charge_node();++index;}if(index==path.visits.size())fail("MAXIMAL_ANCHOR","selected anchor germ absent from path","maximal graph");e_.reserve(RefinementCapacity::Candidates,path.visits.size());for(std::size_t i=0;i<path.visits.size();++i)charge_node();std::rotate(path.visits.begin(),path.visits.begin()+index,path.visits.end());
    }
    e_.reserve(RefinementCapacity::PointUses);path.start=start;path.anchor=path.visits.front().query.endpoints()[slot(start.end)];
}
void MaximalBuilder::sort_paths(){
    e_.reserve(RefinementCapacity::Candidates,paths_.size());std::sort(paths_.begin(),paths_.end(),[&](const auto&a,const auto&b){charge_node();e_.reserve(RefinementCapacity::Candidates);if(a.get()==b.get())return false;const auto& x=scope_->faces()[a->start.face].key;const auto& y=scope_->faces()[b->start.face].key;if(x<y)return true;if(y<x)return false;if(a->topology!=b->topology)return a->topology==MaximalCurveTopology::Open;auto p=compare_ends(a->start,b->start);if(p)return p<0;if(a->ends&&b->ends){p=compare_ends((*a->ends)[1].end,(*b->ends)[1].end);if(p)return p<0;}return preferred_germ(a->start,b->start)<0;});
}
PlanPortAddress MaximalBuilder::port(const PlanEndAddress& end,std::size_t source,std::size_t occurrence){
    const auto& record=face_work_[end.face].ends[2*end.micro+slot(end.end)];const auto& ports=transport(end).ports();std::optional<std::size_t> found;
    for(std::size_t i=0;i<ports.size();++i){charge_node();e_.reserve(RefinementCapacity::Candidates);if(ports[i].germ==*record.germ&&ports[i].source==source&&ports[i].occurrence==occurrence){if(found)fail("MAXIMAL_PORT_DUPLICATE","multiple ports for one actual source occurrence","maximal use");found=i;}}
    if(!found)need(MaximalPlanState::NeedUseProof,"MAXIMAL_PORT_MISSING",end.face,record.point);
    return {end.face,*record.point,*found};
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
