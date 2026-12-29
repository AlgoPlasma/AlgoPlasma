// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_union_detail.hpp"
#include "transverse_union_remaining.hpp"
#include <algorithm>
#include <numeric>
namespace algoplasma::geometry::implicit::detail {
namespace {
template<class T>void append_unique(std::vector<T>& out,const T& value,geometry_internal::Work& w){
    for(const auto& old:out){w.node();if(old==value)return;}
    w.record();out.push_back(value);
}
struct Use {std::size_t original=0,next=0,feature=0;int direction=1,orientation=1;std::optional<std::size_t> partner;};
int parity(const std::array<int,2>& axes,int normal){return ((axes[0]+1)%3==axes[1]&&(axes[1]+1)%3==normal)?1:-1;}
bool inner_cycle(const TransverseContext& a,const TransverseUnionFace& face,const std::vector<Use>& uses,const std::vector<std::size_t>& cycle,AnalysisWork& work,geometry_internal::Work& w){
    struct Atom {const TransverseArcOrigin* arc;int direction;};
    std::vector<Atom> atoms;
    for(auto ui:cycle){
        const auto& use=uses[ui];const auto& original=a.occurrences[use.original];const auto& supports=a.occurrence_supports[use.original].arcs;
        const bool forward=use.orientation>0;
        for(std::size_t j=0;j<supports.size();++j){
            const auto& arc=supports[forward?j:supports.size()-1-j];std::optional<int> canonical;
            for(const auto& backings:a.features[original.feature].backings)for(const auto& backing:backings){
                w.node();if(backing.native.chart==arc.native.chart&&backing.native.stratum==arc.native.stratum&&backing.endpoints==arc.endpoints)canonical=backing.parameter_direction;
            }
            support_internal::require(canonical.has_value(),"TRANSVERSE_UNION_CYCLE_ORIGIN","cycle germ must retain the actual canonical native backing direction");
            w.record();atoms.push_back({&arc,*canonical*original.parameter_direction*use.orientation});
        }
    }
    support_internal::require(!atoms.empty(),"TRANSVERSE_UNION_CYCLE_ORIGIN","a real cycle has actual native arcs");
    const auto& first_piece=face.pieces.front();const auto& original=a.faces[first_piece.atomic_face];const auto& chart=a.charts[original.chart];
    int orientation;
    if(auto lift=std::get_if<TransverseRootEmbedding>(&chart.embedding))orientation=parity(chart.partition.request().axes,a.proof->axis)*a.proof->sources[lift->source].increasing*first_piece.tau;
    else{const auto& plane=std::get<TransversePhysicalEmbedding>(chart.embedding);orientation=parity(plane.chart.axes,plane.chart.normal_axis)*(original.finite.source?a.proof->sources[*original.finite.source].increasing:1)*first_piece.tau;}
    AlgebraicJointWorkspace kernel(work,chart.partition.request());
    auto start=[](const Atom& atom)->const AlgebraicPointSupport&{return atom.arc->trim.endpoints[atom.direction>0?0:1];};
    std::size_t minimum=0;for(std::size_t i=1;i<atoms.size();++i)if(transverse_accept(kernel.compare_points(start(atoms[i]),start(atoms[minimum])))<0)minimum=i;
    const auto& outgoing=atoms[minimum].arc->trim;const auto& incoming=atoms[(minimum+atoms.size()-1)%atoms.size()].arc->trim;
    if(outgoing.vertical||incoming.vertical)return false;
    const auto& actual=start(atoms[minimum]);
    if(transverse_accept(kernel.compare_points(actual,outgoing.endpoints[0]))||transverse_accept(kernel.compare_points(actual,incoming.endpoints[0])))return false;
    auto order=transverse_accept(kernel.compare_same_side_germs(outgoing,JointArcEnd::Lower,incoming,JointArcEnd::Lower,actual,JointGermSide::Right));
    support_internal::require(order!=0,"TRANSVERSE_UNION_CYCLE_GERMS","distinct actual continuation germs prove the inner/outer cycle orientation");
    return order*orientation>0;
}
}
void transverse_union_skeleton(TransverseUnionBuilder& b){
    auto& c=*b.context;const auto& a=*c.atomic;auto& w=b.w();
    const auto n=a.features.size();w.record(w.product(n,32));
    c.feature_map.resize(n);std::iota(c.feature_map.begin(),c.feature_map.end(),0);
    w.record(w.product(c.faces.size(),24));std::vector<std::vector<std::size_t>> boundary(c.faces.size()),creases(c.faces.size());
    std::vector<std::vector<Use>> uses(c.faces.size());
    // Keep original atomic addresses available even for an analysis-only
    // feature. Only the explicitly marked quotient features are published.
    for(std::size_t i=0;i<n;++i){
        const auto& old=a.features[i];std::size_t cost=w.sum(32,old.finite.key.size());
        for(const auto& arc:old.arcs)cost=w.sum(cost,w.sum(16,transverse_copy_cost(arc.trim,w)));
        for(const auto& backings:old.backings)for(const auto& arc:backings)cost=w.sum(cost,w.sum(16,transverse_copy_cost(arc.trim,w)));
        cost=w.sum(cost,w.product(8,w.sum(old.points.size(),w.sum(old.faces.size(),old.components.size()))));w.record(cost);
        TransverseUnionFeature feature;feature.geometry=old;feature.atomic.push_back(i);
        w.record(w.product(old.arcs.size(),3));for(std::size_t chart=0;chart<old.arcs.size();++chart){feature.chart_origins.push_back({i,chart});feature.chart_parent_directions.push_back(1);}
        feature.geometry.finite.physical=false;feature.geometry.finite.key=b.key("original-feature/"+std::to_string(i));
        feature.geometry.faces.clear();feature.geometry.components.clear();feature.geometry.contacts.clear();c.features.push_back(std::move(feature));
    }
    for(std::size_t fi=0;fi<c.faces.size();++fi){
        auto& table=uses[fi];
        for(const auto& piece:c.faces[fi].pieces){
            const auto& face=a.faces[piece.atomic_face].finite;
            for(const auto& cycle:face.cycles){
                const auto start=table.size();w.record(w.product(cycle.size(),8));
                for(std::size_t j=0;j<cycle.size();++j){
                    const auto oi=cycle[piece.tau>0?j:cycle.size()-1-j];const auto& original=a.occurrences[oi];
                    table.push_back({oi,start+(j+1)%cycle.size(),c.curve_alias_map[original.feature],original.parameter_direction*piece.tau*c.curve_alias_direction[original.feature],piece.tau,{}});
                }
            }
        }
        std::map<std::size_t,std::vector<std::size_t>> by_feature;
        for(std::size_t i=0;i<table.size();++i){w.record(2);by_feature[table[i].feature].push_back(i);}
        for(const auto& [feature,indices]:by_feature){
            if(indices.size()==1){append_unique(boundary[fi],feature,w);continue;}
            support_internal::require(indices.size()==2&&table[indices[0]].direction==-table[indices[1]].direction,"TRANSVERSE_UNION_GERM","an eliminated finite sheet edge must have its two actual opposite face-sector occurrences");
            table[indices[0]].partner=indices[1];table[indices[1]].partner=indices[0];
            std::optional<std::size_t> source;
            bool nonsmooth=false;
            for(const auto& piece:c.faces[fi].pieces){
                const auto& original=a.faces[piece.atomic_face];
                if(std::none_of(c.curve_aliases[feature].begin(),c.curve_aliases[feature].end(),[&](auto alias){const auto& faces=a.features[alias].faces;return std::find(faces.begin(),faces.end(),piece.atomic_face)!=faces.end();}))continue;
                if(original.finite.source){if(source&&source!=original.finite.source)nonsmooth=true;else source=original.finite.source;}
            }
            if(nonsmooth)append_unique(creases[fi],feature,w);
        }
    }
    w.record(w.product(n,12));std::vector<bool> active(n,false),keep(n,false);std::vector<std::vector<std::size_t>> fan(n),incident(n);
    for(std::size_t fi=0;fi<c.faces.size();++fi){
        for(auto edge:boundary[fi]){active[edge]=true;append_unique(fan[edge],fi,w);}
        for(auto edge:creases[fi]){active[edge]=true;append_unique(fan[edge],fi,w);}
    }
    std::vector<std::string> carriers(n);
    for(std::size_t edge=0;edge<n;++edge)if(active[edge]){
        const auto& feature=a.features[edge];
        support_internal::require(feature.finite.dimension==1&&!feature.arcs.empty(),"TRANSVERSE_UNION_CURVE","actual nonempty complete atomic curve required");
        w.record(c.curve_carriers[edge].size()+1);carriers[edge]=c.curve_carriers[edge];
        for(auto endpoint:feature.finite.endpoints)append_unique(incident[endpoint],edge,w);
    }
    for(std::size_t point=0;point<n;++point)if(a.features[point].finite.dimension==0&&!incident[point].empty()){
        const auto& edges=incident[point];keep[point]=edges.size()!=2;
        if(edges.size()==2){w.node();keep[point]=carriers[edges[0]]!=carriers[edges[1]]||fan[edges[0]]!=fan[edges[1]];}
        c.features[point].geometry.finite.physical=keep[point];
    }
    std::vector<std::size_t> roots(n);std::iota(roots.begin(),roots.end(),0);
    auto root=[&](std::size_t i){while(roots[i]!=i){w.node();i=roots[i];}return i;};
    for(std::size_t point=0;point<n;++point)if(!keep[point]&&incident[point].size()==2){auto x=root(incident[point][0]),y=root(incident[point][1]);if(x!=y)roots[std::max(x,y)]=std::min(x,y);}
    std::map<std::size_t,std::vector<std::size_t>> groups;
    for(std::size_t edge=0;edge<n;++edge)if(active[edge]){w.record(2);groups[root(edge)].push_back(edge);}
    std::vector<int> directions(n,1);
    for(const auto& [unused,members]:groups){
        (void)unused;TransverseUnionFeature feature;auto& geometry=feature.geometry;
        geometry.finite.dimension=1;geometry.finite.physical=true;geometry.finite.key=b.key("curve/"+std::to_string(c.features.size()));
        std::vector<std::size_t> ends;
        for(auto edge:members)for(auto endpoint:a.features[edge].finite.endpoints)if(keep[endpoint])append_unique(ends,endpoint,w);
        support_internal::require(ends.empty()||ends.size()==2,"TRANSVERSE_UNION_ENDS","complete union chain has two actual open end occurrences or is closed");
        geometry.closed=ends.empty();
        std::size_t at=0;
        if(!ends.empty())at=std::min(ends[0],ends[1]);
        else if(!a.features[members.front()].finite.endpoints.empty())at=a.features[members.front()].finite.endpoints.front();
        const auto initial=at;auto remaining=transverse_union_remaining(members,b.parent.work,w);
        while(!remaining.empty()){
            std::optional<std::size_t> next;
            for(auto edge:remaining){const auto& old=a.features[edge];w.node();if(old.closed||std::find(old.finite.endpoints.begin(),old.finite.endpoints.end(),at)!=old.finite.endpoints.end()){next=edge;break;}}
            support_internal::require(next.has_value(),"TRANSVERSE_UNION_CHAIN","every complete quotient curve must follow its real adjacent atomic chain");
            auto edge=*next;remaining.erase(edge);const auto& old=a.features[edge];int direction=old.closed||old.finite.endpoints[0]==at?1:-1;directions[edge]=direction;
            w.record(w.sum(w.product(old.arcs.size(),24),w.sum(old.components.size(),w.sum(old.faces.size(),8))));
            std::vector<std::vector<bool>> covered;w.record(w.product(c.curve_aliases[edge].size(),4));
            for(auto alias:c.curve_aliases[edge]){w.record(a.features[alias].arcs.size()+1);covered.emplace_back(a.features[alias].arcs.size(),false);feature.atomic.push_back(alias);directions[alias]=direction*c.curve_alias_direction[alias];}
            for(std::size_t j=0;j<old.arcs.size();++j){
                auto k=direction>0?j:old.arcs.size()-1-j;
                const auto& original=old.arcs[k];w.record(transverse_copy_cost(original.trim,w));auto arc=original;arc.parameter_direction*=direction;
                geometry.arcs.push_back(std::move(arc));feature.chart_origins.push_back({edge,k});feature.chart_parent_directions.push_back(direction);w.record(w.product(old.backings[k].size(),16));std::vector<TransverseArcOrigin> backings;
                for(std::size_t ai=0;ai<c.curve_aliases[edge].size();++ai){
                    auto alias=c.curve_aliases[edge][ai];const auto& original_alias=a.features[alias];bool found=false;
                    if(alias==edge){
                        // This is the actual same owning child, not an
                        // equivalence search. Distinct curved children can
                        // share both endpoint IDs (e.g. two semicircles).
                        covered[ai][k]=true;
                        for(const auto& backing:old.backings[k]){
                            w.record(w.sum(8,transverse_copy_cost(backing.trim,w)));
                            auto copy=backing;copy.parameter_direction*=direction;
                            backings.push_back(std::move(copy));
                        }
                        continue;
                    }
                    // Only an additional fully certified physical straight
                    // alias reaches this interval matching branch.
                    for(std::size_t child=0;child<original_alias.arcs.size();++child){
                        const auto& endpoints=original_alias.arcs[child].endpoints;w.node();
                        if(!((endpoints==original.endpoints)||(endpoints[0]==original.endpoints[1]&&endpoints[1]==original.endpoints[0])))continue;
                        support_internal::require(!found,"TRANSVERSE_UNION_ALIAS_COVERAGE","each alias has one actual child on this common finite interval");found=true;covered[ai][child]=true;
                        for(const auto& backing:original_alias.backings[child]){w.record(w.sum(8,transverse_copy_cost(backing.trim,w)));auto copy=backing;copy.parameter_direction*=direction*c.curve_alias_direction[alias];backings.push_back(std::move(copy));}
                    }
                    support_internal::require(found,"TRANSVERSE_UNION_ALIAS_COVERAGE","actual common native cuts must cover every retained finite interval; unmatched cuts are not guessed");
                }
                geometry.backings.push_back(std::move(backings));geometry.chart_directions.push_back(geometry.arcs.back().parameter_direction);
            }
            for(const auto& coverage:covered)for(bool present:coverage)support_internal::require(present,"TRANSVERSE_UNION_ALIAS_COVERAGE","every original alias child/backing must retain a real finite traversal occurrence");
            if(!old.closed)at=old.finite.endpoints[direction>0?1:0];
        }
        if(!geometry.closed)geometry.finite.endpoints={initial,at};
        const auto index=c.features.size();for(auto edge:members)for(auto alias:c.curve_aliases[edge])c.feature_map[alias]=index;
        w.record(32);c.features.push_back(std::move(feature));
    }
    auto append=[&](OrderedOccurrence use,std::vector<std::size_t> originals){
        w.record(16+originals.size());const auto index=c.occurrences.size();c.occurrences.push_back(std::move(use));c.occurrence_supports.push_back({std::move(originals)});return index;
    };
    for(std::size_t fi=0;fi<c.faces.size();++fi){
        auto& face=c.faces[fi];auto& table=uses[fi];
        // Donor provenance remains separate from the once-only geometry walk.
        for(const auto& piece:face.pieces)for(auto oi:a.faces[piece.atomic_face].finite.original_occurrences){
            const auto& old=a.occurrences[oi];w.record(32+old.original.size()+old.strata.size());auto use=old;use.face=fi;use.feature=c.feature_map[old.feature];use.parameter_direction*=directions[old.feature];
            auto id=append(std::move(use),{oi});w.record();face.finite.original_occurrences.push_back(id);
        }
        std::set<std::size_t> remaining;
        for(std::size_t i=0;i<table.size();++i)if(!table[i].partner){w.record();remaining.insert(i);}
        while(!remaining.empty()){
            const auto begin=*remaining.begin();auto at=begin;std::vector<std::size_t> cycle;
            do{
                support_internal::require(remaining.erase(at)==1,"TRANSVERSE_UNION_WALK","each surviving directed boundary occurrence is consumed once");w.record();cycle.push_back(at);
                at=table[at].next;std::size_t crossings=0;
                while(table[at].partner){support_internal::require(++crossings<=table.size(),"TRANSVERSE_UNION_WALK","a glued sector successor must reach a real remaining boundary");at=table[*table[at].partner].next;}
            }while(at!=begin);
            // Start at an actual quotient endpoint, not an artificial old seam.
            for(std::size_t i=0;i<cycle.size();++i){const auto& use=table[cycle[i]];const auto& old=a.features[use.feature];if(!old.closed&&keep[old.finite.endpoints[use.direction>0?0:1]]){std::rotate(cycle.begin(),cycle.begin()+i,cycle.end());break;}}
            std::vector<std::size_t> complete;
            for(std::size_t first=0;first<cycle.size();){
                const auto& seed=table[cycle[first]];auto feature=c.feature_map[seed.feature];int direction=seed.direction*directions[seed.feature];auto last=first+1;
                while(last<cycle.size()&&c.feature_map[table[cycle[last]].feature]==feature&&table[cycle[last]].direction*directions[table[cycle[last]].feature]==direction)++last;
                OrderedOccurrence use;use.face=fi;use.feature=feature;use.direction=use.parameter_direction=direction;
                const auto& geometry=c.features[feature].geometry;
                if(!geometry.closed)use.endpoint_features={geometry.finite.endpoints[direction>0?0:1],geometry.finite.endpoints[direction>0?1:0]};
                std::vector<std::size_t> originals;
                for(auto i=first;i<last;++i){auto oi=table[cycle[i]].original;w.record();originals.push_back(oi);for(const auto& provenance:a.occurrences[oi].original){w.record();use.original.push_back(provenance);}}
                auto oi=append(std::move(use),std::move(originals));w.record();complete.push_back(oi);first=last;
            }
            const bool inner=inner_cycle(a,face,table,cycle,b.parent.work,w);
            w.record(2);face.finite.cycles.push_back(std::move(complete));face.finite.inner.push_back(inner);
        }
        for(auto edge:creases[fi])append_unique(face.internal,c.feature_map[edge],w);
        for(const auto& cycle:face.finite.cycles)for(std::size_t i=0;i<cycle.size();++i){
            auto outgoing=cycle[i],incoming=cycle[(i+cycle.size()-1)%cycle.size()];const auto& edge=c.occurrences[outgoing];
            if(c.features[edge.feature].geometry.closed)continue;
            const auto point=edge.endpoint_features[0];support_internal::require(c.occurrences[incoming].endpoint_features[1]==point,"TRANSVERSE_UNION_POINT_USE","the glued actual sector has matching incoming/outgoing point occurrences");
            OrderedOccurrence use;use.face=fi;use.feature=point;use.direction=use.parameter_direction=0;
            auto oi=append(std::move(use),{});w.record(3);face.finite.point_uses.push_back({oi,incoming,outgoing});
        }
    }
    for(std::size_t i=0;i<c.features.size();++i){
        auto& feature=c.features[i].geometry;if(!feature.finite.physical)continue;
        for(auto original:c.features[i].atomic){
            for(auto face:a.features[original].faces)if(c.face_map[face])append_unique(feature.faces,*c.face_map[face],w);
            for(auto component:a.features[original].components)append_unique(feature.components,c.component_map[component],w);
        }
        for(std::size_t x=0;x<feature.components.size();++x)for(std::size_t y=x+1;y<feature.components.size();++y){
            auto p=feature.components[x],q=feature.components[y];bool separated=false;
            for(auto face:feature.faces){const auto& sides=c.faces[face].components;separated|=(sides[0]==p&&sides[1]==q)||(sides[0]==q&&sides[1]==p);}
            if(!separated){w.record();feature.contacts.emplace_back(std::min(p,q),std::max(p,q));}
        }
    }
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
