// SPDX-License-Identifier: GPL-3.0-only
#include "bounded_nef_detail.hpp"
#include "planar_affine_detail.hpp"
#include <CGAL/Extended_homogeneous.h>
#include <CGAL/Gmpq.h>
#include <CGAL/Nef_polyhedron_3.h>
#include <atomic>
#include <limits>
#include <map>
#include <set>
#include <sstream>
namespace algoplasma::geometry::implicit::detail {
namespace {
using Z=CGAL::Gmpz;using Q=CGAL::Gmpq;
using K=CGAL::Extended_homogeneous<Z>;using N=CGAL::Nef_polyhedron_3<K>;
using Coeff=std::array<Q,4>;
struct Live {std::atomic<std::size_t> count{0};};
struct BoxProof {
    std::array<std::string,3> lower,upper;
    std::array<Q,3> lo,hi;
    BoundedNefLimits limits;
    std::shared_ptr<Live> live;
};
void gate(AnalysisWork& w){
    if(w.failure)fail(w.failure->code,w.failure->message,w.failure->location);
    if(w.shared)(void)remaining_resource(w,AnalysisResource::Nodes);
}
void latch(AnalysisWork& w,const Diagnostic& d){if(!w.failure)w.failure=d;}
template<class F>decltype(auto) guarded(BoundedNefExecution& e,F&& f){
    try{gate(e.work);AnalysisScope scope(e.work);return f();}
    catch(const Failure& x){latch(e.work,x.diagnostic);throw;}
    catch(const std::exception& x){
        Diagnostic d{"BOUNDED_NEF_EXCEPTION",x.what(),"bounded Nef"};latch(e.work,d);
        fail(e.work.failure->code,e.work.failure->message,e.work.failure->location);
    }
}
void add(std::size_t& a,std::size_t b,const char* code){
    if(b>std::numeric_limits<std::size_t>::max()-a)fail(code,"bounded counter addition overflow","bounded Nef");
    a+=b;
}
void call(BoundedNefExecution& e){
    gate(e.work);charge_node();
    if(e.statistics.native_calls>=e.limits.native_calls)
        fail("BOUNDED_NEF_CALL_LIMIT","native call bound reached before entry","bounded Nef");
    ++e.statistics.native_calls;
}
struct Lease {
    std::shared_ptr<Live> live;
    explicit Lease(std::shared_ptr<Live> p):live(std::move(p)){}
    ~Lease(){--live->count;}
};
std::shared_ptr<Lease> lease(const BoxProof& b,BoundedNefExecution& e){
    const auto limit=std::min(b.limits.live_native_objects,e.limits.live_native_objects);
    auto previous=b.live->count.load();
    for(;;){
        charge_node();
        if(previous>=limit)fail("BOUNDED_NEF_LIVE_LIMIT","live native owner/alias bound reached before allocation","bounded Nef");
        if(b.live->count.compare_exchange_weak(previous,previous+1))break;
    }
    e.statistics.peak_live_objects=std::max(e.statistics.peak_live_objects,previous+1);
    try{charge_record();return std::make_shared<Lease>(b.live);}catch(...){--b.live->count;throw;}
}
std::size_t zbits(const Z& z){return mpz_sizeinbase(z.mpz(),2);}
void check_z(const Z& z,std::size_t limit,BoundedNefSummary* summary=nullptr){
    charge_node();const auto n=zbits(z);
    if(n>limit)fail("BOUNDED_NEF_BITS","exact native coordinate exceeds the bit bound","bounded Nef");
    if(summary)summary->maximum_coordinate_bits=std::max(summary->maximum_coordinate_bits,n);
}
Q canonical(const std::string& token,std::size_t bits){
    if(!bits||bits>8192)fail("BOUNDED_NEF_LIMITS","coordinate bits must be in [1,8192]","bounded Nef");
    const auto digits=bits/3+2,slash=token.find('/');
    auto integer=[&](std::size_t a,std::size_t b){
        if(a<b&&(token[a]=='-'||token[a]=='+'))++a;
        if(a==b||b-a>digits)return false;
        for(auto i=a;i<b;++i)if(token[i]<'0'||token[i]>'9')return false;
        return true;
    };
    if(token.size()>2*digits+3||!integer(0,slash==std::string::npos?token.size():slash)||
       (slash!=std::string::npos&&(!integer(slash+1,token.size())||token.find('/',slash+1)!=std::string::npos)))
        fail("BOUNDED_NEF_NUMBER","bounded canonical integer/fraction required","bounded Nef");
    charge_record();Q q;
    if(mpq_set_str(q.mpq(),token.c_str(),10)!=0||mpz_sgn(mpq_denref(q.mpq()))==0)
        fail("BOUNDED_NEF_NUMBER","invalid canonical rational or zero denominator","bounded Nef");
    check_z(q.numerator(),bits);check_z(q.denominator(),bits);
    mpq_canonicalize(q.mpq());return q;
}
Q point_coordinate(const std::string& token,std::size_t bits){
    if(token.find('/')!=std::string::npos)return canonical(token,bits);
    return canonical(text(original_rational(token,bits)),bits);
}
Z multiply(const Z& a,const Z& b,std::size_t bits){
    charge_node();
    if(a!=0&&b!=0&&zbits(a)>bits+1-zbits(b))
        fail("BOUNDED_NEF_BITS","integer product would exceed coordinate bits","bounded Nef");
    Z out=a*b;check_z(out,bits);return out;
}
K::Plane_3 plane(const Coeff& c,std::size_t bits){
    Z denominator(1);
    for(const auto& q:c){
        charge_node();Z gcd;mpz_gcd(gcd.mpz(),denominator.mpz(),q.denominator().mpz());
        Z reduced=denominator/gcd;denominator=multiply(reduced,q.denominator(),bits);
    }
    std::array<K::RT,4> a;charge_record(4);
    for(int i=0;i<4;++i){charge_node();Z factor=denominator/c[i].denominator();a[i]=K::RT(multiply(c[i].numerator(),factor,bits));}
    return K::Plane_3(a[0],a[1],a[2],a[3]);
}
template<class H>const void* address(H h){
    if(h==H())fail("BOUNDED_NEF_INCIDENCE","null native incidence","bounded Nef");
    return &*h;
}
using Handles=std::set<const void*>;
template<class H>void member(H h,const Handles& set){
    charge_node();if(!set.count(address(h)))fail("BOUNDED_NEF_INCIDENCE","native incidence leaves its owning SNC","bounded Nef");
}
template<class It>Handles index(It first,It last,std::size_t count){
    Handles out;std::size_t visited=0;
    for(auto i=first;i!=last;++i){
        charge_node();if(visited>=count)fail("BOUNDED_NEF_CYCLE","native container exceeds its bounded returned count","bounded Nef");
        ++visited;if(!out.insert(address(i)).second)fail("BOUNDED_NEF_CYCLE","native container repeats an entity","bounded Nef");
    }
    if(visited!=count)fail("BOUNDED_NEF_SCALE","native container count disagrees with its returned count","bounded Nef");
    return out;
}
bool standard(N::Vertex_const_handle v){return N::Infi_box::is_standard(v->point());}
bool scaffold(N::Vertex_const_handle v){return !standard(v)&&N::Infi_box::type_of_infibox_point(v->point())>0;}
bool scaffold_plane(const K::Plane_3& p){
    if(p.a().degree()!=0||p.b().degree()!=0||p.c().degree()!=0||p.d().degree()!=1||p.d()[0]!=0)return false;
    const std::array<Z,3> normal={p.a()[0],p.b()[0],p.c()[0]};unsigned nonzero=0;Z value(0);
    for(const auto& q:normal)if(q!=0){++nonzero;value=q;}
    return nonzero==1&&CGAL::abs(value)==CGAL::abs(p.d()[1]);
}
bool exact_incidence(const K::Point_3& p,const K::Plane_3& f,std::size_t bits){
    charge_node();
    if(p.hw().degree()!=0||p.hw()[0]==0)return false;
    if(scaffold_plane(f)){
        // Cancel the certified nonzero axis normal. This checks a polynomial
        // identity, not an evaluation of the extension variable at 100.
        const std::array<K::RT,3> a={f.a(),f.b(),f.c()},q={p.hx(),p.hy(),p.hz()};
        for(int i=0;i<3;++i)if(a[i][0]!=0){
            charge_node();const Z expected=f.d()[1]==a[i][0]?-p.hw()[0]:p.hw()[0];
            return q[i].degree()==1&&q[i][0]==0&&q[i][1]==expected;
        }
        return false;
    }
    if(f.a().degree()!=0||f.b().degree()!=0||f.c().degree()!=0||f.d().degree()!=0)return false;
    // Four products of at most bits-bit input integers need at most 2*bits+2
    // temporary bits. The extra bit is a fixed conservative arithmetic bound,
    // not an increase to accepted native coordinate bits.
    const auto temporary_bits=2*bits+3;
    const std::array<Z,4> a={f.a()[0],f.b()[0],f.c()[0],f.d()[0]};
    const std::array<K::RT,4> q={p.hx(),p.hy(),p.hz(),p.hw()};
    for(int j=0;j<=2;++j){
        Z sum(0);
        for(int i=0;i<4;++i){
            charge_node();if(j>q[i].degree())continue;
            auto product=multiply(a[i],q[i][j],temporary_bits);
            if(std::max(zbits(sum),zbits(product))+1>temporary_bits)
                fail("BOUNDED_NEF_BITS","exact incidence sum exceeds its derived temporary bound","bounded Nef");
            sum+=product;check_z(sum,temporary_bits);
        }
        if(sum!=0)return false;
    }
    return true;
}
void bounded_point(N::Vertex_const_handle v,const BoxProof& b){
    const auto& p=v->point();
    if(!standard(v)||p.hw()[0]==0)fail("BOUNDED_NEF_FINITE","nonfinite physical point","bounded Nef");
    const std::array<Q,3> q={Q(p.hx()[0],p.hw()[0]),Q(p.hy()[0],p.hw()[0]),Q(p.hz()[0],p.hw()[0])};
    for(int k=0;k<3;++k){charge_node();if(q[k]<b.lo[k]||q[k]>b.hi[k])fail("BOUNDED_NEF_SCOPE","marked support leaves the certified closed box","bounded Nef");}
}
template<class Poly>void polynomial(const Poly& p,std::size_t bits,BoundedNefSummary& s){
    charge_node();if(p.degree()>2)fail("BOUNDED_NEF_POLYNOMIAL","unexpected extended-coordinate degree","bounded Nef");
    for(int j=0;j<=p.degree();++j)check_z(p[j],bits,&s);
}
template<class Plane>void plane_bits(const Plane& p,std::size_t bits,BoundedNefSummary& s){
    polynomial(p.a(),bits,s);polynomial(p.b(),bits,s);polynomial(p.c(),bits,s);polynomial(p.d(),bits,s);
}
BoundedNefSummary inspect(N& n,const BoxProof& box,BoundedNefExecution& e,bool finite){
    BoundedNefSummary s;
    s.vertices=n.number_of_vertices();s.halfedges=n.number_of_halfedges();
    s.halffacets=n.number_of_halffacets();s.volumes=n.number_of_volumes();
    s.shalfedges=n.number_of_shalfedges();s.shalfloops=n.number_of_shalfloops();s.sfaces=n.number_of_sfaces();
    const auto cap=std::min(box.limits.raw_entities,e.limits.raw_entities);
    for(auto count:{s.vertices,s.halfedges,s.halffacets,s.volumes,s.shalfedges,s.shalfloops,s.sfaces}){
        if(count>cap-s.raw_entities)fail("BOUNDED_NEF_RAW_LIMIT","returned SNC exceeds raw entity bound before further traversal","bounded Nef");
        s.raw_entities+=count;
    }
    charge_record(s.raw_entities);
    const auto vertices=index(n.vertices_begin(),n.vertices_end(),s.vertices),edges=index(n.halfedges_begin(),n.halfedges_end(),s.halfedges);
    const auto facets=index(n.halffacets_begin(),n.halffacets_end(),s.halffacets),volumes=index(n.volumes_begin(),n.volumes_end(),s.volumes);
    const auto sedges=index(n.shalfedges_begin(),n.shalfedges_end(),s.shalfedges),loops=index(n.shalfloops_begin(),n.shalfloops_end(),s.shalfloops);
    const auto sfaces=index(n.sfaces_begin(),n.sfaces_end(),s.sfaces);
    Handles facet_loop_entries,sface_loop_entries;
    const auto bits=std::min(box.limits.coordinate_bits,e.limits.coordinate_bits);
    // Complete coordinate/plane preflight and bounded owner indexing precede
    // every next opaque native operation, including structural validity.
    auto point_bits=[&](const auto& p){polynomial(p.hx(),bits,s);polynomial(p.hy(),bits,s);polynomial(p.hz(),bits,s);polynomial(p.hw(),bits,s);};
    auto checked_plane=[&](const auto& p){
        plane_bits(p,bits,s);
        if(p.a().degree()!=0||p.b().degree()!=0||p.c().degree()!=0||
           (p.a()==0&&p.b()==0&&p.c()==0))
            fail("BOUNDED_NEF_INVALID","native plane/circle has an invalid fixed normal","bounded Nef");
    };
    for(auto v=n.vertices_begin();v!=n.vertices_end();++v){
        point_bits(v->point());
        if(v->point().hw().degree()!=0||v->point().hw()[0]==0)fail("BOUNDED_NEF_FINITE","invalid extended homogeneous point weight","bounded Nef");
    }
    for(auto a=n.halfedges_begin();a!=n.halfedges_end();++a)point_bits(a->point());
    for(auto f=n.halffacets_begin();f!=n.halffacets_end();++f)checked_plane(f->plane());
    for(auto a=n.shalfedges_begin();a!=n.shalfedges_end();++a){checked_plane(a->circle());if(a->circle().d()!=0)fail("BOUNDED_NEF_INVALID","spherical edge circle has nonzero offset","bounded Nef");}
    for(auto a=n.shalfloops_begin();a!=n.shalfloops_end();++a){checked_plane(a->circle());if(a->circle().d()!=0)fail("BOUNDED_NEF_INVALID","spherical loop circle has nonzero offset","bounded Nef");}
    auto extra=[&](std::size_t& field){
        charge_node();charge_record();if(s.raw_entities>=cap)fail("BOUNDED_NEF_RAW_LIMIT","shell/cycle/incidence bound exceeded","bounded Nef");
        ++s.raw_entities;++field;
    };
    auto relation=[&](auto h,const Handles& owner){extra(s.incidences);member(h,owner);};
    for(auto v=n.vertices_begin();v!=n.vertices_end();++v){
        charge_node();const auto& p=v->point();
        if(finite&&!standard(v)&&!scaffold(v)){
            std::ostringstream position;position<<p;
            fail("BOUNDED_NEF_FINITE","nonfinite vertex is not on the exact infibox shell: "+position.str(),
                "bounded Nef return at native call "+std::to_string(e.statistics.native_calls));
        }
        if(finite&&!standard(v)){
            // Native halfspace clipping can subdivide an infibox face/edge.
            // Membership in that shell needs actual local face incidence;
            // the later edge/facet passes also prove all its edges stay on the
            // shell and reject every standard facet with an infinite cycle.
            bool attached=false;
            std::size_t local=0;
            for(auto a=v->shalfedges_begin();a!=v->shalfedges_end();++a){
                if(++local>s.shalfedges)fail("BOUNDED_NEF_CYCLE","local sphere-map edge range did not terminate","bounded Nef");
                relation(a,sedges);relation(a->facet(),facets);
                if(!scaffold_plane(a->facet()->plane())||!exact_incidence(p,a->facet()->plane(),bits))fail("BOUNDED_NEF_FINITE","nonfinite vertex lacks exact infibox-facet incidence","bounded Nef");
                attached=true;
            }
            N::SHalfloop_const_handle loop(v->shalfloop());
            if(loop!=n.shalfloops_end()){
                relation(loop,loops);relation(loop->facet(),facets);
                if(!scaffold_plane(loop->facet()->plane())||!exact_incidence(p,loop->facet()->plane(),bits))fail("BOUNDED_NEF_FINITE","nonfinite loop lacks exact infibox-facet incidence","bounded Nef");
                attached=true;
            }
            if(!attached)fail("BOUNDED_NEF_FINITE","isolated nonfinite vertex has no infibox-shell incidence","bounded Nef");
        }
        if(standard(v)&&v->mark()){s.marked_dimensions|=1;if(finite)bounded_point(v,box);}
    }
    for(auto a=n.halfedges_begin();a!=n.halfedges_end();++a){
        charge_node();relation(a->twin(),edges);relation(a->source(),vertices);relation(a->twin()->source(),vertices);
        if(a->is_isolated())relation(a->incident_sface(),sfaces);
        else relation(a->out_sedge(),sedges);
        const bool physical=standard(a->source())&&standard(a->twin()->source());
        if(finite&&!physical&&!(scaffold(a->source())&&scaffold(a->twin()->source())&&
            N::Infi_box::is_edge_on_infibox(a)&&N::Infi_box::is_edge_on_infibox(a->twin())))
            fail("BOUNDED_NEF_FINITE","nonfinite edge is not recognized infibox scaffolding","bounded Nef");
        if(physical&&a->mark()){s.marked_dimensions|=2;if(finite){bounded_point(a->source(),box);bounded_point(a->twin()->source(),box);}}
    }
    for(auto f=n.halffacets_begin();f!=n.halffacets_end();++f){
        charge_node();relation(f->twin(),facets);relation(f->incident_volume(),volumes);relation(f->twin()->incident_volume(),volumes);
        const bool physical=N::Infi_box::is_standard(f->plane());
        if(finite&&!physical&&!scaffold_plane(f->plane()))fail("BOUNDED_NEF_FINITE","nonstandard facet is not one of the six infibox planes","bounded Nef");
        const bool active=f->mark()||f->incident_volume()->mark()||f->twin()->incident_volume()->mark();
        bool polygonal_boundary=false;
        if(physical&&f->mark())s.marked_dimensions|=4;
        for(auto c=f->facet_cycles_begin();c!=f->facet_cycles_end();++c){
            extra(s.cycles);
            if(c.is_shalfedge()){
                polygonal_boundary=true;
                N::SHalfedge_const_handle first(c),cur(first);std::size_t steps=0;
                do{
                    relation(cur,sedges);if(++steps>cap)fail("BOUNDED_NEF_CYCLE","facet cycle failed to close","bounded Nef");
                    if(cur->facet()!=f)fail("BOUNDED_NEF_CYCLE","facet cycle belongs to another facet","bounded Nef");
                    relation(cur->source(),edges);auto v=cur->source()->source();relation(v,vertices);
                    if(finite){
                        if(physical){if(!standard(v))fail("BOUNDED_NEF_FINITE","physical facet has an infinite boundary","bounded Nef");if(active)bounded_point(v,box);}
                        else if(!scaffold(v)||!exact_incidence(v->point(),f->plane(),bits))fail("BOUNDED_NEF_FINITE","nonstandard facet vertex has no exact infibox-plane incidence","bounded Nef");
                    }
                    cur=cur->next();
                }while(cur!=first);
            }else if(c.is_shalfloop()){
                // A facet cycle may be an isolated vertex, represented by a
                // spherical loop. It is not a proof of an unbounded plane.
                N::SHalfloop_const_handle l(c);relation(l,loops);relation(l->twin(),loops);
                relation(l->incident_sface(),sfaces);relation(l->twin()->incident_sface(),sfaces);
                auto v=l->incident_sface()->center_vertex();relation(v,vertices);
                relation(l->facet(),facets);relation(l->twin()->facet(),facets);
                relation(l->twin()->incident_sface()->center_vertex(),vertices);
                relation(l->incident_sface()->volume(),volumes);relation(l->twin()->incident_sface()->volume(),volumes);charge_record();
                if(!facet_loop_entries.insert(address(l)).second)fail("BOUNDED_NEF_CYCLE","spherical loop occurs in multiple facet cycles","bounded Nef");
                if(l->facet()!=f||l->twin()->facet()!=f->twin()||l->twin()->twin()!=l||
                   l->twin()->incident_sface()->center_vertex()!=v||
                   l->incident_sface()->volume()!=f->twin()->incident_volume()||
                   l->twin()->incident_sface()->volume()!=f->incident_volume()||l->mark()!=f->mark())
                    fail("BOUNDED_NEF_CYCLE","isolated facet cycle has inconsistent twin/center/volume/own mark","bounded Nef");
                if(!exact_incidence(v->point(),f->plane(),bits)||
                   K::Direction_3(l->circle().orthogonal_vector())!=K::Direction_3(f->twin()->plane().orthogonal_vector()))
                    fail("BOUNDED_NEF_CYCLE","isolated cycle center or spherical circle disagrees with its supporting facet","bounded Nef");
                if(finite){
                    if(physical){if(!standard(v))fail("BOUNDED_NEF_FINITE","physical isolated facet cycle has an infinite center","bounded Nef");if(active)bounded_point(v,box);}
                    else if(!scaffold(v))fail("BOUNDED_NEF_FINITE","infibox facet cycle has no shell center","bounded Nef");
                }
            }else fail("BOUNDED_NEF_CYCLE","unclassified facet boundary cycle","bounded Nef");
        }
        if(finite&&!polygonal_boundary)fail("BOUNDED_NEF_FINITE","facet has no certified polygonal outer support","bounded Nef");
    }
    for(auto v=n.volumes_begin();v!=n.volumes_end();++v){
        charge_node();if(v->mark())s.marked_dimensions|=8;
        for(auto sh=v->shells_begin();sh!=v->shells_end();++sh){
            extra(s.shells);N::SFace_const_handle sf(sh);relation(sf,sfaces);
            relation(sf->volume(),volumes);relation(sf->center_vertex(),vertices);
            if(sf->volume()!=v)fail("BOUNDED_NEF_INCIDENCE","shell is associated with another volume","bounded Nef");
            if(finite&&v->mark()&&!standard(sf->center_vertex()))fail("BOUNDED_NEF_FINITE","marked volume reaches the infibox","bounded Nef");
        }
    }
    for(auto a=n.shalfedges_begin();a!=n.shalfedges_end();++a){
        charge_node();relation(a->twin(),sedges);relation(a->source(),edges);relation(a->next(),sedges);relation(a->prev(),sedges);
        relation(a->snext(),sedges);relation(a->sprev(),sedges);relation(a->facet(),facets);relation(a->incident_sface(),sfaces);
    }
    for(auto a=n.shalfloops_begin();a!=n.shalfloops_end();++a){
        charge_node();relation(a->twin(),loops);relation(a->facet(),facets);relation(a->incident_sface(),sfaces);
    }
    for(auto sf=n.sfaces_begin();sf!=n.sfaces_end();++sf){
        charge_node();relation(sf->center_vertex(),vertices);relation(sf->volume(),volumes);
        for(auto c=sf->sface_cycles_begin();c!=sf->sface_cycles_end();++c){
            extra(s.cycles);
            if(c.is_shalfedge()){
                N::SHalfedge_const_handle first(c),cur(first);std::size_t steps=0;
                do{
                    relation(cur,sedges);if(++steps>cap)fail("BOUNDED_NEF_CYCLE","sphere-face cycle failed to close","bounded Nef");
                    if(cur->incident_sface()!=sf)fail("BOUNDED_NEF_CYCLE","sphere-face cycle has wrong owner","bounded Nef");
                    cur=cur->snext();
                }while(cur!=first);
            }else if(c.is_shalfloop()){
                N::SHalfloop_const_handle a(c);relation(a,loops);charge_record();
                if(a->incident_sface()!=sf||!sface_loop_entries.insert(address(a)).second)
                    fail("BOUNDED_NEF_CYCLE","spherical loop has a foreign or duplicate sphere-face occurrence","bounded Nef");
            }
            else if(c.is_svertex()){N::SVertex_const_handle a(c);relation(a,edges);}
            else fail("BOUNDED_NEF_CYCLE","unclassified sphere-face boundary cycle","bounded Nef");
        }
    }
    if(facet_loop_entries.size()!=loops.size()||sface_loop_entries.size()!=loops.size())
        fail("BOUNDED_NEF_CYCLE","orphan spherical loop lacks a full facet/sphere-face incidence","bounded Nef");
    call(e);
    if(!n.is_valid(false,0))fail("BOUNDED_NEF_INVALID","native SNC structural validity failed","bounded Nef");
    s.empty=s.marked_dimensions==0;
    add(e.statistics.scanned_entities,s.raw_entities,"BOUNDED_NEF_SCALE");
    e.statistics.peak_raw_entities=std::max(e.statistics.peak_raw_entities,s.raw_entities);
    e.statistics.maximum_coordinate_bits=std::max(e.statistics.maximum_coordinate_bits,s.maximum_coordinate_bits);
    return s;
}
} // namespace
struct BoundedNefData {
    std::shared_ptr<const BoxProof> box;std::shared_ptr<Lease> lease;N native;BoundedNefSummary summary;
    BoundedNefData(std::shared_ptr<const BoxProof> b,std::shared_ptr<Lease> l,N&& n,BoundedNefSummary s)
        :box(std::move(b)),lease(std::move(l)),native(std::move(n)),summary(s){}
};
class BoundedNefAccess {
public:
    static const BoundedNefData& get(const BoundedSet& s){return *s.data_;}
    static std::shared_ptr<const BoundedNefData> share(const BoundedSet& s){return s.data_;}
    static BoundedSet save(std::shared_ptr<const BoxProof> b,std::shared_ptr<Lease> l,N&& n,BoundedNefSummary s){
        charge_record();return BoundedSet(std::make_shared<const BoundedNefData>(std::move(b),std::move(l),std::move(n),s));
    }
};
const BoundedNefSummary& BoundedSet::summary()const noexcept{return data_->summary;}
const std::array<std::string,3>& BoundedSet::lower()const noexcept{return data_->box->lower;}
const std::array<std::string,3>& BoundedSet::upper()const noexcept{return data_->box->upper;}
const BoundedNefLimits& BoundedSet::limits()const noexcept{return data_->box->limits;}
std::weak_ptr<const void> BoundedSet::lifetime()const noexcept{return data_;}
namespace {
void operand(const BoundedSet& a,BoundedNefExecution& e){
    charge_node();
    if(a.summary().raw_entities>e.limits.raw_entities)fail("BOUNDED_NEF_RAW_LIMIT","operand exceeds this execution's raw bound","bounded Nef");
    if(a.summary().maximum_coordinate_bits>e.limits.coordinate_bits)fail("BOUNDED_NEF_BITS","operand exceeds this execution's coordinate bits","bounded Nef");
}
BoundedSet finish(std::shared_ptr<const BoxProof> b,std::shared_ptr<Lease> l,N&& n,BoundedNefExecution& e,bool normalize=true){
    auto s=inspect(n,*b,e,true);
    if(s.empty&&normalize){
        auto empty_lease=lease(*b,e);call(e);N empty(N::EMPTY);auto empty_summary=inspect(empty,*b,e,true);
        if(!empty_summary.empty)fail("BOUNDED_NEF_EMPTY_INVARIANT","canonical empty native constructor has finite marks","bounded Nef");
        ++e.statistics.returned_objects;return BoundedNefAccess::save(std::move(b),std::move(empty_lease),std::move(empty),empty_summary);
    }
    ++e.statistics.returned_objects;return BoundedNefAccess::save(std::move(b),std::move(l),std::move(n),s);
}
void same(const BoundedSet& a,const BoundedSet& b){
    charge_comparison();if(BoundedNefAccess::get(a).box!=BoundedNefAccess::get(b).box)
        fail("BOUNDED_NEF_OWNER","native operands do not carry the same actual BoxProof","bounded Nef");
}
template<class F>BoundedSet binary(const BoundedSet& a,const BoundedSet& b,BoundedNefExecution& e,F f){
    return guarded(e,[&]{operand(a,e);operand(b,e);same(a,b);const auto& x=BoundedNefAccess::get(a);const auto& y=BoundedNefAccess::get(b);
        auto l=lease(*x.box,e);call(e);N out=f(x.native,y.native);return finish(x.box,std::move(l),std::move(out),e);});
}
template<class F>BoundedSet unary(const BoundedSet& a,BoundedNefExecution& e,F f){
    return guarded(e,[&]{operand(a,e);const auto& x=BoundedNefAccess::get(a);auto l=lease(*x.box,e);call(e);
        N out=f(x.native);return finish(x.box,std::move(l),std::move(out),e);});
}
template<class F>BoundedPredicate predicate(BoundedNefExecution& e,F f){
    try{return guarded(e,[&]{charge_comparison();return BoundedPredicate{f()?BoundedTruth::True:BoundedTruth::False,{}};});}
    catch(const Failure& x){return {BoundedTruth::Unresolved,{*e.work.failure}};}
}
} // namespace
BoundedSet bounded_nef_box(const std::array<std::string,3>& lo,const std::array<std::string,3>& hi,BoundedNefExecution& e){
    return guarded(e,[&]{
        if(!e.limits.coordinate_bits||e.limits.coordinate_bits>8192)fail("BOUNDED_NEF_LIMITS","invalid coordinate bit limit","bounded Nef bootstrap");
        charge_record(2);auto b=std::make_shared<BoxProof>();b->limits=e.limits;b->live=std::make_shared<Live>();b->lower=lo;b->upper=hi;
        for(int i=0;i<3;++i){b->lo[i]=canonical(lo[i],e.limits.coordinate_bits);b->hi[i]=canonical(hi[i],e.limits.coordinate_bits);
            if(b->lo[i]>=b->hi[i])fail("BOUNDED_NEF_BOX","closed scope requires strictly positive widths","bounded Nef bootstrap");}
        // Sole raw/unbounded exception: this dedicated six-plane box bootstrap.
        auto owner=lease(*b,e);call(e);N current(N::COMPLETE);(void)inspect(current,*b,e,false);
        for(int k=0;k<3;++k)for(int side=0;side<2;++side){
            Coeff c{};c[k]=side?Q(1):Q(-1);c[3]=side?-b->hi[k]:b->lo[k];auto p=plane(c,e.limits.coordinate_bits);
            auto half_owner=lease(*b,e);call(e);N half(p,N::INCLUDED);(void)inspect(half,*b,e,false);
            auto next_owner=lease(*b,e);call(e);N next=current.intersection(half);(void)inspect(next,*b,e,false);
            current=std::move(next);owner=std::move(next_owner);
        }
        return finish(std::move(b),std::move(owner),std::move(current),e);
    });
}
BoundedSet bounded_nef_empty(const BoundedSet& a,BoundedNefExecution& e){
    return guarded(e,[&]{const auto& x=BoundedNefAccess::get(a);auto l=lease(*x.box,e);call(e);N n(N::EMPTY);return finish(x.box,std::move(l),std::move(n),e,false);});
}
BoundedSet bounded_nef_alias(const BoundedSet& a,BoundedNefExecution& e){return unary(a,e,[](const N& n){return N(n);});}
BoundedSet bounded_nef_clip(const BoundedSet& a,const Affine3Coefficients& c,BoundedHalfspace kind,BoundedNefExecution& e){
    return guarded(e,[&]{operand(a,e);const auto& x=BoundedNefAccess::get(a);Coeff q;const auto bits=std::min(x.box->limits.coordinate_bits,e.limits.coordinate_bits);
        for(int k=0;k<4;++k)q[k]=canonical(c[k],bits);
        if(q[0]==0&&q[1]==0&&q[2]==0){
            charge_comparison();const bool yes=kind==BoundedHalfspace::OpenNegative?q[3]<0:q[3]<=0;
            return yes?bounded_nef_alias(a,e):bounded_nef_empty(a,e);
        }
        auto p=plane(q,bits);
        // A single raw halfspace is local to this narrow clip. It is checked
        // for structure/scale, never certified finite or exposed to consumers.
        // The installed default Items do not instantiate CGAL's Plane overload.
        auto half_lease=lease(*x.box,e);call(e);
        N half(p,kind==BoundedHalfspace::OpenNegative?N::EXCLUDED:N::INCLUDED);
        (void)inspect(half,*x.box,e,false);
        auto l=lease(*x.box,e);call(e);N out=x.native.intersection(half);
        return finish(x.box,std::move(l),std::move(out),e);
    });
}
BoundedSet bounded_nef_union(const BoundedSet& a,const BoundedSet& b,BoundedNefExecution& e){return binary(a,b,e,[](const N& x,const N& y){return x.join(y);});}
BoundedSet bounded_nef_intersection(const BoundedSet& a,const BoundedSet& b,BoundedNefExecution& e){return binary(a,b,e,[](const N& x,const N& y){return x.intersection(y);});}
BoundedSet bounded_nef_difference(const BoundedSet& a,const BoundedSet& b,BoundedNefExecution& e){return binary(a,b,e,[](const N& x,const N& y){return x.difference(y);});}
BoundedSet bounded_nef_interior(const BoundedSet& a,BoundedNefExecution& e){return unary(a,e,[](const N& n){return n.interior();});}
BoundedSet bounded_nef_closure(const BoundedSet& a,BoundedNefExecution& e){return unary(a,e,[](const N& n){return n.closure();});}
BoundedPredicate bounded_nef_is_empty(const BoundedSet& a,BoundedNefExecution& e){return predicate(e,[&]{operand(a,e);return a.summary().empty;});}
BoundedPredicate bounded_nef_equal(const BoundedSet& a,const BoundedSet& b,BoundedNefExecution& e){
    return predicate(e,[&]{auto x=bounded_nef_difference(a,b,e);auto y=bounded_nef_difference(b,a,e);return x.summary().empty&&y.summary().empty;});
}
BoundedPredicate bounded_nef_exact_axis_incidence(const Affine3Coefficients& plane_coefficients,
    const BoundedExtendedPoint& point,BoundedNefExecution& e){
    return predicate(e,[&]{
        const auto bits=e.limits.coordinate_bits;
        auto integer=[&](const std::string& text){auto q=canonical(text,bits);if(q.denominator()!=1)fail("BOUNDED_NEF_NUMBER","extension coefficients must be bounded integers","bounded Nef exact incidence");return q.numerator();};
        std::array<Z,4> a;std::array<K::RT,4> p;charge_record(12);
        for(int i=0;i<4;++i){a[i]=integer(plane_coefficients[i]);p[i]=K::RT(integer(point[i][0]),integer(point[i][1]));}
        if((a[0]==0&&a[1]==0&&a[2]==0)||p[3].degree()!=0||p[3][0]==0)return false;
        K::Plane_3 f{K::RT(a[0]),K::RT(a[1]),K::RT(a[2]),K::RT(Z(0),a[3])};
        if(!scaffold_plane(f))fail("BOUNDED_NEF_AXIS","exact incidence probe requires one of the six scaled infibox planes","bounded Nef exact incidence");
        return exact_incidence(K::Point_3(p[0],p[1],p[2],p[3]),f,bits);
    });
}
BoundedLocation bounded_nef_locate(const BoundedSet& a,const std::array<std::string,3>& point,BoundedNefExecution& e){
    try{return guarded(e,[&]{
        charge_location();operand(a,e);const auto& x=BoundedNefAccess::get(a);const auto bits=std::min(x.box->limits.coordinate_bits,e.limits.coordinate_bits);
        std::array<Q,3> q;for(int i=0;i<3;++i)q[i]=point_coordinate(point[i],bits);
        for(int i=0;i<3;++i){charge_comparison();
            if(q[i]<x.box->lo[i]||q[i]>x.box->hi[i])return BoundedLocation{BoundedTruth::False,-1,{}};}
        Coeff c={q[0],q[1],q[2],Q(1)};Z denominator(1);
        for(const auto& v:q){Z gcd;charge_node();mpz_gcd(gcd.mpz(),denominator.mpz(),v.denominator().mpz());denominator=multiply(denominator/gcd,v.denominator(),bits);}
        std::array<K::RT,4> p;
        for(int i=0;i<4;++i)p[i]=K::RT(multiply(c[i].numerator(),denominator/c[i].denominator(),bits));
        call(e);auto object=x.native.locate(K::Point_3(p[0],p[1],p[2],p[3]));
        N::Vertex_const_handle v;N::Halfedge_const_handle h;N::Halffacet_const_handle f;N::Volume_const_handle volume;
        if(CGAL::assign(v,object))return BoundedLocation{v->mark()?BoundedTruth::True:BoundedTruth::False,0,{}};
        if(CGAL::assign(h,object))return BoundedLocation{h->mark()?BoundedTruth::True:BoundedTruth::False,1,{}};
        if(CGAL::assign(f,object))return BoundedLocation{f->mark()?BoundedTruth::True:BoundedTruth::False,2,{}};
        if(CGAL::assign(volume,object))return BoundedLocation{volume->mark()?BoundedTruth::True:BoundedTruth::False,3,{}};
        fail("BOUNDED_NEF_LOCATE","native locator returned an unclassified object","bounded Nef locate");
    });}catch(const Failure& x){return {BoundedTruth::Unresolved,-1,{*e.work.failure}};}
}
struct BoundedNefStructureData {
    std::shared_ptr<const BoundedNefData> original;
    std::vector<BoundedNefVertexRecord> vertices;
    std::vector<BoundedNefEdgeRecord> edges;
    std::vector<BoundedNefPatchRecord> patches;
    std::vector<BoundedNefVolumeRecord> volumes;
    std::vector<BoundedNefShellRecord> shells;
    std::array<std::map<const void*,std::size_t>,4> indices;
    BoundedNefExportStatistics statistics;
};
class BoundedNefStructureAccess {
public:
    static const BoundedNefStructureData& get(const BoundedNefStructureRef& x){return *x.data_;}
    static BoundedNefStructureRef save(std::shared_ptr<const BoundedNefStructureData> x){return BoundedNefStructureRef(std::move(x));}
};
const std::vector<BoundedNefVertexRecord>& BoundedNefStructureRef::vertices()const noexcept{return data_->vertices;}
const std::vector<BoundedNefEdgeRecord>& BoundedNefStructureRef::edges()const noexcept{return data_->edges;}
const std::vector<BoundedNefPatchRecord>& BoundedNefStructureRef::patches()const noexcept{return data_->patches;}
const std::vector<BoundedNefVolumeRecord>& BoundedNefStructureRef::volumes()const noexcept{return data_->volumes;}
const std::vector<BoundedNefShellRecord>& BoundedNefStructureRef::shells()const noexcept{return data_->shells;}
const BoundedNefExportStatistics& BoundedNefStructureRef::statistics()const noexcept{return data_->statistics;}
const BoundedNefSummary& BoundedNefStructureRef::original_summary()const noexcept{return data_->original->summary;}
std::weak_ptr<const void> BoundedNefStructureRef::lifetime()const noexcept{return data_;}
namespace {
struct ExportBudget {
    const BoundedNefExportLimits& limits;BoundedNefExportStatistics& used;
    void records(std::size_t n=1){
        charge_node();if(n>limits.records-used.records)fail("BOUNDED_EXPORT_RECORD_LIMIT","export records exhausted before allocation","bounded Nef export");
        charge_record(n);used.records+=n;
    }
    void characters(std::size_t n){
        charge_node();if(n>limits.coordinate_characters-used.coordinate_characters)fail("BOUNDED_EXPORT_TEXT_LIMIT","coordinate text exhausted before formatting","bounded Nef export");
        charge_record(n);used.coordinate_characters+=n;
    }
    std::string integer(const Z& z){
        // mpz_sizeinbase(10) is an upper bound, by at most one character.
        characters(mpz_sizeinbase(z.mpz(),10)+(z<0?1:0));std::ostringstream s;s<<z;return s.str();
    }
    std::string rational(const Q& q){
        auto a=integer(q.numerator());if(q.denominator()==1)return a;
        characters(1);auto d=integer(q.denominator());return a+"/"+d;
    }
    template<class T>void push(std::vector<T>& v,T value){records();v.push_back(std::move(value));}
};
using Ordinals=std::map<const void*,std::size_t>;
template<class H>std::size_t ordinal(const Ordinals& m,H h){
    charge_node();auto it=m.find(address(h));if(it==m.end())fail("BOUNDED_EXPORT_OWNER","native handle is outside its indexed owner","bounded Nef export");return it->second;
}
template<class It>Ordinals export_index(It first,It last,std::size_t count,ExportBudget& budget){
    budget.records(count);Ordinals m;std::size_t i=0;
    for(auto x=first;x!=last;++x){charge_node();if(i>=count||!m.emplace(address(x),i++).second)fail("BOUNDED_EXPORT_COUNT","native enumeration exceeds original certificate","bounded Nef export");}
    if(i!=count)fail("BOUNDED_EXPORT_COUNT","native enumeration differs from original certificate","bounded Nef export");
    return m;
}
void insert_ordinal(std::set<std::size_t>& values,std::size_t i,ExportBudget& b){
    charge_comparison();if(values.find(i)==values.end()){b.records();values.insert(i);}
}
std::vector<std::size_t> sorted_values(const std::set<std::size_t>& values,ExportBudget& b){
    b.records(values.size());return {values.begin(),values.end()};
}
void export_check(const BoundedNefData& d,BoundedNefExecution& e){
    if(d.summary.raw_entities>e.limits.raw_entities)fail("BOUNDED_NEF_RAW_LIMIT","original SNC exceeds tighter export raw limit","bounded Nef export");
    if(d.summary.maximum_coordinate_bits>e.limits.coordinate_bits)fail("BOUNDED_NEF_BITS","original SNC exceeds tighter export bit limit","bounded Nef export");
}
}
BoundedNefStructureRef bounded_nef_structure_with_work(const BoundedSet& set,const BoundedNefExportLimits& limits,BoundedNefExecution& e){
    return guarded(e,[&]{
        operand(set,e);const auto& original=BoundedNefAccess::get(set);export_check(original,e);
        if(!limits.records)fail("BOUNDED_EXPORT_RECORD_LIMIT","no record for the export owner","bounded Nef export");
        charge_record();auto d=std::make_shared<BoundedNefStructureData>();d->statistics.records=1;d->original=BoundedNefAccess::share(set);
        ExportBudget budget{limits,d->statistics};const N& n=original.native;const auto& s=original.summary;
        const auto all_v=export_index(n.vertices_begin(),n.vertices_end(),s.vertices,budget);
        const auto all_e=export_index(n.halfedges_begin(),n.halfedges_end(),s.halfedges,budget);
        const auto all_f=export_index(n.halffacets_begin(),n.halffacets_end(),s.halffacets,budget);
        d->indices[3]=export_index(n.volumes_begin(),n.volumes_end(),s.volumes,budget);
        const auto all_sf=export_index(n.sfaces_begin(),n.sfaces_end(),s.sfaces,budget);
        const auto all_se=export_index(n.shalfedges_begin(),n.shalfedges_end(),s.shalfedges,budget);
        const auto all_sl=export_index(n.shalfloops_begin(),n.shalfloops_end(),s.shalfloops,budget);
        auto vol=[&](auto h){return ordinal(d->indices[3],h);};
        for(auto v=n.vertices_begin();v!=n.vertices_end();++v){
            charge_node();if(!standard(v))continue;
            budget.records();d->indices[0].emplace(address(v),d->vertices.size());BoundedNefVertexRecord r;r.mark=v->mark();
            const auto& p=v->point();for(int k=0;k<3;++k){const auto& q=k==0?p.hx():k==1?p.hy():p.hz();r.point[k]=budget.rational(Q(q[0],p.hw()[0]));}
            std::set<std::size_t> incident;std::size_t steps=0;
            for(auto sf=v->sfaces_begin();sf!=v->sfaces_end();++sf){
                if(++steps>s.sfaces)fail("BOUNDED_EXPORT_CYCLE","vertex sphere-face range exceeded certificate","bounded Nef export");
                (void)ordinal(all_sf,sf);if(sf->center_vertex()!=v)fail("BOUNDED_EXPORT_OWNER","foreign vertex sphere face","bounded Nef export");insert_ordinal(incident,vol(sf->volume()),budget);
            }
            r.incident_volumes=sorted_values(incident,budget);budget.push(d->vertices,std::move(r));
        }
        for(auto h=n.halfedges_begin();h!=n.halfedges_end();++h){
            charge_node();if(!standard(h->source())||!standard(h->twin()->source()))continue;
            budget.records();d->indices[1].emplace(address(h),d->edges.size());budget.push(d->edges,BoundedNefEdgeRecord{});
        }
        for(auto f=n.halffacets_begin();f!=n.halffacets_end();++f){
            charge_node();if(!N::Infi_box::is_standard(f->plane()))continue;
            budget.records();d->indices[2].emplace(address(f),d->patches.size());budget.push(d->patches,BoundedNefPatchRecord{});
        }
        for(auto h=n.halfedges_begin();h!=n.halfedges_end();++h){
            charge_node();
            auto found=d->indices[1].find(address(h));if(found==d->indices[1].end())continue;
            auto& r=d->edges[found->second];r.mark=h->mark();r.isolated=h->is_isolated();r.source=ordinal(d->indices[0],h->source());r.target=ordinal(d->indices[0],h->twin()->source());r.twin=ordinal(d->indices[1],h->twin());
            std::set<std::size_t> incident;
            if(r.isolated){(void)ordinal(all_sf,h->incident_sface());insert_ordinal(incident,vol(h->incident_sface()->volume()),budget);}
            else {
                (void)ordinal(all_se,h->out_sedge());N::SHalfedge_around_svertex_const_circulator cur(h->out_sedge()),first(cur);std::size_t steps=0;
                do{
                    if(++steps>s.shalfedges)fail("BOUNDED_EXPORT_CYCLE","edge's own fan failed to close","bounded Nef export");
                    N::SHalfedge_const_handle a(cur);(void)ordinal(all_se,a);
                    if(a->source()!=h)fail("BOUNDED_EXPORT_OWNER","edge fan left its actual spherical vertex","bounded Nef export");
                    (void)ordinal(all_sf,a->incident_sface());insert_ordinal(incident,vol(a->incident_sface()->volume()),budget);++cur;
                }while(cur!=first);
            }
            r.incident_volumes=sorted_values(incident,budget);
        }
        for(std::size_t i=0;i<d->edges.size();++i){charge_node();const auto& a=d->edges[i];const auto& t=d->edges.at(a.twin);if(t.twin!=i||t.source!=a.target||t.target!=a.source||t.mark!=a.mark||t.incident_volumes!=a.incident_volumes)fail("BOUNDED_EXPORT_TWIN","edge twins or complete fans disagree","bounded Nef export");}
        for(auto f=n.halffacets_begin();f!=n.halffacets_end();++f){
            charge_node();
            auto found=d->indices[2].find(address(f));if(found==d->indices[2].end())continue;
            auto& r=d->patches[found->second];r.mark=f->mark();r.volume=vol(f->incident_volume());r.opposite_volume=vol(f->twin()->incident_volume());r.twin=ordinal(d->indices[2],f->twin());
            const auto& p=f->plane();r.plane={budget.integer(p.a()[0]),budget.integer(p.b()[0]),budget.integer(p.c()[0]),budget.integer(p.d()[0])};
            std::size_t cycles=0;
            for(auto c=f->facet_cycles_begin();c!=f->facet_cycles_end();++c){
                if(++cycles>s.cycles)fail("BOUNDED_EXPORT_CYCLE","facet cycles exceed certificate","bounded Nef export");
                BoundedNefCycleRecord cycle;
                if(c.is_shalfedge()){
                    N::SHalfedge_const_handle first(c),cur(first);std::size_t steps=0;
                    do{
                        if(++steps>s.shalfedges)fail("BOUNDED_EXPORT_CYCLE","facet polygon failed to close","bounded Nef export");
                        (void)ordinal(all_se,cur);if(cur->facet()!=f)fail("BOUNDED_EXPORT_OWNER","polygon occurrence has a foreign facet","bounded Nef export");
                        (void)ordinal(all_e,cur->source());
                        budget.push(cycle.edges,ordinal(d->indices[1],cur->source()->twin()));cur=cur->next();
                    }while(cur!=first);
                }else if(c.is_shalfloop()){
                    cycle.kind=BoundedNefCycleKind::IsolatedPoint;N::SHalfloop_const_handle l(c);(void)ordinal(all_sl,l);(void)ordinal(all_sf,l->incident_sface());cycle.isolated_vertex=ordinal(d->indices[0],l->incident_sface()->center_vertex());
                }else fail("BOUNDED_EXPORT_CYCLE","unknown facet cycle kind","bounded Nef export");
                if(cycle.kind==BoundedNefCycleKind::Polygon){
                    for(std::size_t i=0;i<cycle.edges.size();++i){
                        charge_comparison();const auto& a=d->edges[cycle.edges[i]];const auto& next=d->edges[cycle.edges[(i+1)%cycle.edges.size()]];
                        if(a.target!=next.source)fail("BOUNDED_EXPORT_CYCLE","ordered physical polygon does not form a closed directed walk","bounded Nef export");
                    }
                }
                budget.push(r.cycles,std::move(cycle));
            }
        }
        for(std::size_t i=0;i<d->patches.size();++i){charge_node();const auto& a=d->patches[i];const auto& t=d->patches.at(a.twin);if(t.twin!=i||t.volume!=a.opposite_volume||t.opposite_volume!=a.volume||t.mark!=a.mark)fail("BOUNDED_EXPORT_TWIN","patch twins disagree","bounded Nef export");}
        budget.records(s.volumes);d->volumes.resize(s.volumes);
        budget.records(s.sfaces+s.halffacets);std::vector<std::optional<std::size_t>> sf_shell(s.sfaces),f_shell(s.halffacets);
        for(auto volume=n.volumes_begin();volume!=n.volumes_end();++volume){
            const auto vi=vol(volume);d->volumes[vi].mark=volume->mark();std::size_t shell_count=0;
            for(auto entry=volume->shells_begin();entry!=volume->shells_end();++entry){
                if(++shell_count>s.shells)fail("BOUNDED_EXPORT_CYCLE","volume shells exceed certificate","bounded Nef export");
                const auto shell_index=d->shells.size();BoundedNefShellRecord shell;shell.volume=vi;
                std::vector<N::SFace_const_handle> sq;std::vector<N::Halffacet_const_handle> fq;std::set<std::size_t> vertices,edges,patches;
                auto enqueue_sf=[&](N::SFace_const_handle sf){
                    const auto i=ordinal(all_sf,sf);if(vol(sf->volume())!=vi)fail("BOUNDED_EXPORT_SHELL","shell crossed into another volume","bounded Nef export");
                    if(sf_shell[i]){if(*sf_shell[i]!=shell_index)fail("BOUNDED_EXPORT_SHELL","sphere face belongs to multiple shells","bounded Nef export");return;}
                    sf_shell[i]=shell_index;budget.push(sq,sf);budget.push(shell.sphere_faces,i);
                };
                auto enqueue_f=[&](N::Halffacet_const_handle f){
                    const auto i=ordinal(all_f,f);if(vol(f->incident_volume())!=vi)fail("BOUNDED_EXPORT_SHELL","shell patch has a foreign volume","bounded Nef export");
                    if(f_shell[i]){if(*f_shell[i]!=shell_index)fail("BOUNDED_EXPORT_SHELL","facet belongs to multiple shells","bounded Nef export");return;}
                    f_shell[i]=shell_index;budget.push(fq,f);
                    auto physical=d->indices[2].find(address(f));if(physical!=d->indices[2].end())insert_ordinal(patches,physical->second,budget);else shell.auxiliary=true;
                };
                N::SFace_const_handle seed(entry);enqueue_sf(seed);std::size_t si=0,fi=0;
                while(si<sq.size()||fi<fq.size()){
                    charge_node();
                    if(fi<fq.size()){
                        const auto f=fq[fi++];std::size_t cycles=0;
                        for(auto c=f->facet_cycles_begin();c!=f->facet_cycles_end();++c){
                            if(++cycles>s.cycles)fail("BOUNDED_EXPORT_CYCLE","shell facet cycle overflow","bounded Nef export");
                            if(c.is_shalfedge()){
                                N::SHalfedge_const_handle first(c),cur(first);std::size_t steps=0;
                                do{if(++steps>s.shalfedges)fail("BOUNDED_EXPORT_CYCLE","shell facet failed to close","bounded Nef export");(void)ordinal(all_se,cur);(void)ordinal(all_se,cur->twin());enqueue_sf(cur->twin()->incident_sface());cur=cur->next();}while(cur!=first);
                            }else if(c.is_shalfloop()){N::SHalfloop_const_handle l(c);(void)ordinal(all_sl,l);(void)ordinal(all_sl,l->twin());enqueue_sf(l->twin()->incident_sface());}
                            else fail("BOUNDED_EXPORT_CYCLE","unknown shell facet cycle","bounded Nef export");
                        }
                    }
                    if(si<sq.size()){
                        const auto sf=sq[si++];(void)ordinal(all_v,sf->center_vertex());auto v=d->indices[0].find(address(sf->center_vertex()));if(v!=d->indices[0].end())insert_ordinal(vertices,v->second,budget);else shell.auxiliary=true;
                        std::size_t cycles=0;
                        for(auto c=sf->sface_cycles_begin();c!=sf->sface_cycles_end();++c){
                            if(++cycles>s.cycles)fail("BOUNDED_EXPORT_CYCLE","shell sphere cycles overflow","bounded Nef export");
                            if(c.is_shalfedge()){
                                N::SHalfedge_const_handle first(c),cur(first);std::size_t steps=0;
                                do{
                                    if(++steps>s.shalfedges)fail("BOUNDED_EXPORT_CYCLE","shell sphere cycle failed to close","bounded Nef export");
                                    (void)ordinal(all_se,cur);(void)ordinal(all_se,cur->twin());
                                    (void)ordinal(all_e,cur->twin()->source());auto h=d->indices[1].find(address(cur->twin()->source()));if(h!=d->indices[1].end()){insert_ordinal(edges,h->second,budget);insert_ordinal(edges,d->edges[h->second].twin,budget);}
                                    enqueue_f(cur->twin()->facet());cur=cur->snext();
                                }while(cur!=first);
                            }else if(c.is_svertex()){
                                N::SVertex_const_handle h(c);(void)ordinal(all_e,h);(void)ordinal(all_e,h->twin());auto id=d->indices[1].find(address(h));if(id!=d->indices[1].end()){insert_ordinal(edges,id->second,budget);insert_ordinal(edges,d->edges[id->second].twin,budget);}enqueue_sf(h->twin()->incident_sface());
                            }else if(c.is_shalfloop()){N::SHalfloop_const_handle l(c);(void)ordinal(all_sl,l);(void)ordinal(all_sl,l->twin());enqueue_f(l->twin()->facet());}
                            else fail("BOUNDED_EXPORT_CYCLE","unknown sphere shell cycle","bounded Nef export");
                        }
                    }
                }
                shell.vertices=sorted_values(vertices,budget);shell.edges=sorted_values(edges,budget);shell.patches=sorted_values(patches,budget);
                budget.push(d->volumes[vi].shells,shell_index);budget.push(d->shells,std::move(shell));
            }
        }
        for(auto x:sf_shell){charge_node();if(!x)fail("BOUNDED_EXPORT_SHELL","sphere face is absent from full shell enumeration","bounded Nef export");}
        for(auto x:f_shell){charge_node();if(!x)fail("BOUNDED_EXPORT_SHELL","directed facet is absent from full shell enumeration","bounded Nef export");}
        if(d->shells.size()!=s.shells)fail("BOUNDED_EXPORT_COUNT","all-shell count differs from original certificate","bounded Nef export");
        return BoundedNefStructureAccess::save(std::move(d));
    });
}
BoundedPredicate bounded_nef_structure_matches(const BoundedNefStructureRef& structure,const BoundedSet& set,BoundedNefExecution& e){
    return predicate(e,[&]{operand(set,e);const auto& d=BoundedNefStructureAccess::get(structure);export_check(*d.original,e);return d.original==BoundedNefAccess::share(set);});
}
BoundedNefStructureLocation bounded_nef_structure_locate(const BoundedNefStructureRef& structure,const std::array<std::string,3>& point,BoundedNefExecution& e){
    try{return guarded(e,[&]{
        charge_location();const auto& d=BoundedNefStructureAccess::get(structure);const auto& x=*d.original;export_check(x,e);const auto bits=std::min(x.box->limits.coordinate_bits,e.limits.coordinate_bits);
        std::array<Q,3> q;for(int i=0;i<3;++i)q[i]=point_coordinate(point[i],bits);
        for(int i=0;i<3;++i){charge_comparison();if(q[i]<x.box->lo[i]||q[i]>x.box->hi[i]){BoundedNefStructureLocation out;out.member=BoundedTruth::False;out.outside_box=true;return out;}}
        Coeff c={q[0],q[1],q[2],Q(1)};Z denominator(1);
        for(const auto& v:q){Z gcd;charge_node();mpz_gcd(gcd.mpz(),denominator.mpz(),v.denominator().mpz());denominator=multiply(denominator/gcd,v.denominator(),bits);}
        std::array<K::RT,4> p;for(int i=0;i<4;++i)p[i]=K::RT(multiply(c[i].numerator(),denominator/c[i].denominator(),bits));
        call(e);auto object=x.native.locate(K::Point_3(p[0],p[1],p[2],p[3]));BoundedNefStructureLocation out;
        auto finish_location=[&](auto h,int dim){out.dimension=dim;out.ordinal=ordinal(d.indices[dim],h);out.member=h->mark()?BoundedTruth::True:BoundedTruth::False;};
        N::Vertex_const_handle v;N::Halfedge_const_handle h;N::Halffacet_const_handle f;N::Volume_const_handle volume;
        if(CGAL::assign(v,object)){finish_location(v,0);charge_record(d.vertices[*out.ordinal].incident_volumes.size());out.incident_volumes=d.vertices[*out.ordinal].incident_volumes;}
        else if(CGAL::assign(h,object)){finish_location(h,1);charge_record(d.edges[*out.ordinal].incident_volumes.size());out.incident_volumes=d.edges[*out.ordinal].incident_volumes;}
        else if(CGAL::assign(f,object)){finish_location(f,2);const auto& a=d.patches[*out.ordinal];charge_record(2);out.incident_volumes={a.volume,a.opposite_volume};}
        else if(CGAL::assign(volume,object)){finish_location(volume,3);charge_record();out.incident_volumes={*out.ordinal};}
        else fail("BOUNDED_NEF_LOCATE","native locator returned an unclassified object","bounded Nef structure locate");
        return out;
    });}catch(const Failure&){BoundedNefStructureLocation out;out.diagnostics={*e.work.failure};return out;}
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
