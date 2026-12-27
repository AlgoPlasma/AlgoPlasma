// SPDX-License-Identifier: GPL-3.0-only
#include "convex_profile.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail::convex {
namespace {
void require(bool condition,const char* message){
    if(!condition)fail("PROFILE_CARRIER_INVARIANT",message,"bounded monotone support");
}

ProfileAxis coordinate(Q lower,Q upper,const Field& field,unsigned term,unsigned k,Work& w){
    const auto& wave=field.profiles->wave[k];
    w.comparison();
    if(!wave){
        const auto& slope=field.terms.at(term).linear[k];
        require(slope!=0,"linear coordinate has zero slope");
        if(slope<0)std::swap(lower,upper);
        return {lower,upper,{}};
    }
    // Remove the exact integer phase first. Even at a large origin the
    // retained angles never straddle a turn or a period-reduction seam.
    auto a=w.add(wave->phase,w.mul(wave->rate,lower));
    auto b=w.add(wave->phase,w.mul(wave->rate,upper));
    const auto mid=w.div(w.add(a,b),2);
    Q whole;
    mpz_fdiv_q(mpq_numref(whole.mpq()),mpq_numref(mid.mpq()),mpq_denref(mid.mpq()));
    a=w.add(a,-whole);b=w.add(b,-whole);
    if((wave->weight>0)!=bool(mpz_odd_p(mpq_numref(whole.mpq())))){
        a=w.add(1,-a);
        b=w.add(1,-b);
    }
    if(a>b){std::swap(a,b);std::swap(lower,upper);}
    require(a>=0&&a<b&&b<=1,"missing a monotone half-turn");
    return {lower,upper,std::array<Q,2>{a,b}};
}

using Address=std::array<Point,2>;
Address domain(const Tet& tet,Work& w){
    Address x{tet.front(),tet.front()};
    for(const auto& p:tet)for(unsigned k=0;k<3;++k){
        w.comparison();w.comparison();
        x[0][k]=std::min(x[0][k],p[k]);
        x[1][k]=std::max(x[1][k],p[k]);
    }
    return x;
}

// Within each monotone box all six flags contain the same body diagonal.
// If mixed, each crosses the level on that diagonal, hence they own a
// single finite EB. The two ordered triangles on a wall share the analogous
// wall diagonal. Thus replacing analysis seams by their value-space images
// preserves the owner of each entire sheet and each strict opening.
struct Cover {
    const Field& field;
    const Cell& cell;
    Work& w;
    ProfileCover& out;
    std::map<Address,std::size_t> index;
    std::size_t box(std::size_t owner){
        const auto& flag=cell.flags.at(owner);
        const auto bounds=domain(flag.corners,w);
        auto old=index.find(bounds);
        if(old!=index.end())return old->second;
        w.record(32);
        const auto slot=out.boxes.size();
        auto& cube=out.boxes.emplace_back();
        for(unsigned k=0;k<3;++k)cube.axes[k]=coordinate(bounds[0][k],bounds[1][k],field,flag.term,k,w);
        for(unsigned i=0;i<8;++i){
            Point point;
            for(unsigned k=0;k<3;++k)point[k]=(i&(1u<<k))?cube.axes[k].last:cube.axes[k].first;
            const auto& vertex=cell.values.at(point);
            if(vertex.sign<0)cube.negative|=1u<<i;
            cube.magnitude[i]=vertex.profile_distance;
        }
        index.emplace(bounds,slot);
        return slot;
    }
};

using Ring=std::vector<ProfileKnot>;
void fan(std::vector<ProfileTriangle>& out,std::size_t owner,const Ring& ring,Work& w){
    require(ring.size()>=3,"empty positive-measure chart");
    w.record(w.product(4,ring.size()-2));
    for(std::size_t i=2;i<ring.size();++i)
        out.push_back({owner,{ring[0],ring[i-1],ring[i]}});
}

std::array<unsigned,4> wall(const ProfileBox& cube,unsigned side){
    const auto axis=side/2;
    const auto& law=cube.axes[axis];
    const unsigned fixed=(bool(side&1)!=(law.last<law.first))?1u<<axis:0u;
    const unsigned a=1u<<((axis+1)%3),b=1u<<((axis+2)%3);
    return {fixed,fixed|a,fixed|a|b,fixed|b};
}
bool negative(const ProfileBox& box,unsigned mask){return box.negative&(1u<<mask);}
ProfileKnot cut(const ProfileBox& box,unsigned a,unsigned b){
    return negative(box,a)?ProfileKnot{a,b}:ProfileKnot{b,a};
}

// The directed univariate value increments give a homeomorphism to a
// unit cube. The original level is now a plane, so its true finite support
// is convex here. Strict corner signs fix its cyclic edge addresses without
// rounding the position of any crossing or choosing a sign at a fold.
void interface(std::vector<ProfileTriangle>& out,std::size_t owner,const ProfileBox& box,Work& w){
    w.record(18);
    std::map<ProfileKnot,Ring> neighbors;
    for(unsigned side=0;side<6;++side){
        const auto order=wall(box,side);
        Ring ends;
        for(unsigned i=0;i<4;++i){
            const auto a=order[i],b=order[(i+1)%4];
            if(negative(box,a)!=negative(box,b))ends.push_back(cut(box,a,b));
        }
        if(ends.empty())continue;
        require(ends.size()==2,"ambiguous plane trace");
        neighbors[ends[0]].push_back(ends[1]);
        neighbors[ends[1]].push_back(ends[0]);
    }
    require(neighbors.size()>=3&&neighbors.size()<=6,"missing bounded level polygon");
    Ring ring;
    auto current=neighbors.begin()->first;
    do{
        w.node();
        const auto& next=neighbors.at(current);
        require(next.size()==2&&ring.size()<neighbors.size(),"noncyclic level event");
        const auto successor=!ring.empty()&&next[0]==ring.back()?next[1]:next[0];
        ring.push_back(current);
        current=successor;
    }while(current!=ring.front());
    require(ring.size()==neighbors.size(),"uncovered polygon edge");
    fan(out,owner,ring,w);
}

void opening(std::vector<ProfileTriangle>& out,std::size_t owner,const ProfileBox& box,
             unsigned side,bool low,Work& w){
    const auto order=wall(box,side);
    Ring ring;
    w.record(6);
    for(unsigned i=0;i<4;++i){
        const auto a=order[i],b=order[(i+1)%4];
        if(negative(box,a)==low)ring.push_back({a,a});
        if(negative(box,a)!=negative(box,b))ring.push_back(cut(box,a,b));
    }
    fan(out,owner,ring,w);
}
}

