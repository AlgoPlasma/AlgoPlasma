// SPDX-License-Identifier: GPL-3.0-only
#include "separable_partition.hpp"
#include <algorithm>
#include <set>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
using support_internal::add3;
using support_internal::scale3;
using support_internal::subtract3;
using Points=std::vector<Point>;
struct Plane {Point normal;Q offset;};
using Planes=std::vector<Plane>;
void require(bool ok,const char* why){
    if(!ok)fail("CONVEX_PARTITION_UNRESOLVED",why,"finite quadratic support");
}
Q dot(const Point& a,const Point& b,Work& w){
    return w.add(w.add(w.mul(a[0],b[0]),w.mul(a[1],b[1])),w.mul(a[2],b[2]));
}
Point cross(const Point& a,const Point& b,Work& w){
    Point out;
    for(unsigned i=0;i<3;++i){
        unsigned j=(i+1)%3,k=(i+2)%3;
        out[i]=w.add(w.mul(a[j],b[k]),-w.mul(a[k],b[j]));
    }
    return out;
}
Q det(const Point& a,const Point& b,const Point& c,Work& w){return dot(a,cross(b,c,w),w);}
Point transform(const Matrix& m,const Point& x,Work& w){
    return {dot(m[0],x,w),dot(m[1],x,w),dot(m[2],x,w)};
}
bool inside(const Planes& cuts,const Point& x,Work& w){
    for(const auto& cut:cuts){
        w.comparison();
        if(dot(cut.normal,x,w)>cut.offset)return false;
    }
    return true;
}
Points basis(const Points& vertices,Work& w){
    Points dirs;
    for(const auto& x:vertices){
        const auto v=subtract3(x,vertices.front(),w);
        w.comparison();
        if((dirs.empty()&&v!=Point{})||(dirs.size()==1&&cross(dirs[0],v,w)!=Point{})||
            (dirs.size()==2&&det(dirs[0],dirs[1],v,w)!=0)){
            w.record();
            dirs.push_back(v);
            if(dirs.size()==3)break;
        }
    }
    return dirs;
}
// A convex edge is the common intersection of two independent tight
// planes. Cut just those edges, including nonsimple vertices only once.
Points clipped(const Points& vertices,const Planes& planes,const Plane& clip,Work& w){
    w.record(w.product(2,vertices.size()));
    std::vector<Q> levels;
    std::vector<std::vector<std::size_t>> tight;
    bool kept=false,removed=false;
    for(const auto& x:vertices){
        const auto d=w.add(dot(clip.normal,x,w),-clip.offset);
        levels.push_back(d);
        kept=kept||d<0;
        removed=removed||d>0;
    }
    if(!removed){w.record(vertices.size());return vertices;}
    if(!kept)return {};
    std::set<Point> result;
    for(std::size_t i=0;i<vertices.size();++i){
        if(levels[i]<=0){w.record();result.insert(vertices[i]);}
        auto& list=tight.emplace_back();
        for(std::size_t j=0;j<planes.size();++j){
            w.comparison();
            if(dot(planes[j].normal,vertices[i],w)==planes[j].offset){
                w.record();list.push_back(j);
            }
        }
    }
    for(std::size_t i=0;i<vertices.size();++i)if(levels[i]<0){
        for(std::size_t j=0;j<vertices.size();++j)if(levels[j]>0){
            bool edge=false;
            const Point* normal=nullptr;
            for(auto a:tight[i]){
                w.comparison();
                if(!std::binary_search(tight[j].begin(),tight[j].end(),a))continue;
                const auto& n=planes[a].normal;
                if(n==Point{})continue;
                if(normal&&cross(*normal,n,w)!=Point{}){edge=true;break;}
                normal=&n;
            }
            if(!edge)continue;
            const auto t=w.div(-levels[i],w.add(levels[j],-levels[i]));
            const auto x=add3(vertices[i],scale3(subtract3(vertices[j],vertices[i],w),t,w),w);
            require(inside(planes,x,w)&&dot(clip.normal,x,w)==clip.offset,"invalid clipped edge");
            w.record();result.insert(x);
        }
    }
    w.record(result.size());
    return {result.begin(),result.end()};
}

