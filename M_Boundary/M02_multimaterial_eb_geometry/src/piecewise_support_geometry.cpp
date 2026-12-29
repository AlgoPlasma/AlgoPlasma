// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_finite_chart_detail.hpp"

namespace algoplasma::geometry::implicit::detail::support_internal {
P3 add3(const P3& a,const P3& b,Work& w){P3 r;for(unsigned k=0;k<3;++k)r[k]=w.add(a[k],b[k]);return r;}
P3 subtract3(const P3& a,const P3& b,Work& w){P3 r;for(unsigned k=0;k<3;++k)r[k]=w.add(a[k],-b[k]);return r;}
P3 scale3(const P3& a,const Q& s,Work& w){P3 r;for(unsigned k=0;k<3;++k)r[k]=w.mul(a[k],s);return r;}
Q equation(const A3& a,const P3& p,Work& w){Q r=a[3];for(unsigned k=0;k<3;++k)r=w.add(r,w.mul(a[k],p[k]));return r;}
P2 project(const PlaneRecord& f,const P3& p,Work& w){require(equation(f.canonical,p,w)==0,"SUPPORT_NONPLANAR","point leaves its exact plane");return {p[f.kept_axes[0]],p[f.kept_axes[1]]};}
P3 lift(const PlaneRecord& f,const P2& p,Work& w){P3 r;r[f.kept_axes[0]]=p[0];r[f.kept_axes[1]]=p[1];r[f.drop_axis]=-w.div(w.add(f.canonical[3],w.add(w.mul(f.canonical[f.kept_axes[0]],p[0]),w.mul(f.canonical[f.kept_axes[1]],p[1]))),f.canonical[f.drop_axis]);return r;}
std::size_t add_plane(Geometry& g,const A3& raw,Work& w){
    unsigned axis=0;while(axis<3&&raw[axis]==0){w.node();++axis;}
    require(axis<3,"SUPPORT_PLANE","zero plane normal");
    PlaneRecord f;f.drop_axis=axis;unsigned j=0;
    for(unsigned k=0;k<3;++k){w.node();if(k!=axis)f.kept_axes[j++]=k;}
    for(unsigned k=0;k<4;++k)f.canonical[k]=w.div(raw[k],raw[axis]);
    for(std::size_t k=0;k<g.planes.size();++k){w.comparison();if(g.planes[k].canonical==f.canonical)return k;}
    require(g.planes.size()<w.limits.planes,"SUPPORT_PLANE_LIMIT","plane count before append");
    w.record();g.planes.push_back(std::move(f));return g.planes.size()-1;
}
Q parameter(const P2& p,const P2& a,const P2& b,Work& w){
    w.comparison();unsigned axis=b[0]!=a[0]?0:1;
    require(a[axis]!=b[axis],"SUPPORT_ZERO_EDGE","zero projected segment");
    auto t=w.div(w.add(p[axis],-a[axis]),w.add(b[axis],-a[axis]));
    for(unsigned k=0;k<2;++k)if(w.add(a[k],w.mul(t,w.add(b[k],-a[k])))!=p[k])return -1;
    return t;
}
bool outside_box(const Geometry& g,const P3& p,Work& w){bool out=false;for(unsigned k=0;k<3;++k){w.comparison();out|=p[k]<g.lower[k]||p[k]>g.upper[k];}return out;}
namespace {
P3 native_point(const BoundedNefVertexRecord& v,Work& w){return {w.parse(v.point[0]),w.parse(v.point[1]),w.parse(v.point[2])};}
void import_occurrences(Geometry& g,Work& w){
    for(std::size_t u=0;u<g.uses.size();++u){
        w.node();auto& use=g.uses[u];use.use=u;
        require(use.owner_slot<g.native.size(),"SUPPORT_OWNER","native use owner range");
        const auto& owner=g.native[use.owner_slot];require(use.patch<owner.patches().size(),"SUPPORT_OWNER","native patch range");
        const auto& patch=owner.patches()[use.patch];
        for(unsigned k=0;k<4;++k)use.raw_oriented_plane[k]=w.parse(patch.plane[k]);
        use.plane=add_plane(g,use.raw_oriented_plane,w);
        use.raw_to_canonical=use.raw_oriented_plane[g.planes[use.plane].drop_axis];
        w.record();g.planes[use.plane].native_uses.push_back(u);
        for(std::size_t ci=0;ci<patch.cycles.size();++ci){
            w.node();const auto& cycle=patch.cycles[ci];bool point=cycle.kind==BoundedNefCycleKind::IsolatedPoint;
            auto count=point?1:cycle.edges.size();
            for(std::size_t oi=0;oi<count;++oi){
                w.node();NativeOccurrence o;o.use=u;o.cycle=ci;o.occurrence=oi;
                o.kind=point?PatchOccurrenceKind::IsolatedPoint:PatchOccurrenceKind::DirectedEdge;
                if(point){
                    require(cycle.isolated_vertex&&*cycle.isolated_vertex<owner.vertices().size(),"SUPPORT_OWNER","isolated cycle vertex range");
                    o.native_edge_or_vertex=*cycle.isolated_vertex;const auto& v=owner.vertices()[o.native_edge_or_vertex];
                    o.source=native_point(v,w);o.target=o.source;o.native_own_mark=v.mark;
                }else{
                    o.native_edge_or_vertex=cycle.edges[oi];require(o.native_edge_or_vertex<owner.edges().size(),"SUPPORT_OWNER","cycle edge range");
                    const auto& e=owner.edges()[o.native_edge_or_vertex];require(e.source<owner.vertices().size()&&e.target<owner.vertices().size(),"SUPPORT_OWNER","edge endpoint range");
                    o.source=native_point(owner.vertices()[e.source],w);o.target=native_point(owner.vertices()[e.target],w);o.native_own_mark=e.mark;
                    require(o.source!=o.target,"SUPPORT_ZERO_EDGE","native cycle zero edge");
                }
                project(g.planes[use.plane],o.source,w);project(g.planes[use.plane],o.target,w);
                w.record(2);g.coverage.push_back({g.occurrences.size(),{}, {}});g.occurrences.push_back(std::move(o));
            }
        }
    }
    w.stats.occurrences=g.occurrences.size();
}
void collect_origins(Geometry& g,Work& w){
    for(unsigned k=0;k<3;++k)for(unsigned side=0;side<2;++side){
        A3 a={0,0,0,side?-g.upper[k]:g.lower[k]};a[k]=side?1:-1;
        auto id=add_plane(g,a,w);w.record();g.planes[id].box_faces.push_back(2*k+side);
    }
    w.record(2*g.planes.size());g.charts.resize(g.planes.size());g.runtime.resize(g.planes.size());
    for(std::size_t ci=0;ci<g.planes.size();++ci){
        w.node();g.charts[ci].plane=ci;const auto& f=g.planes[ci];auto polygon=section(g,f,w);
        for(std::size_t k=0;k<polygon.size();++k){
            if(polygon.size()==2&&k==1)continue;
            SplitOrigin o;o.kind=SplitOriginKind::BoxEdge;o.source=lift(f,polygon[k],w);o.target=lift(f,polygon[(k+1)%polygon.size()],w);o.point=o.source==o.target;add_origin(g,ci,std::move(o),w);
        }
        for(std::size_t j=0;j<g.planes.size();++j){
            w.node();if(j==ci)continue;auto hits=cut(f,g.planes[j],polygon,w);if(hits.empty())continue;
            SplitOrigin o;o.kind=SplitOriginKind::PlaneCut;o.other_plane=j;o.source=lift(f,hits.front(),w);o.target=lift(f,hits.back(),w);o.point=o.source==o.target;add_origin(g,ci,std::move(o),w);
        }
        for(std::size_t id=0;id<g.occurrences.size();++id){
            w.node();const auto& x=g.occurrences[id];const auto& use=g.uses[x.use];if(use.plane!=ci)continue;
            SplitOrigin o;o.point=x.kind==PatchOccurrenceKind::IsolatedPoint;o.kind=o.point?SplitOriginKind::NativePoint:SplitOriginKind::NativeEdge;
            o.source=x.source;o.target=x.target;w.record(2);o.native_occurrences={id};
            o.native_atoms={{use.owner_slot,o.point?NativeAtomKind::Vertex:NativeAtomKind::Edge,x.native_edge_or_vertex}};add_origin(g,ci,std::move(o),w);
        }
        for(std::size_t oi=0;oi<g.native.size();++oi){
            const auto& owner=g.native[oi];
            for(std::size_t ei=0;ei<owner.edges().size();++ei){
                w.node();const auto& e=owner.edges()[ei];auto a=native_point(owner.vertices().at(e.source),w),b=native_point(owner.vertices().at(e.target),w);
                auto va=equation(f.canonical,a,w),vb=equation(f.canonical,b,w);
                SplitOrigin o;o.kind=SplitOriginKind::NativeEdgeIntersection;w.record();o.native_atoms={{oi,NativeAtomKind::Edge,ei}};
                if(va==0&&vb==0){o.source=a;o.target=b;}
                else if(va==0){o.source=a;o.target=a;}
                else if(vb==0){o.source=b;o.target=b;}
                else if((va<0&&vb>0)||(va>0&&vb<0)){auto t=w.div(-va,w.add(vb,-va));o.source=add3(a,scale3(subtract3(b,a,w),t,w),w);o.target=o.source;}
                else continue;
                o.point=o.source==o.target;add_origin(g,ci,std::move(o),w);
            }
            for(std::size_t vi=0;vi<owner.vertices().size();++vi){
                w.node();auto p=native_point(owner.vertices()[vi],w);if(equation(f.canonical,p,w)!=0)continue;
                SplitOrigin o;o.kind=SplitOriginKind::NativeVertexIntersection;o.point=true;o.source=p;o.target=p;w.record();o.native_atoms={{oi,NativeAtomKind::Vertex,vi}};add_origin(g,ci,std::move(o),w);
            }
        }
    }
    w.stats.planes=g.planes.size();
}
bool same_native(const NativeAtomAddress& a,const NativeAtomAddress& b){return a.owner_slot==b.owner_slot&&a.kind==b.kind&&a.native_ordinal==b.native_ordinal;}
void append_atoms(std::vector<NativeAtomAddress>& to,const std::vector<NativeAtomAddress>& from,Work& w){
    for(const auto& a:from){w.node();bool found=false;for(const auto& b:to){w.comparison();found|=same_native(a,b);}if(!found){w.record();to.push_back(a);}}
}
void synchronize(Geometry& g,Work& w){
    std::map<P3,std::size_t> ids;
    for(std::size_t ci=0;ci<g.charts.size();++ci){
        const auto& r=g.runtime[ci];
        for(auto v=r.arrangement->vertices_begin();v!=r.arrangement->vertices_end();++v){
            w.node();P2 q={v->point().x(),v->point().y()};auto p=lift(g.planes[ci],q,w);w.comparison();auto it=ids.find(p);
            if(it==ids.end()){w.record(2);it=ids.emplace(p,g.events.size()).first;g.events.push_back({p,{}, {}});}
            auto& event=g.events[it->second];w.record();event.donor_vertices.push_back({ci,0});
            for(auto oi:r.origins){
                w.node();const auto& o=g.origins[oi];bool on=o.point?o.source==p:false;
                if(!o.point){auto t=parameter(q,project(g.planes[ci],o.source,w),project(g.planes[ci],o.target,w),w);on=t>=0&&t<=1;}
                if(on)append_atoms(event.native_atoms,o.native_atoms,w);
            }
        }
    }
    require(w.product(g.events.size(),g.charts.size())<=w.limits.propagation,"SUPPORT_PROPAGATION_LIMIT","one-round propagation forecast before insertion");
    for(std::size_t ci=0;ci<g.charts.size();++ci){
        auto& r=g.runtime[ci];const auto& f=g.planes[ci];std::size_t count=0;
        for(const auto& e:g.events){w.node();if(equation(f.canonical,e.point,w)==0)++count;}
        auto extra=w.product(count,w.sum(1,w.product(3,r.segment_count)));
        if(extra&&w.stats.first_sync_dcel_reservation==0){w.stats.first_sync_dcel_prefix=w.stats.dcel_reserved;w.stats.first_sync_dcel_reservation=extra;}
        w.reserve_dcel(extra);r.dcel_reserved=w.sum(r.dcel_reserved,extra);
        CGAL::Arr_naive_point_location<Arr> locator(*r.arrangement);
        for(std::size_t ei=0;ei<g.events.size();++ei){
            w.node();const auto& e=g.events[ei];if(equation(f.canonical,e.point,w)!=0)continue;
            SplitOrigin o;o.kind=SplitOriginKind::PropagatedPoint;o.point=true;o.source=e.point;o.target=e.point;o.donor_event=ei;
            w.record(e.native_atoms.size());o.native_atoms=e.native_atoms;add_origin(g,ci,std::move(o),w);
            auto p=project(f,e.point,w);w.opaque();CGAL::insert_point(*r.arrangement,Kernel::Point_2(p[0],p[1]),locator);++w.stats.propagated_points;
        }
        w.opaque();require(r.arrangement->is_valid(),"SUPPORT_DCEL","returned arrangement invalid");
        auto actual=w.sum(r.arrangement->number_of_vertices(),w.sum(r.arrangement->number_of_halfedges(),r.arrangement->number_of_faces()));
        require(actual<=r.dcel_reserved,"SUPPORT_DCEL_LIMIT","returned DCEL exceeds pre-call reservation");w.stats.dcel_actual=w.sum(w.stats.dcel_actual,actual);
    }
}
void check_coverage(Geometry& g,Work& w){
    for(const auto& cover:g.coverage){
        w.node();const auto& occurrence=g.occurrences[cover.occurrence];
        if(occurrence.kind==PatchOccurrenceKind::IsolatedPoint){require(cover.points.size()==1,"SUPPORT_COVERAGE","isolated occurrence not mapped exactly once");continue;}
        w.record(cover.segments.size());std::vector<std::pair<Q,Q>> intervals;
        for(const auto& child:cover.segments){w.node();intervals.push_back(std::minmax(child.t0,child.t1));}
        std::sort(intervals.begin(),intervals.end(),[&](const auto& a,const auto& b){w.comparison();return a<b;});Q end=0;
        for(const auto& interval:intervals){w.comparison();require(interval.first==end&&interval.second>interval.first&&interval.second<=1,"SUPPORT_COVERAGE","directed occurrence interval gap/overlap");end=interval.second;}
        require(end==1,"SUPPORT_COVERAGE","incomplete original directed occurrence");
    }
    for(auto& event:g.events)for(auto& donor:event.donor_vertices){
        w.node();bool found=false;const auto& vertices=g.charts[donor.chart].vertices;
        for(std::size_t vi=0;vi<vertices.size();++vi){w.comparison();if(vertices[vi].point3==event.point){donor.ordinal=vi;found=true;break;}}
        require(found,"SUPPORT_PROPAGATION","missing original donor vertex after propagation");
    }
    for(std::size_t ci=0;ci<g.charts.size();++ci)for(const auto& v:g.charts[ci].vertices){
        w.node();bool known=false;for(const auto& e:g.events){w.comparison();if(e.point==v.point3){known=true;break;}}require(known,"SUPPORT_PROPAGATION","one-round insertion created an unrecorded point");
        for(std::size_t cj=0;cj<g.charts.size();++cj){w.node();if(equation(g.planes[cj].canonical,v.point3,w)!=0)continue;bool present=false;for(const auto& x:g.charts[cj].vertices){w.comparison();if(x.point3==v.point3){present=true;break;}}require(present,"SUPPORT_PROPAGATION","missing point in a containing chart");}
    }
}
} // namespace
void build_geometry(Geometry& g,Work& w){
    w.progress.stage=PiecewiseSupportStage::Import;import_occurrences(g,w);collect_origins(g,w);
    w.progress.stage=PiecewiseSupportStage::Subdivision;initial_arrangements(g,w);synchronize(g,w);
    for(std::size_t ci=0;ci<g.charts.size();++ci)freeze_chart(g,ci,w);
    check_coverage(g,w);
}
} // namespace algoplasma::geometry::implicit::detail::support_internal

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
