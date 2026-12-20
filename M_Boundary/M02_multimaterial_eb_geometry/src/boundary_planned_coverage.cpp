// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_planned_detail.hpp"
#include "boundary_handoff_detail.hpp"
#include <algorithm>
#include <map>
#include <set>
namespace algoplasma::geometry::implicit::detail {
namespace {
struct MeteredLess {bool operator()(std::size_t a,std::size_t c)const{charge_node();return a<c;}};
void quota(std::size_t n,std::size_t cap,const char* code){if(n>=cap)fail(code,"public relation quota exhausted before allocation","planned coverage");}
bool same_point(ComplexBuilder& b,const CurvePointGeometry& a,const CurvePointGeometry& c){
    auto x=planned_coordinates(a),y=planned_coordinates(c);b.candidate();for(int axis=0;axis<3;++axis)if(b.order(x[axis],y[axis]))return false;return true;
}
bool algebraic(const BoundaryCurveRef& curve){return ComplexAccess::get(curve.charts().front()).query.kind==CurveQueryKind::Algebraic;}
void chain(ComplexBuilder& b,const std::vector<BoundaryRestriction>& pieces,const std::array<BoundaryCoordinate,2>& full){
    b.require(!pieces.empty(),"COMPLEX_COVERAGE_EMPTY","every original open atom needs actual restrictions");
    b.require(b.order(pieces.front().original_domain()[0],full[0])==0&&b.order(pieces.back().original_domain()[1],full[1])==0,"COMPLEX_COVERAGE_ENDS","restrictions must reach both true original endpoints");
    for(std::size_t i=1;i<pieces.size();++i){charge_node();const auto& a=pieces[i-1];const auto& c=pieces[i];
        b.require(b.order(a.original_domain()[1],c.original_domain()[0])==0,"COMPLEX_COVERAGE_GAP","original restrictions overlap or leave a gap");
        b.require(same_point(b,a.endpoint_geometry()[a.parameter_direction()>0?1:0],c.endpoint_geometry()[c.parameter_direction()>0?0:1]),"COMPLEX_COVERAGE_JOINT","neighbor restrictions must meet at the same full physical point");
    }
}
const BoundaryCurveRef& public_curve(ComplexBuilder& b,std::size_t plan_curve){
    for(const auto& curve:b.out.curves){charge_node();const auto& q=ComplexAccess::get(curve.charts().front()).query;if(q.kind==CurveQueryKind::Algebraic&&q.algebraic->curve==plan_curve)return curve;}
    fail("COMPLEX_PLANNED_CURVE","actual maximal component is absent from public registry","planned coverage");
}
BoundaryRestriction restriction(ComplexBuilder& b,const BoundaryCurveRef& curve,std::size_t chart,std::size_t backing,std::size_t& count){
    const auto& c=curve.charts().at(chart);const auto& piece=c.backing_pieces().at(backing);
    quota(count,b.request().maximum_restrictions,"COMPLEX_RESTRICTION_BUDGET");b.planned_execution->reserve(RefinementCapacity::Restrictions);
    if(piece.correspondence){quota(b.proofs,b.request().maximum_proofs,"COMPLEX_PROOF_BUDGET");++b.proofs;charge_match_copy(*piece.correspondence);}
    charge_record(5);return ComplexAccess::restriction(std::make_shared<const ComplexRestrictionData>(ComplexRestrictionData{{count++},piece.atom,curve,chart,c,
        piece.chart_domain,piece.original_domain,piece.endpoint_geometry,piece.parameter_direction,piece.correspondence}));
}
void walk_proofs(ComplexBuilder& b){
    auto& relations=*b.out.planned_relations;const auto& plan=b.out.input->planned->plan;
    for(std::size_t o=0;o<b.preparation().original_boundaries().size();++o){
        const auto& original=b.preparation().original_boundaries()[o];const auto& partition=*original.algebraic_partition();
        std::map<std::size_t,std::pair<std::size_t,int>,MeteredLess> cancellation;
        for(std::size_t a=0;a<original.ancestors().size();++a){const auto& ancestor=original.ancestors()[a];
            for(std::size_t w=0;w<ancestor.walks.size();++w){const auto& walk=ancestor.walks[w];std::optional<std::size_t> start,cursor;
                b.require(!walk.uses.empty(),"COMPLEX_RAW_WALK","actual original walk must contain its directed source spans");
                for(std::size_t u=0;u<walk.uses.size();++u){charge_node();const auto& source=walk.uses[u];const auto& native=partition.supports().at(source.source_stratum).arc;
                    b.require(native.has_value()&&(source.direction==1||source.direction==-1),"COMPLEX_RAW_WALK","raw walk must reference an actual directed native arc");
                    auto lower=native->endpoints[source.direction>0?0:1],upper=native->endpoints[source.direction>0?1:0];
                    if(!start)start=lower;
                    b.require(!cursor||*cursor==lower,"COMPLEX_RAW_WALK_GAP","raw directed spans must meet at their actual source point");cursor=upper;
                    b.planned_execution->reserve(RefinementCapacity::Uses);charge_record();
                    PlannedWalkSpan span{o,a,w,u,source.source_stratum,source.direction,source.role==OriginalUseRole::InteriorBacking,{}, {},false};
                    if(!source.atom){
                        b.require(source.role==OriginalUseRole::InteriorBacking,"COMPLEX_RAW_WALK_ATOM","target boundary occurrence needs an actual atom");
                        bool selected=false;for(auto id:original.selected_strata()){charge_node();if(id==source.source_stratum)selected=true;}
                        b.require(selected,"COMPLEX_RAW_IB_SELECTION","raw IB must be included in the actual selected component");
                        auto found=cancellation.find(source.source_stratum);if(found==cancellation.end()){b.planned_execution->reserve(RefinementCapacity::Candidates);found=cancellation.emplace(source.source_stratum,std::make_pair(0,0)).first;}
                        ++found->second.first;found->second.second+=source.direction;
                    }else{
                        const auto& atom=*source.atom;const auto& coverage=b.out.coverage.at(atom.id().value);
                        b.require(atom.face().id()==original.face().id()&&!coverage.open_intervals.empty(),"COMPLEX_WALK_COVERAGE","original walk atom requires its full actual restriction coverage");
                        for(const auto& piece:coverage.open_intervals){charge_node();b.planned_execution->reserve(RefinementCapacity::Uses);span.restrictions.push_back(piece.id().value);}
                        if(!legacy_atom(b,atom.id().value)){
                            for(const auto& logical:relations.uses){charge_node();const auto& path=plan.curves()[logical.plan_curve];bool included=false;
                                for(auto claim_id:logical.claims){charge_node();const auto& claim=path.use_proof().claims[claim_id];const auto& visit=path.visits()[claim.visit];const auto& ref=plan.scope().faces()[visit.face].stars->refinement();const auto& occurrence=ref.sources()[claim.source].occurrences()[claim.occurrence];
                                    if(occurrence.original==o&&occurrence.ancestor==a&&occurrence.walk==w&&occurrence.use==u&&!occurrence.isolated)included=true;
                                }
                                if(included){b.planned_execution->reserve(RefinementCapacity::Uses);span.logical_uses.push_back(logical.public_use);}
                            }
                        }else for(const auto& use:b.out.uses){charge_node();if(use.face.id()!=original.face().id())continue;bool on=false;for(const auto& piece:use.pieces){charge_node();on|=piece.atom().id()==atom.id();}if(on){b.planned_execution->reserve(RefinementCapacity::Uses);span.logical_uses.push_back(use.id.value);}}
                        b.require(!span.logical_uses.empty(),"COMPLEX_WALK_USE","actual boundary occurrence has no corresponding complete-curve use");
                    }
                    relations.walks.push_back(std::move(span));
                }
                b.require(start&&cursor&&*start==*cursor,"COMPLEX_RAW_WALK_OPEN","every actual directed source walk must close exactly");
            }
            for(std::size_t u=0;u<ancestor.isolated_points.size();++u){charge_node();const auto& isolated=ancestor.isolated_points[u];
                b.planned_execution->reserve(RefinementCapacity::PointUses);charge_record();
                if(isolated.atom)b.require(b.out.coverage.at(isolated.atom->id().value).point.has_value(),"COMPLEX_ISOLATED_COVERAGE","each actual isolated occurrence needs its point mapping");
                else b.require(isolated.role==OriginalUseRole::InteriorBacking,"COMPLEX_ISOLATED_ROLE","non-target isolated occurrence retains its original auxiliary role");
                relations.walks.push_back({o,a,0,u,isolated.source_point,0,isolated.role==OriginalUseRole::InteriorBacking,{},{},true});
            }
        }
        for(const auto& entry:cancellation){charge_node();b.require(entry.second.first==2&&entry.second.second==0,"COMPLEX_RAW_IB_PAIR_UNRESOLVED","selected raw IB needs its two actual opposite ancestor occurrences");}
    }
}
}
void collect_planned_coverage(ComplexBuilder& b,std::size_t& count){
    if(!b.out.input->planned)return;
    const auto& plan=b.out.input->planned->plan;auto& relations=*b.out.planned_relations;
    for(std::size_t c=0;c<plan.curves().size();++c){const auto& path=plan.curves()[c];const auto& curve=public_curve(b,c);
        b.planned_execution->reserve(RefinementCapacity::Candidates,curve.charts().size());
        std::vector<std::vector<BoundaryRestriction>> restrictions;
        for(std::size_t v=0;v<curve.charts().size();++v){charge_node();b.planned_execution->reserve(RefinementCapacity::Candidates,curve.charts()[v].backing_pieces().size());restrictions.emplace_back();
            for(std::size_t k=0;k<curve.charts()[v].backing_pieces().size();++k){auto piece=restriction(b,curve,v,k,count);charge_record(2);restrictions.back().push_back(piece);b.out.coverage.at(piece.atom().id().value).open_intervals.push_back(std::move(piece));}
        }
        const auto& proof=path.use_proof();b.planned_execution->reserve(RefinementCapacity::Candidates,curve.charts().size());std::vector<std::vector<std::size_t>> fibers(curve.charts().size());
        for(std::size_t i=0;i<proof.claims.size();++i){charge_node();b.planned_execution->reserve(RefinementCapacity::Candidates);fibers.at(proof.claims[i].visit).push_back(i);}
        b.require(!fibers.empty()&&fibers.front().size()==proof.start_fiber.size(),"COMPLEX_PLANNED_FIBER","public uses require the complete original start fiber");
        for(std::size_t start=0;start<fibers.front().size();++start){
            quota(b.out.uses.size(),b.request().maximum_uses,"COMPLEX_USE_BUDGET");b.planned_execution->reserve(RefinementCapacity::Uses);charge_record();
            PlannedLogicalUse logical{b.out.uses.size(),c,start,{},0};std::vector<BoundaryRestriction> pieces;std::optional<GeometricFaceRef> face;int direction=0;std::optional<int> native;std::size_t slot=start;
            for(std::size_t v=0;v<fibers.size();++v){charge_node();b.require(slot<fibers[v].size(),"COMPLEX_PLANNED_FIBER","Seam transport must stay in the actual next complete fiber");
                const auto claim_id=fibers[v][slot];const auto& claim=proof.claims[claim_id];const auto& piece=restrictions[v].at(claim.backing);
                if(!face){face=piece.atom().face();direction=piece.parameter_direction();native=piece.atom().parameter_axis();logical.walk_direction=claim.directed;}
                b.require(face->id()==piece.atom().face().id()&&logical.walk_direction==claim.directed,"COMPLEX_PLANNED_USE_OWNER","one logical use must preserve its actual owner and directed walk relation");
                if(native!=piece.atom().parameter_axis()||direction!=piece.parameter_direction())direction=0;
                b.planned_execution->reserve(RefinementCapacity::Uses,2);logical.claims.push_back(claim_id);pieces.push_back(piece);
                if(v+1<fibers.size()||curve.topology()==CurveTopology::Closed){const auto& seam=proof.seams.at(v);b.require(seam.after_visit==v,"COMPLEX_PLANNED_USE_SEAM","every actual continuation must use its retained Seam");slot=seam.next.at(slot);}
            }
            if(curve.topology()==CurveTopology::Closed)b.require(slot==start&&proof.permutation.at(start)==start,"COMPLEX_PLANNED_MONODROMY","one whole traversal must return to the same complete original use");
            const auto occurrence=checked_key({face->key(),curve.key(),"planned-use-v1",std::to_string(start)});
            charge_record(2);b.out.uses.push_back({{b.out.uses.size()},*face,curve,occurrence,direction,std::move(pieces)});relations.uses.push_back(std::move(logical));
        }
    }
    for(auto& coverage:b.out.coverage){charge_node();const auto& atom=coverage.atom;if(legacy_atom(b,atom.id().value))continue;
        if(atom.dimension()==0){b.require(atom.point()!=nullptr,"COMPLEX_POINT_COVERAGE","zero-dimensional atom needs its actual point");charge_record();coverage.point=BoundaryPointMapping{atom,CurvePointGeometry{*atom.point()},planned_target(b,CurvePointGeometry{*atom.point()})};continue;}
        auto& pieces=coverage.open_intervals;std::sort(pieces.begin(),pieces.end(),[&](const auto& a,const auto& c){return b.order(a.original_domain()[0],c.original_domain()[0])<0;});
        const auto axis=*atom.parameter_axis();chain(b,pieces,{atom.endpoints()->at(0).coordinates()[axis],atom.endpoints()->at(1).coordinates()[axis]});
        for(std::size_t i=1;i<pieces.size();++i){const auto& next=pieces[i];const auto& geometry=next.endpoint_geometry()[next.parameter_direction()>0?0:1];
            b.planned_execution->reserve(RefinementCapacity::PointUses);charge_record();coverage.interior_cuts.push_back({geometry,next.original_domain()[0],planned_target(b,geometry)});
        }
    }
    // Legacy coverage is completed by the original function immediately after
    // this hook. Its source walks are checked in the final mixed validator.
}
namespace {
using PortKey=std::tuple<std::size_t,std::size_t,std::size_t>;
struct PortLess {bool operator()(const PortKey& a,const PortKey& c)const{charge_node();return a<c;}};
struct FanLess {bool operator()(const std::pair<std::size_t,std::size_t>& a,const std::pair<std::size_t,std::size_t>& c)const{charge_node();return a<c;}};
struct PlannedEndBranch {FacePointBranch branch;std::size_t vertex;};
struct PlannedFanBranches {std::vector<FacePointBranch> branches;std::vector<std::size_t> ports;int outgoing=0;};
void append_point_use(ComplexBuilder& b,const GeometricFaceRef& face,const BoundaryVertexRef& vertex,
    std::string key,bool isolated,std::vector<FacePointBranch> branches,PlannedPointUseProof proof){
    b.location.stage="planned certified point-use publication";b.location.face=face.id();b.location.carrier=vertex.carrier();b.location.point.reset();
    quota(b.out.point_uses.size(),b.request().maximum_point_uses,"COMPLEX_POINT_USE_BUDGET");
    b.planned_execution->reserve(RefinementCapacity::PointUses);charge_record(2);
    std::vector<BoundaryPointRef> origins;std::vector<BoundaryAtomRef> cuts;
    for(const auto& origin:vertex.origins()){charge_node();if(origin.face().id()==face.id()){charge_record();origins.push_back(origin);}}
    for(const auto& coverage:b.out.coverage){charge_node();if(coverage.atom.face().id()!=face.id())continue;for(const auto& cut:coverage.interior_cuts){charge_node();const auto* target=std::get_if<BoundaryVertexRef>(&cut.target);if(target&&target->id()==vertex.id()){charge_record();cuts.push_back(coverage.atom);}}}
    b.require(!origins.empty()||!cuts.empty(),"COMPLEX_POINT_FAN_EVIDENCE","a planned point fan needs its actual original point or full-atom cut evidence");
    proof.public_use=b.out.point_uses.size();charge_record(2);
    b.out.point_uses.push_back({{b.out.point_uses.size()},face,vertex,std::move(key),isolated,std::move(branches),std::move(origins),std::move(cuts)});
    b.out.planned_relations->point_uses.push_back(std::move(proof));
}
}
void publish_planned_point_uses(ComplexBuilder& b){
    if(!b.out.input->planned)return;
    b.location.stage="planned target-end and selected-fan mapping";b.location.atom.reset();b.location.face.reset();b.location.carrier.reset();b.location.point.reset();b.location.other_point.reset();
    auto& relations=*b.out.planned_relations;const auto& plan=b.out.input->planned->plan;
    std::map<PortKey,PlannedEndBranch,PortLess> end_branches;
    for(const auto& logical:relations.uses){charge_node();const auto& path=plan.curves().at(logical.plan_curve);if(!path.end_occurrences())continue;
        const auto& curve=public_curve(b,logical.plan_curve);b.require(curve.end_occurrences().has_value(),"COMPLEX_POINT_FAN_END","actual Open use must retain its two complete-curve end occurrences");
        for(std::size_t end=0;end<2;++end){const auto claim_index=end?logical.claims.back():logical.claims.front();const auto& claim=path.use_proof().claims.at(claim_index);const auto& port=claim.ports[end];
            b.planned_execution->reserve(RefinementCapacity::Candidates);
            b.require(end_branches.emplace(PortKey{port.face,port.point,port.port},PlannedEndBranch{{{logical.public_use},end},(*curve.end_occurrences())[end].vertex.id().value}).second,"COMPLEX_POINT_FAN_PORT","one actual target port cannot become two formal branch occurrences");
        }
    }
    b.planned_execution->reserve(RefinementCapacity::Candidates,b.out.vertices.size());
    std::vector<std::size_t> emitted(b.out.vertices.size(),0);
    b.planned_execution->reserve(RefinementCapacity::Candidates,b.out.vertices.size());std::vector<bool> required(b.out.vertices.size(),false);
    for(std::size_t f=0;f<plan.scope().faces().size();++f){const auto& scope=plan.scope().faces()[f];if(!scope.stars)continue;
        const auto& stars=*scope.stars;const auto& ref=stars.refinement();
        for(std::size_t p=0;p<stars.points().size();++p){charge_node();const auto& point=stars.points()[p];if(point.decision!=JunctionDecision::Mandatory||!point.roles.active_germs)continue;
            auto target=planned_target(b,CurvePointGeometry{ref.points().at(p).point});const auto* vertex=std::get_if<BoundaryVertexRef>(&target);
            b.require(vertex!=nullptr,"COMPLEX_POINT_FAN_BOUNDARY_UNSUPPORTED","a planned active junction requires its actual formal vertex");
            if(handoff_point_use_owner(b,*vertex))continue;
            required.at(vertex->id().value)=true;
            b.require(point.transport&&point.transport->complete()&&point.geometry,"COMPLEX_POINT_FAN_UNRESOLVED","planned point-use requires complete original fan and target-end inventory");
            const auto& transport=*point.transport;std::map<std::pair<std::size_t,std::size_t>,PlannedFanBranches,FanLess> groups;
            for(std::size_t i=0;i<transport.ports().size();++i){charge_node();const auto& port=transport.ports()[i];auto branch=end_branches.find({f,p,i});
                b.require(branch!=end_branches.end()&&branch->second.vertex==vertex->id().value,"COMPLEX_POINT_FAN_PORT","every genuine target port must map to this actual formal end occurrence");
                b.require(port.raw_fan<transport.raw_fans().size(),"COMPLEX_POINT_FAN_OWNER","target port has its actual raw fan");const auto& raw=transport.raw_fans()[port.raw_fan];
                b.require(raw.original()&&port.fan<raw.fan_count()&&port.raw_sector<raw.sectors().size()&&raw.sectors()[port.raw_sector].selected&&raw.sectors()[port.raw_sector].fan==port.fan,"COMPLEX_POINT_FAN_OWNER","branch must belong to its certified selected local sector");
                const auto& occurrence=ref.sources().at(port.source).occurrences().at(port.occurrence);
                b.require(&occurrence.owner.ancestors()==&raw.original()->ancestors(),"COMPLEX_POINT_FAN_OWNER","selected fan keeps its actual physical original occurrence owner");
                const auto key=std::make_pair(port.raw_fan,port.fan);auto found=groups.find(key);
                if(found==groups.end()){b.planned_execution->reserve(RefinementCapacity::Candidates);found=groups.emplace(key,PlannedFanBranches{}).first;}
                b.planned_execution->reserve(RefinementCapacity::Uses,2);found->second.branches.push_back(branch->second.branch);found->second.ports.push_back(i);found->second.outgoing+=port.outgoing;
            }
            for(auto& group:groups){charge_node();const auto& raw=transport.raw_fans()[group.first.first];
                b.require(group.second.branches.size()==2&&group.second.outgoing==0,"COMPLEX_POINT_FAN_UNSUPPORTED","each supported selected local fan needs its two opposite boundary occurrences");
                auto key=checked_key({raw.original()->face().key(),vertex->key(),"planned-fan",std::to_string(group.first.first),std::to_string(group.first.second)});
                append_point_use(b,raw.original()->face(),*vertex,std::move(key),false,std::move(group.second.branches),
                    {0,{f,p},group.first,std::move(group.second.ports),{}});
                ++emitted.at(vertex->id().value);
            }
        }
    }
    // A genuine original isolated BoundaryAtom occurrence is independent of
    // incident arc fans. Raw isolated IB is auxiliary and never enters here.
    for(const auto& row:plan.original_coverage()){charge_node();if(row.original.kind!=PlanOriginalKind::IsolatedUse||row.disposition!=PlanOriginalDisposition::TargetPoint)continue;
        b.require(row.original.input==0&&row.original.ancestor&&row.original.use&&!row.points.empty(),"COMPLEX_ISOLATED_OWNER","independent0D must keep its full actual original isolated occurrence");
        const auto& original=b.preparation().original_boundaries().at(row.original.entity);const auto& isolated=original.ancestors().at(*row.original.ancestor).isolated_points.at(*row.original.use);
        b.require(isolated.role==OriginalUseRole::BoundaryAtom&&isolated.atom&&isolated.atom->point(),"COMPLEX_ISOLATED_ROLE","raw isolated IB cannot be promoted to a formal0D obligation");
        auto target=planned_target(b,CurvePointGeometry{*isolated.atom->point()});const auto* vertex=std::get_if<BoundaryVertexRef>(&target);
        b.require(vertex!=nullptr,"COMPLEX_ISOLATED_TARGET","actual independent point needs its true formal vertex");
        required.at(vertex->id().value)=true;
        const auto witness=row.points.front();const auto& analysis=plan.scope().faces().at(witness.face).stars->points().at(witness.point);
        b.require(analysis.roles.active_zero_dimensional&&analysis.decision==JunctionDecision::Mandatory,"COMPLEX_ISOLATED_WITNESS","true independent0D has its certified P2b role and mandatory decision");
        auto key=checked_key({original.face().key(),vertex->key(),"planned-isolated",std::to_string(row.original.entity),std::to_string(*row.original.ancestor),std::to_string(*row.original.use)});
        append_point_use(b,original.face(),*vertex,std::move(key),true,{}, {0,witness,{},{},row.original});
        ++emitted.at(vertex->id().value);
    }
    for(std::size_t i=0;i<emitted.size();++i){charge_node();if(!required[i])continue;b.require(emitted[i]>0,"COMPLEX_POINT_FAN_COVERAGE","every new formal point needs complete actual local fan or isolated occurrences");}
}

namespace {
void point_target(ComplexBuilder& b,const CurvePointGeometry& p,const BoundaryPointTarget& target){
    const auto coordinates=planned_coordinates(p);
    if(const auto* v=std::get_if<BoundaryVertexRef>(&target)){
        b.require(v->id().value<b.out.vertices.size()&&ComplexAccess::get(*v).input.get()==b.out.input.get(),"COMPLEX_TARGET_OWNER","point target belongs to this complete complex");
        for(int axis=0;axis<3;++axis)b.require(!b.order(coordinates[axis],v->coordinates()[axis]),"COMPLEX_TARGET_POINT","formal point target preserves the complete physical point");
    }else{
        const auto& address=std::get<CurveInteriorAddress>(target);b.require(ComplexAccess::get(address.curve).input.get()==b.out.input.get()&&address.chart<address.curve.charts().size(),"COMPLEX_TARGET_OWNER","interior target has its actual complete curve/chart owner");
        const auto& chart=address.curve.charts()[address.chart];b.require(!b.order(coordinates[chart.parameter_axis()],address.parameter)&&b.order(address.parameter,chart.domain()[0])>=0&&b.order(address.parameter,chart.domain()[1])<=0,"COMPLEX_TARGET_PARAMETER","interior target lies in the exact closed chart parameter domain");
        if(!b.order(address.parameter,chart.domain()[0])||!b.order(address.parameter,chart.domain()[1])){
            b.require(same_point(b,p,chart.endpoints()[!b.order(address.parameter,chart.domain()[0])?0:1]),"COMPLEX_TARGET_JOINT","chart-limit target must be the same full actual endpoint");
            if(address.curve.end_occurrences())for(const auto& end:*address.curve.end_occurrences())
                b.require(!(end.chart==address.chart&&((end.end==ChartEnd::Lower&&!b.order(address.parameter,chart.domain()[0]))||(end.end==ChartEnd::Upper&&!b.order(address.parameter,chart.domain()[1])))),"COMPLEX_TARGET_ENDPOINT","a real formal endpoint cannot be marked curve Interior");
        }
    }
}
}
void validate_planned_complex(ComplexBuilder& b){
    b.require(b.out.coverage.size()==b.preparation().atoms().size(),"COMPLEX_COVERAGE_COUNT","every original atom needs exactly one coverage record");
    for(const auto& curve:b.out.curves){charge_node();b.require(!curve.charts().empty()&&(curve.topology()==CurveTopology::Open)==bool(curve.end_occurrences()),"COMPLEX_CURVE_TOPOLOGY","only Open has two actual formal end occurrences");
        for(std::size_t k=0;k<curve.charts().size();++k){const auto& chart=curve.charts()[k];
            b.require(chart.direction()==1||chart.direction()==-1,"COMPLEX_CHART_DIRECTION","chart traversal direction must be explicit");
            b.require(b.order(chart.domain()[0],chart.domain()[1])<0&&!chart.backing_pieces().empty(),"COMPLEX_CHART_DOMAIN","every actual chart is a positive-length backed open interval");
            for(int end=0;end<2;++end)b.require(!b.order(planned_coordinates(chart.endpoints()[end])[chart.parameter_axis()],chart.domain()[end]),"COMPLEX_CHART_ENDPOINT","chart endpoints have their actual parameter values");
            for(std::size_t j=0;j<chart.backing_pieces().size();++j){const auto& backing=chart.backing_pieces()[j];
                b.require(backing.atom.id().value<b.preparation().atoms().size()&&BoundaryAccess::owned(backing.atom).get()==BoundaryAccess::owned(b.preparation().atoms().at(backing.atom.id().value)).get(),"COMPLEX_BACKING_OWNER","backing names an actual original atom");
                if(algebraic(curve)){
                    const auto& query=*ComplexAccess::get(chart).query.algebraic;const auto& path=b.out.input->planned->plan.curves().at(query.curve);const auto& visit=path.visits().at(query.visit);const auto& ref=path.scope().faces().at(visit.face).stars->refinement();
                    const auto& actual=ref.micros().at(visit.micro).backings().at(query.evidence.at(j));
                    b.require(backing.correspondence&&backing.correspondence->kind==SupportMatchKind::AlgebraicTrim&&actual.fragment.source().atom()&&
                        &BoundaryAccess::get(backing.atom.face())==&BoundaryAccess::get(actual.fragment.source().atom()->face())&&backing.atom.id()==actual.fragment.source().atom()->id(),"COMPLEX_ALGEBRAIC_TRIM","AlgebraicTrim label must retain the actual qualified full-overlap backing");
                    b.require(!b.order(backing.chart_domain[0],chart.domain()[0])&&!b.order(backing.chart_domain[1],chart.domain()[1]),"COMPLEX_ALGEBRAIC_TRIM","every micro backing must cover its entire actual chart");
                }else if(!backing.correspondence)b.require(std::holds_alternative<GridEdgeKey>(curve.carrier())&&carrier_key(backing.atom.carrier())==carrier_key(curve.carrier()),"COMPLEX_GRID_EDGE_PROOF","legacy null correspondence needs the same exact grid-edge carrier");
            }
            if(k+1<curve.charts().size()||curve.topology()==CurveTopology::Closed){const auto& next=curve.charts()[(k+1)%curve.charts().size()];
                b.require(same_point(b,chart.endpoints()[chart.direction()>0?1:0],next.endpoints()[next.direction()>0?0:1]),"COMPLEX_CHART_GAP","ordered actual chart visits must meet at the same full physical point");
            }
        }
        if(curve.end_occurrences())for(const auto& end:*curve.end_occurrences()){b.require(end.chart<curve.charts().size(),"COMPLEX_END_OCCURRENCES","formal end occurrence needs its actual chart");auto coordinates=planned_coordinates(curve.charts()[end.chart].endpoints()[end.end==ChartEnd::Lower?0:1]);for(int axis=0;axis<3;++axis)b.require(!b.order(coordinates[axis],end.vertex.coordinates()[axis]),"COMPLEX_END_GEOMETRY","formal endpoint equals its true chart-end geometry");}
        bool used=false;for(const auto& use:b.out.uses){charge_node();used|=use.curve.id()==curve.id();}b.require(used,"COMPLEX_UNUSED_CURVE","complete curve needs every actual face occurrence");
    }
    for(const auto& coverage:b.out.coverage){charge_node();const auto& atom=coverage.atom;
        if(atom.dimension()==0){b.require(coverage.point&&coverage.open_intervals.empty(),"COMPLEX_POINT_COVERAGE","point atom needs its exact tagged map");point_target(b,coverage.point->geometry,coverage.point->target);}
        else{b.require(!coverage.point&&coverage.open_intervals.size()==coverage.interior_cuts.size()+1,"COMPLEX_OPEN_COVERAGE","open restrictions and exact cuts cover the original open atom");const auto axis=*atom.parameter_axis();chain(b,coverage.open_intervals,{atom.endpoints()->at(0).coordinates()[axis],atom.endpoints()->at(1).coordinates()[axis]});for(const auto& cut:coverage.interior_cuts){point_target(b,cut.geometry,cut.target);b.require(!b.order(cut.original_parameter,planned_coordinates(cut.geometry)[axis]),"COMPLEX_CUT_PARAMETER","cut preserves its exact native parameter");}}
    }
    for(const auto& use:b.out.uses){charge_node();b.require(!use.pieces.empty(),"COMPLEX_USE_BACKING","actual logical use has complete backing");
        b.planned_execution->reserve(RefinementCapacity::Candidates,use.curve.charts().size());std::vector<std::size_t> per_chart(use.curve.charts().size(),0);
        for(const auto& piece:use.pieces){charge_node();b.require(piece.atom().face().id()==use.face.id()&&piece.curve().id()==use.curve.id()&&piece.chart_index()<use.curve.charts().size(),"COMPLEX_USE_OWNER","restriction is on this actual face/complete curve");++per_chart[piece.chart_index()];
            for(int end=0;end<2;++end){const auto coordinates=planned_coordinates(piece.endpoint_geometry()[end]);b.require(!b.order(coordinates[piece.chart().parameter_axis()],piece.chart_domain()[end])&&!b.order(coordinates[*piece.atom().parameter_axis()],piece.original_domain()[piece.parameter_direction()>0?end:1-end]),"COMPLEX_RESTRICTION_GEOMETRY","restriction has its full correlated native/chart endpoint geometry");}}
        if(algebraic(use.curve))for(auto n:per_chart)b.require(n==1,"COMPLEX_LOGICAL_USE_COVERAGE","each actual complete-fiber use has one restriction per visit");
    }
    walk_proofs(b);
    // Actual legacy vertex sectors close the open parts of every face boundary.
    // Closed logical uses are complete cycles by the retained one-round proof.
    for(const auto& use:b.out.point_uses){charge_node();b.require(use.isolated?use.branches.empty():use.branches.size()==2,"COMPLEX_POINT_SECTOR_UNRESOLVED","point-use branches must be its complete real local sector");}
}
void serialize_planned_complex(ComplexBuilder& b){
    auto& out=b.out.signature;auto add=[&](const std::string& s){const auto n=std::to_string(s.size());const auto cap=b.request().maximum_signature_characters;if(out.size()>cap||n.size()+1>cap-out.size()||s.size()>cap-out.size()-n.size()-1)fail("COMPLEX_SIGNATURE_BUDGET","representation signature quota exhausted before append","planned signature");out+=n;out+=':';out+=s;};
    add("BoundaryComplex-planned-v1");add(b.preparation().definition_key());add(b.request().preparation.faces.geometry_version);
    for(const auto& vertex:b.out.vertices){charge_node();add("vertex");add(vertex.key());add(carrier_key(vertex.carrier()));for(const auto& c:vertex.coordinates())add(coordinate_key(c));}
    for(const auto& curve:b.out.curves){charge_node();add("curve");add(curve.key());add(curve.topology()==CurveTopology::Closed?"Closed":"Open");add(std::to_string(curve.charts().size()));
        if(curve.end_occurrences())for(const auto& end:*curve.end_occurrences()){add(end.vertex.key());add(std::to_string(end.chart));add(std::to_string(int(end.end)));}
        for(const auto& chart:curve.charts()){add(std::to_string(chart.parameter_axis()));add(std::to_string(chart.direction()));for(const auto& q:chart.domain())add(coordinate_key(q));for(const auto& piece:chart.backing_pieces()){add(atom_origin_key(piece.atom));add(std::to_string(piece.parameter_direction));for(const auto& q:piece.original_domain)add(coordinate_key(q));}}
    }
    for(const auto& use:b.out.uses){charge_node();add("use");add(use.occurrence);add(use.curve.key());add(use.face.key());add(std::to_string(use.parameter_direction));for(const auto& p:use.pieces)add(std::to_string(p.id().value));}
    for(const auto& use:b.out.point_uses){charge_node();add("point-use");add(use.occurrence);add(use.vertex.key());for(const auto& branch:use.branches){add(std::to_string(branch.use.value));add(std::to_string(branch.end_occurrence));}}
    for(const auto& coverage:b.out.coverage){charge_node();add("coverage");add(atom_origin_key(coverage.atom));for(const auto& p:coverage.open_intervals)add(std::to_string(p.id().value));
        auto target=[&](const BoundaryPointTarget& p){if(const auto* v=std::get_if<BoundaryVertexRef>(&p)){add("vertex");add(v->key());}else{const auto& a=std::get<CurveInteriorAddress>(p);add("interior");add(a.curve.key());add(std::to_string(a.chart));add(coordinate_key(a.parameter));}};
        for(const auto& cut:coverage.interior_cuts){add(coordinate_key(cut.original_parameter));target(cut.target);}if(coverage.point)target(coverage.point->target);
    }
    for(const auto& walk:b.out.planned_relations->walks){charge_node();add("raw-walk");for(auto n:{walk.original,walk.ancestor,walk.walk,walk.use,walk.stratum})add(std::to_string(n));add(std::to_string(walk.direction));add(walk.auxiliary?"IB":"Boundary");add(walk.isolated?"isolated":"arc");for(auto r:walk.restrictions)add(std::to_string(r));for(auto u:walk.logical_uses)add(std::to_string(u));}
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
