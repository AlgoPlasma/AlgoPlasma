// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_preparation_detail.hpp"
#include <algoplasma/geometry/boundary_complex.hpp>
#include <map>
#include <set>
namespace algoplasma::geometry::implicit::detail {
struct RootKey {
    ScalarAnalysisRef analysis;
    std::size_t ordinal;
    bool operator<(const RootKey&) const;
};
struct RootWorkState {
    std::size_t evaluations=0,refinements=0;
    std::optional<RootLocation> location;
};
struct FactorEvidence {
    ProductPartition owner;
    std::size_t plane=0,analysis=0;
    int axis=0;
    TraceKey trace;
    std::size_t fiber_analysis=0;
    ScalarAnalysisRef fiber;
    std::string plane_key;
};
struct ComparisonGeometry {
    std::shared_ptr<const std::string> definition;
    std::string geometry_version;
    std::map<std::string,ScalarAnalysisRef> analyses;
    std::map<std::string,std::vector<FactorEvidence>> factors;
    std::map<std::string,CanonicalEdgeAnalysis> edges;
};
class RefinementExecution;
struct PlannedComplexInput;
struct PlannedChartQuery;
struct PlannedRelations;
struct ComplexInput {
    BoundaryComplexRequest request;
    BoundaryPreparation preparation;
    ComparisonGeometry comparisons;
    std::shared_ptr<const PlannedComplexInput> planned=nullptr;
};
class RootEquivalence {
public:
    RootEquivalence(const ComparisonGeometry&,AnalysisWork&,std::size_t maximum_proofs,std::size_t* shared_proofs=nullptr);
    RootOrder compare(const BoundaryCoordinate&,const BoundaryCoordinate&,CoordinateProof* =nullptr);
    std::optional<RootLocation> locate(const ScalarRootRef&,const std::string&);
    const std::vector<ZeroSetCertificate>& certificates() const{return certificates_;}
private:
    const ComparisonGeometry& geometry_;
    AnalysisWork& work_;
    std::size_t maximum_proofs_;
    std::size_t* shared_proofs_;
    std::map<RootKey,RootWorkState> states_;
    std::vector<ZeroSetCertificate> certificates_;
    std::map<std::pair<std::string,std::string>,std::size_t> certificate_cache_;
    RootWorkState& state(const ScalarRootRef&);
    std::optional<std::size_t> equivalent(const ScalarAnalysisRef&,const ScalarAnalysisRef&);
};
ComparisonGeometry comparison_geometry(const BoundaryPreparation&,AnalysisWork&);
ScalarRootRef actual_root(const ScalarAnalysisRef&,std::size_t);
std::string coordinate_key(const BoundaryCoordinate&);
std::string carrier_key(const BoundaryCarrier&);
std::string point_origin_key(const BoundaryPointRef&);
std::string atom_origin_key(const BoundaryAtomRef&);
std::string checked_key(const std::vector<std::string>&,std::size_t maximum=65536);
void charge_zero_set_copy(const ZeroSetCertificate&);
void charge_match_copy(const SupportMatchCertificate&);
void charge_equality_copy(const EventEquality&);

struct ComplexVertexData {
    std::shared_ptr<const ComplexInput> input;
    BoundaryVertexId id;
    std::string key;
    BoundaryCarrier carrier;
    std::array<BoundaryCoordinate,3> coordinates;
    std::vector<BoundaryPointRef> origins;
    std::vector<EventEquality> equalities;
};
enum class CurveQueryKind { GridEdge, Ordinary, Product, Affine, Algebraic };
struct EndpointOrdinaryEvidence;
struct CurveQuerySource {
    CurveQueryKind kind=CurveQueryKind::GridEdge;
    std::optional<CanonicalEdgeAnalysis> edge;
    std::optional<FaceAnalysis> face;
    std::optional<CurveSupport> ordinary;
    std::optional<ScalarRootRef> constant_root;
    std::optional<BoundaryCoordinate> constant_coordinate;
    std::optional<AffineCoefficients> affine;
    FaceChart chart;
    int constant_axis=-1;
    std::shared_ptr<const PlannedChartQuery> algebraic;
    /// Immutable original-source proofs, retained even by a standalone chart.
    /// The chain owns no public curve/chart, builder or mutable work ledger.
    std::shared_ptr<const EndpointOrdinaryEvidence> endpoint_evidence;
};
struct ComplexChartData {
    std::shared_ptr<const ComplexInput> input;
    int axis;
    std::array<BoundaryCoordinate,2> domain;
    std::array<CurvePointGeometry,2> endpoints;
    int direction=1;
    std::vector<CurveBackingPiece> backing;
    CurveQuerySource query;
};
struct ComplexCurveData {
    std::shared_ptr<const ComplexInput> input;
    BoundaryCurveId id;
    std::string key,branch;
    BoundaryCarrier carrier;
    CurveTopology topology=CurveTopology::Open;
    std::vector<CurveChartRef> charts;
    std::optional<std::array<CurveEndOccurrence,2>> ends;
};
struct ComplexRestrictionData {
    BoundaryRestrictionId id;
    BoundaryAtomRef atom;
    BoundaryCurveRef curve;
    std::size_t chart_index;
    CurveChartRef chart;
    std::array<BoundaryCoordinate,2> canonical,original;
    std::array<CurvePointGeometry,2> endpoints;
    int direction=1;
    std::optional<SupportMatchCertificate> correspondence;
};
struct ComplexData {
    std::shared_ptr<const ComplexInput> input;
    std::vector<BoundaryVertexRef> vertices;
    std::vector<BoundaryCurveRef> curves;
    std::vector<FaceBoundaryUse> uses;
    std::vector<FacePointUse> point_uses;
    std::vector<BoundaryCoverage> coverage;
    std::vector<ZeroSetCertificate> zero_sets;
    std::string signature;
    AnalysisConsumption used;
    std::shared_ptr<PlannedRelations> planned_relations;
};
struct ComplexAccess {
    static BoundaryVertexRef vertex(std::shared_ptr<const ComplexVertexData> p){return BoundaryVertexRef(std::move(p));}
    static const ComplexVertexData& get(const BoundaryVertexRef& p){return *p.data_;}
    static CurveChartRef chart(std::shared_ptr<const ComplexChartData> p){return CurveChartRef(std::move(p));}
    static const ComplexChartData& get(const CurveChartRef& p){return *p.data_;}
    static BoundaryCurveRef curve(std::shared_ptr<const ComplexCurveData> p){return BoundaryCurveRef(std::move(p));}
    static const ComplexCurveData& get(const BoundaryCurveRef& p){return *p.data_;}
    static BoundaryRestriction restriction(std::shared_ptr<const ComplexRestrictionData> p){return BoundaryRestriction(std::move(p));}
    static const ComplexRestrictionData& get(const BoundaryRestriction& p){return *p.data_;}
    static BoundaryComplex complex(std::shared_ptr<const ComplexData> p){return BoundaryComplex(std::move(p));}
    static const ComplexData& get(const BoundaryComplex& p){return *p.data_;}
};
struct PointClass {
    std::string key;
    BoundaryCarrier carrier;
    std::array<BoundaryCoordinate,3> coordinates;
    std::vector<BoundaryPointRef> origins;
    std::vector<EventEquality> equalities;
    bool mandatory=false;
    std::optional<BoundaryVertexRef> vertex;
};
struct AtomMatch {
    BoundaryAtomRef atom;
    std::array<std::size_t,2> nodes;
    std::array<BoundaryCoordinate,2> domain;
    int direction=1;
    std::optional<SupportMatchCertificate> certificate;
};
struct ArcClass {
    std::string key;
    BoundaryCarrier carrier;
    int axis;
    CurveQuerySource query;
    std::array<BoundaryCoordinate,2> full_domain;
    std::vector<AtomMatch> atoms;
    std::vector<std::size_t> nodes;
};
struct MicroSegment {
    std::size_t arc,lower,upper;
    std::vector<std::size_t> matches;
    std::multiset<std::size_t> faces;
};
struct PublishedSpan {
    std::size_t arc,lower,upper;
    BoundaryCurveRef curve;
};
struct HandoffBuildContext;
struct ComplexBuilder {
    ComplexData& out;
    AnalysisWork& work;
    std::size_t candidates=0,proofs=0,charts=0;
    RootEquivalence roots;
    BoundaryComplexFailure location;
    HandoffBuildContext* handoff=nullptr;
    RefinementExecution* planned_execution=nullptr; ///< Build-local, never stored in owning results.
    std::vector<PointClass> points;
    std::vector<std::size_t> point_map;
    std::vector<ArcClass> arcs;
    std::vector<MicroSegment> micro;
    std::vector<PublishedSpan> published;
    explicit ComplexBuilder(ComplexData&,AnalysisWork&);
    const BoundaryComplexRequest& request() const{return out.input->request;}
    const BoundaryPreparation& preparation() const{return out.input->preparation;}
    void candidate();
    int order(const BoundaryCoordinate&,const BoundaryCoordinate&);
    void require(bool,const char*,const char*);
};
bool legacy_atom(const ComplexBuilder&,std::size_t);
bool legacy_point(const ComplexBuilder&,std::size_t);
void register_point_classes(ComplexBuilder&);
void match_original_atoms(ComplexBuilder&);
void refine_boundaries(ComplexBuilder&);
void build_coverage(ComplexBuilder&);
void validate_complex(ComplexBuilder&);
void serialize_complex(ComplexBuilder&);
Result<BoundaryComplexOutcome> complex_with_work(const CheckedDefinition&,BoundaryComplexRequest,AnalysisWork&,
    const CartesianLeafSourceRef* =nullptr,SingleSourceMaterialQuota* =nullptr,const ActiveCartesianCells* =nullptr);
Result<BoundaryPosition> point_position_with_work(const std::array<BoundaryCoordinate,3>&,
    RootEquivalence&,const std::string&,AnalysisWork&);
Result<CurveChartLocation> chart_query_with_work(const CurveChartRef&,const std::string&,const std::string&,RootEquivalence&,AnalysisWork&);
Result<CurveChartLocation> chart_end_with_work(const CurveChartRef&,ChartEnd,const std::string&,RootEquivalence&,AnalysisWork&);
Result<BoundaryCurveLocation> curve_chart_with_work(const BoundaryCurveRef&,std::size_t,const std::string*,ChartEnd,const std::string&,RootEquivalence&,AnalysisWork&);
Result<BoundaryCurveLocation> curve_query_with_work(const BoundaryCurveRef&,const std::string&,
    const std::string&,RootEquivalence&,AnalysisWork&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
