// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "transverse_detail.hpp"
#include "transverse_geometry.hpp"
#include <map>
#include <set>
namespace algoplasma::geometry::implicit::detail {
struct TransverseUnionComponent {
    std::size_t cell=0;
    MaterialId material;
    std::vector<RegionTag> confirmed;
    std::vector<std::size_t> atomic,faces;
};
struct TransverseUnionPiece {std::size_t atomic_face=0;int tau=1;};
struct TransverseUnionFace {
    OrderedFace finite;
    std::optional<std::size_t> cell;
    FaceRole role=FaceRole::PhysicalExterior;
    std::array<std::optional<std::size_t>,2> components;
    std::vector<TransverseUnionPiece> pieces;
    std::vector<std::size_t> internal;
};
struct TransverseUnionFeature {
    TransverseFeature geometry;
    std::vector<std::size_t> atomic;
    std::vector<std::array<std::size_t,2>> chart_origins;
    std::vector<int> chart_parent_directions;
};
struct TransverseUnionOccurrence {
    // Original indices always name actual owning atomic occurrences.
    std::vector<std::size_t> atomic;
};
struct TransverseUnionContext {
    std::shared_ptr<const TransverseContext> atomic;
    std::shared_ptr<const std::string> identity;
    std::vector<TransverseUnionComponent> components;
    std::vector<std::size_t> component_map;
    std::vector<std::size_t> curve_alias_map;
    std::vector<int> curve_alias_direction;
    std::vector<std::vector<std::size_t>> curve_aliases;
    std::vector<std::string> curve_carriers;
    std::vector<TransverseUnionFace> faces;
    std::vector<std::optional<std::size_t>> face_map;
    std::vector<TransverseUnionFeature> features;
    std::vector<std::size_t> feature_map;
    std::vector<OrderedOccurrence> occurrences;
    std::vector<TransverseUnionOccurrence> occurrence_supports;
};
struct TransverseUnionBuilder {
    TransverseBuilder& parent;
    const MaterialTopologyRequest& request;
    std::shared_ptr<TransverseUnionContext> context;
    explicit TransverseUnionBuilder(TransverseBuilder&);
    geometry_internal::Work& w(){return parent.w();}
    void limit(std::size_t n,std::size_t maximum,const char* code){parent.limit(n,maximum,code);}
    void relation(std::size_t n=1){parent.relation(n);}
    std::string key(const std::string&);
};
void transverse_union_components(TransverseUnionBuilder&);
void transverse_union_aliases(TransverseUnionBuilder&);
void transverse_union_faces(TransverseUnionBuilder&);
void transverse_union_skeleton(TransverseUnionBuilder&);
void transverse_union_publish(TransverseUnionBuilder&,ImplicitTopologyData&);
std::shared_ptr<const TransverseUnionContext> transverse_union_build(TransverseBuilder&,ImplicitTopologyData&);
OrderedFaceRef transverse_union_piece(const TransverseUnionFaceAddress&,std::size_t);
int transverse_union_tau(const TransverseUnionFaceAddress&,std::size_t)noexcept;
Result<FragmentPointQuery> transverse_union_volume_query(const TransverseUnionVolumeAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<FiniteFaceQuery> transverse_union_face_query(const FiniteFaceSupportRef&,const TransverseUnionFaceAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<PiecewiseFeatureQuery> transverse_union_feature_query(const TransverseUnionFeatureAddress&,const geometry_internal::P3&,AnalysisWork&);
Result<BoundaryPosition> transverse_union_point_position(const TransverseUnionFeatureAddress&,const std::string&,AnalysisWork&);
Result<BoundaryCurveLocation> transverse_union_curve_position(const TransverseUnionFeatureAddress&,std::size_t,const std::string&,const std::string&,AnalysisWork&);
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
