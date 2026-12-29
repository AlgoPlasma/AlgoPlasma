// SPDX-License-Identifier: GPL-3.0-only
#include "section_height.hpp"
#include "connectivity_location.hpp"
#include "finite_normal_interval_detail.hpp"
#include "scoped_mpfr_detail.hpp"
#include "mother_geometry_detail.hpp"
#include "implicit_logic_detail.hpp"
#include "material_shared_face_detail.hpp"
#include "single_source_material_detail.hpp"
#include "area_support_detail.hpp"
#include "finite_geometry_detail.hpp"
#include "boundary_preparation_detail.hpp"
#include "snapshot_charts.hpp"
#include <algorithm>
#include <numeric>
#include <set>

namespace algoplasma::geometry::implicit::detail::convex {
std::optional<Field> lower_height_profile(const CheckedDefinition&,const SourceId&,root_relation::Algebra&);
}

namespace algoplasma::geometry::implicit::detail::height {
int Law::compare(const Q& u,const Q& v,const Q& level,Work& w)const{
    const auto constant=w.add(p[0],-level);
    if(wave()){
        P3 point{};
        point[x]=u;
        const auto plane=w.add(constant,w.add(w.mul(p[1],u),w.mul(b[0],v)));
        return convex::profile_sign(profile,plane,point,w);
    }
    const auto top=w.add(w.mul(u,p[3]==0?p[2]:w.add(p[2],w.mul(u,p[3]))),p[1]);
    const auto slope=w.add(w.mul(u,b[1]),b[0]);
    const auto result=w.add(constant,w.add(w.mul(top,u),w.mul(slope,v)));
    return mpq_sgn(result.mpq());
}
namespace {
void require(bool ok,const char* message){
    mother_require(ok,"CONNECTIVITY_HEIGHT_UNRESOLVED",message);
}

std::optional<Law> extract(const CheckedDefinition& definition,const SourceId& source,Work& w,bool native=false){
    RootRelationLimits limits;
    root_relation::Algebra algebra(limits,w);
    try{
        root_relation::Lowering lowering(definition,algebra);
        const auto f=lowering.source(source);
        if(f.denominator!=algebra.one())return {};
        for(const auto& divisor:lowering.divisors)
            if(divisor.numerator.size()!=1||divisor.numerator.begin()->first!=root_relation::Exponent{})return {};
        for(int z=0;z<3;++z)for(int x=0;x<3;++x)if(x!=z){
            Law h{x,3-x-z,z,{}};
            bool graph=true;
            for(const auto& [power,c]:f.numerator){
                if(power[z]){
                    if(power[z]!=1||power[x]||power[h.y]){graph=false;break;}
                    h.scale=c;
                }else if(!power[h.y]&&power[x]<=(native?3u:2u))h.p[power[x]]=c;
                else if(power[h.y]==1&&power[x]<=1)h.b[power[x]]=c;
                else{graph=false;break;}
            }
            if(!graph||h.scale==0)continue;
            if(native){
                if(h.b[0]!=0||h.b[1]!=0||h.p[3]==0)continue;
                // A globally monotone cubic has no interior turning branch.
                if(w.mul(h.p[2],h.p[2])>w.mul(3,w.mul(h.p[1],h.p[3])))continue;
            }else if(h.b[1]==0)continue;
            for(auto& c:h.p)c=w.div(-c,h.scale);
            for(auto& c:h.b)c=w.div(-c,h.scale);
            return h;
        }
    }catch(const root_relation::NonCertificate&){mother_check(w.work);}
    const auto field=convex::lower_height_profile(definition,source,algebra);
    if(!field||field->terms.size()!=1||field->profiles->fold)return {};
    const auto& affine=field->terms.front();
    for(int x=0;x<3;++x)if(field->profiles->wave[x]){
        for(int z=0;z<3;++z)if(z!=x&&affine.linear[z]!=0){
            const int y=3-x-z;
            if(field->profiles->wave[y]||field->profiles->wave[z])continue;
            // Prefer the better conditioned of the two affine graph axes.
            if(abs(affine.linear[y])>abs(affine.linear[z]))continue;
            Law h{x,y,z,affine.linear[z]};
            h.p[0]=w.div(-affine.constant,h.scale);
            h.p[1]=w.div(-affine.linear[x],h.scale);
            h.b[0]=w.div(-affine.linear[y],h.scale);
            h.profile=*field->profiles;
            h.profile.wave[x]->weight=w.div(-h.wave()->weight,h.scale);
            return h;
        }
    }
    return {};
}

// Divide the whole column at every transverse slope change and every
// intersection of a transverse grid edge with a height knot. Every cell
// using the column therefore shares the same ordered addresses.
struct Column {
    const Law& law;
    const std::vector<Q>& y;
    const std::vector<Q>& z;
    Work& w;
    std::vector<Trim> cuts;
    void insert(const Q& x){
        w.record();cuts.push_back({x,x});
    }
    struct Knot {Q x;int slope;};
    int slope(const Q& x){
        const auto& drift=law.p[1];
        for(unsigned step=0;;++step){
            const auto d=convex::harmonic_slope(*law.wave(),x,96u<<step,w);
            if(w.add(drift,d[0])>0)return 1;
            if(w.add(drift,d[1])<0)return -1;
            if(drift==0&&d[0]==0&&d[1]==0)return 0;
            require(step<3&&step<w.work.budget.line.maximum_refinement_steps,
                    "unresolved derivative on a harmonic section");
            charge_refinement();
        }
    }
    // Between consecutive extrema of sin(pi*phase) the derivative of a
    // tilted wave is monotone. For zero drift the graph itself is monotone
    // between cosine extrema. Keep these phase seams in the stored charts.
    std::vector<Knot> intervals(const Q& low,const Q& high,const Q& oscillation){
        const auto& a=*law.wave();
        const auto& drift=law.p[1];
        const bool strict=abs(drift)>oscillation;
        std::vector<Knot> result;
        const auto append=[&](const Q& x){
            w.record();result.push_back({x,strict?mpq_sgn(drift.mpq()):slope(x)});
        };
        append(low);
        const int divisions=drift==0?1:2;
        const auto phase=[&](const Q& u){return w.mul(divisions,w.add(w.mul(a.rate,u),a.phase));};
        Q l=phase(low),r=phase(high);
        if(l>r)std::swap(l,r);
        Q i=0;
        mpz_fdiv_q(mpq_numref(i.mpq()),mpq_numref(l.mpq()),mpq_denref(l.mpq()));
        for(i=w.add(i,1);i<r;i=w.add(i,1)){
            const auto x=w.div(w.add(w.div(i,divisions),-a.phase),a.rate);
            insert(x);
            append(x);
        }
        if(a.rate<0)std::reverse(result.begin()+1,result.end());
        append(high);
        return result;
    }
    void isolate(Q l,Q r,std::size_t j,std::size_t k,int a,int b,std::size_t step=0){
        if(a*b>=0)return;
        // Bounds remain on opposite sides of a unique monotone event.
        // Charge each refinement and stop before exporting a trim.
        for(;step<88;++step){
            require(step<w.work.budget.line.maximum_refinement_steps,"height trim refinement limit");
            charge_refinement();
            const Q mid=w.div(w.add(l,r),2);
            const int side=law.compare(mid,y[j],z[k],w);
            if(!side){l=r=mid;break;}
            (side==a?l:r)=mid;
        }
        w.record();cuts.push_back({l,r,j,k,b});
    }
    void harmonic_edge(Knot l,Knot r,std::size_t j,std::size_t k,const Q& bound){
        // There is at most one stationary point in this interval. Bisect
        // the unique child still containing it. Discard that child only
        // after proving the entire range misses the given level.
        for(std::size_t step=0;;++step){
            const int a=law.compare(l.x,y[j],z[k],w),b=law.compare(r.x,y[j],z[k],w);
            if(l.slope*r.slope>=0){
                isolate(l.x,r.x,j,k,a,b,step);
                return;
            }
            if(a==b&&a){
                // Moving away from the level on both sides of a turn
                // suffices. Otherwise use |H(t)-H(l)| <= bound*(r-l).
                if(a==l.slope)return;
                const auto radius=w.mul(bound,w.add(r.x,-l.x));
                if(law.compare(l.x,y[j],w.add(z[k],a>0?radius:-radius),w)==a)return;
            }
            require(step<88&&step<w.work.budget.line.maximum_refinement_steps,
                    "unresolved harmonic turning value");
            charge_refinement();
            const auto x=w.div(w.add(l.x,r.x),2);
            const int sign=law.compare(x,y[j],z[k],w);
            if(!sign)insert(x);
            const int direction=slope(x);
            require(direction!=0,"stationary point on an unresolved tilted branch");
            if(direction==l.slope){
                isolate(l.x,x,j,k,a,sign,step+1);
                l={x,direction};
            }else{
                isolate(x,r.x,j,k,sign,b,step+1);
                r={x,direction};
            }
        }
    }
    void harmonic(const Q& low,const Q& high){
        const auto& a=*law.wave();
        // pi < 22/7 gives a rational bound on the harmonic derivative.
        const Q oscillation=w.mul(Q(22,7),abs(w.mul(a.rate,a.weight)));
        const Q bound=w.add(abs(law.p[1]),oscillation);
        const auto breaks=intervals(low,high,oscillation);
        // Equal z - b*y gives the same univariate equation. Share the
        // exact address even when its solution is transcendental.
        const auto less=[&](const Q& a,const Q& b){w.comparison();return a<b;};
        std::set<Q,decltype(less)> levels(less);
        const auto sides=law.b[0]==0?std::size_t{1}:y.size();
        for(std::size_t j=0;j<sides;++j)for(std::size_t k=0;k<z.size();++k){
            w.record();
            if(!levels.insert(w.add(z[k],-w.mul(law.b[0],y[j]))).second)continue;
            for(std::size_t i=1;i<breaks.size();++i)
                harmonic_edge(breaks[i-1],breaks[i],j,k,bound);
        }
    }
    void polynomial_edge(const Q& low,const Q& high,std::size_t j,std::size_t k){
        const auto rate=w.add(law.p[1],w.mul(law.b[1],y[j]));
        const int a=law.compare(low,y[j],z[k],w),b=law.compare(high,y[j],z[k],w);
        if(law.p[3]==0&&law.p[2]!=0){
            const auto turn=w.div(-rate,w.mul(2,law.p[2]));
            if(low<turn&&turn<high){
                const int sign=law.compare(turn,y[j],z[k],w);
                if(!sign)insert(turn);
                isolate(low,turn,j,k,a,sign);
                isolate(turn,high,j,k,sign,b);
                return;
            }
        }
        require(a||b||(law.p[3]==0&&law.p[2]==0&&rate==0),
                "missing turn on an edge with equal endpoint values");
        isolate(low,high,j,k,a,b);
    }
    std::vector<Trim> build(const Q& low,const Q& high){
        insert(low);insert(high);
        if(law.b[1]!=0){
            const auto zero=w.div(-law.b[0],law.b[1]);
            if(low<zero&&zero<high){
                for(const auto& knot:z)
                    require(law.compare(zero,0,knot,w)!=0,"collapsed transverse fibre on a knot");
                insert(zero);
            }
        }
        if(law.wave())harmonic(low,high);
        else{
            const auto sides=law.b[0]==0&&law.b[1]==0?std::size_t{1}:y.size();
            for(std::size_t j=0;j<sides;++j)
                for(std::size_t k=0;k<z.size();++k)polynomial_edge(low,high,j,k);
        }
        std::sort(cuts.begin(),cuts.end(),[&](const Trim& a,const Trim& b){w.comparison();return a.low<b.low;});
        std::vector<Trim> ordered;
        for(auto& cut:cuts){
            if(!ordered.empty()){
                const auto& prev=ordered.back();
                if(prev.high==cut.low&&prev.low==cut.high)continue;
                const Q gap=w.add(cut.low,-prev.high);
                const Q error=w.add(w.add(prev.high,-prev.low),w.add(cut.high,-cut.low));
                require(gap>0&&w.mul(error,Q(1UL<<56))<gap,"unseparated height trims");
            }
            w.record();ordered.push_back(std::move(cut));
        }
        // Convert only after proving that both bounds of each event give
        // the same working coordinate. Location retains the exact address.
        ScopedMpfrEnvironment environment("height trim","correct rounding requires thread-local MPFR state");
        mpfr_t rounded;
        mpfr_init2(rounded,std::numeric_limits<long double>::digits);
        const auto convert=[&](const Q& x){
            const Q relative=x-low;
            mpfr_set_q(rounded,relative.mpq(),MPFR_RNDN);
            return mpfr_get_ld(rounded,MPFR_RNDN);
        };
        long double previous=-1;
        for(auto& trim:ordered){
            trim.offset=convert(trim.low);
            const auto upper=convert(trim.high);
            if(!(std::isfinite(upper)&&trim.offset==upper&&trim.offset>previous)){
                mpfr_clear(rounded);
                require(false,"height event has no uniquely rounded local address");
            }
            previous=upper;
        }
        mpfr_clear(rounded);
        return ordered;
    }
};
} // namespace
namespace {
struct Section {
    int bottom,top; // signs of H-z at the two horizontal levels
    Bound trim(Bound edge)const{
        return bottom<0?Bound::Bottom:top>0?Bound::Top:edge;
    }
};
// All fibres are open intervals (the graph has one point per fibre).
// A run ends exactly where its strict section disappears. At a turning
// point on a level, check this section at the event itself. Merging across
// a vanishing fibre would join distinct open components by a tangency.
struct Row {
    std::vector<Run> bodies;
    std::array<std::vector<Opening>,7> walls;
    void body(std::size_t i,unsigned side,Work& w,bool join){
        for(auto& part:bodies)if(join&&part.side==side&&part.last+1==i){
            part.last=i;return;
        }
        w.record();bodies.push_back({i,i,side});
    }
    void wall(unsigned face,std::size_t i,unsigned side,Bound a,Bound b,Work& w,bool join=true){
        auto& list=walls[face];
        w.record();
        for(auto& part:list)if(join&&part.range.side==side&&part.range.last+1==i){
            part.range.last=i;
            part.tiles.push_back({i,a,b});
            return;
        }
        w.record();list.push_back({{i,i,side},{{i,a,b}},{}});
    }
    void slice(const Atlas& mesh,LocalIndex p,const Q& u,std::size_t i,Work& w,int fixed=-1){
        const auto& h=mesh.law;
        const auto& y=mesh.edges[h.y];
        const auto& z=mesh.edges[h.z];
        std::array<Section,2> s;
        for(unsigned j=0;j<2;++j){
            const auto& v=y[p[h.y]+j];
            s[j]={h.compare(u,v,z[p[h.z]],w),h.compare(u,v,z[p[h.z]+1],w)};
        }
        const bool below=std::max(s[0].bottom,s[1].bottom)>0;
        const bool above=std::min(s[0].top,s[1].top)<0;
        if(fixed>=0){
            // A fixed-x wall is clipped in the (y,z) plane. Its sloping
            // edge is affine, so each strict side is connected.
            const std::array<int,4> signs{s[0].bottom,s[1].bottom,s[1].top,s[0].top};
            using Vertex=std::array<Bound,2>;
            const std::array<Vertex,4> corners{{
                {Bound::Lower,Bound::Lower},{Bound::Upper,Bound::Lower},
                {Bound::Upper,Bound::Upper},{Bound::Lower,Bound::Upper}}};
            for(unsigned sign=0;sign<2;++sign){
                if(sign?!above:!below)continue;
                wall(fixed,i,sign,Bound::Lower,Bound::Upper,w);
                auto& polygon=walls[fixed].back().polygon;
                w.record(6);
                for(unsigned k=0;k<4;++k){
                    if(sign?signs[k]<=0:signs[k]>=0)polygon.push_back(corners[k]);
                    if(signs[k]*signs[(k+1)%4]<0){
                        auto trim=corners[k];
                        if(k%2)trim[1]=Bound::Graph;
                        else trim[0]=k?Bound::Top:Bound::Bottom;
                        polygon.push_back(trim);
                    }
                }
                require(polygon.size()>=3,"collapsed planar opening");
            }
            return;
        }
        std::array<Section,2> bridge{{{1,-1},{1,-1}}};
        const auto& event=mesh.cuts[p[h.x]][i];
        if(i&&!event.orientation)for(unsigned j=0;j<2;++j){
            const auto& v=y[p[h.y]+j];
            bridge[j]={h.compare(event.low,v,z[p[h.z]],w),h.compare(event.low,v,z[p[h.z]+1],w)};
        }
        const bool down=std::max(bridge[0].bottom,bridge[1].bottom)>0;
        const bool up=std::min(bridge[0].top,bridge[1].top)<0;
        if(below)body(i,0,w,down);
        if(above)body(i,1,w,up);
        if(below&&above)wall(6,i,2,s[0].trim(Bound::Lower),s[1].trim(Bound::Upper),w,down&&up);
        for(unsigned j=0;j<2;++j){
            const int lateral=2*h.y+j;
            if(s[j].bottom>0)wall(lateral,i,0,Bound::Lower,s[j].top<0?Bound::Graph:Bound::Upper,w,bridge[j].bottom>0);
            if(s[j].top<0)wall(lateral,i,1,s[j].bottom>0?Bound::Graph:Bound::Lower,Bound::Upper,w,bridge[j].top<0);
            const int cap=2*h.z+j;
            const auto l=j?s[0].top:s[0].bottom,r=j?s[1].top:s[1].bottom;
            const auto cut=j?Bound::Top:Bound::Bottom;
            const auto u0=j?bridge[0].top:bridge[0].bottom,u1=j?bridge[1].top:bridge[1].bottom;
            const bool pass=i==0||event.orientation;
            if(l>0||r>0)wall(cap,i,0,l<0?cut:Bound::Lower,r<0?cut:Bound::Upper,w,pass||std::max(u0,u1)>0);
            if(l<0||r<0)wall(cap,i,1,l>0?cut:Bound::Lower,r>0?cut:Bound::Upper,w,pass||std::min(u0,u1)<0);
        }
    }
    std::size_t owner(const Run& range,unsigned side)const{
        for(std::size_t i=0;i<bodies.size();++i){
            const auto& b=bodies[i];
            if(b.side==side&&b.first<=range.first&&range.last<=b.last)return i;
        }
        fail("CONNECTIVITY_HEIGHT_UNRESOLVED","no unique open sector for a height face","height section");
    }
};

struct Builder {
    ConnectivityData& data;
    Atlas& mesh;
    const MaterialTopologyLimits& limits;
    Work& w;
    std::size_t pieces=0,bindings=0;
    void publish(std::size_t index,Row& row){
        const auto n=row.bodies.size();
        require(n>0,"height section omitted a host cell");
        auto& stats=data.stats;
        stats.fragments=mother_sum(stats.fragments,n);
        mother_require(stats.fragments<=limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET","height fragments");
        const auto label=[&](unsigned side){return std::size_t(side==(mesh.law.scale>0));};
        auto& cell=data.cells[index];
        cell.count=n;
        if(n==1)cell.first=label(row.bodies[0].side);
        else{
            w.record(n+1);
            cell.first=data.multiple.size();
            for(const auto& body:row.bodies)data.multiple.push_back(label(body.side));
            cell.special=64;
        }
        const auto p=data.index(index);
        for(int side=0;side<7;++side){
            const int axis=side/2;
            auto address=p;
            if(side%2)++address[axis];
            const auto key=SectionFaceKey{address,axis};
            auto& openings=row.walls[side];
            const bool shared=axis<3&&side%2==0&&p[axis];
            if(axis<3)require(!openings.empty(),"uncovered height wall");
            if(shared){
                const auto& stored=mesh.faces.at(key);
                require(openings.size()==stored.size(),"inconsistent wall subdivision");
                for(std::size_t j=0;j<stored.size();++j){
                    w.comparison();
                    const auto& a=stored[j].range;
                    const auto& b=openings[j].range;
                    require(a.side==b.side&&(axis==mesh.law.x||(a.first==b.first&&a.last==b.last)),
                            "inconsistent shared-wall order");
                    data.exceptions.at(key)[j].local[1]=row.owner(b,b.side);
                }
                continue;
            }
            if(openings.empty())continue;
            const bool exterior=axis<3&&(!address[axis]||address[axis]==data.grid.cell_shape[axis]);
            const auto role=axis==3?FaceRole::MaterialInterface:
                             exterior?FaceRole::PhysicalExterior:FaceRole::OrdinaryChannel;
            for(auto& open:openings){
                const auto& range=open.range;
                std::array<std::size_t,2> owners{};
                if(axis==3){
                    const bool positive=mesh.law.scale>0;
                    owners={row.owner(range,!positive),row.owner(range,positive)};
                }else owners[!(side%2)]=row.owner(range,range.side);
                pieces=mother_sum(pieces,open.tiles.size());
                if(axis==3)bindings=mother_sum(bindings,open.tiles.size());
                mother_require(pieces<=limits.maximum_pieces,"TOPOLOGY_PIECE_BUDGET","height integration pieces");
                mother_require(bindings<=limits.maximum_source_bindings,"TOPOLOGY_SOURCE_BINDING_BUDGET","height bindings");
                w.record(4);
                data.exceptions[key].push_back({role,owners,false,0,{}});
            }
            mesh.faces.emplace(key,std::move(openings));
        }
        if(n>1)mesh.bodies.emplace(index,std::move(row.bodies));
    }
    void finish(){
        // Only after both incidences are known can a whole wall be
        // reconstructed directly from the two default local addresses.
        for(auto it=data.exceptions.begin();it!=data.exceptions.end();){
            auto& [address,axis]=it->first;
            const auto& faces=it->second;
            const auto& face=faces.front();
            const bool implicit=axis<3&&faces.size()==1&&!face.local[0]&&!face.local[1];
            for(const auto& entry:faces)count_connectivity_face(data,limits,address,axis,entry.role,implicit);
            mother_require(mother_sum(data.stats.cells,data.stats.stored_faces)<=limits.maximum_relations,
                           "TOPOLOGY_RELATION_BUDGET","height relations");
            if(!implicit){++it;continue;}
            if(address[axis]){
                auto lower=address;
                --lower[axis];
                data.cells[data.row(lower)].derived|=1u<<(2*axis+1);
            }
            if(address[axis]<data.grid.cell_shape[axis])
                data.cells[data.row(address)].derived|=1u<<(2*axis);
            mesh.faces.erase(it->first);
            it=data.exceptions.erase(it);
        }
    }
    void run(){
        const auto n=data.grid.cell_shape;
        auto& runs=data.runs;
        runs.axis=mesh.law.x;
        const auto m=n[runs.axis];
        w.record(w.sum(w.product(4,m+1),data.grid.cell_count));
        runs.cells.resize(m);runs.knots.resize(m+1);
        std::iota(runs.cells.begin(),runs.cells.end(),0);
        std::iota(runs.knots.begin(),runs.knots.end(),0);
        runs.cell_repeats.assign(m,1);runs.knot_repeats.assign(m+1,1);
        data.cells.resize(data.grid.cell_count);
        data.stats.template_cells=data.stats.cells;
        for(unsigned a=0;a<3;++a)for(const auto& edge:data.grid.exact_edges[a])
            mesh.edges[a].push_back(w.derived(edge));
        const auto& h=mesh.law;
        const auto& x=mesh.edges[h.x];
        w.record(m);mesh.cuts.reserve(m);
        for(std::size_t i=0;i<m;++i){
            Column column{h,mesh.edges[h.y],mesh.edges[h.z],w,{}};
            mesh.cuts.push_back(column.build(x[i],x[i+1]));
        }
        for(std::size_t r=0;r<data.grid.cell_count;++r){
            const auto p=data.index(r);
            const auto& cuts=mesh.cuts[p[h.x]];
            Row row;
            for(std::size_t i=0;i+1<cuts.size();++i){
                const Q sample=w.div(w.add(cuts[i].high,cuts[i+1].low),2);
                row.slice(mesh,p,sample,i,w);
            }
            row.slice(mesh,p,cuts.front().low,0,w,2*h.x);
            row.slice(mesh,p,cuts.back().high,cuts.size()-2,w,2*h.x+1);
            publish(r,row);
        }
        finish();
    }
};
}
bool assemble(const CheckedDefinition& definition,const SourceId& source,const MaterialTopologyRequest& request,
              ConnectivityData& data,AnalysisWork& work){
    geometry_internal::Ledger ledger(work);
    ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
    auto& w=ledger.w;
    auto law=extract(definition,source,w);
    if(!law)return false;
    for(auto sign:{Sign::Negative,Sign::Positive}){
        auto result=interpret_with_work(definition,{{source,sign,Domain::Valid,{}}},work);
        if(!result){
            const auto& d=result.diagnostics.front();
            fail(d.code,d.message,d.location);
        }
        require(result.value->complete&&result.value->query.state==MaterialState::Interior&&
                result.value->query.material.has_value(),"missing height sign label");
        w.record();data.labels.push_back(std::move(result.value->query));
    }
    require(data.labels[0].material!=data.labels[1].material,"height must separate distinct materials");
    mother_string(work,source.value);w.record();
    auto mesh=std::make_shared<Atlas>(Atlas{source,std::move(*law),{},{},{},{}});
    Builder{data,*mesh,request.limits,w}.run();
    if(data.stats.fragments>data.stats.cells){
        const auto side=[&](unsigned i){
            const auto& id=data.labels[i].material;
            mother_string(work,id->value);
            return SurfaceSideEvidence{SurfaceSideKind::KnownMaterial,id};
        };
        for(const auto& selector:definition.input().surfaces)
            if(selector.source==source)mother_string(work,selector.tag.value);
        w.record(4);
        auto tags=surfaces_with_work(definition,source,side(0),side(1),work);
        if(!tags){
            const auto& d=tags.diagnostics.front();
            fail(d.code,d.message,d.location);
        }
        require(tags.value->complete,"missing height surface tags");
        data.surfaces.push_back({false,{0,1},std::move(tags.value->tags)});
    }
    data.height=std::move(mesh);
    return true;
}
namespace {
// Compare against the stored trim, including rational queries falling
// inside its enclosure. The branch orientation is part of the proof.
bool contains(const Atlas& mesh,const std::vector<Trim>& cuts,const Run& run,const Q& x,Work& w){
    const auto order=[&](const Trim& t){
        w.comparison();
        if(x<t.low)return -1;
        if(x>t.high)return 1;
        if(!t.orientation)return 0;
        const auto& h=mesh.law;
        return t.orientation*h.compare(x,mesh.edges[h.y][t.edge],mesh.edges[h.z][t.level],w);
    };
    return order(cuts[run.first])>=0&&order(cuts[run.last+1])<=0;
}
FiniteNormalValue direction(ConnectivityLocation& at,const Law& h){
    auto& w=at.w;
    P3 ray{};
    ray[h.z]=h.scale;
    if(!h.wave()){
        const auto& x=at.point[h.x];
        const auto& y=at.point[h.y];
        auto slope=w.add(h.p[1],w.add(w.mul(w.mul(2,h.p[2]),x),w.mul(h.b[1],y)));
        if(h.p[3]!=0)slope=w.add(slope,w.mul(w.mul(3,h.p[3]),w.mul(x,x)));
        ray[h.x]=w.mul(-h.scale,slope);
        ray[h.y]=w.mul(-h.scale,w.add(h.b[0],w.mul(h.b[1],x)));
        return at.normal(ray);
    }
    ray[h.y]=w.mul(-h.scale,h.b[0]);
    auto request=at.request;
    request.maximum_precision_bits=std::min<std::size_t>(48,at.request.maximum_precision_bits);
    for(;;){
        auto d=convex::harmonic_slope(*h.wave(),at.point[h.x],request.maximum_precision_bits,w);
        for(auto& value:d)value=w.add(value,h.p[1]);
        if(d[0]==d[1]){
            ray[h.x]=w.mul(-h.scale,d[0]);
            return at.normal(ray);
        }
        finite_internal::RationalGradientBounds bounds{};
        bounds[h.z]={h.scale,h.scale};
        bounds[h.y]={ray[h.y],ray[h.y]};
        bounds[h.x]={w.mul(-h.scale,d[0]),w.mul(-h.scale,d[1])};
        if(h.scale>0)std::swap(bounds[h.x][0],bounds[h.x][1]);
        auto value=finite_internal::interval_normal_with_work(bounds,request,w);
        if(value.target_reached||request.maximum_precision_bits==at.request.maximum_precision_bits)return value;
        charge_refinement();
        request.maximum_precision_bits=std::min(2*request.maximum_precision_bits,at.request.maximum_precision_bits);
    }
}
}
std::shared_ptr<const Snapshot> snapshot(const CheckedDefinition& definition,const SourceId& source,
                                         const CartesianFaceAssembly& assembly,AnalysisWork& work){
    geometry_internal::Ledger ledger(work);
    ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
    auto& w=ledger.w;
    if(definition.input().coordinates!=Coordinates::XYZ)return {};
    const auto& grid=assembly.descriptor();
    if(std::none_of(assembly.cells().begin(),assembly.cells().end(),[](const auto& c){
        return !c.partition.root_surfaces().empty();
    }))return {};
    try{
        auto law=extract(definition,source,w,true);
        if(!law)return {};
        w.record(8);
        auto result=std::make_shared<Snapshot>(Snapshot{Atlas{source,std::move(*law),{},{},{},{}},{}});
        auto& mesh=result->mesh;
        const auto& h=mesh.law;
        for(int a=0;a<3;++a)for(const auto& e:grid.exact_edges[a]){
            w.record();mesh.edges[a].push_back(w.derived(e));
        }
        const auto& x=mesh.edges[h.x];
        for(std::size_t i=1;i<x.size();++i){
            Column column{h,mesh.edges[h.y],mesh.edges[h.z],w,{}};
            w.record();mesh.cuts.push_back(column.build(x[i-1],x[i]));
        }
        const auto local=[&](const CellKey& cell){
            LocalIndex p;
            for(int a=0;a<3;++a)p[a]=static_cast<std::size_t>(cell.index[a]-grid.original.first_cell[a]);
            return p;
        };
        // Reuse the compact route's section proof solely for the finite
        // chart. The native component and its labelled witness are the
        // authority. No second volume graph or material assignment exists.
        for(const auto& cell:assembly.cells()){
            const auto p=local(cell.key);
            const auto& cuts=mesh.cuts[p[h.x]];
            Row row;
            for(std::size_t i=0;i+1<cuts.size();++i){
                const auto sample=w.div(w.add(cuts[i].high,cuts[i+1].low),2);
                row.slice(mesh,p,sample,i,w);
            }
            row.slice(mesh,p,cuts.front().low,0,w,2*h.x);
            row.slice(mesh,p,cuts.back().high,cuts.size()-2,w,2*h.x+1);
            for(int index=0;index<7;++index){
                const int axis=index/2;
                auto anchor=p;
                if(index%2)++anchor[axis];
                auto& rows=row.walls[index];
                if(rows.empty())continue;
                w.record();
                mesh.faces.try_emplace({anchor,axis},std::move(rows));
            }
        }
        std::set<std::pair<SectionFaceKey,std::size_t>> bound;
        const auto bind=[&](const PlanarAreaSupport& area,const SectionFaceKey& key,unsigned side,
                            const AreaWitness* witness){
            const auto it=mesh.faces.find(key);
            if(it==mesh.faces.end())return false;
            const auto& rows=it->second;
            std::optional<std::size_t> selected;
            for(std::size_t i=0;i<rows.size();++i){
                w.node();
                const auto& run=rows[i].range;
                if(run.side!=side)continue;
                if(witness&&key.second!=h.x){
                    if(!witness->certified||witness->component!=area.component())return false;
                    const int coordinate=area.axes()[0]==h.x?0:1;
                    if(area.axes()[coordinate]!=h.x)return false;
                    const auto sample=finite_internal::native_decimal(witness->point[coordinate],w);
                    if(!contains(mesh,mesh.cuts[key.first[h.x]],run,sample,w))continue;
                }
                if(selected)return false;
                selected=i;
            }
            w.record(6);
            if(!selected||!bound.emplace(key,*selected).second)return false;
            return result->rows.emplace(AreaAccess::owned(area).get(),
                Snapshot::Binding{key.first,key.second,*selected}).second;
        };
        for(const auto& patch:assembly.patches()){
            const auto& face=patch.support;
            const auto& key=face.key();
            LocalIndex p;
            for(int a=0,t=0;a<3;++a)
                p[a]=static_cast<std::size_t>((a==key.axis?key.fixed_index:key.tangent_index[t++])-grid.original.first_cell[a]);
            if(!bind(face.area(),{p,key.axis},(patch.sign==Sign::Positive)==(h.scale>0),&face.witness()))return {};
        }
        for(const auto& cell:assembly.cells()){
            const auto& roots=cell.partition.root_surfaces();
            for(const auto& item:roots){
                const auto& area=item.support.projection();
                const SectionFaceKey key{local(cell.key),3};
                if(roots.size()==1){
                    if(!bind(area,key,2,nullptr))return {};
                }else{
                    AreaWitnessBudget options;options.work=work.budget;
                    const auto point=witness_with_work(area,options,work);
                    mother_check(work);
                    rethrow_numeric_environment_failure(point.diagnostics);
                    if(!point||!bind(area,key,2,&*point.value))return {};
                }
            }
        }
        std::size_t expected=0;
        for(const auto& row:mesh.faces)expected=w.sum(expected,row.second.size());
        if(expected!=bound.size())return {};
        return result;
    }catch(const root_relation::NonCertificate&){mother_check(work);return {};}
     catch(const Failure& e){
        mother_check(work);
        if(e.diagnostic.code=="CONNECTIVITY_HEIGHT_UNRESOLVED")return {};
        throw;
    }
}
const Snapshot::Binding* binding(const GeometricFaceRef& face,const Atlas*& atlas){
    const auto& stored=BoundaryAccess::get(face);
    if(!stored.input||!stored.input->charts||!stored.input->charts->profile)return nullptr;
    const auto& item=*stored.input->charts->profile;
    const auto* area=face.grid_patch()?&face.grid_patch()->area():
        face.cell_root()?&face.cell_root()->projection():nullptr;
    if(!area)return nullptr;
    const auto found=item.rows.find(AreaAccess::owned(*area).get());
    if(found==item.rows.end())return nullptr;
    atlas=&item.mesh;
    return &found->second;
}
void locate(ConnectivityLocation& at){
    const auto& mesh=*at.data.height;
    const auto& h=mesh.law;
    const auto& x=at.point[h.x];
    const int sign=h.compare(x,at.point[h.y],at.point[h.z],at.w);
    const auto& cuts=mesh.cuts[at.index[h.x]];
    const auto member=[&](const Run& run){
        return (run.side==0?sign>=0:run.side==1?sign<=0:sign==0)&&contains(mesh,cuts,run,x,at.w);
    };
    const auto bodies=mesh.bodies.find(at.data.row(at.index));
    if(bodies==mesh.bodies.end())at.volume(0);
    else for(std::size_t i=0;i<bodies->second.size();++i)if(member(bodies->second[i]))at.volume(i);
    for(unsigned side=0;side<=6;++side){
        if(side<6&&!(at.walls&(1u<<side)))continue;
        auto anchor=at.index;
        if(side%2)++anchor[side/2];
        const auto face=mesh.faces.find({anchor,int(side/2)});
        if(face==mesh.faces.end()){
            if(side<6)at.face(side,0);
            continue;
        }
        for(std::size_t i=0;i<face->second.size();++i){
            const auto& range=face->second[i].range;
            if(int(side/2)==h.x){
                if(range.side==0?sign<0:sign>0)continue;
            }else if(!member(range))continue;
            if(side==6)at.face(side,i,&mesh.source).reference_normals.push_back(direction(at,h));
            else at.face(side,i);
        }
    }
}
} // namespace algoplasma::geometry::implicit::detail::height

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | create (Codex-assisted)