// Unique unconstrained minimum in this affine hull. The restriction of a
// positive definite form to independent directions has positive pivots.
Point stationary(const Field& field,std::size_t term,const Point& origin,const Points& dirs,Work& w){
    const auto g=gradient(field,term,origin,w);
    const auto n=dirs.size();
    Matrix m{};
    Point b{};
    for(std::size_t i=0;i<n;++i){
        b[i]=w.div(-dot(dirs[i],g,w),2);
        const auto h=transform(field.quadratic,dirs[i],w);
        for(std::size_t j=0;j<n;++j)m[i][j]=dot(dirs[j],h,w);
    }
    for(std::size_t i=0;i<n;++i){
        const Q pivot=m[i][i];
        require(pivot>0,"nonpositive restricted Hessian");
        for(std::size_t j=i;j<n;++j)m[i][j]=w.div(m[i][j],pivot);
        b[i]=w.div(b[i],pivot);
        for(std::size_t j=0;j<n;++j)if(i!=j){
            const Q scale=m[j][i];
            for(std::size_t k=i;k<n;++k)m[j][k]=w.add(m[j][k],-w.mul(m[i][k],scale));
            b[j]=w.add(b[j],-w.mul(b[i],scale));
        }
    }
    Point p=origin;
    for(std::size_t i=0;i<n;++i)p=add3(p,scale3(dirs[i],b[i],w),w);
    return p;
}

struct Fan {
    Point apex;
    std::vector<Points> simplices;
};
// Work from vertices up. The constrained minimum is either the interior
// stationary point or an already certified minimum on a proper facet.
// Reusing the same minimum in every incident cone makes their traces agree.
struct Piece {
    const Field& field;
    std::size_t term;
    Work& w;
    Planes cuts;
    std::map<Points,Fan> cache;
    const Fan& build(const Points& vertices){
        w.node();
        const auto found=cache.find(vertices);
        if(found!=cache.end())return found->second;
        const auto dirs=basis(vertices,w);
        const auto dim=dirs.size();
        w.record(vertices.size()+2);
        if(dim==0)return cache.emplace(vertices,Fan{vertices.front(),{vertices}}).first->second;
        std::set<Points> facets;
        for(const auto& plane:cuts){
            Points face;
            for(const auto& v:vertices){
                if(dot(plane.normal,v,w)==plane.offset){w.record();face.push_back(v);}
            }
            if(face.size()>=dim&&face.size()<vertices.size()&&basis(face,w).size()==dim-1){
                w.record();facets.insert(std::move(face));
            }
        }
        require(facets.size()>dim,"incomplete facet lattice");
        auto p=stationary(field,term,vertices.front(),dirs,w);
        if(!inside(cuts,p,w))p=vertices.front();
        auto best=polynomial_part(field,term,p,w);
        for(const auto& side:facets){
            const auto& candidate=build(side).apex;
            const auto next=polynomial_part(field,term,candidate,w);
            w.comparison();
            if(next<best){best=next;p=candidate;}
        }
        const auto g=gradient(field,term,p,w);
        require(inside(cuts,p,w),"apex outside branch");
        for(const auto& v:vertices)
            require(dot(g,subtract3(v,p,w),w)>=0,"minimum lacks a supporting plane");
        Fan fan{p,{}};
        for(const auto& side:facets){
            const auto& child=cache.at(side);
            if(child.apex==p)continue;
            // Strict convexity and the variational inequality above prove
            // strict increase along every nontrivial ray, not just edges.
            for(const auto& simplex:child.simplices){
                w.record(dim+2);
                auto& cone=fan.simplices.emplace_back(simplex);
                cone.push_back(p);
                std::sort(cone.begin(),cone.end());
                for(const auto& v:simplex)
                    require(polynomial_part(field,term,v,w)>best,"non-increasing flag");
            }
        }
        require(!fan.simplices.empty(),"missing rays");
        return cache.emplace(vertices,std::move(fan)).first->second;
    }
};

// If an affine branch difference has one sign throughout the box and
// every derivative has one sign, the constrained minimum on each box
// face is its low corner in the corresponding increasing coordinates.
// The recursive cone construction then has exactly six coordinate orders.
std::optional<std::size_t> dominant(const Field& field,const Box& box,Work& w){
    for(std::size_t i=0;i<field.terms.size();++i){
        bool whole=true;
        for(std::size_t j=0;j<field.terms.size();++j)if(i!=j){
            const auto& first=field.terms[field.maximum?j:i];
            const auto& second=field.terms[field.maximum?i:j];
            Q upper=w.add(first.constant,-second.constant);
            for(unsigned a=0;a<3;++a){
                const auto n=w.add(first.linear[a],-second.linear[a]);
                if(n!=0)upper=w.add(upper,w.mul(n,n>0?box.upper[a]:box.lower[a]));
            }
            w.comparison();
            if(upper>0){whole=false;break;}
        }
        if(whole)return i;
    }
    return {};
}
bool box_flags(const Field& field,const Box& box,std::size_t term,Cell& out,Work& w){
    unsigned low=0;
    for(unsigned i=0;i<3;++i){
        Q lower=field.terms[term].linear[i],upper=lower;
        for(unsigned j=0;j<3;++j){
            if(field.quadratic[i][j]==0)continue;
            const auto a=w.mul(2,field.quadratic[i][j]);
            lower=w.add(lower,w.mul(a,a>0?box.lower[j]:box.upper[j]));
            upper=w.add(upper,w.mul(a,a>0?box.upper[j]:box.lower[j]));
        }
        w.comparison();
        if(upper<=0)low|=1u<<i;
        else if(lower<0)return false;
    }
    append_monotone_box(field,box,box,term,low,out,w);
    for(auto& wall:out.walls){
        require(wall.size()==2,"missing monotone wall restriction");
        if(wall[1].corners<wall[0].corners)std::swap(wall[0],wall[1]);
    }
    return true;
}

