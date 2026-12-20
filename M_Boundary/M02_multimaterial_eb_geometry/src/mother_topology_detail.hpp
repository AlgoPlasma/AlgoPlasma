// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "subblock_aggregation_detail.hpp"
#include "mother_geometry_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
enum class MotherMappingKind {Retained,InternalFace,FaceInterior,CurveInterior};
// Physical parameter domains remain ascending. Direction transports the
// source complete-curve traversal to the mother complete-curve traversal;
// source lower/upper chart limits are never relabelled as formal curve ends.
struct MotherSourceChartMapping {
    std::size_t source_curve=0,source_chart=0,feature=0,chart=0;
    int direction=1;
    std::array<std::optional<std::size_t>,2> formal_end;
};
struct MotherOccurrenceTarget {
    MotherMappingKind kind=MotherMappingKind::Retained;
    std::optional<std::size_t> source_edge,source_point,restriction;
    std::optional<std::size_t> face,feature,occurrence,chart,end;
    std::optional<ChartEnd> chart_end;
    std::optional<BoundaryRestriction> finite_restriction;
    int parameter_direction=0;
};
struct MotherSourceOccurrenceMapping {
    std::size_t source=0;
    MotherMappingKind kind=MotherMappingKind::Retained;
    std::optional<std::size_t> face,feature,occurrence,chart,end;
    int parameter_direction=0;
    std::vector<std::size_t> edge_targets,point_targets,restrictions;
    std::vector<MotherOccurrenceTarget> targets;
};
struct MotherTopologyMapping {
    explicit MotherTopologyMapping(SubblockAggregationRef s):source(std::move(s)){}
    SubblockAggregationRef source;
    std::shared_ptr<const MotherGeometryContext> geometry;
    std::vector<std::size_t> fragment_to_volume;
    std::vector<std::optional<std::size_t>> face_to_parent,feature_to_parent;
    std::vector<MotherSourceOccurrenceMapping> occurrences;
    std::vector<MotherSourceChartMapping> charts;
    std::size_t pieces_reserved=0,relations_reserved=0,queue_reserved=0,proofs_reserved=0;
    std::vector<std::pair<std::size_t,std::size_t>> compatible_pairs,glue_pairs,point_only_pairs;
};
struct MotherFaceAnnotation {
    FaceRole role;
    ImplicitFaceDirection direction;
    std::vector<SurfaceTag> tags;
    std::array<std::optional<std::size_t>,2> volumes;
    std::array<int,2> sigma{};
};
struct TensorJoinCapacity;
struct MotherPublicOptions {
    const ImplicitTopologyRequest& policy;
    const MaterialTopologyRequest* material;
    const AnalysisConsumption& start;
    SingleSourceMaterialQuota* quota;
    const FaceExecutionReport* initial_execution;
    std::shared_ptr<MotherGeometryContext>* join_context=nullptr;
    TensorJoinCapacity* join_capacity=nullptr;
    std::shared_ptr<const SignedFactorPlane> signed_factor=nullptr;
};
struct MotherBuilder {
    const SubblockAggregationRef& source;
    const MotherTopologyRequest& request;
    AnalysisWork& work;
    std::shared_ptr<MotherGeometryContext> geometry;
    std::shared_ptr<MotherTopologyMapping> mapping;
    std::vector<MotherFaceAnnotation> annotations;
    std::vector<std::size_t> source_face_geometry,source_feature_geometry;
    std::vector<std::vector<BoundaryUseId>> face_uses;
    std::size_t proof_count=0,relations=0,pieces=0,queued=0;
    std::shared_ptr<const std::string> identity;
    std::optional<ImplicitTopologySnapshot> snapshot;
    const MotherPublicOptions* public_options;
    MotherBuilder(const SubblockAggregationRef& s,const MotherTopologyRequest& r,AnalysisWork& w,
        const MotherPublicOptions* options=nullptr):source(s),request(r),work(w),public_options(options){}
    void limit(std::size_t,std::size_t,const char*);
    void proof();
    void reserve_pieces(std::size_t);
    void relation(std::size_t);
    void queue(std::size_t);
};
bool mother_order_less_equal(RootOrder);
void mother_sources(MotherBuilder&);
MotherSeamCertificate mother_seam(MotherBuilder&,std::size_t,std::size_t,std::size_t);
MotherRankCertificate mother_rank(MotherBuilder&,const std::vector<int>&,const std::vector<std::string>&,const std::vector<std::size_t>&);
void mother_continuation_halves(MotherBuilder&,MotherContinuationCertificate&,const std::vector<std::size_t>&,RootEquivalence&);
void mother_faces(MotherBuilder&);
void mother_skeleton(MotherBuilder&);
void mother_publish(MotherBuilder&,const AnalysisConsumption&);
Result<ImplicitTopologyOutcome> build_mother_topology_with_work(
    const SubblockAggregationRef&,const MotherTopologyRequest&,AnalysisWork&);
Result<ImplicitTopologyOutcome> build_public_tensor_mother_with_work(
    const SubblockAggregationRef&,const MotherTopologyRequest&,AnalysisWork&,const MotherPublicOptions&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)
