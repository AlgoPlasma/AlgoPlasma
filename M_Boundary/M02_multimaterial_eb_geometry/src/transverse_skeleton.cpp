// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_geometry.hpp"
#include "transverse_location.hpp"
#include <algorithm>
#include <map>
#include <numeric>
#include <set>
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Work;
struct Child {std::size_t atom=0,backing=0;int direction=1;};
struct RawArc {TransverseNativeAddress native;TransverseCarrier carrier;std::array<std::size_t,2> ends;std::vector<Child> children;};
struct RawUse {std::size_t face=0,raw=0,ancestor=0,walk=0,ordinal=0;int direction=1;AreaBoundaryRef original;};
struct Atom {TransverseCarrier carrier;std::array<std::size_t,2> ends;std::vector<TransverseArcOrigin> backing;std::vector<std::size_t> faces;};
struct PointBox {bool available=false;std::array<std::pair<geometry_internal::Q,geometry_internal::Q>,3> bounds;};
struct AtomUse {std::size_t atom=0,backing=0,raw_use=0;int direction=1;};
int parity(const std::array<int,2>& axes,int normal){std::array<int,3> p{axes[0],axes[1],normal};int out=1;for(unsigned a=0;a<3;++a)for(unsigned b=a+1;b<3;++b)if(p[a]>p[b])out=-out;return out;}
struct Skeleton {
    TransverseBuilder& builder;TransverseContext& c;AnalysisWork& work;Work& w;
    std::map<std::pair<std::size_t,std::size_t>,std::size_t> point_map,arc_map;
    std::vector<std::set<std::string>> point_carriers;
    std::vector<PointBox> point_boxes;
    std::vector<RawArc> raw;std::vector<RawUse> raw_uses;std::vector<Atom> atoms;
    std::vector<AtomUse> uses;
    std::vector<std::vector<std::vector<std::size_t>>> cycles;
    std::vector<std::vector<std::size_t>> isolated;
    std::vector<std::size_t> atom_feature;std::vector<int> atom_direction;
    std::size_t known_two_end_raws=0;AnalysisConsumption known_two_end_cost,other_split_cost;
    explicit Skeleton(TransverseBuilder& b):builder(b),c(*b.context),work(b.work),w(b.w()){}
    template<class T>void relate(std::vector<T>& values,const T& value){for(const auto& old:values){w.comparison();if(old==value)return;}builder.relation();values.push_back(value);}
    std::size_t point(TransverseNativeAddress native){
        auto key=std::make_pair(native.chart,native.stratum);auto old=point_map.find(key);if(old!=point_map.end())return old->second;
        if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
        PointBox box;
        const auto& chart=c.charts.at(native.chart);
        AlgebraicJointWorkspace kernel(work,chart.partition.request());
        auto local=transverse_accept(kernel.locate_point(*chart.partition.supports().at(native.stratum).point,"0.0001"));
        if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
        if(!local.lower[0].empty()&&!local.lower[1].empty()){
            auto physical=transverse_position(c,native.chart,std::move(local),"0.0001",work,w);
            if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
            if(physical.exact_bounds){
                // Reliable outer bounds remain useful even when their target
                // width was not reached. Never infer equality from overlap.
                w.record(8);
                for(unsigned axis=0;axis<3;++axis)box.bounds[axis]={w.derived((*physical.exact_bounds)[axis].lower),w.derived((*physical.exact_bounds)[axis].upper)};
                box.available=true;
            }
        }
        std::optional<std::size_t> found;
        for(std::size_t id=0;id<c.features.size();++id){
            w.node();bool disjoint=false;
            if(box.available&&point_boxes[id].available)for(unsigned axis=0;axis<3;++axis){
                w.comparison();const auto& a=box.bounds[axis];const auto& b=point_boxes[id].bounds[axis];
                if(a.second<b.first||b.second<a.first){disjoint=true;break;}
            }
            if(disjoint)continue;
            if(transverse_compare_points(c,native,c.features[id].points.front(),work,w)==0){found=id;break;}
        }
        if(!found){builder.limit(c.features.size(),builder.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");w.record(16);TransverseFeature feature;feature.finite.dimension=0;feature.finite.physical=false;feature.finite.key=builder.key("point/"+std::to_string(native.chart)+"/"+std::to_string(native.stratum));found=c.features.size();c.features.push_back(std::move(feature));point_carriers.emplace_back();w.record(8);point_boxes.push_back(std::move(box));}
        w.record(4);c.features[*found].points.push_back(native);point_map.emplace(key,*found);return *found;
    }
    int orientation(std::size_t face)const{
        const auto& f=c.faces[face];const auto& chart=c.charts[f.chart];
        if(auto lift=std::get_if<TransverseRootEmbedding>(&chart.embedding))return parity(chart.partition.request().axes,c.proof->axis)*c.proof->sources[lift->source].increasing;
        const auto& physical=std::get<TransversePhysicalEmbedding>(chart.embedding);return parity(physical.chart.axes,physical.chart.normal_axis)*(f.finite.source?c.proof->sources[*f.finite.source].increasing:1);
    }
    void collect(){
        w.record(w.product(c.faces.size(),8));cycles.resize(c.faces.size());isolated.resize(c.faces.size());
        for(std::size_t fi=0;fi<c.faces.size();++fi){
            const auto& face=c.faces[fi];const auto& atlas=c.charts[face.chart].partition;const auto& area=*face.finite.area;const auto& selection=*face.finite.selection;
            for(const auto& boundary:area.boundary()){
                if(boundary.dimension()==0)point({face.chart,boundary.entity()});
                else if(boundary.dimension()==1){const auto& arc=*atlas.supports()[boundary.entity()].arc;for(auto endpoint:arc.endpoints)point({face.chart,endpoint});}
            }
            for(auto ancestor:selection.components().at(area.component()).strata){
                const auto& support=atlas.supports()[ancestor];if(!support.face)continue;
                for(std::size_t wi=0;wi<support.face->walks.size();++wi)for(std::size_t ui=0;ui<support.face->walks[wi].size();++ui){
                    const auto& use=support.face->walks[wi][ui];
                    auto boundary=std::find_if(area.boundary().begin(),area.boundary().end(),[&](const auto& value){return value.dimension()==1&&value.entity()==use.stratum;});
                    if(boundary==area.boundary().end())continue;
                    auto key=std::make_pair(face.chart,use.stratum);auto found=arc_map.find(key);std::size_t id;
                    if(found==arc_map.end()){
                        const auto& arc=*atlas.supports()[use.stratum].arc;auto carrier=transverse_carrier(c,fi,use.stratum,w);
                        std::array<std::size_t,2> ends{point({face.chart,arc.endpoints[0]}),point({face.chart,arc.endpoints[1]})};
                        for(auto p:ends){w.record(carrier.key.size()+1);point_carriers[p].insert(carrier.key);}
                        w.record(16);id=raw.size();raw.push_back({{face.chart,use.stratum},std::move(carrier),ends,{}});arc_map.emplace(key,id);
                    }else id=found->second;
                    w.record(16);raw_uses.push_back({fi,id,ancestor,wi,ui,use.direction*orientation(fi),*boundary});
                }
            }
        }
    }
    bool same_trim(const Atom& old,const TransverseArcOrigin& actual){
        if(old.carrier.kind!=TransverseCarrierKind::OriginalRootOnPlane||!old.carrier.fixed[c.proof->axis])return true;
        // At a fiber-normal physical cut there may be multiple different arcs
        // with the same endpoints. Compare real common-plane finite overlaps.
        const auto& before=old.backing.front();const auto& chart=c.charts[before.native.chart];
        support_internal::require(chart.partition.request().axes==c.proof->axes&&c.charts[actual.native.chart].partition.request().axes==c.proof->axes,"TRANSVERSE_TRIM_FRAME","the actual root/height cut uses the real transverse frame");
        AlgebraicJointWorkspace kernel(work,chart.partition.request());auto hits=transverse_accept(kernel.intersect(before.trim,actual.trim));
        return std::any_of(hits.begin(),hits.end(),[](const auto& hit){return std::holds_alternative<JointArcSupport>(hit);});
    }
    void split(){
        for(auto& original:raw){
            const auto raw_before=work.used;
            const auto& chart=c.charts[original.native.chart];AlgebraicJointWorkspace kernel(work,chart.partition.request());
            auto support=transverse_native_arc(c,original.native,w);std::vector<std::pair<AlgebraicPointSupport,std::size_t>> cuts;
            for(std::size_t pi=0;pi<c.features.size();++pi){
                w.node();if(!point_carriers[pi].count(original.carrier.key))continue;
                std::optional<AlgebraicPointSupport> actual;
                if(pi==original.ends[0]||pi==original.ends[1]){
                    // This address is the original raw's own native endpoint,
                    // already associated with this canonical physical point.
                    const auto end=pi==original.ends[0]?0u:1u;
                    w.record(transverse_copy_cost(support.endpoints[end],w));
                    actual=support.endpoints[end];
                }else{
                    bool same_chart=false;
                    for(const auto& origin:c.features[pi].points)if(origin.chart==original.native.chart){same_chart=true;actual=transverse_point_on_arc(c,original.native,origin,work,w);break;}
                    // An actual same-chart Outside proof decides this physical
                    // point too; another alias must not repeat its transport.
                    if(!same_chart)for(const auto& origin:c.features[pi].points){actual=transverse_point_on_arc(c,original.native,origin,work,w);if(actual)break;}
                }
                if(actual){w.record(w.sum(4,transverse_copy_cost(*actual,w)));cuts.emplace_back(std::move(*actual),pi);}
            }
            auto axis=support.vertical?1:0;
            const bool own_two=cuts.size()==2&&((cuts[0].second==original.ends[0]&&cuts[1].second==original.ends[1])||(cuts[1].second==original.ends[0]&&cuts[0].second==original.ends[1]));
            if(own_two){
                // Native arc endpoints and original.ends share their declared
                // increasing native-parameter order. With no real interior cut,
                // the complete finite support is already the required child.
                if(cuts[0].second!=original.ends[0])std::swap(cuts[0],cuts[1]);
            }else std::sort(cuts.begin(),cuts.end(),[&](const auto& a,const auto& b){return transverse_accept(kernel.compare_coordinates(a.first,axis,b.first,axis))<0;});
            support_internal::require(cuts.size()>=2,"TRANSVERSE_ATOMIC_COVERAGE","every actual raw arc retains both real end occurrences");
            w.record(transverse_copy_cost(support,w));std::vector<JointArcSupport> pieces{support};
            if(!own_two)for(const auto& cut:cuts)for(std::size_t index=0;index<pieces.size();++index){
                auto hit=transverse_accept(kernel.classify_point(pieces[index],cut.first));
                if(hit!=JointContainment::Interior)continue;
                auto divided=transverse_accept(kernel.split(pieces[index],cut.first));
                support_internal::require(divided.kind==JointSplitKind::Interior&&divided.pieces.size()==2,"TRANSVERSE_ATOMIC_COVERAGE","a real interior native split must cover its original trim exactly twice");
                pieces[index]=std::move(divided.pieces[0]);w.record(1);pieces.push_back(std::move(divided.pieces[1]));break;
            }
            if(!own_two)std::sort(pieces.begin(),pieces.end(),[&](const auto& a,const auto& b){return transverse_accept(kernel.compare_coordinates(a.endpoints[0],axis,b.endpoints[0],axis))<0;});
            for(auto& piece:pieces){
                std::array<std::size_t,2> ends=own_two?original.ends:std::array<std::size_t,2>{};
                if(!own_two)for(unsigned end=0;end<2;++end){bool found=false;for(const auto& cut:cuts)if(transverse_accept(kernel.compare_points(piece.endpoints[end],cut.first))==0){ends[end]=cut.second;found=true;break;}support_internal::require(found,"TRANSVERSE_ATOMIC_ENDPOINT","each finite child endpoint must resolve the true owning global point");}
                TransverseArcOrigin actual{original.native,ends,1,std::move(piece)};std::optional<std::size_t> atom;
                for(std::size_t id=0;id<atoms.size();++id){w.comparison();const auto& a=atoms[id];if(a.carrier.key!=original.carrier.key)continue;if(!((a.ends==ends)||(a.ends[0]==ends[1]&&a.ends[1]==ends[0])))continue;if(same_trim(a,actual)){atom=id;break;}}
                if(!atom){w.record(original.carrier.key.size()+32);atom=atoms.size();atoms.push_back({original.carrier,ends,{},{}});}
                auto& record=atoms[*atom];auto backing=record.backing.size();w.record(w.sum(8,transverse_copy_cost(actual.trim,w)));record.backing.push_back(std::move(actual));
                w.record(3);original.children.push_back({*atom,backing,record.ends==ends?1:-1});
            }
            if(cuts.size()==2&&cuts[0].second==original.ends[0]&&cuts[1].second==original.ends[1]){++known_two_end_raws;add_consumption(known_two_end_cost,difference(work.used,raw_before));}
            else add_consumption(other_split_cost,difference(work.used,raw_before));
        }
        for(std::size_t ri=0;ri<raw_uses.size();++ri){
            const auto& use=raw_uses[ri];const auto& children=raw[use.raw].children;
            for(std::size_t i=0;i<children.size();++i){const auto& child=children[use.direction>0?i:children.size()-1-i];w.record(4);uses.push_back({child.atom,child.backing,ri,use.direction*child.direction});relate(atoms[child.atom].faces,use.face);}
        }
        for(auto& atom:atoms)std::sort(atom.faces.begin(),atom.faces.end());
    }
    std::size_t start(const AtomUse& use)const{return atoms[use.atom].ends[use.direction>0?0:1];}
    std::size_t end(const AtomUse& use)const{return atoms[use.atom].ends[use.direction>0?1:0];}
    std::size_t successor(std::size_t fi,std::size_t incoming,const std::vector<std::size_t>& candidates){
        const auto& in=uses[incoming];const auto& ru=raw_uses[in.raw_use];const auto& native=raw[ru.raw].native;
        const auto& chart=c.charts[native.chart];const auto& atlas=chart.partition;const auto& support=atoms[in.atom].backing[in.backing];
        const auto& actual=support.trim.endpoints[ru.direction>0?1:0];AlgebraicJointWorkspace kernel(work,atlas.request());const AlgebraicEvent* event=nullptr;
        for(const auto& e:atlas.events())if(transverse_accept(kernel.compare_points(actual,*atlas.supports()[e.point].point))==0){event=&e;break;}
        support_internal::require(event&&!event->branches.empty()&&event->sectors.size()==event->branches.size(),"TRANSVERSE_WALK_EVENT_UNSUPPORTED","ambiguous physical continuation needs its actual native endpoint sectors");
        std::optional<std::size_t> enter;
        for(std::size_t branch=0;branch<event->branches.size();++branch)if(event->branches[branch].arc==native.stratum&&event->branches[branch].direction==-ru.direction){support_internal::require(!enter,"TRANSVERSE_WALK_GERM_UNSUPPORTED","one actual incoming native germ required");enter=branch;}
        support_internal::require(enter.has_value(),"TRANSVERSE_WALK_GERM_UNSUPPORTED","incoming finite boundary must retain its actual native germ");
        const auto& face=c.faces[fi];const auto& selected=face.finite.selection->components().at(face.finite.area->component()).strata;
        auto selected_sector=[&](std::size_t i){auto id=event->sectors[i].face;w.comparison();return id&&std::find(selected.begin(),selected.end(),*id)!=selected.end();};
        const auto count=event->branches.size();auto branch=*enter;bool found=false;const bool left=orientation(fi)>0;
        for(std::size_t step=0;step<count;++step){w.node();auto sector=left?(branch+count-1)%count:branch;support_internal::require(selected_sector(sector),"TRANSVERSE_WALK_SECTOR_UNSUPPORTED","incoming boundary must border its real selected face sector");branch=left?(branch+count-1)%count:(branch+1)%count;auto next=left?(branch+count-1)%count:branch;if(!selected_sector(next)){found=true;break;}}
        support_internal::require(found,"TRANSVERSE_WALK_SECTOR_UNSUPPORTED","selected native sector must reach a true outgoing boundary");
        std::optional<std::size_t> result;
        for(auto candidate:candidates){const auto& out=raw_uses[uses[candidate].raw_use];if(raw[out.raw].native.stratum==event->branches[branch].arc&&out.direction==event->branches[branch].direction){support_internal::require(!result,"TRANSVERSE_WALK_SECTOR_UNSUPPORTED","one real outgoing occurrence per selected sector required");result=candidate;}}
        support_internal::require(result.has_value(),"TRANSVERSE_WALK_SECTOR_UNSUPPORTED","a real outgoing occurrence must retain the selected native sector");return *result;
    }
    void walk(){
        for(std::size_t fi=0;fi<c.faces.size();++fi){
            std::set<std::size_t> remaining;for(std::size_t i=0;i<uses.size();++i)if(raw_uses[uses[i].raw_use].face==fi){w.record();remaining.insert(i);}
            while(!remaining.empty()){
                auto first=*remaining.begin(),current=first;std::vector<std::size_t> cycle;
                for(;;){
                    w.node();support_internal::require(remaining.erase(current)==1,"TRANSVERSE_WALK_COVERAGE","consume every actual boundary occurrence exactly once");w.record();cycle.push_back(current);
                    std::vector<std::size_t> next;for(auto candidate:remaining)if(start(uses[candidate])==end(uses[current])){w.record();next.push_back(candidate);}
                    if(start(uses[first])==end(uses[current])){w.record();next.push_back(first);}
                    support_internal::require(!next.empty(),"TRANSVERSE_WALK_OPEN_UNSUPPORTED","the actual finite face boundary must close");
                    auto following=next.size()==1?next.front():successor(fi,current,next);if(following==first)break;current=following;
                }
                w.record();cycles[fi].push_back(std::move(cycle));
            }
            const auto& face=c.faces[fi];
            for(const auto& boundary:face.finite.area->boundary())if(boundary.dimension()==0){
                auto pi=point_map.at({face.chart,boundary.entity()});bool on_cycle=false;
                for(const auto& cycle:cycles[fi])for(auto ui:cycle)on_cycle|=start(uses[ui])==pi||end(uses[ui])==pi;
                if(!on_cycle){relate(isolated[fi],pi);c.features[pi].finite.physical=true;}
            }
        }
    }
    void features();
    void occurrences();
    void closure();
};
void Skeleton::features(){
    const auto point_count=c.features.size();w.record(w.sum(w.product(point_count,4),w.product(atoms.size(),8)));
    std::vector<std::vector<std::size_t>> incident(point_count);
    for(std::size_t ai=0;ai<atoms.size();++ai)for(auto pi:atoms[ai].ends){w.record();incident[pi].push_back(ai);}
    std::vector<std::size_t> parent(atoms.size());std::iota(parent.begin(),parent.end(),0);
    auto root=[&](std::size_t a){while(parent[a]!=a){w.node();a=parent[a];}return a;};
    for(std::size_t pi=0;pi<point_count;++pi){
        auto& point=c.features[pi].finite;const auto& edges=incident[pi];
        if(edges.size()!=2){point.physical=true;continue;}
        const auto& a=atoms[edges[0]];const auto& b=atoms[edges[1]];
        if(point.physical||a.carrier.key!=b.carrier.key||a.faces!=b.faces){point.physical=true;continue;}
        auto x=root(edges[0]),y=root(edges[1]);if(x!=y)parent[y]=x;
    }
    std::map<std::size_t,std::vector<std::size_t>> groups;
    for(std::size_t ai=0;ai<atoms.size();++ai){w.record();groups[root(ai)].push_back(ai);}
    atom_feature.resize(atoms.size());atom_direction.resize(atoms.size());
    for(const auto& item:groups){
        const auto& group=item.second;std::vector<std::pair<std::size_t,std::size_t>> formal;
        for(auto ai:group)for(auto endpoint:atoms[ai].ends)if(c.features[endpoint].finite.physical){w.record(2);formal.emplace_back(endpoint,ai);}
        support_internal::require(formal.empty()||formal.size()==2,"TRANSVERSE_FEATURE_ENDS_UNSUPPORTED","an actual complete feature retains zero closed or two ordered endpoint occurrences");
        const bool closed=formal.empty();std::size_t at=0,edge=group.front();
        if(!closed){
            auto a=formal[0],b=formal[1];auto order=transverse_compare_points(c,c.features[a.first].points.front(),c.features[b.first].points.front(),work,w);
            if(order<=0){at=a.first;edge=a.second;}else{at=b.first;edge=b.second;}
        }else{
            at=atoms[edge].ends[0];
            for(auto ai:group)for(auto endpoint:atoms[ai].ends)if(transverse_compare_points(c,c.features[endpoint].points.front(),c.features[at].points.front(),work,w)<0){at=endpoint;edge=ai;}
            std::vector<std::size_t> choices;for(auto ai:group)if(atoms[ai].ends[0]==at||atoms[ai].ends[1]==at){w.record();choices.push_back(ai);}
            support_internal::require(choices.size()==2,"TRANSVERSE_CLOSED_FEATURE_UNSUPPORTED","a complete closed regular curve has two real local continuation germs");
            auto other=[&](std::size_t ai){return atoms[ai].ends[0]==at?atoms[ai].ends[1]:atoms[ai].ends[0];};
            auto order=transverse_compare_points(c,c.features[other(choices[0])].points.front(),c.features[other(choices[1])].points.front(),work,w);
            if(order==0){
                const auto& a=atoms[choices[0]].backing.front();const auto& b=atoms[choices[1]].backing.front();
                support_internal::require(!a.trim.vertical&&!b.trim.vertical&&a.endpoints[0]==at&&b.endpoints[0]==at,"TRANSVERSE_CLOSED_CANONICAL_UNSUPPORTED","closed canonical tie needs actual same-side native endpoint germs");
                AlgebraicJointWorkspace kernel(work,c.charts[a.native.chart].partition.request());
                order=transverse_accept(kernel.compare_same_side_germs(a.trim,JointArcEnd::Lower,b.trim,JointArcEnd::Lower,a.trim.endpoints[0],JointGermSide::Right));
                support_internal::require(order!=0,"TRANSVERSE_CLOSED_CANONICAL_UNSUPPORTED","distinct real closed-curve germs required");
            }
            edge=order<0?choices[0]:choices[1];
        }
        auto first=at;std::set<std::size_t> remaining;w.record(group.size());remaining.insert(group.begin(),group.end());
        TransverseFeature feature;feature.finite.dimension=1;feature.finite.physical=true;feature.closed=closed;feature.finite.key=builder.key("curve/"+std::to_string(item.first));
        feature.faces=atoms[group.front()].faces;w.record(feature.faces.size());
        if(!closed){w.record(2);feature.finite.endpoints.push_back(first);}
        const auto id=c.features.size();
        for(;;){
            w.node();support_internal::require(remaining.erase(edge)==1,"TRANSVERSE_FEATURE_COVERAGE","every actual atomic domain traversed exactly once");
            const auto& atom=atoms[edge];int direction=atom.ends[0]==at?1:-1;atom_feature[edge]=id;atom_direction[edge]=direction;
            w.record(w.sum(16,transverse_copy_cost(atom.backing.front().trim,w)));
            auto origin=atom.backing.front();origin.parameter_direction=(origin.endpoints[0]==at?1:-1);
            const auto& chart=c.charts[origin.native.chart];int axis=chart.partition.request().axes[origin.trim.vertical?1:0];
            if(feature.arcs.empty())feature.finite.parameter_axis=axis;
            feature.arcs.push_back(std::move(origin));feature.chart_directions.push_back(feature.arcs.back().parameter_direction);
            std::vector<TransverseArcOrigin> backing;w.record(atom.backing.size());
            for(const auto& value:atom.backing){w.record(w.sum(8,transverse_copy_cost(value.trim,w)));auto copy=value;copy.parameter_direction=copy.endpoints[0]==at?1:-1;backing.push_back(std::move(copy));}
            feature.backings.push_back(std::move(backing));
            at=atom.ends[direction>0?1:0];
            if((!closed&&c.features[at].finite.physical)||(closed&&at==first))break;
            std::optional<std::size_t> next;
            for(auto candidate:incident[at])if(remaining.count(candidate)){support_internal::require(!next,"TRANSVERSE_FEATURE_CONTINUATION_UNSUPPORTED","regular internal native seam has one actual successor");next=candidate;}
            support_internal::require(next.has_value(),"TRANSVERSE_FEATURE_COVERAGE","complete geometric feature cannot end at an artificial chart seam");edge=*next;
        }
        support_internal::require(remaining.empty(),"TRANSVERSE_FEATURE_COVERAGE","the exact continuation consumes the complete owning curve");
        if(!closed){w.record();feature.finite.endpoints.push_back(at);}
        builder.limit(c.features.size(),builder.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");w.record();c.features.push_back(std::move(feature));
    }
}
void Skeleton::occurrences(){
    auto append=[&](OrderedOccurrence occurrence,TransverseOccurrenceSupport support){
        w.record(16);auto id=c.occurrences.size();c.occurrences.push_back(std::move(occurrence));c.occurrence_supports.push_back(std::move(support));return id;
    };
    // Original donor occurrences stay distinct from the geometric traversal.
    for(std::size_t ui=0;ui<uses.size();++ui){
        const auto& actual=uses[ui];const auto& raw_use=raw_uses[actual.raw_use];auto& face=c.faces[raw_use.face];const auto& support=atoms[actual.atom].backing[actual.backing];
        const auto direction=actual.direction*atom_direction[actual.atom];
        for(std::size_t donor=0;donor<face.donors.size();++donor){
            auto original=std::find_if(face.donors[donor].projection.area.boundary().begin(),face.donors[donor].projection.area.boundary().end(),[&](const auto& b){return b.dimension()==1&&b.entity()==raw[raw_use.raw].native.stratum;});
            support_internal::require(original!=face.donors[donor].projection.area.boundary().end(),"TRANSVERSE_DONOR_BOUNDARY","every original child owns an actual donor boundary occurrence");
            OrderedOccurrence use;use.face=raw_use.face;use.feature=atom_feature[actual.atom];use.plane=support.native.chart;use.donor_face=donor;use.ancestor=raw_use.ancestor;use.walk=raw_use.walk;use.ordinal=raw_use.ordinal;use.direction=direction;use.parameter_direction=direction;
            use.original.push_back(*original);use.strata.push_back(support.native.stratum);use.endpoint_features={start(actual),end(actual)};
            w.record(w.sum(8,transverse_copy_cost(support.trim,w)));TransverseOccurrenceSupport finite;finite.arcs.push_back(support);
            auto id=append(std::move(use),std::move(finite));w.record();face.finite.original_occurrences.push_back(id);
        }
    }
    for(std::size_t fi=0;fi<c.faces.size();++fi){
        auto& face=c.faces[fi];
        for(std::size_t donor=0;donor<face.donors.size();++donor)for(const auto& boundary:face.donors[donor].projection.area.boundary())if(boundary.dimension()==0){
            auto pi=point_map.at({face.chart,boundary.entity()});OrderedOccurrence use;use.face=fi;use.feature=pi;use.plane=face.chart;use.donor_face=donor;use.direction=use.parameter_direction=0;use.original.push_back(boundary);use.strata.push_back(boundary.entity());
            auto id=append(std::move(use),{{},TransverseNativeAddress{face.chart,boundary.entity()}});w.record();face.finite.original_occurrences.push_back(id);
        }
        for(auto cycle:cycles[fi]){
            support_internal::require(!cycle.empty(),"TRANSVERSE_CYCLE","a real finite boundary cycle cannot be empty");
            auto feature=[&](std::size_t ui){return atom_feature[uses[ui].atom];};
            auto direction=[&](std::size_t ui){return uses[ui].direction*atom_direction[uses[ui].atom];};
            std::size_t rotate=0;bool chosen=false;
            for(std::size_t index=0;index<cycle.size();++index)if(c.features[start(uses[cycle[index]])].finite.physical){rotate=index;chosen=true;break;}
            if(!chosen)for(std::size_t index=0;index<cycle.size();++index)if(feature(cycle[index])!=feature(cycle[(index+cycle.size()-1)%cycle.size()])){rotate=index;break;}
            std::rotate(cycle.begin(),cycle.begin()+rotate,cycle.end());std::vector<std::size_t> complete;
            for(std::size_t begin=0;begin<cycle.size();){
                auto finish=begin+1;auto fi_feature=feature(cycle[begin]);auto dir=direction(cycle[begin]);
                while(finish<cycle.size()&&feature(cycle[finish])==fi_feature&&direction(cycle[finish])==dir&&!c.features[start(uses[cycle[finish]])].finite.physical)++finish;
                const auto& actual=c.features[fi_feature];OrderedOccurrence use;use.face=fi;use.feature=fi_feature;use.direction=dir;use.parameter_direction=dir;
                use.plane=atoms[uses[cycle[begin]].atom].backing[uses[cycle[begin]].backing].native.chart;
                if(!actual.closed){support_internal::require(actual.finite.endpoints.size()==2,"TRANSVERSE_OCCURRENCE_ENDS","actual open endpoint occurrences required");use.endpoint_features={actual.finite.endpoints[dir>0?0:1],actual.finite.endpoints[dir>0?1:0]};}
                TransverseOccurrenceSupport finite;std::set<std::size_t> raw_seen;
                for(auto index=begin;index<finish;++index){
                    const auto& atom_use=uses[cycle[index]];const auto& raw_use=raw_uses[atom_use.raw_use];const auto& backing=atoms[atom_use.atom].backing[atom_use.backing];
                    w.record(w.sum(8,transverse_copy_cost(backing.trim,w)));finite.arcs.push_back(backing);
                    if(raw_seen.insert(atom_use.raw_use).second){w.record(3);use.original.push_back(raw_use.original);use.strata.push_back(backing.native.stratum);}
                }
                auto id=append(std::move(use),std::move(finite));w.record();complete.push_back(id);begin=finish;
            }
            // All native cycles are retained. Hole orientation is proved below
            // using actual same-side native germs, never a floating polygon area.
            w.record(2);face.finite.cycles.push_back(std::move(complete));face.finite.inner.push_back(false);
        }
        for(std::size_t ci=0;ci<cycles[fi].size();++ci){
            const auto& atomic=cycles[fi][ci];const auto& chart=c.charts[face.chart];AlgebraicJointWorkspace kernel(work,chart.partition.request());
            auto native_start=[&](std::size_t ui)->const AlgebraicPointSupport&{const auto& a=uses[ui];const auto& backing=atoms[a.atom].backing[a.backing];return backing.trim.endpoints[raw_uses[a.raw_use].direction>0?0:1];};
            std::size_t minimum=0;
            for(std::size_t i=1;i<atomic.size();++i)if(transverse_accept(kernel.compare_points(native_start(atomic[i]),native_start(atomic[minimum])))<0)minimum=i;
            const auto& out_use=uses[atomic[minimum]];const auto& in_use=uses[atomic[(minimum+atomic.size()-1)%atomic.size()]];
            const auto& outgoing=atoms[out_use.atom].backing[out_use.backing].trim;const auto& incoming=atoms[in_use.atom].backing[in_use.backing].trim;
            if(outgoing.vertical||incoming.vertical)continue;
            const auto& actual=native_start(atomic[minimum]);
            if(transverse_accept(kernel.compare_points(actual,outgoing.endpoints[0]))||transverse_accept(kernel.compare_points(actual,incoming.endpoints[0])))continue;
            auto order=transverse_accept(kernel.compare_same_side_germs(outgoing,JointArcEnd::Lower,incoming,JointArcEnd::Lower,actual,JointGermSide::Right));
            support_internal::require(order!=0,"TRANSVERSE_CYCLE_GERMS_UNSUPPORTED","real inner/outer orientation needs distinct native continuation germs");
            face.finite.inner[ci]=order*orientation(fi)>0;
        }
        for(std::size_t ci=0;ci<face.finite.cycles.size();++ci){
            const auto& cycle=face.finite.cycles[ci];
            for(std::size_t index=0;index<cycle.size();++index){
                auto outgoing=cycle[index],incoming=cycle[(index+cycle.size()-1)%cycle.size()];const auto& edge=c.occurrences[outgoing];if(c.features[edge.feature].closed)continue;
                auto pi=edge.endpoint_features[0];support_internal::require(c.occurrences[incoming].endpoint_features[1]==pi,"TRANSVERSE_POINT_USE","actual incoming and outgoing complete features share this endpoint occurrence");
                OrderedOccurrence point_use;point_use.face=fi;point_use.feature=pi;point_use.plane=c.features[pi].points.front().chart;point_use.direction=point_use.parameter_direction=0;
                auto occurrence=append(std::move(point_use),{{},c.features[pi].points.front()});w.record(3);face.finite.point_uses.push_back({occurrence,incoming,outgoing});
            }
        }
        for(auto pi:isolated[fi]){OrderedOccurrence use;use.face=fi;use.feature=pi;use.plane=c.features[pi].points.front().chart;use.direction=use.parameter_direction=0;auto occurrence=append(std::move(use),{{},c.features[pi].points.front()});w.record();face.finite.isolated.push_back(occurrence);}
    }
}
void Skeleton::closure(){
    for(auto& feature:c.features){feature.faces.clear();feature.components.clear();feature.contacts.clear();}
    for(std::size_t fi=0;fi<c.faces.size();++fi){
        const auto& face=c.faces[fi];
        for(const auto& cycle:face.finite.cycles)for(auto oi:cycle){
            auto feature=c.occurrences[oi].feature;relate(c.features[feature].faces,fi);
            for(auto endpoint:c.features[feature].finite.endpoints)relate(c.features[endpoint].faces,fi);
        }
        for(auto oi:face.finite.isolated)relate(c.features[c.occurrences[oi].feature].faces,fi);
    }
    for(auto& feature:c.features){
        for(auto face:feature.faces)for(auto component:c.faces[face].components)if(component)relate(feature.components,*component);
        std::sort(feature.faces.begin(),feature.faces.end());std::sort(feature.components.begin(),feature.components.end());
        for(std::size_t a=0;a<feature.components.size();++a)for(std::size_t b=a+1;b<feature.components.size();++b){
            auto x=feature.components[a],y=feature.components[b];bool face_pair=false;
            for(auto fi:feature.faces){const auto& sides=c.faces[fi].components;face_pair|=(sides[0]==x&&sides[1]==y)||(sides[0]==y&&sides[1]==x);}
            if(!face_pair){builder.relation(2);feature.contacts.emplace_back(x,y);}
        }
    }
}

}
// Private diagnostic entry: the same production bodies and cumulative ledger,
// with an optional observer. It never constructs or substitutes a formal graph.
void transverse_skeleton_profile(TransverseBuilder& builder,void(*observer)(const char*,const AnalysisConsumption&,const AnalysisConsumption&)){
    Skeleton s(builder);
    auto phase=[&](const char* name,const auto& function){
        const auto before=builder.work.used;
        try{function();}catch(...){if(observer)observer(name,difference(builder.work.used,before),builder.work.used);throw;}
        if(observer)observer(name,difference(builder.work.used,before),builder.work.used);
    };
    phase("collect",[&]{s.collect();});phase("split",[&]{s.split();});
    if(observer){auto label="split-known-two-ends-"+std::to_string(s.known_two_end_raws);observer(label.c_str(),s.known_two_end_cost,builder.work.used);observer("split-other",s.other_split_cost,builder.work.used);}
    phase("walk",[&]{s.walk();});
    phase("features",[&]{s.features();});phase("occurrences",[&]{s.occurrences();});phase("closure",[&]{s.closure();});
}
void transverse_skeleton(TransverseBuilder& builder){transverse_skeleton_profile(builder,nullptr);}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
