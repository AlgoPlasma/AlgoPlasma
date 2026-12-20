// SPDX-License-Identifier: GPL-3.0-only
#include "material_topology_multicell_detail.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Q;using geometry_internal::P3;using geometry_internal::Work;
P3 at(const P3& a,const P3& z,const Q& t,Work& w){P3 p;for(unsigned k=0;k<3;++k)p[k]=w.add(a[k],w.mul(t,w.add(z[k],-a[k])));return p;}
bool less(const Q& a,const Q& z,Work& w){w.comparison();return a<z;}
bool same_point(const P3& a,const P3& z,Work& w){
    for(unsigned k=0;k<3;++k){w.comparison();if(a[k]!=z[k])return false;}
    return true;
}
bool is_endpoint(const P3& p,const MulticellRawOccurrence& edge,Work& w){
    return same_point(p,edge.source,w)||same_point(p,edge.target,w);
}
std::optional<Q> interior_parameter(const P3& p,const MulticellRawOccurrence& edge,Work& w){
    if(is_endpoint(p,edge,w)||!geometry_internal::on_segment(p,edge.source,edge.target,w))return {};
    for(unsigned k=0;k<3;++k)if(edge.source[k]!=edge.target[k])
        return w.div(w.add(p[k],-edge.source[k]),w.add(edge.target[k],-edge.source[k]));
    return {};
}
void cut(MulticellBuilder& b,MulticellRawOccurrence& raw,const Q& t,std::size_t& count){
    auto& w=b.w();
    // Both endpoints already belong to every directed segment. Only an
    // additional, distinct interior parameter consumes the trace quota.
    if(!less(Q(0),t,w)||!less(t,Q(1),w))return;
    auto where=std::lower_bound(raw.cuts.begin(),raw.cuts.end(),t,[&](const auto& a,const auto& z){return less(a,z,w);});
    w.comparison();
    if(where!=raw.cuts.end()&&*where==t)return;
    b.limit(count,b.request.limits.maximum_relations,"TOPOLOGY_TRACE_BUDGET");
    for(auto later=where;later!=raw.cuts.end();++later)w.node();
    w.record();raw.cuts.insert(where,t);++count;
}

struct TraceBox {P3 lo,hi;};
TraceBox trace_box(const MulticellRawOccurrence& raw,Work& w){
    TraceBox out{raw.source,raw.target};
    for(unsigned k=0;k<3;++k)if(less(out.hi[k],out.lo[k],w))std::swap(out.lo[k],out.hi[k]);
    return out;
}
void include(TraceBox& target,const TraceBox& source,Work& w){
    for(unsigned k=0;k<3;++k){
        if(less(source.lo[k],target.lo[k],w))target.lo[k]=source.lo[k];
        if(less(target.hi[k],source.hi[k],w))target.hi[k]=source.hi[k];
    }
}
bool overlap(const TraceBox& a,const TraceBox& z,Work& w){
    for(unsigned k=0;k<3;++k)if(less(a.hi[k],z.lo[k],w)||less(z.hi[k],a.lo[k],w))return false;
    return true;
}
bool only_a_point(const TraceBox& a,const TraceBox& z,Work& w){
    for(unsigned k=0;k<3;++k){
        w.comparison();if(a.hi[k]==z.lo[k])continue;
        w.comparison();if(z.hi[k]!=a.lo[k])return false;
    }
    return true;
}

void split_at_intersection(MulticellBuilder& b,MulticellRawOccurrence& a,MulticellRawOccurrence& z,
    const TraceBox& a_box,const TraceBox& z_box,std::size_t& count){
    auto& w=b.w();
    if(a.point||z.point){
        auto& edge=a.point?z:a;
        if(const auto parameter=interior_parameter(a.point?a.source:z.source,edge,w))cut(b,edge,*parameter,count);
        return;
    }
    const bool first_shared=is_endpoint(a.source,z,w);
    const bool last_shared=is_endpoint(a.target,z,w);
    // Coincident segments keep their separate directed occurrences. A box
    // meeting in a single known common endpoint cannot add an interior cut.
    if((first_shared&&last_shared)||((first_shared||last_shared)&&only_a_point(a_box,z_box,w)))return;
    P3 u,v,delta;
    for(unsigned k=0;k<3;++k){
        u[k]=w.add(a.target[k],-a.source[k]);
        v[k]=w.add(z.target[k],-z.source[k]);
        delta[k]=w.add(z.source[k],-a.source[k]);
    }
    for(unsigned x=0;x<3;++x)for(unsigned y=x+1;y<3;++y){
        const auto det=w.add(w.mul(u[x],v[y]),-w.mul(u[y],v[x]));
        if(det==0)continue;
        const auto t=w.div(w.add(w.mul(delta[x],v[y]),-w.mul(delta[y],v[x])),det);
        const auto s=w.div(w.add(w.mul(delta[x],u[y]),-w.mul(delta[y],u[x])),det);
        if(t<0||t>1||s<0||s>1)return;
        if(same_point(at(a.source,a.target,t,w),at(z.source,z.target,s,w),w)){
            cut(b,a,t,count);cut(b,z,s,count);
        }
        return;
    }
    for(const auto* p:{&a.source,&a.target})if(const auto s=interior_parameter(*p,z,w))cut(b,z,*s,count);
    for(const auto* p:{&z.source,&z.target})if(const auto t=interior_parameter(*p,a,w))cut(b,a,*t,count);
}