struct Use {std::size_t owner;Point opposite;};
using Uses=std::map<Triangle,std::vector<Use>>;
void store(Cell& out,Uses& uses,Q& six_volume,const Piece& piece,const Points& s,Work& w){
    require(s.size()==4,"wrong flag dimension");
    const auto v=det(subtract3(s[1],s[0],w),subtract3(s[2],s[0],w),subtract3(s[3],s[0],w),w);
    require(v!=0,"flat flag");
    six_volume=w.add(six_volume,v<0?-v:v);
    w.record(5);
    const auto id=out.flags.size();
    out.flags.push_back({{s[0],s[1],s[2],s[3]},piece.term});
    for(unsigned j=0;j<4;++j){
        const auto& x=s[j];
        const auto value=polynomial_part(piece.field,piece.term,x,w);
        const auto prev=out.values.find(x);
        if(prev!=out.values.end())require(prev->second.polynomial==value,"inconsistent sign restrictions");
        else{
            for(std::size_t i=0;i<piece.field.terms.size();++i){
                const auto other=polynomial_part(piece.field,i,x,w);
                require(piece.field.maximum?value>=other:value<=other,"inactive support");
            }
            w.record(2);out.values.emplace(x,value);
        }
        Triangle face;
        for(unsigned i=0,k=0;i<4;++i)if(i!=j)face[k++]=s[i];
        w.record(5);
        uses[face].push_back({id,x});
    }
}
void certify(Cell& out,const Uses& uses,const Box& box,Work& w){
    for(const auto& [tri,sides]:uses){
        w.node();
        int boundary=-1;
        for(int a=0;a<3;++a)if(tri[0][a]==tri[1][a]&&tri[0][a]==tri[2][a]){
            if(tri[0][a]==box.lower[a])boundary=2*a;
            if(tri[0][a]==box.upper[a])boundary=2*a+1;
        }
        if(boundary>=0){
            require(sides.size()==1,"overlapping wall supports");
            w.record(4);out.walls[boundary].push_back({tri,sides[0].owner});
        }else{
            require(sides.size()==2,"unmatched internal support");
            const auto n=cross(subtract3(tri[1],tri[0],w),subtract3(tri[2],tri[0],w),w);
            const auto side=[&](const Use& u){return dot(n,subtract3(u.opposite,tri[0],w),w);};
            const Q lo=side(sides[0]),hi=side(sides[1]);
            require((lo<0&&hi>0)||(lo>0&&hi<0),"overlapping internal supports");
        }
    }
    for(const auto& wall:out.walls)require(!wall.empty(),"uncovered physical wall");
}
}

