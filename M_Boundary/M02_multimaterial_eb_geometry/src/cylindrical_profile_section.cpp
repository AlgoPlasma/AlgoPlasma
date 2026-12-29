// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_height_profile_detail.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "ordered_root_relation_algebra.hpp"
#include "separable_partition.hpp"
#include <algorithm>
#include <map>
#include <set>

namespace algoplasma::geometry::implicit::detail::convex {
std::optional<Field> lower_height_profile(const CheckedDefinition&,const SourceId&,root_relation::Algebra&);
}

namespace algoplasma::geometry::implicit::detail::height_profile {
namespace {
using Q=Rational;
using Law=CylindricalSectionProfile;
using Contact=CylindricalSectionContact;
using Id=std::size_t;
using height_arithmetic::quadratic_sign;
void check(bool condition,const char* why){
    if(!condition)fail("CYLINDRICAL_HEIGHT_PROJECTION","finite transverse graph lacks a proof",why);
}
Q scalar(const geometry_internal::Q& x){return Q(x.mpq());}
struct MP {
    mpfr_t n;
    explicit MP(Id bits){mpfr_init2(n,bits);}
    ~MP(){mpfr_clear(n);}
    MP(const MP&)=delete;
    Q value()const{
        check(mpfr_number_p(n),"nonfinite directed profile bound");
        if(mpfr_zero_p(n))return 0;
        const auto e=mpfr_get_exp(n);
        check(-65536<=e&&e<=65536,"profile exponent outside the exact conversion range");
        charge_record(2+(mpfr_get_prec(n)+std::abs(e))/64);
        Q out;
        mpfr_get_q(out.get_mp(),n);
        return out;
    }
};
Q integer_below(const Q& x){
    charge_node();
    Q result;
    mpz_fdiv_q(mpq_numref(result.get_mp()),mpq_numref(x.get_mp()),mpq_denref(x.get_mp()));
    return result;
}
int parity(const Q& i){return mpz_odd_p(mpq_numref(i.get_mp()));}
Range constant(const Q& x){
    return {cylindrical_rational_value(x),cylindrical_rational_value(x)};
}
Range local_bounds(const Range& x){
    return {cylindrical_rational_value(x[0]),cylindrical_rational_value(x[1])};
}
Range cosine(const Q& u,const Exact& exact,Id bits){
    // Reduce the phase exactly. The only rational cosine values at
    // rational multiples of pi have absolute value 0, 1/2 or 1.
    Q r=exact.add(u,-exact.mul(2,integer_below(exact.div(u,2))));
    if(r>1)r=exact.add(2,-r);
    if(r==0)return {1,1};
    if(r==1)return {-1,-1};
    if(r==Q(1,2))return {0,0};
    if(r==Q(1,3))return {Q(1,2),Q(1,2)};
    if(r==Q(2,3))return {Q(-1,2),Q(-1,2)};
    charge_evaluation();
    MP lower(bits),upper(bits),value(bits);
    mpfr_const_pi(lower.n,MPFR_RNDD);mpfr_const_pi(upper.n,MPFR_RNDU);
    mpfr_mul_q(lower.n,lower.n,r.get_mp(),MPFR_RNDD);mpfr_mul_q(upper.n,upper.n,r.get_mp(),MPFR_RNDU);
    Range out;
    check(mpfr_cmp(upper.n,lower.n)>=0,"reversed directed phase");
    mpfr_cos(value.n,lower.n,MPFR_RNDU);out[1]=value.value();
    // Clip at pi when outward rounding can cross the endpoint minimum.
    MP pi(bits);mpfr_const_pi(pi.n,MPFR_RNDD);
    if(mpfr_cmp(upper.n,pi.n)>=0)out[0]=-1;
    else{mpfr_cos(value.n,upper.n,MPFR_RNDD);out[0]=value.value();}
    return out;
}
Range periodic(const Law& h,const Range& u,bool slope,const Exact& exact,Id bits){
    const Q phase=exact.add(h.phase,slope?Q(-1,2):Q(0));
    auto angle=exact.sum(exact.scale(h.rate,u),constant(phase));
    const auto a=cosine(angle[0],exact,bits),b=cosine(angle[1],exact,bits);
    Range value{std::min(a[0],b[0]),std::max(a[1],b[1])};
    const auto next=exact.add(integer_below(angle[0]),1);
    if(next<=angle[1])value[parity(next)?0:1]=parity(next)?-1:1;
    if(exact.add(next,1)<=angle[1])value={-1,1};
    if(!slope)return value;
    MP pi(bits);mpfr_const_pi(pi.n,MPFR_RNDD);
    const auto low=pi.value();mpfr_const_pi(pi.n,MPFR_RNDU);
    return exact.scale(-h.rate,exact.multiply(value,{low,pi.value()}));
}
Range variable(const Law& h,const Range& u,bool slope,const Exact& exact,Id bits){
    if(h.harmonic())return periodic(h,u,slope,exact,bits);
    const auto d=exact.sum(u,constant(-h.shift));
    if(slope)return exact.scale(3,exact.multiply(d,d));
    Range out{};
    for(unsigned end:{0u,1u})out[end]=exact.mul(d[end],exact.mul(d[end],d[end]));
    return out;
}
Range height(const Law& h,const Range& u,const Exact& exact,Id bits=160){
    return exact.sum(constant(h.bias),exact.scale(h.amplitude,variable(h,u,false,exact,bits)));
}
Range root(const Law& h,const Q& level,const Q& branch,const Exact& exact,Id bits){
    // Retained symbolic endpoint, on one signed cosine half-period or one
    // strictly increasing cubic. Use outward inverse images, including the
    // decreasing branches. There is no iterative evaluation in G.M.
    const auto v=exact.div(exact.add(level,-h.bias),h.amplitude);
    charge_evaluation();
    MP l(bits),r(bits),den(bits),out(bits);
    Range t;
    for(unsigned side:{0u,1u}){
        const auto rounding=side?MPFR_RNDU:MPFR_RNDD;
        const auto opposite=side?MPFR_RNDD:MPFR_RNDU;
        if(h.harmonic()){
            const auto arg=parity(branch)?-v:v;
            if(arg==0)t[side]=Q(1,2);
            else if(arg==Q(1,2))t[side]=Q(1,3);
            else if(arg==Q(-1,2))t[side]=Q(2,3);
            else{
                mpfr_set_q(l.n,arg.get_mp(),opposite);
                mpfr_acos(r.n,l.n,rounding);
                mpfr_const_pi(den.n,opposite);
                mpfr_div(out.n,r.n,den.n,rounding);
                t[side]=out.value();
            }
            t[side]=exact.div(exact.add(exact.add(branch,-h.phase),t[side]),h.rate);
        }else{
            mpfr_set_q(l.n,v.get_mp(),rounding);
            mpfr_cbrt(r.n,l.n,rounding);
            t[side]=exact.add(h.shift,r.value());
        }
    }
    if(t[1]<t[0])std::swap(t[0],t[1]);
    return t;
}
} // namespace

std::optional<CylindricalHeightLaw> extract(const CheckedDefinition& definition,const SourceId& source,AnalysisWork& work){
    if(definition.input().coordinates!=Coordinates::XYZ)return {};
    geometry_internal::Ledger ledger(work);
    ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
    RootRelationLimits limits;
    root_relation::Algebra algebra(limits,ledger.w);
    const Exact exact(work.budget.line.maximum_coefficient_bits);
    auto make=[&](const Q& axial,const Q& intercept,Law h){
        h.amplitude=exact.div(-h.amplitude,axial);
        h.bias=exact.div(-intercept,axial);
        charge_record(12);
        CylindricalHeightLaw result{source,axial,intercept,0,0,0,0,0};
        result.profile=std::make_shared<const Law>(std::move(h));
        return result;
    };
    try{
        root_relation::Lowering lowering(definition,algebra);
        const auto f=lowering.source(source);
        if(f.denominator!=algebra.one())return {};
        for(const auto& divisor:lowering.divisors)
            if(divisor.numerator.size()!=1||divisor.numerator.begin()->first!=root_relation::Exponent{})return {};
        for(unsigned x:{0u,1u}){
            bool valid=true;
            Q axial=0;
            std::array<Q,4> p{};
            for(const auto& [e,coefficient]:f.numerator){
                if(e==root_relation::Exponent{0,0,1})axial=scalar(coefficient);
                else if(!e[2]&&!e[1-x]&&e[x]<=3)p[e[x]]=scalar(coefficient);
                else{valid=false;break;}
            }
            if(!valid||axial==0||p[3]==0)continue;
            const auto shift=exact.div(-p[2],exact.mul(3,p[3]));
            if(p[1]!=exact.mul(-p[2],shift))continue;
            return make(axial,exact.add(p[0],exact.mul(p[3],exact.mul(shift,exact.mul(shift,shift)))),
                        Law{x,{},p[3],shift,0,0});
        }
    }catch(const root_relation::NonCertificate&){
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    }
    const auto f=convex::lower_height_profile(definition,source,algebra);
    if(!f||f->terms.size()!=1||f->profiles->fold)return {};
    const auto& affine=f->terms.front();
    if(affine.linear[2]==0||affine.linear[0]!=0||affine.linear[1]!=0)return {};
    for(unsigned x:{0u,1u})if(const auto& wave=f->profiles->wave[x]){
        if(f->profiles->wave[1-x]||wave->rate==0)return {};
        // Reduce an arbitrary rational offset before any conversion to
        // physical floating-point units in a moment chart.
        const auto phase=scalar(wave->phase);
        const auto turn=integer_below(exact.div(phase,2));
        return make(scalar(affine.linear[2]),scalar(affine.constant),
                    Law{x,{},scalar(wave->weight),{},scalar(wave->rate),exact.add(phase,-exact.mul(2,turn))});
    }
    return {};
}

Range term(const CylindricalHeightLaw& law,const Pair& xy,const Exact& exact){
    const auto& h=*law.profile;
    return exact.scale(-law.axial,height(h,xy[h.coordinate],exact));
}
std::array<Range,3> gradient(const CylindricalHeightLaw& law,const Pair& xy,const Exact& exact){
    const auto& h=*law.profile;
    std::array<Range,3> out{};
    out[2]=constant(law.axial);
    out[h.coordinate]=exact.scale(exact.mul(-law.axial,h.amplitude),
                                  variable(h,xy[h.coordinate],true,exact,160));
    return out;
}
int order(const CylindricalSectionContact& c,const Range& x,const Exact& exact){
    if(x[0]>c.u[1])return 1;
    if(x[1]<c.u[0])return -1;
    if(c.law->harmonic()){
        const auto phase=exact.sum(exact.scale(c.law->rate,x),constant(c.law->phase));
        // A sign of H(u)-level only determines the order relative to
        // the stored event on its own monotone cosine half-period.
        check(phase[0]>=c.branch&&phase[1]<=exact.add(c.branch,1),
              "query phase overlaps a distinct harmonic branch");
    }
    const auto enclosure=height(*c.law,x,exact);
    if(enclosure[0]>c.level)return c.orientation;
    if(enclosure[1]<c.level)return -c.orientation;
    if(enclosure[0]==enclosure[1]&&enclosure[0]==c.level)return 0;
    fail("CYLINDRICAL_HEIGHT_PROFILE_UNRESOLVED","query cannot be separated from the stored branch trim","profile coordinate");
}
namespace {
using Partition=CylindricalHeightChordPartition;
using Vertex=CylindricalHeightChordPoint;
using Use=CylindricalHeightChordUse;
using Chain=std::vector<Use>;
using Kind=CylindricalHeightChordEdgeKind;
using Signs=std::array<int,2>;
using Level=std::optional<Id>;
constexpr unsigned working_bits=192;
struct Event {
    Q level,branch;
    Id cap;
    int orientation;
    Range u;
};
Range radical(const Range& range,int sign,Id bits,const Exact& q){
    if(sign==0)return {};
    check(range[0]>=0,"negative transverse square");
    if(range[0]==range[1])if(auto exact=cylindrical_exact_sqrt(range[0]))
        return constant(sign>0?*exact:-*exact);
    Range out;
    MP square(bits),bound(bits);
    for(unsigned e:{0u,1u}){
        const auto rounding=e?MPFR_RNDU:MPFR_RNDD;
        mpfr_set_q(square.n,range[e].get_mp(),rounding);
        mpfr_sqrt(bound.n,square.n,rounding);
        out[e]=bound.value();
    }
    return q.scale(sign,out);
}
Pair contact_bounds(const Law& law,const Range& u,int other_sign,const std::optional<Q>& circle,
                    const Q& ratio,Id bits,const Exact& q){
    Pair xy;
    xy[law.coordinate]=u;
    auto square=q.multiply(u,u);
    if(circle)square=q.sum(constant(*circle),{-square[1],-square[0]});
    else square=q.scale(ratio,square);
    xy[1-law.coordinate]=radical(square,other_sign,bits,q);
    return xy;
}
Range coordinate(const Vertex& v,unsigned axis,const Exact& q){
    if(v.contact)return local_bounds(v.contact->xy[axis]);
    if(v.axis())return {};
    const auto& xy=*v.squared_xy;
    return radical(constant(xy.square[axis]),xy.sign[axis],working_bits,q);
}
int compare(const Range& x,const Range& y){
    charge_comparison();
    if(x[1]<y[0])return -1;
    if(y[1]<x[0])return 1;
    if(x[0]==x[1]&&x[0]==y[0]&&y[0]==y[1])return 0;
    fail("CYLINDRICAL_HEIGHT_PROFILE_ORDER","distinct physical events could not be ordered","transverse profile");
}
// On a circle and on a positive ray in a quadrant the active coordinate
// is monotone. Independent branches meet the same carrier in the same
// finite order on both sides. Only native corners and certified level
// contacts can terminate one of these physical pieces.
class Sweep {
    using Key=std::tuple<Kind,Id,Id>;
    const CylindricalGrid& grid;
    const std::shared_ptr<const Law>& profile;
    const Law& h;
    Exact q;
    Partition result;
    std::vector<Event> events;
    std::map<std::pair<Id,Id>,Id> corners;
    std::map<Key,Chain> chains;
    Id sectors()const{return grid.shape[1];}
    Id next(Id j)const{return (j+1)%sectors();}
    Q square(Id r)const{
        const auto& radius=grid.radial_edges[r];return q.mul(radius,radius);
    }
    Q projection(Id j)const{
        const auto n=sectors();
        auto i=j%(n/2);
        if(i>n/4)i=n/2-i;
        const auto cosine=[&]()->Q{
            if(!i)return 1;
            if(4*i==n)return 0;
            if(8*i==n)return q.div(1,2);
            if(12*i==n)return q.div(3,4);
            if(6*i==n)return q.div(1,4);
            fail("CYLINDRICAL_HEIGHT_PROFILE_GRID","nonrational squared transverse carrier","profile sweep");
        }();
        return h.coordinate?q.add(1,-cosine):cosine;
    }
    Signs direction(Id j)const{
        return {j>=sectors()/4&&j<3*sectors()/4?-1:1,j<sectors()/2?1:-1};
    }
    int compare_level(const Range& x,const Q& level)const{
        const auto enclosed=height(h,x,q,working_bits);
        charge_comparison();
        if(enclosed[0]>level)return 1;
        if(enclosed[1]<level)return -1;
        if(enclosed[0]==level&&enclosed[1]==level)return 0;
        fail("CYLINDRICAL_HEIGHT_PROFILE_ORDER","cannot separate the host contact from the graph level","profile sweep");
    }
    void levels(){
        const auto& outer=grid.radial_edges.back();
        Q begin=0,end=0;
        if(h.harmonic()){
            const auto span=q.mul(outer,abs(h.rate));
            begin=integer_below(q.add(h.phase,-span));
            end=integer_below(q.add(h.phase,span));
        }
        for(Id k=0;k<grid.axial_edges.size();++k){
            charge_node();charge_record();result.caps.push_back(k);
            const auto& level=grid.axial_edges[k];
            const auto scaled=q.div(q.add(level,-h.bias),h.amplitude);
            if(h.harmonic()){
                if(abs(scaled)>1)continue;
                check(abs(scaled)!=1,"a harmonic extremum lies on an axial knot");
            }
            for(auto branch=begin;branch<=end;branch=q.add(branch,1)){
                charge_node();charge_record(8);
                const auto u=root(h,level,branch,q,working_bits);
                if(u[1]<-outer||u[0]>outer)continue;
                const int slope=h.harmonic()?(parity(branch)?1:-1)*CORE::sign(h.rate):1;
                events.push_back({cylindrical_rational_value(level),branch,k,slope*CORE::sign(h.amplitude),u});
            }
        }
        std::sort(events.begin(),events.end(),[](const Event& x,const Event& y){return compare(x.u,y.u)<0;});
        for(Id k=1;k<events.size();++k)check(compare(events[k-1].u,events[k].u)<0,"duplicate graph trims");
    }
    Id point(Vertex vertex,Level cap){
        const auto row=result.points.size();
        charge_record(10);
        result.points.push_back(std::move(vertex));result.point_caps.push_back(cap);
        return row;
    }
    Id corner(Id r,Id j){
        if(square(r)==0)j=0;
        const auto key=std::pair{r,j};
        auto it=corners.find(key);
        if(it!=corners.end())return it->second;
        Vertex v{{},{},square(r)};
        if(!v.axis()){
            const auto cosine2=projection(j);
            const auto active=q.mul(*v.radius_squared,cosine2);
            CylindricalChordSquaredXY term{};
            term.square[h.coordinate]=active;
            term.square[1-h.coordinate]=q.add(*v.radius_squared,-active);
            term.sign=direction(j);
            for(unsigned i:{0u,1u})if(term.square[i]==0)term.sign[i]=0;
            v.squared_xy=std::move(term);
            v.ray=CylindricalChordNativeRay{grid.turn(j),{}};
        }
        const auto u=coordinate(v,h.coordinate,q);
        Level cap;
        for(const auto& e:events)if(e.u[1]>=u[0]&&u[1]>=e.u[0]){
            check(compare_level(u,e.level)==0,"a polar corner has unresolved profile incidence");
            cap=e.cap;
        }
        const auto id=point(std::move(v),cap);
        charge_record(3);corners.emplace(key,id);
        return id;
    }
    Id contact(Kind kind,Id r,Id j,const Event& e){
        const bool radial=kind==Kind::Ray;
        const auto circle=radial?std::optional<Q>{}:std::optional<Q>{square(r)};
        const auto fraction=projection(j);
        const auto ratio=radial?q.div(q.add(1,-fraction),fraction):Q(0);
        const int side=direction(j)[1-h.coordinate];
        const auto xy=contact_bounds(h,e.u,side,circle,ratio,working_bits,q);
        auto retained=std::make_shared<const Contact>(Contact{profile,e.level,e.branch,e.orientation,e.u,xy,circle,ratio,side});
        Vertex v{{},{},circle};
        if(radial)v.ray=CylindricalChordNativeRay{grid.turn(j),r,xy};
        v.contact=std::move(retained);
        return point(std::move(v),e.cap);
    }
    Id edge(Kind kind,Id r,Id j,Id from,Id to,Id band,Level cap){
        charge_record(8);
        const auto i=result.edges.size();
        result.edges.push_back({kind,j,{from,to},false,r,band,cap});
        return i;
    }
    Range u(Id point)const{return coordinate(result.points[point],h.coordinate,q);}
    int order(Id a,Id b)const{
        if(a==b)return 0;
        const auto& x=result.points[a];const auto& y=result.points[b];
        if(x.contact&&y.contact&&x.contact->level==y.contact->level&&x.contact->branch==y.contact->branch)return 0;
        if(x.squared_xy&&y.squared_xy){
            const auto k=h.coordinate;
            const auto& v=*x.squared_xy;const auto& w=*y.squared_xy;
            if(v.sign[k]==w.sign[k]&&v.square[k]==w.square[k])return 0;
        }
        return compare(u(a),u(b));
    }
    const Chain& carrier(Kind kind,Id r,Id j){
        charge_node();
        const Key key{kind,r,j};
        auto found=chains.find(key);
        if(found!=chains.end())return found->second;
        const bool arc=kind==Kind::Circle;
        const Id from=corner(r,j),to=arc?corner(r,next(j)):corner(r+1,j);
        const int increasing=order(to,from);
        std::vector<Id> sequence{from};
        const auto first=u(from),last=u(to);
        const auto lo=increasing>0?first:last,hi=increasing>0?last:first;
        if(increasing)for(const auto& e:events){
            charge_comparison();
            if(e.u[1]<=lo[1]||e.u[0]>=hi[0])continue;
            check(lo[1]<e.u[0]&&hi[0]>e.u[1],"unresolved shared profile trim");
            charge_record(12);sequence.push_back(contact(kind,r,j,e));
        }
        if(increasing<0)std::reverse(sequence.begin()+1,sequence.end());
        sequence.push_back(to);
        Chain chain;
        for(Id i=1;i<sequence.size();++i){
            charge_node();
            const auto a=sequence[i-1],b=sequence[i];
            const auto left=u(a),right=u(b);
            const auto sample=q.div(q.add(increasing>0?left[1]:left[0],increasing>0?right[0]:right[1]),2);
            Id band=0;
            for(const auto& knot:grid.axial_edges){
                charge_node();if(compare_level({sample,sample},knot)<=0)break;
                ++band;
            }
            Level cap;
            if(!increasing)cap=result.point_caps[a];
            charge_record(2);
            chain.push_back({edge(kind,r,j,a,b,band,cap),true});
        }
        charge_record(4);return chains.emplace(key,std::move(chain)).first->second;
    }
    Id begin(Use item)const{return result.edges[item.edge].endpoints[!item.forward];}
    void sector(Id ring,Id j){
        Chain outer;
        const auto add=[&](const Chain& edges,bool forward){
            charge_record(edges.size());
            if(forward)outer.insert(outer.end(),edges.begin(),edges.end());
            else for(auto it=edges.rbegin();it!=edges.rend();++it)outer.push_back({it->edge,false});
        };
        add(carrier(Kind::Ray,ring,j),true);
        add(carrier(Kind::Circle,ring+1,j),true);
        add(carrier(Kind::Ray,ring,next(j)),false);
        if(grid.radial_edges[ring]!=0)add(carrier(Kind::Circle,ring,j),false);
        // Every signed coordinate section of a quadrant sector is a single
        // interval. Thus each strict trim has exactly two original endpoints,
        // and disjoint trims are parallel. Split by their actual vertex IDs.
        std::vector<Chain> cells{std::move(outer)};
        const auto positive=direction(j)[h.coordinate];
        for(const auto& e:events){
            charge_node();
            std::vector<Id> hits;
            for(Id area=0;area<cells.size();++area){
                auto& loop=cells[area];
                hits.clear();
                bool lower=false,upper=false;
                for(Id i=0;i<loop.size();++i){
                    charge_node();
                    const auto id=begin(loop[i]);const auto at=u(id);
                    if(at[1]<e.u[0])lower=true;
                    else if(at[0]>e.u[1])upper=true;
                    else{
                        check(result.point_caps[id]==e.cap,"unresolved level vertex");
                        charge_record();hits.push_back(i);
                    }
                }
                if(!(lower&&upper))continue;
                check(hits.size()==2,"a finite transverse line needs its two distinct intersections");
                const Id a=hits[0],b=hits[1];
                // The positive transverse direction has constant sign in
                // this entire sector. Order the chord by physical angle.
                const auto at_corner=[&](Id slot){
                    const auto& v=result.points[slot];
                    if(v.contact)return v.contact->xy[1-h.coordinate];
                    return coordinate(v,1-h.coordinate,q);
                };
                const int det=compare(at_corner(begin(loop[b])),at_corner(begin(loop[a])))*
                              (h.coordinate? -positive:positive);
                check(det!=0,"undirected projected interval");
                std::array<Id,2> ends{begin(loop[a]),begin(loop[b])};
                if(det<0)std::swap(ends[0],ends[1]);
                const Id id=edge(Kind::Chord,ring,j,ends[0],ends[1],0,e.cap);
                const auto chain=[&](Id k,Id stop,bool forward){
                    Chain split;
                    for(;k!=stop;k=(k+1)%loop.size()){charge_node();charge_record();split.push_back(loop[k]);}
                    charge_record();split.push_back({id,forward});return split;
                };
                auto right=chain(a,b,det<0);
                auto left=chain(b,a,det>0);
                loop=std::move(right);charge_record();cells.push_back(std::move(left));
                break;
            }
        }
        for(auto& region:cells){
            charge_node();
            std::optional<Id> band;
            std::optional<std::array<Id,2>> limits;
            std::array<Id,2> extent{begin(region.front()),begin(region.front())};
            for(const auto& use:region){
                const auto id=begin(use);
                auto& wall=result.edges[use.edge];
                if(!wall.cap){
                    check(!band||*band==wall.band,"one column projection straddles a physical level");
                    band=wall.band;
                }
                if(order(id,extent[0])<0)extent[0]=id;
                if(order(id,extent[1])>0)extent[1]=id;
                if(result.points[id].axis())continue;
                if(!limits)limits=std::array<Id,2>{id,id};
                if(cylindrical_compare_chord_rays_with_work(result,id,result,(*limits)[0],work)>0)(*limits)[0]=id;
                if(cylindrical_compare_chord_rays_with_work(result,(*limits)[1],result,id,work)>0)(*limits)[1]=id;
            }
            check(band&&limits&&order(extent[0],extent[1])<0,"invalid column projection");
            charge_record(6);
            result.rings[ring][j].push_back({*band,std::move(region),*limits,extent});
        }
    }
    AnalysisWork& work;
public:
    Sweep(const CylindricalGrid& g,const std::shared_ptr<const Law>& h,AnalysisWork& w)
        :grid(g),profile(h),h(*h),q(w.budget.line.maximum_coefficient_bits),result{{},0,0,{},{},{}},work(w){}
    Partition build(){
        const auto n=grid.shape[1];
        check(n==4||n==8||n==12,"native sector must have exact monotone Cartesian side projections");
        const Q r=cylindrical_rational_value(grid.radial_edges.back());
        if(h.harmonic())result.height={q.add(h.bias,-abs(h.amplitude)),q.add(h.bias,abs(h.amplitude))};
        else result.height=height(h,{-r,r},q);
        levels();
        charge_record(grid.shape[0]+1);result.rings.resize(grid.shape[0]);
        for(Id ring=0;ring<grid.shape[0];++ring){
            charge_record(n);result.rings[ring].resize(n);
            for(Id j=0;j<n;++j)sector(ring,j);
        }
        return std::move(result);
    }
};
} // namespace
CylindricalHeightChordPartition partition(const CylindricalHeightLaw& law,const CylindricalGrid& grid,AnalysisWork& work){
    ScopedMpfrEnvironment environment("finite transverse graph");
    return Sweep(grid,law.profile,work).build();
}
CylindricalExactPosition position(const CylindricalSectionContact& c,const Q& z,const Q& width,AnalysisWork& work){
    ScopedMpfrEnvironment environment("finite transverse trace");
    const auto maximum=work.budget.line.maximum_coefficient_bits;
    const Exact q(maximum);
    Pair bounds{local_bounds(c.xy[0]),local_bounds(c.xy[1])};
    const auto axial=cylindrical_rational_value(z);
    const auto limit=refinement_limit(work.budget.line.maximum_refinement_steps);
    const auto capacity=std::min<Id>(1024,maximum/4);
    for(Id step=0,bits=working_bits;;++step,bits*=2){
        const bool reached=bounds[0][1]-bounds[0][0]<=width&&bounds[1][1]-bounds[1][0]<=width;
        if(reached||step==limit||bits*2>capacity){
            CylindricalExactPosition p{{bounds[0][0],bounds[1][0],axial},{bounds[0][1],bounds[1][1],axial},reached,{}};
            if(!reached)p.diagnostics.push_back({"CYLINDRICAL_HEIGHT_PROFILE_WIDTH","profile trim precision exhausted","profile vertex"});
            return p;
        }
        charge_refinement();
        const auto address=root(*c.law,c.level,c.branch,q,bits*2);
        bounds=contact_bounds(*c.law,address,c.transverse_sign,c.circle,c.transverse_ratio_squared,bits*2,q);
    }
}
} // namespace algoplasma::geometry::implicit::detail::height_profile

// 2026-12-27 14:23 +0800 | Kunpeng Zhong | create (Codex-assisted)
