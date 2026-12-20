// SPDX-License-Identifier: GPL-3.0-only
#include "connectivity_location.hpp"
#include "quadratic_storage.hpp"
#include "convex_partition.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace quad {
namespace {
using geometry_internal::Q;
using geometry_internal::P3;
using geometry_internal::Work;
using Corners=std::array<P3,8>;

Q value(const Quadratic& f,const P3& p,Work& w){
    auto q=f.constant;
    for(unsigned k=0;k<3;++k)
        q=w.add(q,w.mul(p[k],w.add(f.linear[k],w.mul(f.square[k],p[k]))));
    return q;
}
P3 gradient(const Quadratic& f,const P3& p,Work& w){
    P3 g;
    for(unsigned k=0;k<3;++k)g[k]=w.add(f.linear[k],w.mul(2,w.mul(f.square[k],p[k])));
    return g;
}
Q evaluate(const QuadraticConnectivity& mesh,const P3& p,Work& w){
    ensure(!mesh.forms.empty(),"missing original quadratic");
    auto q=value(mesh.forms[0],p,w);
    for(std::size_t i=1;i<mesh.forms.size();++i){
        const auto v=value(mesh.forms[i],p,w);
        w.comparison();
        if(mesh.maximum?v>q:v<q)q=v;
    }
    return q;
}

// Entries in an additive mask address subboxes. For an envelope, volume
// masks address vertices and EB masks address the six proved simplices.
struct Domain {
    Byte vertices=0,patches=0;
    std::array<Byte,6> carriers{};
};
Domain monotone(const QuadraticConnectivity& mesh,const Event& event,ConnectivityLocation& at){
    unsigned lower=0,upper=0;
    for(unsigned k=0;k<3;++k)if(event.split&(1u<<k)){
        const auto turn=at.w.derived(*mesh.stationary[k]);
        at.w.comparison();
        if(at.point[k]<=turn)lower|=1u<<k;
        if(at.point[k]>=turn)upper|=1u<<k;
    }
    Domain d;
    for(unsigned i=0;i<8;++i)
        if(!(i&~upper)&&!((event.split&~i)&~lower))d.vertices|=1u<<i;
    d.patches=d.vertices;
    return d;
}
Corners corners(ConnectivityLocation& at){
    Corners box;
    for(unsigned k=0;k<3;++k){
        const auto& knots=at.data.grid.exact_edges[k];
        const auto lo=at.w.derived(knots[at.index[k]]),hi=at.w.derived(knots[at.index[k]+1]);
        for(unsigned i=0;i<8;++i)box[i][k]=(i&(1u<<k))?hi:lo;
    }
    return box;
}
Domain envelope(const Event& e,const Corners& box,ConnectivityLocation& at){
    Domain d;
    if(e.diagonal()==EnvelopeCut::monotone){
        d.vertices=255;d.patches=1;d.carriers[0]=255;
        return d;
    }
    unsigned n=0;
    simplices(e.diagonal(),[&](Byte vertices){
        convex::Tet tet;
        unsigned j=0;
        for(unsigned k=0;k<8;++k)if(vertices&(1u<<k))tet[j++]=box[k];
        if(convex::contains(tet,at.point,at.w)){
            d.vertices|=vertices;d.patches|=1u<<n;
            d.carriers[n]=vertices;
        }
        ++n;
    });
    return d;
}

// A tie at a single point is insufficient: an actual one-sided branch
// must dominate on a whole incident simplex (or on the monotone box).
void directions(const QuadraticConnectivity& mesh,const Domain& d,Byte patches,
                const Corners& box,ConnectivityLocation& at,ConnectivityFaceHit& hit){
    std::array<Q,8> values;
    for(unsigned i=0;i<8;++i)values[i]=evaluate(mesh,box[i],at.w);
    Byte covered=0;
    for(const auto& f:mesh.forms){
        Byte vertices=0;
        for(unsigned i=0;i<8;++i){
            at.w.comparison();
            if(value(f,box[i],at.w)==values[i])vertices|=1u<<i;
        }
        Byte supported=0;
        for(unsigned j=0;j<6;++j)if((patches&(1u<<j))&&!(d.carriers[j]&~vertices))
            supported|=1u<<j;
        // Agreement on one whole tetrahedron proves identical affine
        // residuals. Equivalent syntax must not duplicate a smooth normal.
        if(supported&~covered){
            covered|=supported;
            at.w.record();
            hit.reference_normals.push_back(at.normal(gradient(f,at.point,at.w)));
        }
    }
    ensure(covered==patches,"no one-sided source on an incident patch");
}
Byte face_vertices(const Event& owner,unsigned slot,unsigned local_side,
                   const Corners& box,ConnectivityLocation& at){
    const unsigned fixed=1u<<(slot/2),high=slot%2?fixed:0;
    if(owner.diagonal()==EnvelopeCut::monotone)return 255;
    const auto start=(owner.diagonal()&~fixed)|high,end=start^(7^fixed);
    // The stored face belongs to the low cell if that cell has an event.
    // Its vertex numbers can therefore use the opposite normal coordinate.
    const auto vertex=[&](unsigned i)->const P3&{
        return box[(i&~fixed)|(local_side%2?fixed:0)];
    };
    Byte mask=0;
    for(unsigned bit:{1u,2u,4u})if(bit!=fixed){
        const auto third=start^bit;
        const convex::Triangle tri{vertex(start),vertex(end),vertex(third)};
        if(convex::contains(tri,slot/2,at.point,at.w))
            mask|=(1u<<start)|(1u<<end)|(1u<<third);
    }
    return mask;
}
void wall(const QuadraticConnectivity& mesh,const Event& e,const Domain& d,const Corners& box,
          unsigned side,ConnectivityLocation& at){
    auto slot=side;
    const auto axis=side/2;
    const Event* owner=&e;
    if(!(side%2)&&at.index[axis]){
        auto low=at.index;
        --low[axis];
        if(const auto* previous=mesh.cell(low).event){owner=previous;++slot;}
    }
    const auto& group=owner->walls[slot];
    ensure(group.count,"missing quadratic wall");
    if(group.count==1){at.face(side,0);return;}
    Byte mask=0;
    if(mesh.envelope)mask=face_vertices(*owner,slot,side,box,at);
    else{
        const auto fixed=1u<<axis;
        const auto bit=slot%2?(fixed&owner->split):0;
        for(unsigned i=0;i<8;++i)if(d.vertices&(1u<<i))mask|=1u<<((i&~fixed)|bit);
    }
    const auto& bodies=at.result.fragments;
    const auto start=at.result.faces.size();
    for(unsigned i=0;i<group.count;++i){
        const auto& part=group.parts[i];
        const auto local=side%2?part.low:part.high;
        if((part.mask&mask)&&std::find(bodies.begin(),bodies.end(),local)!=bodies.end())at.face(side,i);
    }
    ensure(at.result.faces.size()>start,"no open wall closure at the query point");
}
} // namespace
} // namespace quad