void append_monotone_box(const Field& field,const Box& host,const Box& box,std::size_t term,
                         unsigned low,Cell& out,Work& w){
    w.record(8+8*2+6*5+12*4);
    std::array<Point,8> corners;
    for(unsigned i=0;i<8;++i){
        for(unsigned j=0;j<3;++j)corners[i][j]=(i&(1u<<j))?box.upper[j]:box.lower[j];
        const auto q=polynomial_part(field,term,corners[i],w);
        const auto [it,fresh]=out.values.try_emplace(corners[i],q);
        if(!fresh)require(it->second.polynomial==q,"unequal restrictions at a common corner");
        else if(field.profiles)it->second.sign=profile_sign(*field.profiles,q,corners[i],w);
    }
    std::array<unsigned,3> order{0,1,2};
    do{
        const unsigned first=low^(1u<<order[0]),second=first^(1u<<order[1]),high=low^7u;
        const auto id=out.flags.size();
        Tet t{corners[low],corners[first],corners[second],corners[high]};
        std::sort(t.begin(),t.end());
        out.flags.push_back({t,term});
        const auto side=[&](unsigned a,unsigned i,Triangle face){
            if(face.front()[a]!=host.lower[a]&&face.front()[a]!=host.upper[a])return;
            std::sort(face.begin(),face.end());
            out.walls[2*a+((i>>a)&1u)].push_back({face,id});
        };
        side(order[2],low,{corners[low],corners[first],corners[second]});
        side(order[0],high,{corners[first],corners[second],corners[high]});
    }while(std::next_permutation(order.begin(),order.end()));
}
Q polynomial_part(const Field& f,std::size_t i,const Point& x,Work& w){
    const auto& term=f.terms.at(i);
    return w.add(dot(add3(transform(f.quadratic,x,w),term.linear,w),x,w),term.constant);
}
Point gradient(const Field& f,std::size_t i,const Point& x,Work& w){
    require(!f.profiles,"harmonic gradients require the original source");
    return add3(scale3(transform(f.quadratic,x,w),2,w),f.terms.at(i).linear,w);
}
namespace {
template<class Simplex> bool in_bounds(const Simplex& t,const Point& x,Work& w){
    for(unsigned a=0;a<3;++a){
        bool before=true,after=true;
        for(const auto& p:t){
            w.comparison();before&=x[a]<p[a];after&=x[a]>p[a];
            if(!before&&!after)break;
        }
        if(before||after)return false;
    }
    return true;
}
}
bool contains(const Tet& t,const Point& x,Work& w){
    if(!in_bounds(t,x,w))return false;
    const auto a=subtract3(t[1],t[0],w),b=subtract3(t[2],t[0],w),c=subtract3(t[3],t[0],w);
    const auto p=subtract3(x,t[0],w);
    const auto total=det(a,b,c,w);
    require(total!=0,"degenerate flag carrier");
    const auto u=det(p,b,c,w),v=det(a,p,c,w),s=det(a,b,p,w);
    const auto sum=w.add(w.add(u,v),s);
    return total>0?(u>=0&&v>=0&&s>=0&&sum<=total):(u<=0&&v<=0&&s<=0&&sum>=total);
}
bool contains(const Triangle& t,unsigned axis,const Point& x,Work& w){
    if(t[0].at(axis)!=x.at(axis)||!in_bounds(t,x,w))return false;
    const unsigned u=(axis+1)%3,v=(axis+2)%3;
    bool pos=false,neg=false;
    for(unsigned i=0;i<3;++i){
        const auto& a=t[i];const auto& b=t[(i+1)%3];
        const auto s=w.add(w.mul(w.add(b[u],-a[u]),w.add(x[v],-a[v])),
                          -w.mul(w.add(b[v],-a[v]),w.add(x[u],-a[u])));
        pos=pos||s>0;neg=neg||s<0;
    }
    return !(pos&&neg);
}
Cell partition(const Field& field,const Box& box,Work& w){
    if(field.profiles)return profile_partition(field,box,w);
    Cell out;
    Uses uses;
    Q six_volume=0,expected=6;
    w.record(14);
    Planes bounds;
    for(unsigned i=0;i<3;++i){
        Point n{};
        require(box.lower[i]<box.upper[i],"invalid cell extent");
        n[i]=-1;bounds.push_back({n,-box.lower[i]});
        n[i]=1;bounds.push_back({n,box.upper[i]});
        expected=w.mul(expected,w.add(box.upper[i],-box.lower[i]));
    }
    const auto only=dominant(field,box,w);
    if(only&&box_flags(field,box,*only,out,w))return out;
    for(std::size_t i=0;i<field.terms.size();++i){
        if(only&&i!=*only)continue;
        w.record(14);
        Piece piece{field,i,w,bounds,{}};
        Points vertices(8);
        for(unsigned j=0;j<8;++j)for(unsigned a=0;a<3;++a)
            vertices[j][a]=(j&(1u<<a))?box.upper[a]:box.lower[a];
        std::sort(vertices.begin(),vertices.end());
        for(std::size_t j=0;!only&&j<field.terms.size()&&!vertices.empty();++j)if(j!=i){
            const auto& first=field.terms[field.maximum?j:i];
            const auto& second=field.terms[field.maximum?i:j];
            const Plane plane{subtract3(first.linear,second.linear,w),w.add(second.constant,-first.constant)};
            vertices=clipped(vertices,piece.cuts,plane,w);
            w.record();piece.cuts.push_back(plane);
        }
        if(vertices.empty())continue;
        require(basis(vertices,w).size()==3,"lower-dimensional branch published as a volume");
        for(const auto& tet:piece.build(vertices).simplices)store(out,uses,six_volume,piece,tet,w);
    }
    require(six_volume==expected,"incomplete dominance coverage");
    certify(out,uses,box,w);
    return out;
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-19 23:50 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-19 23:56 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:13 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)
