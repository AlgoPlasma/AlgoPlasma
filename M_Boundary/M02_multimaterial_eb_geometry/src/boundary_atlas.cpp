// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_atlas_detail.hpp"
#include "boundary_overlap_coverage.hpp"
#include "boundary_handoff_detail.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
namespace {
std::array<int,2> tangent(int n){std::array<int,2>a{};int k=0;for(int i=0;i<3;++i)if(i!=n)a[k++]=i;return a;}
int incidence(const BoundaryCarrier& carrier,const GridFaceKey& face){
    auto axes=tangent(face.axis);
    if(auto p=std::get_if<GridFaceKey>(&carrier))return *p==face?2:0;
    if(auto p=std::get_if<GridVertexKey>(&carrier)){
        if(p->grid!=face.grid||p->version!=face.version||(p->layer.ml!=face.layer.ml||p->layer.mg!=face.layer.mg)||p->index[face.axis]!=face.fixed_index)return 0;
        for(int j=0;j<2;++j)if(p->index[axes[j]]!=face.tangent_index[j]&&p->index[axes[j]]!=face.tangent_index[j]+1)return 0;
        return 1;
    }
    const auto& edge=std::get<GridEdgeKey>(carrier);if(edge.grid!=face.grid||edge.version!=face.version||(edge.layer.ml!=face.layer.ml||edge.layer.mg!=face.layer.mg)||edge.axis==face.axis)return 0;
    auto fixed=tangent(edge.axis);std::array<std::int64_t,3> index{};index[edge.axis]=edge.interval_index;for(int j=0;j<2;++j)index[fixed[j]]=edge.fixed_index[j];
    if(index[face.axis]!=face.fixed_index)return 0;
    for(int j=0;j<2;++j){if(axes[j]==edge.axis){if(index[axes[j]]!=face.tangent_index[j])return 0;}else if(index[axes[j]]!=face.tangent_index[j]&&index[axes[j]]!=face.tangent_index[j]+1)return 0;}return 1;
}
// Invert the incidence predicate on the integer lattice. At a domain edge
// some candidate keys lie outside the assembly. Only registered faces count.
template<class Emit>
void incident_keys(const BoundaryCarrier& carrier, Emit emit) {
    if (const auto* face=std::get_if<GridFaceKey>(&carrier)) {
        emit(*face);
        return;
    }
    auto around=[&](const auto& key, const std::array<std::int64_t,3>& index, int along) {
        for(int normal=0;normal<3;++normal) {
            if(normal==along)continue;
            const auto axes=tangent(normal);
            for(int bits=0;bits<4;++bits) {
                GridFaceKey face{key.grid,key.version,key.layer,normal,index[normal],{}};
                bool possible=true;
                for(int j=0;j<2;++j) {
                    const auto i=index[axes[j]];
                    const bool previous=(bits&(1<<j))!=0;
                    // An edge already fixes its own interval. A vertex does not.
                    if(previous&&(axes[j]==along||i==std::numeric_limits<std::int64_t>::min())) {
                        possible=false;
                        break;
                    }
                    face.tangent_index[j]=i-int(previous);
                }
                if(possible)emit(face);
            }
        }
    };
    if(const auto* edge=std::get_if<GridEdgeKey>(&carrier)) {
        const auto fixed=tangent(edge->axis);
        std::array<std::int64_t,3> index{};
        index[edge->axis]=edge->interval_index;
        for(int j=0;j<2;++j)index[fixed[j]]=edge->fixed_index[j];
        around(*edge,index,edge->axis);
    }else{
        const auto& vertex=std::get<GridVertexKey>(carrier);
        around(vertex,vertex.index,-1);
    }
}

// A projected raw use without an atom must still be tested on every plane
// bounding its owning cell. Only the original lift can decide its role there.
template<class Emit>
void owner_keys(const GeometricFaceRef& owner, Emit emit) {
    if(const auto* key=owner.grid_face()) {
        emit(*key);
        return;
    }
    const auto* cell=owner.cell();
    if(!cell)fail("REFINEMENT_OWNER","original face lacks a physical owner","face refinement");
    for(int n=0;n<3;++n) {
        const auto axes=tangent(n);
        GridFaceKey key{cell->grid,cell->version,cell->layer,n,cell->index[n],
                        {cell->index[axes[0]],cell->index[axes[1]]}};
        emit(key);
        if(key.fixed_index==std::numeric_limits<std::int64_t>::max())
            fail("REFINEMENT_OWNER","upper cell face index overflows","face refinement");
        ++key.fixed_index;
        emit(key);
    }
}

template<class Visit>
void visit_rows(std::size_t count, const std::vector<std::size_t>* selected, Visit visit) {
    if(selected) {
        for(auto id:*selected)visit(id);
    }else{
        for(std::size_t id=0;id<count;++id)visit(id);
    }
}
// A regular graph may be split by a turning point of another parameter.
// Exact point classes and *whole* source-to-graph proofs must agree on both
// sides. Coincident coordinates or a lone arc endpoint are insufficient.
bool ordinary_graph_cut(const HandoffBuildContext* handoff,const BoundaryPointRef& point,
                        const GridFaceKey& face) {
    if(!handoff||!handoff->ledger||!point.evidence().joint)return false;
    const auto& owner=HandoffAccess::get(*handoff->ledger);
    const auto node=handoff->builder.point_map.at(point.id().value);
    const auto& ends=owner.points.at(node).ends;
    if(ends.size()!=2)return false;
    std::optional<std::size_t> branch;
    std::optional<PreparationFaceId> original;
    bool left=false,right=false;
    for(const auto& end:ends) {
        charge_node();
        const auto binding=owner.side_by_atom.at(end.atom);
        if(!binding)return false;
        const auto& arc=owner.sides.at(*binding).get();
        if(!arc.endpoint||!(arc.canonical_face.key()==face)||
           (branch&&*branch!=arc.canonical_arc)||(original&&!(arc.original.face().id()==*original)))return false;
        branch=arc.canonical_arc;
        original=arc.original.face().id();
        left|=arc.match.nodes[1]==node;
        right|=arc.match.nodes[0]==node;
    }
    if(!left||!right||!(point.face().id()==*original))return false;
    handoff->execution.reserve(RefinementCapacity::Proofs);
    return true;
}

bool original_on_face(const OriginalBoundaryRef& original,std::size_t stratum,const GridFaceKey& target,FaceChart* chart=nullptr){
    const auto& face=original.face();if(face.grid_patch()){auto rectangle=face_rectangle(face);if(chart)*chart=rectangle.chart;return rectangle.key==target;}
    if(!face.cell_root())return false;
    const auto& p=*original.algebraic_partition();const auto& s=p.strata().at(stratum);
    for(const auto& plane:p.planes())for(const auto& sign:s.signs)if(sign.trace==plane.spec.key&&sign.sign==Sign::Zero){
        auto rectangle=endpoint_rectangle(face,plane.spec.key);if(rectangle.key==target){if(chart)*chart=rectangle.chart;return true;}}
    return false;
}
bool atlas_zero(const AlgebraicPartition& p,std::size_t stratum){for(const auto& s:p.strata().at(stratum).signs)if(s.sign==Sign::Zero)return true;return false;}
}
void HandoffBuildContext::index_face_sources(const std::vector<BoundaryPreparation>& inputs) try {
    require_execution(execution,inputs);
    AnalysisScope scope(execution.work());
    const auto& prep=inputs.front();
    FaceSourceIndex index;
    const auto& faces=prep.assembly().faces();
    for(std::size_t i=0;i<faces.size();++i) {
        execution.reserve(RefinementCapacity::Candidates);
        auto [it,inserted]=index.try_emplace(faces[i].key);
        if(!inserted)fail("REFINEMENT_FACE","duplicate physical face","face refinement");
        it->second.canonical=i;
    }
    const auto& origins=ledger->original();
    for(std::size_t i=0;i<origins.size();++i) {
        charge_node();
        const auto& row=origins[i];
        const auto& a=row.address;
        // Full edges have their own maximal-scope transfer, not an atlas row.
        if(a.kind==HandoffOriginalKind::Edge)continue;
        bool routed=false;
        auto emit=[&](const GridFaceKey& key) {
            charge_node();
            auto it=index.find(key);
            if(it==index.end()) {
                if(!row.carrier)fail("REFINEMENT_OWNER","owner plane missing from assembly","face refinement");
                return;
            }
            if(row.carrier&&!incidence(*row.carrier,key))
                fail("REFINEMENT_INCIDENCE","source does not meet selected face","face refinement");
            execution.reserve(RefinementCapacity::Candidates);
            auto& part=it->second;
            switch(a.kind) {
            case HandoffOriginalKind::Face: part.faces.push_back(a.entity);break;
            case HandoffOriginalKind::Atom: part.atoms.push_back(a.entity);break;
            case HandoffOriginalKind::Point: part.points.push_back(a.entity);break;
            case HandoffOriginalKind::EdgeEvent: part.events.push_back(a.entity);break;
            case HandoffOriginalKind::WalkUse:
            case HandoffOriginalKind::IsolatedUse: part.uses.push_back(i);break;
            case HandoffOriginalKind::Edge: break;
            }
            routed=true;
        };
        if(row.carrier)incident_keys(*row.carrier,emit);
        else if(a.kind==HandoffOriginalKind::Face)owner_keys(prep.faces().at(a.entity),emit);
        else owner_keys(prep.original_boundaries().at(a.entity).face(),emit);
        if(!routed)fail("REFINEMENT_INCIDENCE","original has no incident physical face","face refinement");
    }
    face_sources=std::move(index);
} catch(const Failure& error) {
    const auto& first=execution.retain_failure(error.diagnostic);
    fail(first.code,first.message,first.location);
} catch(const std::exception& error) {
    const auto& first=execution.retain_failure({"REFINEMENT_EXCEPTION",error.what(),"face refinement"});
    fail(first.code,first.message,first.location);
}
AtlasBuilder::AtlasBuilder(const std::vector<BoundaryPreparation>& in,const GridFaceKey& f,JointLimits l,RefinementExecution& e,HandoffBuildContext* h):inputs_(in),face_(f),operation_(l),active_(l),execution_(e),handoff_(h){}
void AtlasBuilder::inspect(){
    if(inputs_.empty()||face_.axis<0||face_.axis>2)fail("REFINEMENT_INPUT","requires actual preparations and a valid target physical face","face refinement");
    execution_.check();charge_record(1+inputs_.size());auto data=std::make_shared<RefinementInventoryData>(RefinementInventoryData{inputs_,face_,{}, {}});
    const auto& first=inputs_.front();const auto& descriptor=FacesAccess::get(first.assembly()).input->descriptor;
    auto append=[&](RefinementInventoryEntry row,const BoundaryCarrier* carrier=nullptr){
        execution_.check();charge_record();const auto id=data->entries.size();
        if(row.disposition==RefinementDisposition::RequiredArc){candidate();charge_record();required_arcs_.push_back(id);}
        if(row.disposition==RefinementDisposition::RequiredPoint){candidate();charge_record();required_points_.push_back(id);}
        if(row.disposition==RefinementDisposition::InteriorBacking){candidate();charge_record();required_backings_.push_back(id);}
        if(row.disposition==RefinementDisposition::OwnedHandoff&&carrier){execution_.reserve(RefinementCapacity::PointUses);data->handoffs.push_back({id,*carrier});}
        data->entries.push_back(std::move(row));
    };
    for(std::size_t i=0;i<inputs_.size();++i){const auto& in=inputs_[i];charge_node();
        if(in.definition_key()!=first.definition_key()||in.request().faces.geometry_version!=first.request().faces.geometry_version)fail("REFINEMENT_SOURCE","definitions or geometry versions differ","face refinement");
        const auto& other=FacesAccess::get(in.assembly()).input->descriptor;auto compatible=compatible_grid_descriptors(descriptor,other);
        if(!compatible){const auto& e=compatible.diagnostics.front();fail(e.code,e.message,e.location); }
        if(!*compatible.value)fail("REFINEMENT_GRID","complete physical grid descriptors differ","face refinement");
        const FaceSourceRows* selected=nullptr;
        bool found=false;
        if(handoff_&&handoff_->face_sources) {
            const auto& index=*handoff_->face_sources;
            if(auto it=index.find(face_);it!=index.end()) {
                selected=&it->second;
                found=true;
            }
        }else{
            for(const auto& f:in.assembly().faces())if(f.key==face_)found=true;
        }
        if(!found)fail("REFINEMENT_FACE","target physical face is absent from an input assembly","face refinement");
        visit_rows(in.faces().size(),selected?&selected->faces:nullptr,[&](std::size_t f){charge_node();const auto& face=in.faces()[f];RefinementInventoryEntry row;row.input=i;row.kind=RefinementInventoryKind::Face;row.face=f;row.disposition=RefinementDisposition::InventoryOnly;row.basis="actual geometric face owner context; spatial obligations belong to its atom/point/use inventory";
            if(face.whole_zero()&&face.grid_face()&&*face.grid_face()==face_){row.disposition=RefinementDisposition::UnsupportedRequired;row.basis="target WholeZero two-dimensional source is outside relative-interior arc refinement";}append(std::move(row));});
        visit_rows(in.atoms().size(),selected?&selected->atoms:nullptr,[&](std::size_t a){charge_node();const auto& atom=in.atoms()[a];auto scope=incidence(atom.carrier(),face_);RefinementInventoryEntry row;row.input=i;row.kind=RefinementInventoryKind::Atom;row.atom=a;row.face=atom.face().id().value;
            if(scope==1){row.disposition=RefinementDisposition::OwnedHandoff;row.basis="exact GridEdge/GridVertex incidence on target perimeter";}
            else if(scope==0){row.disposition=RefinementDisposition::OtherCarrier;row.basis="original carrier is outside target open face";}
            else if(handoff_&&handoff_->legacy_face_atom(in,atom)){row.disposition=RefinementDisposition::OwnedHandoff;row.basis="owned whole SideRoot/canonical B1 correspondence on the actual physical face";}
            else if(atom.dimension()==0&&atom.point()&&ordinary_graph_cut(handoff_,*atom.point(),face_)){
                row.disposition=RefinementDisposition::OwnedHandoff;row.basis="exact two-sided cut on one certified ordinary graph";
            }
            else if(atom.dimension()==0&&atom.point()){row.disposition=RefinementDisposition::RequiredPoint;row.point=atom.point()->id().value;row.basis="actual target-interior original point atom";}
            else if(atom.dimension()==1&&atom.area_boundary()&&atom.area_boundary()->algebraic_partition()&&atom.lift()!=BoundaryLiftKind::SideRoot){row.disposition=RefinementDisposition::RequiredArc;row.basis="target-interior original algebraic atom; factory qualification remains mandatory";}
            else{row.disposition=RefinementDisposition::UnsupportedRequired;row.basis="target-interior side/root or nonalgebraic lift lacks supported whole-arc binding";}append(std::move(row),&atom.carrier());});
        visit_rows(in.points().size(),selected?&selected->points:nullptr,[&](std::size_t p){charge_node();const auto& point=in.points()[p];const auto scope=incidence(point.carrier(),face_);RefinementInventoryEntry row;row.input=i;row.kind=RefinementInventoryKind::Point;row.point=p;row.face=point.face().id().value;
            if(scope==2&&ordinary_graph_cut(handoff_,point,face_)){
                row.disposition=RefinementDisposition::OwnedHandoff;row.basis="exact two-sided cut on one certified ordinary graph";
            }else{
                row.disposition=scope==2?RefinementDisposition::RequiredPoint:scope==1?RefinementDisposition::OwnedHandoff:RefinementDisposition::OtherCarrier;
                row.basis=scope==2?"actual original interior point occurrence":"exact original point carrier incidence";
            }
            append(std::move(row),&point.carrier());});
        visit_rows(in.edge_events().size(),selected?&selected->events:nullptr,[&](std::size_t e){charge_node();const auto& event=in.edge_events()[e];BoundaryCarrier carrier=event.edge;RefinementInventoryEntry row;row.input=i;row.kind=RefinementInventoryKind::EdgeEvent;row.edge_event=e;row.disposition=incidence(carrier,face_)==1?RefinementDisposition::OwnedHandoff:RefinementDisposition::OtherCarrier;row.basis="actual edge event with owned original analysis";append(std::move(row),&carrier);});
        auto visit_use=[&](std::size_t o,std::size_t a,std::size_t w,std::size_t u,bool isolated){
            const auto& original=in.original_boundaries().at(o);
            const auto& ancestor=original.ancestors().at(a);
            const auto raw=[&](std::size_t entity,OriginalUseRole role,const std::optional<BoundaryAtomRef>& atom){
                charge_node();RefinementInventoryEntry row;row.input=i;row.kind=isolated?RefinementInventoryKind::IsolatedUse:RefinementInventoryKind::WalkUse;row.original=o;row.ancestor=a;if(!isolated)row.walk=w;row.use=u;row.face=original.face().id().value;
                if(atom){row.atom=atom->id().value;const auto scope=incidence(atom->carrier(),face_);row.disposition=scope==2?(isolated?RefinementDisposition::RequiredPoint:RefinementDisposition::RequiredArc):scope==1?RefinementDisposition::OwnedHandoff:RefinementDisposition::OtherCarrier;if(scope==2&&handoff_&&handoff_->legacy_face_atom(in,*atom))row.disposition=RefinementDisposition::OwnedHandoff;if(isolated&&atom->point())row.point=atom->point()->id().value;row.basis="unchanged original BoundaryAtom use occurrence";}
                else if(role==OriginalUseRole::InteriorBacking){
                    if(original_on_face(original,entity,face_)){row.disposition=RefinementDisposition::InteriorBacking;row.basis="actual original backing on this physical plane";}
                    else if(original.face().cell_root()){
                        const auto& partition=*original.algebraic_partition();const auto& stratum=partition.strata().at(entity);bool endpoint=false;
                        for(const auto& sign:stratum.signs)if(sign.sign==Sign::Zero)endpoint=true;
                        if(endpoint){row.disposition=RefinementDisposition::OtherCarrier;row.basis="actual zero endpoint trace lifts this whole raw stratum to another endpoint plane";}
                        else if(stratum.request_interior&&partition.supports().at(entity).request_edges.empty()&&original.face().owning_cell()->monotonicity()){
                            row.disposition=RefinementDisposition::OtherCarrier;row.basis="selected D interior with both endpoint traces nonzero and original strict fiber: lift lies inside cell, away from every grid face";
                        }else{row.disposition=RefinementDisposition::UnsupportedRequired;row.basis="raw projection backing has no certified target-plane exclusion or supported physical lift";}
                    }
                    else{row.disposition=RefinementDisposition::OtherCarrier;row.basis="raw backing belongs to another actual GridPatch plane";}
                }else{row.disposition=RefinementDisposition::UnsupportedRequired;row.basis="original use has no supported atom or backing";}
                if(atom)append(std::move(row),&atom->carrier());else append(std::move(row));
            };
            if(isolated) {
                const auto& item=ancestor.isolated_points.at(u);
                raw(item.source_point,item.role,item.atom);
            }else{
                const auto& item=ancestor.walks.at(w).uses.at(u);
                raw(item.source_stratum,item.role,item.atom);
            }
        };
        if(selected) {
            for(auto pos:selected->uses) {
                const auto& address=handoff_->ledger->original().at(pos).address;
                visit_use(address.entity,address.ancestor.value(),address.walk.value_or(0),
                          address.use.value(),address.kind==HandoffOriginalKind::IsolatedUse);
            }
        }else{
            for(std::size_t o=0;o<in.original_boundaries().size();++o){
                const auto& original=in.original_boundaries()[o];
                for(std::size_t a=0;a<original.ancestors().size();++a){
                    const auto& ancestor=original.ancestors()[a];
                    for(std::size_t w=0;w<ancestor.walks.size();++w)
                        for(std::size_t u=0;u<ancestor.walks[w].uses.size();++u)visit_use(o,a,w,u,false);
                    for(std::size_t u=0;u<ancestor.isolated_points.size();++u)visit_use(o,a,0,u,true);
                }
            }
        }
    }
    inventory_=RefinementAccess::inventory(std::move(data));
}
std::vector<PhysicalFaceAtlasRef> AtlasBuilder::candidates(){std::vector<PhysicalFaceAtlasRef> result;
    const auto accept=[&](std::size_t i,const CanonicalGridFace& face){
        const auto* p=face.analysis.algebraic_partition();if(!p||p->completeness()!=LineCompleteness::Complete)return;
        candidate();execution_.reserve(RefinementCapacity::Charts);charge_record(3);auto context=std::make_shared<const JointSourceContext>(JointSourceContext{BoundaryAccess::input(inputs_[i]),face_,intersect_limits(operation_,joint_limits(p->request()))});
        result.push_back(RefinementAccess::atlas(std::make_shared<const PhysicalFaceAtlasData>(PhysicalFaceAtlasData{i,face.analysis,*p,face.chart,std::move(context)})));
    };
    if(handoff_&&handoff_->face_sources) {
        const auto position=handoff_->face_sources->at(face_).canonical;
        accept(0,inputs_.front().assembly().faces().at(position));
    }else{
        for(std::size_t i=0;i<inputs_.size();++i)
            for(const auto& face:inputs_[i].assembly().faces())if(face.key==face_)accept(i,face);
    }
    return result;
}
RefinementSourceArcRef AtlasBuilder::original_source(std::size_t row,const PhysicalFaceAtlasRef& atlas){const auto& entry=inventory_->entries().at(row);const auto& prep=inputs_.at(entry.input);const auto& atom=prep.atoms().at(*entry.atom);
    auto binding=execution_.invoke([&]{return bind_original_arc(prep,atom,intersect_limits(operation_,atlas.context()->limits),execution_.work());});
    std::vector<RefinementUseOccurrence> uses;for(const auto& use:binding->occurrences){
        std::size_t original=0;while(original<prep.original_boundaries().size()&&prep.original_boundaries()[original].face().id()!=use.owner.face().id())++original;
        if(original==prep.original_boundaries().size())fail("REFINEMENT_USE_OWNER","bound use lacks its actual original owner","face refinement");
        execution_.reserve(RefinementCapacity::Uses);uses.push_back({entry.input,original,use.ancestor,use.walk,use.use,use.owner,use.walk_direction,false});}
    charge_record(2);std::shared_ptr<const JointArcSupport> support(binding,&binding->arc);
    return RefinementAccess::source(std::make_shared<const RefinementSourceArcData>(RefinementSourceArcData{RefinementSourceKind::BoundaryAtom,entry.input,atom,std::nullopt,binding->partition,atom.area_boundary()->entity(),binding->chart,std::move(support),*atom.parameter_axis(),binding->embedding_direction,std::move(uses),binding->context,binding,std::nullopt}));
}
RefinementSourceArcRef AtlasBuilder::backing_source(std::size_t row,const PhysicalFaceAtlasRef& atlas){
    const auto& entry=inventory_->entries().at(row);const auto& original=inputs_.at(entry.input).original_boundaries().at(*entry.original);const auto& ancestor=original.ancestors().at(*entry.ancestor);
    if(entry.kind==RefinementInventoryKind::IsolatedUse)need("REFINEMENT_ISOLATED_BACKING_UNSUPPORTED",FaceRefinementState::UnsupportedCoverage,row);
    const auto& use=ancestor.walks.at(*entry.walk).uses.at(*entry.use);FaceChart chart;
    if(use.role!=OriginalUseRole::InteriorBacking||use.atom||!original_on_face(original,use.source_stratum,face_,&chart))fail("REFINEMENT_BACKING_QUALIFICATION","backing does not retain its actual physical owner/indices","face refinement");
    const auto& p=*original.algebraic_partition();const auto& cell=p.supports().at(use.source_stratum);if(!cell.arc)need("REFINEMENT_BACKING_NOT_ARC",FaceRefinementState::UnsupportedCoverage,row);
    const auto& a=*cell.arc;const auto& lo=*p.supports().at(a.endpoints[0]).point;const auto& hi=*p.supports().at(a.endpoints[1]).point;
    copy_point(lo);copy_point(hi);charge_record(2+a.carrier.terms.size());auto support=std::make_shared<const JointArcSupport>(JointArcSupport{a.carrier,{lo,hi},a.vertical,a.interior_branch,a.endpoint_branches});
    const auto limits_=intersect_limits(intersect_limits(operation_,joint_limits(p.request())),atlas.context()->limits);AlgebraicJointWorkspace kernel(execution_.work(),limits_);(void)execution_.invoke([&]{return kernel.restore_arc(*support);});
    charge_record(2);auto context=std::make_shared<const JointSourceContext>(JointSourceContext{BoundaryAccess::get(original.face()).input,face_,limits_});
    std::vector<RefinementUseOccurrence> occurrences;
    for(std::size_t aidx=0;aidx<original.ancestors().size();++aidx)for(std::size_t w=0;w<original.ancestors()[aidx].walks.size();++w)for(std::size_t u=0;u<original.ancestors()[aidx].walks[w].uses.size();++u){const auto& actual=original.ancestors()[aidx].walks[w].uses[u];if(actual.role==OriginalUseRole::InteriorBacking&&actual.source_stratum==use.source_stratum){execution_.reserve(RefinementCapacity::Uses);occurrences.push_back({entry.input,*entry.original,aidx,w,u,original,actual.direction,false});}}
    return RefinementAccess::source(std::make_shared<const RefinementSourceArcData>(RefinementSourceArcData{RefinementSourceKind::InteriorBacking,entry.input,std::nullopt,original,p,use.source_stratum,chart,std::move(support),chart.axes[a.vertical?1:0],original.embedding_direction(),std::move(occurrences),std::move(context),std::nullopt,std::nullopt}));
}
RefinementSourceArcRef AtlasBuilder::atlas_source(const PhysicalFaceAtlasRef& atlas,std::size_t stratum){const auto& p=atlas.partition();const auto& a=*p.supports().at(stratum).arc;
    const auto& lo=*p.supports().at(a.endpoints[0]).point;const auto& hi=*p.supports().at(a.endpoints[1]).point;copy_point(lo);copy_point(hi);charge_record(3+a.carrier.terms.size());
    auto support=std::make_shared<const JointArcSupport>(JointArcSupport{a.carrier,{lo,hi},a.vertical,a.interior_branch,a.endpoint_branches});
    return RefinementAccess::source(std::make_shared<const RefinementSourceArcData>(RefinementSourceArcData{RefinementSourceKind::AtlasStratum,atlas.input_ordinal(),std::nullopt,std::nullopt,p,stratum,atlas.chart(),std::move(support),atlas.chart().axes[a.vertical?1:0],atlas.chart().normal_axis==1?-1:1,{},atlas.context(),std::nullopt,atlas}));
}
FaceRefinementRef AtlasBuilder::attempt(const PhysicalFaceAtlasRef& atlas){
    active_=intersect_limits(operation_,atlas.context()->limits);points_.clear();std::vector<RefinementSourceArcRef> sources;
    for(auto row:required_arcs_){const auto& e=inventory_->entries()[row];bool present=false;for(const auto& s:sources)if(s.kind()==RefinementSourceKind::BoundaryAtom&&s.input_ordinal()==e.input&&s.atom()->id().value==*e.atom)present=true;
        if(!present){candidate();charge_record();sources.push_back(original_source(row,atlas));}}
    for(auto row:required_backings_){const auto& e=inventory_->entries()[row];bool present=false;
        const auto& original=inputs_[e.input].original_boundaries()[*e.original];
        std::size_t id=e.kind==RefinementInventoryKind::IsolatedUse?original.ancestors()[*e.ancestor].isolated_points[*e.use].source_point:original.ancestors()[*e.ancestor].walks[*e.walk].uses[*e.use].source_stratum;
        for(const auto& s:sources)if(s.kind()==RefinementSourceKind::InteriorBacking&&s.input_ordinal()==e.input&&s.stratum()==id&&s.original_boundary()->face().id()==original.face().id())present=true;
        if(!present){candidate();charge_record();sources.push_back(backing_source(row,atlas));}}
    // All operations in this candidate use the intersection of every source's
    // structural limits. Resource counters remain the one current parent work.
    auto limit=intersect_limits(operation_,atlas.context()->limits);for(const auto& s:sources)limit=intersect_limits(limit,s.context()->limits);
    active_=limit;AlgebraicJointWorkspace kernel(execution_.work(),limit);const auto& partition=atlas.partition();
    std::vector<QualifiedArcFragmentRef> atlas_arcs;std::vector<std::vector<QualifiedArcFragmentRef>> canonical_sources;
    for(const auto& cell:partition.strata())if(cell.dimension==0&&partition.supports().at(cell.id).point){auto p=atlas_point(atlas,cell.id);(void)point_class(p,atlas.chart(),cell.id);}
    for(const auto& cell:partition.strata())if(cell.dimension==1&&cell.request_interior&&partition.supports().at(cell.id).arc&&partition.supports()[cell.id].request_edges.empty()){
        candidate();charge_record();atlas_arcs.push_back(whole(atlas_source(atlas,cell.id)));}
    for(const auto& source:sources){auto pieces=canonical(whole(source),atlas.chart());charge_record();canonical_sources.push_back(std::move(pieces));}
    // The candidate must cover every required original open arc, not merely
    // contain its two ends. Only actual native overlap outputs enter this union.
    for(const auto& pieces:canonical_sources)for(const auto& source:pieces){
        std::vector<JointArcSupport> overlaps;
        for(const auto& target:atlas_arcs){candidate();auto intersections=execution_.invoke([&]{return kernel.intersect(source.support(),target.support());});
            for(auto& intersection:intersections){
                if(auto contact=std::get_if<JointPointContact>(&intersection)){auto p=associated_point(source,contact->point,atlas.chart());(void)point_class(p,atlas.chart());}
                else{auto& overlap=std::get<JointArcSupport>(intersection);proof();
                    for(const auto& endpoint:overlap.endpoints){auto p=associated_point(source,endpoint,atlas.chart());(void)point_class(p,atlas.chart());}
                    candidate();charge_record();overlaps.push_back(std::move(overlap));}
            }
        }
        std::array<const JointArcSupport*,2> original{&source.support(),&source.support()};const int axis=source.support().vertical?1:0;
        proof();execution_.reserve(RefinementCapacity::Candidates,overlaps.size());
        auto covered=native_overlap_union_coverage(original,overlaps.size(),[&](auto i)->const JointArcSupport&{return overlaps[i];},
            [&](const auto& a,const auto& b){candidate();return execution_.invoke([&]{return kernel.compare_coordinates(a,axis,b,axis);});},[&](auto n){execution_.check();charge_record(n);});
        if(!covered.whole[0])need("REFINEMENT_NEED_JOINT_ATLAS",FaceRefinementState::NeedJointAtlas);
        for(const auto& endpoint:source.endpoints())(void)point_class(endpoint,atlas.chart());
    }
    // Actual original points, including isolated 0D objects, are independent
    // mandatory inputs. They must land on an existing event or certified arc.
    for(auto row:required_points_){const auto& entry=inventory_->entries()[row];if(!entry.point)need("REFINEMENT_POINT_UNSUPPORTED",FaceRefinementState::UnsupportedCoverage,row);
        const auto& original=inputs_[entry.input].points().at(*entry.point);const auto& joint=original.evidence().joint;
        if(!joint)need("REFINEMENT_POINT_UNSUPPORTED",FaceRefinementState::UnsupportedCoverage,row);
        auto point=encoding(*joint,atlas.chart());bool mapped=false;
        for(const auto& record:points_)if(record.atlas_event){candidate();auto event=encoding(record.point,atlas.chart());if(execution_.invoke([&]{return kernel.compare_points(point,event);})==0){mapped=true;break;}}
        if(!mapped)for(const auto& arc:atlas_arcs){candidate();if(execution_.invoke([&]{return kernel.classify_point(arc.support(),point);})!=JointContainment::Outside){mapped=true;break;}}
        if(!mapped)need("REFINEMENT_POINT_NEED_JOINT_ATLAS",FaceRefinementState::NeedJointAtlas,row);
        point_origin(point_class(*joint,atlas.chart()),row);
    }
    // Required arc endpoints on the perimeter are also obligations. Their raw
    // point rows remain OwnedHandoff, while the endpoint mapping is retained.
    for(std::size_t row=0;row<inventory_->entries().size();++row){const auto& e=inventory_->entries()[row];if(!e.point)continue;
        const auto& original=inputs_[e.input].points().at(*e.point);if(!original.evidence().joint)continue;
        bool endpoint=false;for(const auto& source:sources)if(source.input_ordinal()==e.input&&source.atom()&&source.atom()->endpoints())for(const auto& end:*source.atom()->endpoints())if(end.id().value==*e.point)endpoint=true;
        if(endpoint)point_origin(point_class(*original.evidence().joint,atlas.chart()),row);
    }
    // Split the actual atlas inventory by every exact source/event cut. Native
    // point association, not an enclosure center, determines each split.
    std::vector<QualifiedArcFragmentRef> pieces;
    for(const auto& original:atlas_arcs){candidate();charge_record();std::vector<QualifiedArcFragmentRef> current{original};
        for(const auto& point:points_){std::vector<QualifiedArcFragmentRef> next;
            for(const auto& part:current){auto children=split(part,point.point);execution_.reserve(RefinementCapacity::Candidates,children.size());charge_record(children.size());for(auto& child:children)next.push_back(std::move(child));}current=std::move(next);}
        execution_.reserve(RefinementCapacity::Candidates,current.size());charge_record(current.size());for(auto& part:current)pieces.push_back(std::move(part));}
    std::vector<GeometricMicroRef> micros;std::vector<RefinementSourceCoverage> coverage;
    for(const auto& s:sources){charge_record();coverage.push_back({s,{},{},{}});}
    for(const auto& piece:pieces){std::vector<RefinementBacking> backings;bool active=false;
        for(std::size_t s=0;s<sources.size();++s){bool found=false;
            for(const auto& source:canonical_sources[s]){candidate();auto intersections=execution_.invoke([&]{return kernel.intersect(piece.support(),source.support());});
                for(auto& intersection:intersections)if(auto overlap=std::get_if<JointArcSupport>(&intersection)){
                    candidate();auto lower=execution_.invoke([&]{return kernel.compare_points(overlap->endpoints[0],piece.support().endpoints[0]);});
                    candidate();auto upper=execution_.invoke([&]{return kernel.compare_points(overlap->endpoints[1],piece.support().endpoints[1]);});
                    if(lower!=0||upper!=0)
                        fail("REFINEMENT_PARTITION_INVARIANT","a native overlap covers only part of an already cut atlas piece","face refinement");
                    if(found)fail("REFINEMENT_DUPLICATE_BACKING","one original source has overlapping canonical children","face refinement");
                    found=true;proof();
                    auto ends=piece.endpoints();copy_arc(*overlap);charge_record();auto support=std::make_shared<const JointArcSupport>(*overlap);
                    auto child=fragment(sources[s],atlas.chart(),std::move(support),std::move(ends),source.parameter_direction(),FragmentProofKind::NativeOverlap,source);
                    execution_.reserve(RefinementCapacity::Restrictions);backings.push_back({s,child,std::move(*overlap),source.parameter_direction()});
                    charge_record(2);coverage[s].pieces.push_back(child);coverage[s].micros.push_back(micros.size());
                    active|=sources[s].kind()==RefinementSourceKind::BoundaryAtom;
                }
            }
        }
        if(atlas_zero(partition,piece.source().stratum())&&!active)need("REFINEMENT_ATLAS_ZERO_WITHOUT_SOURCE",FaceRefinementState::NeedJointAtlas);
        execution_.reserve(RefinementCapacity::Charts);charge_record(2);micros.push_back(RefinementAccess::micro(std::make_shared<const GeometricMicroData>(GeometricMicroData{piece,std::move(backings),active})));
    }
    // Stronger than union coverage: a strict increasing, positive-length source
    // partition with exactly adjacent full joint endpoints and no overlaps.
    for(std::size_t s=0;s<sources.size();++s){proof();auto& covered=coverage[s];const auto& source=sources[s];const int local=source.support().vertical?1:0;
        auto native=[&](const JointPointRef& point){return encoding(point,source.chart());};
        std::sort(covered.pieces.begin(),covered.pieces.end(),[&](const auto& a,const auto& b){candidate();auto first=native(a.endpoints()[a.parameter_direction()>0?0:1]);auto second=native(b.endpoints()[b.parameter_direction()>0?0:1]);return execution_.invoke([&]{return kernel.compare_coordinates(first,local,second,local);})<0;});
        const AlgebraicPointSupport* cursor=&source.support().endpoints[0];std::optional<AlgebraicPointSupport> owned_cursor;
        if(covered.pieces.empty())need("REFINEMENT_EMPTY_SOURCE_PARTITION",FaceRefinementState::NeedJointAtlas);
        // Keep the micro index sequence aligned with its now sorted pieces.
        for(std::size_t p=0;p<covered.pieces.size();++p){execution_.reserve(RefinementCapacity::Candidates,2);const auto& part=covered.pieces[p];auto lo=native(part.endpoints()[part.parameter_direction()>0?0:1]);auto hi=native(part.endpoints()[part.parameter_direction()>0?1:0]);
            auto adjacent=execution_.invoke([&]{return kernel.compare_points(*cursor,lo);});
            auto length=execution_.invoke([&]{return kernel.compare_coordinates(lo,local,hi,local);});
            if(adjacent!=0||length>=0)
                fail("REFINEMENT_STRICT_PARTITION","source partition has a gap, overlap or nonpositive child","face refinement");
            if(p){execution_.reserve(RefinementCapacity::PointUses);covered.cuts.push_back(part.endpoints()[part.parameter_direction()>0?0:1]);}
            owned_cursor=std::move(hi);cursor=&*owned_cursor;
            bool index_found=false;for(std::size_t m=0;m<micros.size();++m)for(const auto& backing:micros[m].backings())if(backing.source_ordinal==s&&&RefinementAccess::get(backing.fragment)==&RefinementAccess::get(part)){covered.micros[p]=m;index_found=true;}
            if(!index_found)fail("REFINEMENT_MICRO_INDEX","source child has no actual geometric micro backing","face refinement");
        }
        candidate();if(execution_.invoke([&]{return kernel.compare_points(*cursor,source.support().endpoints[1]);})!=0)fail("REFINEMENT_STRICT_PARTITION","source upper endpoint is missing","face refinement");
    }
    charge_record();return RefinementAccess::face(std::make_shared<const FaceRefinementData>(FaceRefinementData{*inventory_,atlas,std::move(sources),std::move(points_),std::move(micros),std::move(coverage)}));
}
FaceRefinementOutcome AtlasBuilder::run(){
    inspect();FaceRefinementOutcome out;out.inventory=inventory_;
    for(std::size_t i=0;i<inventory_->entries().size();++i)if(inventory_->entries()[i].disposition==RefinementDisposition::UnsupportedRequired){execution_.check();charge_record();out.issues.push_back({"REFINEMENT_UNSUPPORTED_REQUIRED",i,{}});out.state=FaceRefinementState::UnsupportedCoverage;}
    if(out.state==FaceRefinementState::UnsupportedCoverage)return out;
    auto available=candidates();for(const auto& atlas:available){try{auto result=attempt(atlas);out.state=FaceRefinementState::CompleteInteriorRefinement;out.refinement=std::move(result);return out;}
        catch(const RefinementNeed& need){execution_.check();charge_record();out.issues.push_back({need.code,need.inventory,{}});out.state=need.state;if(need.state!=FaceRefinementState::NeedJointAtlas)return out;}}
    if(available.empty()){charge_record();out.issues.push_back({"REFINEMENT_NEED_JOINT_ATLAS",std::nullopt,{}});}return out;
}
JointOperation<FaceRefinementOutcome> refine_face_boundaries_with_work(const std::vector<BoundaryPreparation>& inputs,const GridFaceKey& face,const JointLimits& limits,RefinementExecution& execution,HandoffBuildContext* handoff){
    auto& work=execution.work();const auto before=work.used;const auto metrics=execution.metrics();JointOperation<FaceRefinementOutcome> out;
    try{execution.check();if(handoff)handoff->require_execution(execution,inputs);AnalysisScope scope(work);AtlasBuilder builder(inputs,face,limits,execution,handoff);out.value=builder.run();}
    catch(const Failure& failure){out.diagnostics.push_back(execution.retain_failure(failure.diagnostic));}
    catch(const std::exception& failure){out.diagnostics.push_back(execution.retain_failure({"REFINEMENT_EXCEPTION",failure.what(),"face refinement"}));}
    out.consumption=difference(work.used,before);out.native_calls=execution.metrics().native-metrics.native;out.reconstructions=execution.metrics().reconstructions-metrics.reconstructions;return out;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:09 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-14 11:18 +0800 | Kunpeng Zhong | edit (Codex-assisted)