void locate_quadratic(ConnectivityLocation& at){
    const auto& mesh=*at.data.quadratic;
    const auto* event=mesh.cell(at.index).event;
    if(!event){at.whole();return;}
    const auto& e=*event;
    quad::Corners box;
    if(mesh.envelope)box=quad::corners(at);
    const auto domain=mesh.envelope?quad::envelope(e,box,at):quad::monotone(mesh,e,at);
    const auto q=quad::evaluate(mesh,at.point,at.w);
    for(unsigned s=0;s<2;++s)if(s?q>=0:q<=0){
        for(unsigned i=0;i<8;++i)if(domain.vertices&(1u<<i)){
            const auto j=e.owner[s][i];const auto& known=at.result.fragments;
            if(j!=quad::absent&&std::find(known.begin(),known.end(),j)==known.end())at.volume(j);
        }
    }
    for(unsigned i=0;i<6;++i)if(at.walls&(1u<<i))quad::wall(mesh,e,domain,box,i,at);
    if(q==0)for(unsigned i=0;i<e.interface.count;++i){
        const auto mask=domain.patches&e.interface.parts[i].mask;
        if(!mask)continue;
        auto& hit=at.face(6,i,&mesh.source);
        if(mesh.envelope)quad::directions(mesh,domain,mask,box,at,hit);
        else{
            at.w.record();
            hit.reference_normals.push_back(at.normal(quad::gradient(mesh.forms[0],at.point,at.w)));
        }
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-20 01:47 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-20 01:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)
