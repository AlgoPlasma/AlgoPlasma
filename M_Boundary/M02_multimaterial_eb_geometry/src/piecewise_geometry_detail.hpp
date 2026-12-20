// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/piecewise_geometry.hpp>
#include "piecewise_support_internal.hpp"
#include <string_view>
namespace algoplasma::geometry::implicit::detail {
std::string checked_key(const std::vector<std::string>&,std::size_t);
struct GeometryRawCycle {std::vector<std::size_t> uses;bool inner=false;};
struct GeometryPieceRecord {
    std::string key;std::vector<std::size_t> cells,facts;
    std::vector<PiecewiseProofDomain> domains;
    std::vector<GeometryRawCycle> cycles;std::vector<std::size_t> isolated;
    std::optional<PiecewisePlanarView> plane;
};
struct GeometryFaceRecord {
    std::string key;std::vector<std::size_t> cells,pieces,internal_features;
    std::vector<GeometryRawCycle> cycles;std::vector<std::size_t> isolated;
};
struct PiecewiseGeometryContext {
    // The context owns only value/ordinal tables and original C4. Facades own
    // child handles to this context; no table owns a facade back to itself.
    PiecewiseSupportRef support;CellKey cell;
    std::shared_ptr<const std::string> identity;
    std::shared_ptr<const std::string> definition_identity;
    std::vector<PiecewiseSourceFact> facts;
    std::vector<PiecewiseProofDomain> fact_domains;
    std::vector<PiecewiseFeatureRecord> features;
    std::vector<PiecewiseBoundaryOccurrence> occurrences;
    std::vector<GeometryPieceRecord> pieces;
    std::vector<GeometryFaceRecord> faces;
    std::vector<std::optional<std::size_t>> edge_features,vertex_features;
    std::vector<bool> suppressed_vertices;
    PiecewiseGeometryContext(PiecewiseSupportRef s,CellKey c,std::shared_ptr<const std::string> i,std::shared_ptr<const std::string> d)
        :support(std::move(s)),cell(std::move(c)),identity(std::move(i)),definition_identity(std::move(d)){}
};
struct PiecewisePieceData {
    std::shared_ptr<const PiecewiseGeometryContext> owner;std::size_t ordinal=0;
    std::vector<PiecewiseBoundaryCycle> cycles;
    std::vector<PiecewisePointOccurrence> isolated;
    std::vector<PieceSourceFactRef> facts;
    std::shared_ptr<const GeometryPieceRecord> selection{};
    const GeometryPieceRecord& record()const noexcept{return selection?*selection:owner->pieces[ordinal];}
};
struct PiecewiseFaceData {
    std::shared_ptr<const PiecewiseGeometryContext> owner;std::size_t ordinal=0;
    std::vector<PiecewiseFacePieceRef> pieces;
    std::vector<PiecewiseFeatureRef> internal;
    std::vector<PiecewiseBoundaryCycle> cycles;
    std::vector<PiecewisePointOccurrence> isolated;
    std::shared_ptr<const GeometryFaceRecord> selection{};
    const GeometryFaceRecord& record()const noexcept{return selection?*selection:owner->faces[ordinal];}
};
struct PiecewiseVolumeData {
    PiecewiseComponentSupportRef component;
    std::string key;CellKey cell;PiecewiseComponentAddress address;MaterialId material;
};
struct PiecewiseGeometryAccess {
    static PiecewiseFaceSupportRef face(std::shared_ptr<const PiecewiseFaceData> p){return PiecewiseFaceSupportRef(std::move(p));}
    static PiecewiseFacePieceRef piece(std::shared_ptr<const PiecewisePieceData> p){return PiecewiseFacePieceRef(std::move(p));}
    static PieceSourceFactRef fact(std::shared_ptr<const PiecewiseGeometryContext> p,std::size_t i){return PieceSourceFactRef(std::move(p),i);}
    static PiecewiseFeatureRef feature(std::shared_ptr<const PiecewiseGeometryContext> p,std::size_t i){return PiecewiseFeatureRef(std::move(p),i);}
    static PiecewiseBoundaryOccurrenceRef occurrence(std::shared_ptr<const PiecewiseGeometryContext> p,std::size_t i){return PiecewiseBoundaryOccurrenceRef(std::move(p),i);}
    static PiecewiseVolumeSupportRef volume(std::shared_ptr<const PiecewiseVolumeData> p){return PiecewiseVolumeSupportRef(std::move(p));}
    static const PiecewiseFaceData& get(const PiecewiseFaceSupportRef& r){return *r.data_;}
    static const PiecewisePieceData& get(const PiecewiseFacePieceRef& r){return *r.data_;}
    static const PiecewiseVolumeData& get(const PiecewiseVolumeSupportRef& r){return *r.data_;}
    static const PiecewiseGeometryContext& get(const PiecewiseFeatureRef& r){return *r.owner_;}
    static std::shared_ptr<const PiecewiseGeometryContext> owner(const PiecewiseFeatureRef& r){return r.owner_;}
    static std::shared_ptr<const PiecewiseGeometryContext> owner(const PieceSourceFactRef& r){return r.owner_;}
    static std::shared_ptr<const PiecewiseGeometryContext> owner(const PiecewiseBoundaryOccurrenceRef& r){return r.owner_;}
};
namespace geometry_internal {
using Q=SupportQ;using P3=SupportPoint3;
struct Work:support_internal::Work {
    Work(AnalysisWork& a,const PiecewiseSupportLimits& l,PiecewiseSupportStatistics& s,PiecewiseSupportProgress& p)
        :support_internal::Work{a,l,s,p}{}
    std::string text(const Q& q){auto s=support_internal::Work::text(q);if(s.size()>2&&s.compare(s.size()-2,2,"/1")==0)s.resize(s.size()-2);return s;}
    std::array<std::string,3> codec(const P3& p){return {text(p[0]),text(p[1]),text(p[2])};}
    Q derived(const std::string& s){
        // Only immutable cached/emitted canonical values enter here. Caller
        // decimal, ExactPhysicalPoint and parameter inputs keep the input gate.
        node();const auto slash=s.find('/');const auto maximum=limits.derived_bits/3+2;
        auto integer=[&](std::size_t a,std::size_t b,bool numerator){if(numerator&&a<b&&s[a]=='-')++a;if(a==b||b-a>maximum)return false;for(;a<b;++a){node();if(s[a]<'0'||s[a]>'9')return false;}return true;};
        support_internal::require(s.size()<=2*maximum+3&&integer(0,slash==std::string::npos?s.size():slash,true)&&(slash==std::string::npos||(s.find('/',slash+1)==std::string::npos&&integer(slash+1,s.size(),false))),"GEOMETRY_DERIVED_CODEC","bounded internally emitted canonical rational required");
        record();Q q;support_internal::require(mpq_set_str(q.mpq(),s.c_str(),10)==0&&mpz_sgn(mpq_denref(q.mpq()))>0,"GEOMETRY_DERIVED_CODEC","invalid internally emitted rational");mpq_canonicalize(q.mpq());number(q);return q;
    }
};
struct Ledger {
    PiecewiseSupportLimits limits;PiecewiseSupportStatistics stats;PiecewiseSupportProgress progress;
    Work w;
    explicit Ledger(AnalysisWork& a):w{a,limits,stats,progress}{}
};
std::string owned_key(std::initializer_list<std::string_view>,std::size_t maximum,Work&);
bool stopped(AnalysisWork&);
ExactPhysicalPoint point(const P3&,Work&);
P3 parse_point(const PhysicalPoint&,Work&);
P3 parse_point(const ExactPhysicalPoint&,Work&);
P3 parse_physical_coordinates(const ExactPhysicalPoint&,Work&);
P3 derived_point(const ExactPhysicalPoint&,Work&);
Q decimal_number(const std::string&,Work&);
std::string point_key(const P3&,Work&);
std::string edge_key(const P3&,const P3&,Work&);
bool on_segment(const P3&,const P3&,const P3&,Work&,bool* endpoint=nullptr);
PiecewiseProofDomain proof_domain(const PiecewiseSupportRef&,std::size_t,Work&);
PiecewiseRuleSupportFact rule_support_fact(const LocalRuleSupportRef&,std::size_t,Work&);
void import_facts(PiecewiseGeometryContext&,Work&);
PiecewiseFaceSupportRef freeze_face(std::shared_ptr<const PiecewiseGeometryContext>,std::size_t,Work&);
/// Select a connected coplanar set of complete original box chart cells.
PiecewiseFaceSupportRef restrict_box_face(const PiecewiseFaceSupportRef&,const std::vector<std::size_t>&,
    std::size_t maximum_key,Work&);
Result<PiecewiseFaceQuery> face_query_with_work(const PiecewiseFaceSupportRef&,const P3&,AnalysisWork&);
Result<PiecewiseVolumeQuery> volume_query_with_work(const PiecewiseVolumeSupportRef&,const P3&,AnalysisWork&);
Result<PiecewiseFeatureQuery> feature_query_with_work(const PiecewiseFeatureRef&,const P3&,AnalysisWork&);
Result<OriginalNormalQuery> original_normals_with_work(const PiecewiseFaceSupportRef&,const P3&,const NormalQueryRequest&,AnalysisWork&);
void validate_normal_request(const NormalQueryRequest&,Work&);
CertifiedNormal normalize(const P3&,const NormalQueryRequest&,Work&);
} // namespace geometry_internal
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
