// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "mother_geometry_fwd.hpp"
#include "ordered_root_support_detail.hpp"
#include "boundary_handoff_product.hpp"
#include "ordered_root_relation.hpp"
namespace algoplasma::geometry::implicit::detail {
// All indices below are local geometric addresses, never Implicit*Id values.
// This owner deliberately contains no Snapshot, SubblockRef, Builder or Work.
struct MotherLeafGeometry {
    CellKey cell;
    CellPartition partition;
    std::vector<std::size_t> region_volume;
};
struct MotherVolumeGeometry {
    std::string key;
    std::vector<VolumeSupport> pieces;
    std::vector<std::size_t> leaves;
};
struct MotherPositiveChart {
    CurveChartRef chart;
    CoordinateProof lower_to_upper;
};
struct MotherSeamCertificate {
    std::size_t first=0,second=0,curve=0;
    std::array<std::vector<BoundaryUseId>,2> occurrences;
    std::vector<MotherPositiveChart> positive_charts;
    std::vector<BoundaryRestriction> restrictions;
    std::array<std::vector<std::size_t>,2> planned_uses;
    // These actual owners carry closed-domain C1/strict-gradient evidence.
    std::vector<CellPartition> regular_owners;
};
enum class MotherRankMethod {StrictFreeDerivative,QuadraticCriticalLocus,IndependentPlanes,RestrictedIntervalCover};
struct MotherRankLeaf {
    std::size_t owner;
    std::array<std::string,3> lower,upper;
    std::optional<int> derivative_axis; // Absent when the original value excludes zero.
    Bounds strict_bound;
};
struct MotherRankCertificate {
    std::vector<int> fixed_axes;
    std::vector<std::string> fixed_values;
    MotherRankMethod method=MotherRankMethod::StrictFreeDerivative;
    RootRelationPolynomial original_numerator;
    std::vector<std::vector<std::string>> reduced_system;
    std::optional<std::string> critical_value;
    std::vector<CellPartition> original_owners;
    std::vector<MotherRankLeaf> restricted_cover;
};
struct MotherCurveSpan {std::size_t source_curve=0;int direction=1;};
struct MotherFeatureGeometry {
    OrderedFeature finite;
    std::optional<BoundaryVertexRef> point;
    std::vector<MotherCurveSpan> spans;
    bool closed=false,published=false;
    // Actual source point IDs; empty for Closed, ordered occurrences for Open.
    std::vector<std::size_t> source_ends;
};
struct MotherBoundaryOccurrence {
    std::size_t face=0,feature=0;
    int parameter_direction=1;
    std::array<std::size_t,2> endpoints{}; // Complete-curve canonical ends, in this use's traversal order.
    std::vector<BoundaryUseId> source_uses;
    std::vector<BoundaryRestriction> restrictions;
    std::vector<FiniteBoundaryOccurrenceRef> original;
};
struct MotherFaceGeometry {
    OrderedFace finite;
    std::vector<std::size_t> children;
    // A geometric root plane, independent of Exterior/BC/neighbor policy.
    std::optional<std::size_t> root_plane;
    bool source_zero=false;
    std::vector<std::size_t> internal={};
};
struct MotherContinuationCertificate {
    std::size_t point=0;
    std::array<std::size_t,2> curves{};
    int parameter_axis=-1;
    std::array<int,2> half_sides{};
    std::vector<std::pair<std::size_t,int>> labelled_face_star;
    std::vector<FacePointUse> source_sectors;
    MotherRankCertificate rank;
};
struct AdaptiveMotherGeometry;
struct SignedFactorPlane;
struct RimSignProof;
struct SeparableSectionProof;
struct SectionSweepGeometry;
struct CoupledFiberGeometry;
struct RimVolumeSection {
    std::size_t body=0,face=0;
    bool lower_slab=false;
};
struct MotherFeatureTransport {
    MotherFeatureAddress target;
    int direction=1;
};
struct MotherGeometryContext {
    MotherGeometryContext(CheckedDefinition d,BoundaryComplex c,FragmentCellScope r,ExactGridDescriptor grid_)
        :definition(std::move(d)),source(std::move(c)),root(std::move(r)),grid(std::move(grid_)){}
    MotherGeometryContext(CheckedDefinition d,FragmentCellScope r,ExactGridDescriptor grid_,std::shared_ptr<const AdaptiveMotherGeometry> a)
        :definition(std::move(d)),root(std::move(r)),grid(std::move(grid_)),adaptive(std::move(a)){}
    CheckedDefinition definition;
    std::optional<BoundaryComplex> source; // Tensor original, present only in that route.
    FragmentCellScope root;
    ExactGridDescriptor grid;
    std::shared_ptr<const AdaptiveMotherGeometry> adaptive;
    std::shared_ptr<const struct AdaptiveBankIndex> bank_index{};
    std::shared_ptr<const SignedFactorPlane> signed_factor;
    std::shared_ptr<const RimSignProof> curved_rim;
    std::shared_ptr<const SeparableSectionProof> strict_section;
    std::shared_ptr<const SectionSweepGeometry> section_sweep;
    std::shared_ptr<const CoupledFiberGeometry> coupled_fiber;
    std::vector<RimVolumeSection> rim_volume_sections;
    bool private_carrier()const noexcept{return signed_factor||curved_rim||strict_section||section_sweep||coupled_fiber;}
    std::shared_ptr<const std::string> identity,definition_identity;
    std::vector<MotherLeafGeometry> leaves;
    std::vector<MotherVolumeGeometry> volumes;
    std::vector<GeometricFaceRef> source_faces;
    std::vector<std::optional<std::size_t>> face_parent;
    std::vector<MotherFaceGeometry> faces;
    std::vector<MotherFeatureGeometry> features;
    std::vector<MotherBoundaryOccurrence> occurrences;
    std::vector<MotherSeamCertificate> seams;
    std::vector<MotherContinuationCertificate> continuations;
    std::vector<MotherRankCertificate> ranks;
    std::vector<std::optional<std::size_t>> curve_parent,point_parent;
    std::vector<std::vector<std::size_t>> curve_faces;
    std::vector<std::vector<BoundaryUseId>> curve_uses;
    std::vector<std::optional<std::size_t>> source_use_occurrence,source_point_occurrence;
    std::vector<std::optional<std::size_t>> source_use_face;
    std::vector<bool> source_use_visible;
    std::vector<std::size_t> source_curve_feature,source_point_feature;
    // Only the nonauthoritative two-cell shell refers to the shared feature owner.
    // Original finite occurrences retain their own charts and source support.
    std::vector<std::optional<MotherFeatureTransport>> shared_features;
};
using MotherP3=geometry_internal::P3;
void mother_check(AnalysisWork&);
void mother_require(bool,const char*,const char*);
std::size_t mother_sum(std::size_t,std::size_t);
void mother_record(AnalysisWork&,std::size_t);
void mother_string(AnalysisWork&,const std::string&);
const MotherBoundaryOccurrence& mother_occurrence(const FiniteBoundaryOccurrenceRef&);
inline const MotherFeatureTransport* mother_feature_transport(const MotherGeometryContext& owner,std::size_t feature) noexcept{
    if(feature>=owner.shared_features.size()||!owner.shared_features[feature])return nullptr;
    return &*owner.shared_features[feature];
}
Result<FragmentPointQuery> mother_volume_query(const MotherVolumeAddress&,const PhysicalPoint&,AnalysisWork&);
FiniteFacePieceRef mother_piece(const MotherFaceAddress&,std::size_t);
Result<FiniteFaceQuery> mother_face_query(const FiniteFaceSupportRef&,const MotherFaceAddress&,const MotherP3&,AnalysisWork&);
Result<PiecewiseFeatureQuery> mother_feature_query(const MotherFeatureAddress&,const MotherP3&,AnalysisWork&);
Result<BoundaryPosition> mother_point_position(const MotherFeatureAddress&,const std::string&,AnalysisWork&);
Result<BoundaryCurveLocation> mother_curve_position(const MotherFeatureAddress&,std::size_t,const std::string*,ChartEnd,const std::string&,AnalysisWork&);
std::size_t mother_chart_count(const MotherFeatureAddress&);
Result<FragmentPointQuery> adaptive_mother_volume_query(const MotherVolumeAddress&,const MotherP3&,AnalysisWork&);
Result<PiecewiseFeatureQuery> adaptive_mother_feature_query(const MotherFeatureAddress&,const MotherP3&,AnalysisWork&);
Result<BoundaryPosition> adaptive_mother_point_position(const MotherFeatureAddress&,const std::string&,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