std::shared_ptr<const ProfileCover> profile_cover(const Field& field,const Cell& support,
                                                 const Layout& layout,Work& w){
    w.record(1+support.flags.size());
    auto result=std::make_shared<ProfileCover>();
    Cover cover{field,support,w,*result,{}};
    std::vector<std::size_t> owners;
    for(std::size_t i=0;i<support.flags.size();++i)owners.push_back(cover.box(i));
    const auto count=result->boxes.size();
    const auto group=[&](const auto& rows,ProfileCover::Pieces& atlas,const auto& owner,const auto& add){
        w.record(rows.size()+count);
        atlas.resize(rows.size());
        std::vector<std::optional<std::size_t>> assigned(count);
        for(std::size_t row=0;row<rows.size();++row)for(auto flag:rows[row].flags){
            w.node();
            const auto box=owners.at(owner(flag));
            auto& selected=assigned[box];
            if(selected){
                require(*selected==row,"one carrier belongs to two published faces");
                continue;
            }
            selected=row;
            add(atlas[row],box,rows[row]);
        }
    };
    group(layout.surfaces,result->interfaces,[](auto i){return i;},[&](auto& triangles,auto id,const auto&){
        interface(triangles,id,result->boxes[id],w);
    });
    for(unsigned s=0;s<6;++s){
        const auto& openings=layout.openings[s];
        const auto& wall_flags=support.walls[s];
        // A mixed rectangle owns one relatively open channel per strict sign.
        // Never let one owner's ordering select the other sign's chart.
        for(bool low:{false,true}){
            std::vector<std::optional<std::size_t>> assigned(count);
            w.record(count+openings.size());
            auto& patches=result->openings[s];
            patches.resize(openings.size());
            for(std::size_t i=0;i<openings.size();++i){
                const auto& face=openings[i];
                if((face.volume<layout.negative)!=low)continue;
                for(auto id:face.flags){
                    w.node();
                    const auto box=owners.at(wall_flags.at(id).owner);
                    if(assigned[box]){
                        require(*assigned[box]==i,"one finite opening has multiple owners");
                        continue;
                    }
                    assigned[box]=i;
                    opening(patches[i],box,result->boxes[box],s,low,w);
                }
            }
        }
    }
    return result;
}
} // namespace algoplasma::geometry::implicit::detail::convex

// 2026-12-26 17:27 +0800 | Kunpeng Zhong | create (Codex-assisted)
