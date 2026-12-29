// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "piecewise_support_detail.hpp"
#include "shared_analysis_budget.hpp"
#include <CGAL/Cartesian.h>
#include <CGAL/Arrangement_2.h>
#include <CGAL/Arr_segment_traits_2.h>
#include <CGAL/Arr_naive_point_location.h>
#include <algorithm>
#include <limits>
#include <map>
#include <set>
#include <sstream>

namespace algoplasma::geometry::implicit::detail::support_internal {
using Q=SupportQ;using P2=SupportPoint2;using P3=SupportPoint3;using A3=SupportAffine3;
using Kernel=CGAL::Cartesian<Q>;using Traits=CGAL::Arr_segment_traits_2<Kernel>;using Arr=CGAL::Arrangement_2<Traits>;
using Index=std::map<const void*,std::size_t>;
struct InputError {Diagnostic diagnostic;};
[[noreturn]] inline void reject(const char* code,const char* message){throw InputError{{code,message,"piecewise support"}};}
inline void require(bool b,const char* code,const char* message){if(!b)fail(code,message,"piecewise support");}
bool stopped(AnalysisWork&);
void latch(AnalysisWork&,const Diagnostic&);
struct Work {
    AnalysisWork& work;const PiecewiseSupportLimits& limits;
    PiecewiseSupportStatistics& stats;PiecewiseSupportProgress& progress;
    void node(){charge_node();}
    void comparison(){charge_comparison();}
    std::size_t product(std::size_t a,std::size_t b){node();if(a&&b>std::numeric_limits<std::size_t>::max()/a)fail("SUPPORT_SIZE","size product overflow","piecewise support");return a*b;}
    std::size_t sum(std::size_t a,std::size_t b){node();if(b>std::numeric_limits<std::size_t>::max()-a)fail("SUPPORT_SIZE","size sum overflow","piecewise support");return a+b;}
    void record(std::size_t n=1){node();require(n<=limits.proof_records-stats.proof_records,"SUPPORT_RECORD_LIMIT","record limit before allocation");charge_record(n);stats.proof_records+=n;}
    void reserve_dcel(std::size_t n){node();require(n<=limits.dcel_records-stats.dcel_reserved,"SUPPORT_DCEL_LIMIT","DCEL reservation before opaque call");record(n);stats.dcel_reserved+=n;}
    void opaque(){node();require(stats.arrangement_calls<limits.arrangement_calls,"SUPPORT_CALL_LIMIT","arrangement call limit before entry");++stats.arrangement_calls;}
    void location(bool native=true){node();if(native)require(stats.native_locations<limits.native_locations,"SUPPORT_LOCATION_LIMIT","native location limit before entry");charge_location();if(native)++stats.native_locations;else ++stats.point_locations;}
    // Inspect GMP limbs through const borrowed views: numerator()/denominator()
    // would first allocate/copy Gmpz, before a hostile typed value's size gate.
    static std::size_t numerator_bits(const Q& q){return mpz_sizeinbase(mpq_numref(q.mpq()),2);}
    static std::size_t denominator_bits(const Q& q){return mpz_sizeinbase(mpq_denref(q.mpq()),2);}
    static std::size_t number_bits(const Q& q){return std::max(numerator_bits(q),denominator_bits(q));}
    void number(const Q& q,bool input=false){node();auto b=number_bits(q);require(b<=(input?limits.input_bits:limits.derived_bits),"SUPPORT_BITS","exact number exceeds bit limit");auto& s=input?stats.input_bits:stats.maximum_derived_bits;s=std::max(s,b);}
    Q parse(const std::string& s){
        node();const auto slash=s.find('/');
        auto integer=[&](std::size_t a,std::size_t b){if(a<b&&(s[a]=='-'||s[a]=='+'))++a;if(a==b||b-a>limits.input_bits/3+2)return false;for(;a<b;++a){node();if(s[a]<'0'||s[a]>'9')return false;}return true;};
        require(s.size()<=2*(limits.input_bits/3+2)+3&&integer(0,slash==std::string::npos?s.size():slash)&&(slash==std::string::npos||(s.find('/',slash+1)==std::string::npos&&integer(slash+1,s.size()))),"SUPPORT_NUMBER","bounded canonical rational required");
        record();Q q;require(mpq_set_str(q.mpq(),s.c_str(),10)==0&&mpz_sgn(mpq_denref(q.mpq()))!=0,"SUPPORT_NUMBER","invalid rational or zero denominator");mpq_canonicalize(q.mpq());number(q,true);return q;
    }
    Q add(const Q& a,const Q& b){node();require(std::max(numerator_bits(a)+denominator_bits(b),numerator_bits(b)+denominator_bits(a))+1<=limits.derived_bits&&denominator_bits(a)+denominator_bits(b)<=limits.derived_bits,"SUPPORT_BITS","sum forecast before arithmetic");Q r=a+b;number(r);return r;}
    Q mul(const Q& a,const Q& b){node();require(numerator_bits(a)+numerator_bits(b)<=limits.derived_bits&&denominator_bits(a)+denominator_bits(b)<=limits.derived_bits,"SUPPORT_BITS","product forecast before arithmetic");Q r=a*b;number(r);return r;}
    Q div(const Q& a,const Q& b){node();require(b!=0,"SUPPORT_DIVISOR","zero exact divisor");require(numerator_bits(a)+denominator_bits(b)<=limits.derived_bits&&denominator_bits(a)+numerator_bits(b)<=limits.derived_bits,"SUPPORT_BITS","quotient forecast before arithmetic");Q r=a/b;number(r);return r;}
    std::string text(const Q& q){number(q);auto bound=2*(number_bits(q)/3+2)+4;record(product(2,bound));std::ostringstream s;s.imbue(std::locale::classic());s<<q;auto r=s.str();require(r.size()<=bound,"SUPPORT_CODEC","canonical rational exceeds proved character bound");return r;}
    std::array<std::string,3> codec(const P3& p){return {text(p[0]),text(p[1]),text(p[2])};}
};
template<class H>const void* address(H h){return &*h;}
template<class H>std::size_t index(const Index& m,H h,Work& w){w.node();w.comparison();auto p=m.find(address(h));require(p!=m.end(),"SUPPORT_DCEL_OWNER","DCEL handle outside actual chart owner");return p->second;}
struct RuntimeChart {
    std::unique_ptr<Arr> arrangement=std::make_unique<Arr>();
    std::vector<std::size_t> origins;
    Index vertices,halfedges,faces;
    std::vector<Arr::Face_const_handle> face_handles;
    std::size_t segment_count=0,point_count=0,dcel_reserved=0;
};
struct Geometry {
    P3 lower,upper;
    std::size_t coordinate_bits=0;
    std::vector<BoundedNefStructureRef> native;
    std::vector<NativePatchUse> uses;
    std::vector<NativeOccurrence> occurrences;
    std::vector<OccurrenceCoverage> coverage;
    std::vector<SplitOrigin> origins;
    std::vector<SupportEventRecord> events;
    std::vector<PlaneRecord> planes;
    std::vector<ChartRecord> charts;
    std::vector<RuntimeChart> runtime;
};
P3 add3(const P3&,const P3&,Work&);
P3 subtract3(const P3&,const P3&,Work&);
P3 scale3(const P3&,const Q&,Work&);
Q equation(const A3&,const P3&,Work&);
P2 project(const PlaneRecord&,const P3&,Work&);
P3 lift(const PlaneRecord&,const P2&,Work&);
std::size_t add_plane(Geometry&,const A3&,Work&);
Q parameter(const P2&,const P2&,const P2&,Work&);
bool outside_box(const Geometry&,const P3&,Work&);
SupportAtlasHit locate(const Geometry&,std::size_t,const P3&,Work&);
P3 face_seed(const Geometry&,std::size_t,std::size_t,Work&);
void build_geometry(Geometry&,Work&);
PatchMembership native_membership(const Geometry&,const P3&,Work&);
std::vector<ComponentAddress> closure_components(const std::vector<PiecewiseComponentsRef>&,const P3&,Work&);
TwoSidedCertificate side_certificate(const PiecewiseSupportData&,std::size_t,const P3&,const PatchMembership&,Work&);
bool physical(const SurfaceCellRecord&);
bool same_component(const ComponentAddress&,const ComponentAddress&);
}

namespace algoplasma::geometry::implicit::detail {
struct PiecewiseSupportData {
    PiecewiseMaterialRef material;
    PiecewiseSupportLimits limits;
    std::vector<PiecewiseComponentsRef> components;
    support_internal::Geometry geometry;
    std::vector<SourceAddress> sources;
    std::vector<RootGuardOccurrence> breaks;
    std::vector<SurfaceCellRecord> cells;
    std::vector<AffineRestrictionProof> restrictions;
    std::vector<SourceFaceEvidence> evidence;
    std::vector<SupportSourceSamples> samples;
    std::vector<SupportEdgeRecord> edges;
    std::vector<SupportVertexRecord> vertices;
    PiecewiseSupportStatistics statistics;
    explicit PiecewiseSupportData(const PiecewiseMaterialRef& r):material(r){}
};
struct PiecewiseSupportAccess {
    static const PiecewiseSupportData& get(const PiecewiseSupportRef& r){return *r.data_;}
};
namespace support_internal {
void collect_sources(PiecewiseSupportData&,Work&);
void label_geometry(PiecewiseSupportData&,Work&);
void prove_sources(PiecewiseSupportData&,Work&);
void link_features(PiecewiseSupportData&,Work&);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
