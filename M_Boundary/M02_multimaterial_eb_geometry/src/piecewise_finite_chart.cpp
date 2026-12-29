// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_finite_chart_detail.hpp"

namespace algoplasma::geometry::implicit::detail::support_internal {
void add_origin(Geometry& g,std::size_t chart,SplitOrigin o,Work& w){
    auto& r=g.runtime[chart];auto& count=o.point?r.point_count:r.segment_count;
    require(count<(o.point?w.limits.input_points:w.limits.input_occurrences),"SUPPORT_INPUT_LIMIT","per-chart origin count before append");
    // Native provenance vectors are charged by each producer before allocation.
    w.record(2);o.chart=chart;
    r.origins.push_back(g.origins.size());g.origins.push_back(std::move(o));++count;
    if(g.origins.back().point)++w.stats.input_points;
}
std::vector<P2> section(const Geometry& g,const PlaneRecord& f,Work& w){
    const auto a=f.kept_axes[0],b=f.kept_axes[1];w.record(4);
    std::vector<P2> poly={{{g.lower[a],g.lower[b]}},{{g.upper[a],g.lower[b]}},{{g.upper[a],g.upper[b]}},{{g.lower[a],g.upper[b]}}};
    for(unsigned side=0;side<2;++side){
        std::vector<P2> next;
        for(std::size_t k=0;k<poly.size();++k){
            w.node();const auto& p=poly[k];const auto& q=poly[(k+1)%poly.size()];
            auto vp=w.add(lift(f,p,w)[f.drop_axis],-(side?g.upper[f.drop_axis]:g.lower[f.drop_axis]));
            auto vq=w.add(lift(f,q,w)[f.drop_axis],-(side?g.upper[f.drop_axis]:g.lower[f.drop_axis]));
            if(!side){vp=-vp;vq=-vq;}
            if(vp<=0){w.record();next.push_back(p);}
            if((vp<0&&vq>0)||(vp>0&&vq<0)){
                auto t=w.div(-vp,w.add(vq,-vp));P2 x;
                for(unsigned j=0;j<2;++j)x[j]=w.add(p[j],w.mul(t,w.add(q[j],-p[j])));
                w.record();next.push_back(std::move(x));
            }
        }
        poly=std::move(next);
    }
    std::vector<P2> result;
    for(const auto& p:poly){w.node();bool seen=false;for(const auto& q:result){w.comparison();seen|=p==q;}if(!seen){w.record();result.push_back(p);}}
    return result;
}
std::vector<P2> cut(const PlaneRecord& base,const PlaneRecord& other,const std::vector<P2>& polygon,Work& w){
    std::vector<P2> hits;
    auto append=[&](const P2& p){for(const auto& q:hits){w.comparison();if(q==p)return;}w.record();hits.push_back(p);};
    for(std::size_t k=0;k<polygon.size();++k){
        w.node();const auto& a=polygon[k];const auto& b=polygon[(k+1)%polygon.size()];
        auto va=equation(other.canonical,lift(base,a,w),w),vb=equation(other.canonical,lift(base,b,w),w);
        if(va==0)append(a);
        if((va<0&&vb>0)||(va>0&&vb<0)){
            auto t=w.div(-va,w.add(vb,-va));P2 p;for(unsigned j=0;j<2;++j)p[j]=w.add(a[j],w.mul(t,w.add(b[j],-a[j])));append(p);
        }
    }
    std::sort(hits.begin(),hits.end(),[&](const auto& a,const auto& b){w.comparison();return a<b;});
    if(hits.size()>2){P2 a=hits.front(),b=hits.back();hits={a,b};}return hits;
}
void initial_arrangements(Geometry& g,Work& w){
    for(std::size_t ci=0;ci<g.charts.size();++ci){
        w.node();auto& r=g.runtime[ci];const auto& f=g.planes[ci];auto n=r.segment_count,p=r.point_count;
        auto eb=w.product(n,w.sum(w.product(2,n),p));
        auto vb=w.sum(w.sum(w.product(2,n),p),w.product(n,n?n-1:0)/2);
        auto forecast=w.sum(w.product(n,eb),w.product(w.sum(n,p),vb));
        require(forecast<=w.limits.pair_forecast-w.stats.pair_forecast,"SUPPORT_PAIR_LIMIT","whole chart backcheck forecast before opaque entry");w.stats.pair_forecast+=forecast;
        r.dcel_reserved=w.sum(vb,w.sum(w.product(3,eb),1));
        if(w.stats.first_initial_dcel_reservation==0){w.stats.first_initial_dcel_prefix=w.stats.dcel_reserved;w.stats.first_initial_dcel_reservation=r.dcel_reserved;}
        w.reserve_dcel(r.dcel_reserved);
        w.record(n);std::vector<Traits::Curve_2> curves;curves.reserve(n);std::size_t maxbits=0;
        for(auto id:r.origins){
            w.node();const auto& o=g.origins[id];auto a=project(f,o.source,w),b=project(f,o.target,w);
            for(const auto& q:{a,b})for(const auto& x:q){w.node();maxbits=std::max(maxbits,w.number_bits(x));}
            if(!o.point)curves.emplace_back(Kernel::Point_2(a[0],a[1]),Kernel::Point_2(b[0],b[1]));
        }
        require(w.sum(w.product(128,maxbits),256)<=w.limits.derived_bits,"SUPPORT_BITS","opaque coordinate bit forecast before construction");
        w.opaque();CGAL::insert(*r.arrangement,curves.begin(),curves.end());CGAL::Arr_naive_point_location<Arr> locator(*r.arrangement);
        for(auto id:r.origins){w.node();const auto& o=g.origins[id];if(o.point){auto p2=project(f,o.source,w);w.opaque();CGAL::insert_point(*r.arrangement,Kernel::Point_2(p2[0],p2[1]),locator);}}
    }
}
void freeze_chart(Geometry& g,std::size_t ci,Work& w){
    auto& r=g.runtime[ci];auto& c=g.charts[ci];const auto& f=g.planes[ci];const auto& arr=*r.arrangement;
    auto entities=w.sum(arr.number_of_vertices(),w.sum(arr.number_of_halfedges(),arr.number_of_faces()));
    // Typed rows, index-map nodes, and retained face handles are distinct storage.
    w.record(w.sum(w.product(2,entities),arr.number_of_faces()));
    for(auto v=arr.vertices_begin();v!=arr.vertices_end();++v){
        w.node();w.comparison();r.vertices.emplace(address(v),r.vertices.size());DcelVertexRecord row;
        row.point2={v->point().x(),v->point().y()};for(const auto& q:row.point2){w.number(q);g.coordinate_bits=std::max(g.coordinate_bits,w.number_bits(q));}row.point3=lift(f,row.point2,w);
        require(project(f,row.point3,w)==row.point2,"SUPPORT_LIFT","final exact lift round trip");c.vertices.push_back(std::move(row));
    }
    for(auto h=arr.halfedges_begin();h!=arr.halfedges_end();++h){w.node();w.comparison();r.halfedges.emplace(address(h),r.halfedges.size());}
    for(auto face=arr.faces_begin();face!=arr.faces_end();++face){w.node();w.comparison();r.faces.emplace(address(face),r.faces.size());r.face_handles.push_back(face);}
    c.halfedges.resize(r.halfedges.size());
    for(auto h=arr.halfedges_begin();h!=arr.halfedges_end();++h){
        w.node();auto id=index(r.halfedges,h,w);auto& e=c.halfedges[id];
        e.source=index(r.vertices,h->source(),w);e.target=index(r.vertices,h->target(),w);e.twin=index(r.halfedges,h->twin(),w);
        e.next=index(r.halfedges,h->next(),w);e.prev=index(r.halfedges,h->prev(),w);e.face=index(r.faces,h->face(),w);
        w.record();c.vertices[e.source].outgoing_halfedges.push_back(id);
        for(auto oi:r.origins){
            w.node();const auto& o=g.origins[oi];if(o.point)continue;
            auto a=project(f,o.source,w),b=project(f,o.target,w);
            auto t0=parameter(c.vertices[e.source].point2,a,b,w),t1=parameter(c.vertices[e.target].point2,a,b,w);
            if(t0<0||t0>1||t1<0||t1>1)continue;
            require(t0!=t1,"SUPPORT_COVERAGE","zero directed child interval");
            w.record(2);e.origins.push_back(oi);e.origin_parameters.push_back({t0,t1});
            if(id<e.twin)for(auto occurrence:o.native_occurrences){w.node();w.record();g.coverage[occurrence].segments.push_back({{ci,id},t0,t1});}
        }
        require(!e.origins.empty(),"SUPPORT_COVERAGE","output halfedge lacks a complete source segment");
    }
    for(std::size_t vi=0;vi<c.vertices.size();++vi){
        auto& v=c.vertices[vi];
        for(auto oi:r.origins){
            w.node();const auto& o=g.origins[oi];bool on=o.point?o.source==v.point3:false;
            if(!o.point){auto t=parameter(v.point2,project(f,o.source,w),project(f,o.target,w),w);on=t>=0&&t<=1;}
            if(on){w.record();v.origins.push_back(oi);if(o.point)for(auto occurrence:o.native_occurrences){w.record();g.coverage[occurrence].points.push_back({ci,vi});}}
        }
        require(!v.origins.empty(),"SUPPORT_COVERAGE","output vertex lacks complete source provenance");
    }
    w.record(c.halfedges.size());std::vector<unsigned> visits(c.halfedges.size(),0);std::set<std::size_t> isolated;
    auto cycle=[&](auto first,std::size_t face){
        DcelCycleRecord row;auto cur=first;std::size_t steps=0;
        do{w.node();require(++steps<=c.halfedges.size(),"SUPPORT_DCEL","cycle does not close");auto h=index(r.halfedges,cur,w);require(c.halfedges[h].face==face&&++visits[h]==1,"SUPPORT_DCEL","cycle ownership or multiplicity");w.record();row.halfedges.push_back(h);++cur;}while(cur!=first);
        w.record();auto id=c.cycles.size();c.cycles.push_back(std::move(row));return id;
    };
    for(auto face=arr.faces_begin();face!=arr.faces_end();++face){
        w.node();auto id=index(r.faces,face,w);DcelFaceRecord row;row.unbounded=face->is_unbounded();
        for(auto x=face->outer_ccbs_begin();x!=face->outer_ccbs_end();++x){w.node();w.record();row.outer_cycles.push_back(cycle(*x,id));}
        for(auto x=face->inner_ccbs_begin();x!=face->inner_ccbs_end();++x){w.node();w.record();row.inner_cycles.push_back(cycle(*x,id));}
        for(auto x=face->isolated_vertices_begin();x!=face->isolated_vertices_end();++x){w.node();auto v=index(r.vertices,x,w);w.comparison();w.record();require(isolated.insert(v).second,"SUPPORT_DCEL","duplicate isolated vertex");w.record(2);row.isolated_vertices.push_back(v);c.vertices[v].isolated_in_faces.push_back(id);}
        c.faces.push_back(std::move(row));
    }
    for(auto n:visits){w.node();require(n==1,"SUPPORT_DCEL","orphan halfedge");}
    for(std::size_t h=0;h<c.halfedges.size();++h){w.node();const auto& e=c.halfedges[h];require(c.halfedges[e.twin].twin==h&&c.halfedges[e.next].prev==h&&c.halfedges[e.prev].next==h,"SUPPORT_DCEL","full twin/next/prev inverse relation");}
    ++w.progress.completed_charts;
}
SupportAtlasHit locate(const Geometry& g,std::size_t ci,const P3& p,Work& w){
    const auto q=project(g.planes[ci],p,w);
    const auto& chart=g.charts[ci];
    w.location(false);
    // Check the exact point before perturbing the ray. Isolated vertices
    // and edges inside another boundary cycle have their own identities.
    for(std::size_t i=0;i<chart.vertices.size();++i){
        w.node();w.comparison();
        if(q==chart.vertices[i].point2)return {ci,0,i};
    }
    // In an open face, (x,y+epsilon) belongs to that same face for all
    // sufficiently small positive epsilon. Its first hit to the right is
    // ordered by (x_cross,dx/dy), retaining y_low <= y < y_high. The DCEL
    // face to the left of the upward halfedge is the face approached.
    std::optional<std::size_t> first;
    Q best_x,best_slope;
    for(std::size_t i=0;i<chart.halfedges.size();++i){
        w.node();
        const auto& e=chart.halfedges[i];
        const auto& a=chart.vertices[e.source].point2;
        const auto& b=chart.vertices[e.target].point2;
        w.comparison();
        if(a[1]>b[1])continue;
        w.comparison();w.comparison();
        if(q[1]<a[1]||q[1]>b[1])continue;
        w.comparison();
        if(a[1]==b[1]){
            w.comparison();w.comparison();
            if(a[0]<q[0]&&q[0]<b[0])return {ci,1,i};
            continue;
        }
        const auto slope=w.div(w.add(b[0],-a[0]),w.add(b[1],-a[1]));
        const auto x=w.add(a[0],w.mul(w.add(q[1],-a[1]),slope));
        w.comparison();
        if(x==q[0])return {ci,1,i};
        w.comparison();w.comparison();
        if(x<q[0]||q[1]==b[1])continue;
        w.comparison();
        if(!first||x<best_x||(x==best_x&&slope<best_slope)){
            first=i;best_x=x;best_slope=slope;
        }
    }
    if(first)return {ci,2,chart.halfedges[*first].face};
    for(std::size_t i=0;i<chart.faces.size();++i){
        w.node();
        if(chart.faces[i].unbounded)return {ci,2,i};
    }
    fail("SUPPORT_LOCATION","missing unbounded face","finite chart");
}
P3 face_seed(const Geometry& g,std::size_t ci,std::size_t fi,Work& w){
    const auto& c=g.charts[ci];const auto& face=c.faces[fi];require(!face.unbounded&&!face.outer_cycles.empty(),"SUPPORT_SEED","bounded face lacks outer cycle");
    auto h=c.cycles[face.outer_cycles.front()].halfedges.front();const auto& e=c.halfedges[h];auto a=c.vertices[e.source].point2,b=c.vertices[e.target].point2;
    P2 m,direction;for(unsigned k=0;k<2;++k)m[k]=w.mul(w.add(a[k],b[k]),Q(1,2));direction={-w.add(b[1],-a[1]),w.add(b[0],-a[0])};
    auto cross=[&](const P2& x,const P2& y){return w.add(w.mul(x[0],y[1]),-w.mul(x[1],y[0]));};
    auto sub=[&](const P2& x,const P2& y){return P2{w.add(x[0],-y[0]),w.add(x[1],-y[1])};};
    std::optional<Q> limit;auto candidate=[&](const Q& t){w.comparison();if(t>0&&(!limit||t<*limit))limit=t;};
    for(std::size_t hi=0;hi<c.halfedges.size();++hi){
        w.node();const auto& x=c.halfedges[hi];if(hi>x.twin)continue;auto u=c.vertices[x.source].point2,v=c.vertices[x.target].point2;
        auto s=sub(v,u),r=sub(u,m);auto det=cross(direction,s);
        if(det!=0){auto t=w.div(cross(r,s),det),q=w.div(cross(r,direction),det);if(q>=0&&q<=1)candidate(t);}
        else if(cross(r,direction)==0){unsigned k=direction[0]!=0?0:1;candidate(w.div(w.add(u[k],-m[k]),direction[k]));candidate(w.div(w.add(v[k],-m[k]),direction[k]));}
    }
    for(const auto& v:c.vertices){w.node();auto r=sub(v.point2,m);if(cross(r,direction)==0){unsigned k=direction[0]!=0?0:1;candidate(w.div(r[k],direction[k]));}}
    auto step=limit?w.mul(*limit,Q(1,2)):Q(1);P2 p;for(unsigned k=0;k<2;++k)p[k]=w.add(m[k],w.mul(step,direction[k]));
    auto p3=lift(g.planes[ci],p,w);auto actual=locate(g,ci,p3,w);require(actual.dimension==2&&actual.ordinal==fi,"SUPPORT_SEED","exact seed not in its original relative-open face");return p3;
}
} // namespace algoplasma::geometry::implicit::detail::support_internal

// 2026-12-26 19:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)