class TraceIntersections {
public:
    explicit TraceIntersections(MulticellBuilder& builder):b_(builder),w_(b_.w()){}
    void run(){
        const auto n=b_.raw.size();
        if(n<2)return;
        w_.record(w_.product(n,7));
        boxes_.reserve(n);order_.reserve(n);
        for(std::size_t i=0;i<n;++i){w_.node();boxes_.push_back(trace_box(b_.raw[i],w_));order_.push_back(i);}
        within(build(0,n,0));
    }
private:
    struct Node {
        TraceBox box;
        std::size_t first,last,left=0,right=0;
        bool has_segment=false;
        bool leaf()const noexcept{return left==right;}
        std::size_t size()const noexcept{return last-first;}
    };
    MulticellBuilder& b_;Work& w_;
    std::vector<TraceBox> boxes_;
    std::vector<std::size_t> order_;
    std::vector<Node> nodes_;
    std::size_t cuts_=0;

    std::size_t build(std::size_t first,std::size_t last,unsigned axis){
        w_.node();
        Node node{boxes_[order_[first]],first,last};
        if(last-first<=8){
            for(auto i=first;i<last;++i){
                w_.node();const auto raw=order_[i];
                if(i!=first)include(node.box,boxes_[raw],w_);
                node.has_segment|=!b_.raw[raw].point;
            }
        }else{
            const auto mid=first+(last-first)/2;
            std::nth_element(order_.begin()+first,order_.begin()+mid,order_.begin()+last,
                [&](auto ai,auto zi){
                    const auto& a=boxes_[ai];const auto& z=boxes_[zi];
                    w_.comparison();if(a.lo[axis]!=z.lo[axis])return less(a.lo[axis],z.lo[axis],w_);
                    w_.comparison();if(a.hi[axis]!=z.hi[axis])return less(a.hi[axis],z.hi[axis],w_);
                    return ai<zi;
                });
            node.left=build(first,mid,(axis+1)%3);
            node.right=build(mid,last,(axis+1)%3);
            node.box=nodes_[node.left].box;include(node.box,nodes_[node.right].box,w_);
            node.has_segment=nodes_[node.left].has_segment||nodes_[node.right].has_segment;
        }
        w_.record(11);const auto id=nodes_.size();nodes_.push_back(std::move(node));return id;
    }
    void pair(std::size_t i,std::size_t j){
        w_.node();
        const auto a=order_[i],z=order_[j];
        if((b_.raw[a].point&&b_.raw[z].point)||!overlap(boxes_[a],boxes_[z],w_))return;
        split_at_intersection(b_,b_.raw[a],b_.raw[z],boxes_[a],boxes_[z],cuts_);
    }
    void between(const Node& a,const Node& z){
        w_.node();
        if((!a.has_segment&&!z.has_segment)||!overlap(a.box,z.box,w_))return;
        if(a.leaf()&&z.leaf()){
            for(auto i=a.first;i<a.last;++i)for(auto j=z.first;j<z.last;++j)pair(i,j);
        }else if(z.leaf()||(!a.leaf()&&a.size()>=z.size())){
            between(nodes_[a.left],z);between(nodes_[a.right],z);
        }else{
            between(a,nodes_[z.left]);between(a,nodes_[z.right]);
        }
    }
    void within(std::size_t here){
        w_.node();const auto& node=nodes_[here];
        if(!node.has_segment)return;
        if(node.leaf()){
            for(auto i=node.first;i<node.last;++i)for(auto j=i+1;j<node.last;++j)pair(i,j);
            return;
        }
        within(node.left);within(node.right);between(nodes_[node.left],nodes_[node.right]);
    }
};
std::size_t point_feature(MulticellBuilder& b,const P3& p){
    auto& w=b.w();auto key=geometry_internal::point_key(p,w);auto found=b.point_features.find(key);if(found!=b.point_features.end())return found->second;b.limit(b.assembly->features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");AssembledFeatureRecord r;r.key=geometry_internal::owned_key({*b.identity,"assembled-point",key},b.request.limits.maximum_identity_characters,w);r.dimension=0;w.record();r.points.push_back(geometry_internal::point(p,w));w.record(key.size()+3);auto index=b.assembly->features.size();b.assembly->features.push_back(std::move(r));b.point_features.emplace(std::move(key),index);b.assembly->feature_occurrences.emplace_back();b.visible.push_back(false);return index;
}
std::size_t segment_feature(MulticellBuilder& b,const P3& a,const P3& z){
    auto& w=b.w();auto key=geometry_internal::edge_key(a,z,w);auto found=b.segment_features.find(key);if(found!=b.segment_features.end())return found->second;point_feature(b,a);point_feature(b,z);b.limit(b.assembly->features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");AssembledFeatureRecord r;r.key=geometry_internal::owned_key({*b.identity,"assembled-segment",key},b.request.limits.maximum_identity_characters,w);r.dimension=1;auto endpoints=std::minmax(a,z);w.record(3);auto first=geometry_internal::point(endpoints.first,w),last=geometry_internal::point(endpoints.second,w);r.segments.push_back({first,last,{}});r.points={std::move(first),std::move(last)};w.record(key.size()+3);auto index=b.assembly->features.size();b.assembly->features.push_back(std::move(r));b.segment_features.emplace(std::move(key),index);b.assembly->feature_occurrences.emplace_back();b.visible.push_back(false);return index;
}
AssembledBacking backing(MulticellBuilder& b,const MulticellRawOccurrence& raw,const Q& a,const Q& z){
    auto& w=b.w();AssembledBacking out=raw.backing;out.t0=w.text(a);out.t1=w.text(z);out.original_point.reset();out.shared_point.reset();
    if(a==z){if(raw.point){out.original_point=raw.backing.original_point;out.shared_point=raw.backing.shared_point;}
        else if(a==0||a==1){auto end=a==0?0:1;if(out.original){auto ends=out.original->endpoints();support_internal::require(ends.has_value(),"TOPOLOGY_ATOMIC_ENDPOINT","actual original atomic edge requires its original endpoints");out.original_point=ends->at(end);}if(out.shared){auto ends=out.shared->endpoints();support_internal::require(ends.has_value(),"TOPOLOGY_OVERLAY_ENDPOINT","actual overlay halfedge requires its original overlay endpoints");out.shared_point=ends->at(end);}}}
    return out;
}
std::size_t point_occurrence(MulticellBuilder& b,const MulticellRawOccurrence& raw,const P3& p,const Q& t,bool isolated){
    auto& w=b.w();AssembledOccurrence r;r.feature=point_feature(b,p);r.dimension=0;r.isolated=isolated;r.source=r.target=geometry_internal::point(p,w);w.record();r.backing.push_back(backing(b,raw,t,t));w.record(3);auto index=b.assembly->occurrences.size();b.assembly->features[r.feature].backing.push_back(r.backing[0]);b.assembly->feature_occurrences[r.feature].push_back(index);b.assembly->occurrences.push_back(std::move(r));return index;
}
void import_raw(MulticellBuilder& b){
    auto& w=b.w();auto add=[&](MulticellRawOccurrence r){b.limit(b.raw.size(),b.request.limits.maximum_relations,"TOPOLOGY_TRACE_BUDGET");w.record(3);r.cuts=r.point?std::vector<Q>{0}:std::vector<Q>{0,1};b.raw.push_back(std::move(r));return b.raw.size()-1;};
    for(std::size_t cell=0;cell<b.cells.size();++cell){auto owner=b.cells[cell].geometry;for(std::size_t oi=0;oi<owner->occurrences.size();++oi){const auto& original=owner->occurrences[oi];if(!original.backing_occurrences.empty())continue;MulticellRawOccurrence r;r.cell=cell;r.original_ordinal=oi;r.backing.original=PiecewiseGeometryAccess::occurrence(owner,oi);r.source=geometry_internal::derived_point(original.source,w);r.target=geometry_internal::derived_point(original.target,w);r.point=r.source==r.target;if(r.point){r.backing.original_point=r.backing.original;r.backing.t1="0";}auto index=add(std::move(r));w.record();b.original_raw.emplace(std::make_pair(cell,oi),index);}}
    for(std::size_t shared=0;shared<b.shared.size();++shared){auto owner=b.shared[shared].geometry;for(std::size_t oi=0;oi<owner->occurrences.size();++oi){const auto& original=owner->occurrences[oi];MulticellRawOccurrence r;r.shared=shared;r.original_ordinal=oi;r.backing.shared=SharedGeometryAccess::occurrence(owner,oi);r.source=geometry_internal::derived_point(original.source,w);r.target=geometry_internal::derived_point(original.target,w);r.point=!original.halfedge;if(r.point){r.backing.shared_point=r.backing.shared;r.backing.t1="0";}auto index=add(std::move(r));w.record();b.shared_raw.emplace(std::make_pair(shared,oi),index);}}
}
template<class RawMap,class Visit>
void for_owner(const RawMap& mapping,std::size_t owner,Work& w,Visit visit){
    w.node();
    for(auto i=mapping.lower_bound({owner,0});i!=mapping.end()&&i->first.first==owner;++i){
        w.node();visit(i->second);
    }
}
void face_walks(MulticellBuilder& b){
    auto& w=b.w();for(auto& face:b.faces){
        if(face.original_geometry){for(const auto& cycle:face.original_geometry->boundary_cycles()){MulticellRawCycle out;out.inner=cycle.inner;for(const auto& use:cycle.uses)for(std::size_t ai=0;ai<use.atomic_occurrence_count();++ai){auto atom=use.atomic_occurrence(ai);w.record();out.occurrences.push_back(b.original_raw.at({*face.cell,atom.ordinal()}));}w.record();face.cycles.push_back(std::move(out));}for(const auto& p:face.original_geometry->isolated_boundary_points()){w.record();face.isolated.push_back(b.original_raw.at({*face.cell,p.occurrence.ordinal()}));}
            for(const auto& feature:face.original_geometry->internal_features())for_owner(b.original_raw,*face.cell,w,[&](auto index){const auto& raw=b.raw[index];if(!raw.point&&raw.backing.original->record().feature==feature.ordinal()){w.record();face.internal_raw.push_back(index);}});
        }else{const auto& geometry=*face.shared_geometry;bool reverse=(geometry.pieces().front().planar_view().drop_axis%2==1)!=(face.spatial_to_face[0]!=0);for(const auto& cycle:geometry.boundary_cycles()){MulticellRawCycle out;out.inner=cycle.inner;out.reverse=reverse;w.record(cycle.uses.size());for(const auto& use:cycle.uses)out.occurrences.push_back(b.shared_raw.at({*face.shared,use.ordinal()}));w.record();face.cycles.push_back(std::move(out));}for(const auto& p:geometry.isolated_boundary_points()){w.record();face.isolated.push_back(b.shared_raw.at({*face.shared,p.occurrence.ordinal()}));}}
    }
}
}
void multicell_skeleton(MulticellBuilder& b){
    auto& w=b.w();w.record();b.assembly=std::make_shared<AssemblyContext>();import_raw(b);face_walks(b);TraceIntersections(b).run();
    for(auto& raw:b.raw){w.node();
        if(raw.point){auto oi=point_occurrence(b,raw,raw.source,Q(0),raw.backing.original?raw.backing.original->record().isolated:raw.backing.shared->record().isolated);w.record();raw.children.push_back({0,0,b.assembly->occurrences[oi].feature,oi});continue;}
        support_internal::require(raw.cuts.front()==0&&raw.cuts.back()==1,"TOPOLOGY_ATOMIC_COVERAGE","directed original occurrence must cover both original endpoints");Q end=0;
        for(std::size_t i=1;i<raw.cuts.size();++i){const auto& a=raw.cuts[i-1];const auto& z=raw.cuts[i];support_internal::require(a==end&&z>a,"TOPOLOGY_ATOMIC_COVERAGE","individual original occurrence has a parameter gap/overlap");end=z;auto first=at(raw.source,raw.target,a,w),last=at(raw.source,raw.target,z,w);auto feature=segment_feature(b,first,last);AssembledOccurrence occurrence;occurrence.feature=feature;occurrence.dimension=1;occurrence.source=geometry_internal::point(first,w);occurrence.target=geometry_internal::point(last,w);w.record();occurrence.backing.push_back(backing(b,raw,a,z));occurrence.endpoint_occurrences={point_occurrence(b,raw,first,a,false),point_occurrence(b,raw,last,z,false)};w.record(4);auto oi=b.assembly->occurrences.size();b.assembly->occurrences.push_back(std::move(occurrence));b.assembly->feature_occurrences[feature].push_back(oi);for(auto pi:b.assembly->occurrences[oi].endpoint_occurrences){w.record();b.assembly->occurrences[pi].incident_occurrences.push_back(oi);}auto support=backing(b,raw,first<last?a:z,first<last?z:a);w.record();b.assembly->features[feature].backing.push_back(std::move(support));raw.children.push_back({a,z,feature,oi});}
        support_internal::require(end==1,"TOPOLOGY_ATOMIC_COVERAGE","whole directed atomic occurrence was not covered");
    }
    // Retain original point-sector incidence by actual original owner/ordinal;
    // equal point coordinates do not pair two independent occurrences.
    for(auto& raw:b.raw)if(raw.point){auto& point=b.assembly->occurrences[raw.children[0].occurrence];std::vector<std::size_t> edges;
        const auto append=[&](auto index,const auto& edge){if(edge.endpoint_occurrences[0]==raw.original_ordinal||edge.endpoint_occurrences[1]==raw.original_ordinal){w.record();edges.push_back(index);}};
        if(raw.backing.original){const auto& r=raw.backing.original->record();w.record(r.incident_occurrences.size());for(auto oi:r.incident_occurrences){auto found=b.original_raw.find({*raw.cell,oi});if(found!=b.original_raw.end())edges.push_back(found->second);}for_owner(b.original_raw,*raw.cell,w,[&](auto index){const auto& edge=b.raw[index];if(!edge.point)append(index,edge.backing.original->record());});}
        else for_owner(b.shared_raw,*raw.shared,w,[&](auto index){const auto& edge=b.raw[index];if(!edge.point)append(index,edge.backing.shared->record());});
        if(raw.backing.shared&&raw.backing.shared->record().isolated&&raw.backing.shared->record().vertex){
            const auto& source=raw.backing.shared->record();const auto& shared=b.shared[*raw.shared];std::set<std::size_t> atoms;
            for(const auto& group:shared.support->groups())if(std::find(group.atoms.begin(),group.atoms.end(),source.piece)!=group.atoms.end()){w.record(group.atoms.size());atoms.insert(group.atoms.begin(),group.atoms.end());break;}
            for_owner(b.shared_raw,*raw.shared,w,[&](auto index){const auto& raw_edge=b.raw[index];if(raw_edge.point)return;const auto& occurrence=raw_edge.backing.shared->record();if(!atoms.count(occurrence.piece))return;const auto& edge=shared.support->atlas().halfedges.at(*occurrence.halfedge);if(edge.source==*source.vertex||edge.target==*source.vertex){w.record();edges.push_back(index);}});
        }
        for(auto ri:edges)for(const auto& child:b.raw[ri].children){const auto& occurrence=b.assembly->occurrences[child.occurrence];if(occurrence.source.values==point.source.values||occurrence.target.values==point.source.values){w.record();point.incident_occurrences.push_back(child.occurrence);}}
        std::sort(point.incident_occurrences.begin(),point.incident_occurrences.end());point.incident_occurrences.erase(std::unique(point.incident_occurrences.begin(),point.incident_occurrences.end()),point.incident_occurrences.end());
    }
    for(const auto& face:b.faces){for(const auto& cycle:face.cycles)for(auto ri:cycle.occurrences)for(const auto& child:b.raw[ri].children){b.visible[child.feature]=true;for(auto pi:b.assembly->occurrences[child.occurrence].endpoint_occurrences)b.visible[b.assembly->occurrences[pi].feature]=true;}for(auto ri:face.isolated)for(const auto& child:b.raw[ri].children)b.visible[child.feature]=true;for(auto ri:face.internal_raw)for(const auto& child:b.raw[ri].children){b.visible[child.feature]=true;for(auto pi:b.assembly->occurrences[child.occurrence].endpoint_occurrences)b.visible[b.assembly->occurrences[pi].feature]=true;}}
    w.record(b.assembly->features.size());b.feature_faces.resize(b.assembly->features.size());
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 19:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
