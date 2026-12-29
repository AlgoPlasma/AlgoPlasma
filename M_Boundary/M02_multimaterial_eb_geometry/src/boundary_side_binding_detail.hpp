// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_complex_detail.hpp"
#include "boundary_common_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
/// Mechanical shared entry for the existing physical support algorithm.
/// Uses this construction's point registry and RootEquivalence state.
std::optional<AtomMatch> match_physical_arc(ComplexBuilder&,const BoundaryAtomRef&,ArcClass&);
void collect_canonical_arcs(ComplexBuilder&);
/// A restored simple whole original zero arc plus strict canonical fiber
/// uniqueness proves a continuous injective canonical-parameter projection.
/// Its image is the entire exact interval between the two original limits;
/// no second strict tangential derivative or native-overlap claim is needed.
struct EndpointOrdinaryProof {
    PhysicalArcBinding original;
    FaceAnalysis canonical_face;
    CurveSupport canonical_curve;
    SupportMatchCertificate correspondence;
    enum class Method {WholeZeroArcStrictCanonicalFiber};
    Method method=Method::WholeZeroArcStrictCanonicalFiber;
};
struct EndpointOrdinaryEvidence {
    std::shared_ptr<const EndpointOrdinaryProof> proof;
    std::shared_ptr<const EndpointOrdinaryEvidence> previous;
};
struct SideArcBindingData {
    BoundaryPreparation owner;
    BoundaryAtomRef original,canonical_atom;
    FaceAnalysis canonical_face;
    CurveSupport canonical_curve;
    SupportMatchCertificate correspondence;
    /// Build-local arc/point ordinals are not geometry identities. The owning
    /// original endpoints and correspondence above define the actual support.
    /// These ordinals expire when match_original_atoms sorts/erases arc slots;
    /// later stages use canonical_curve/canonical_atom, never these indices.
    std::size_t canonical_arc;
    AtomMatch match;
    std::shared_ptr<const EndpointOrdinaryProof> endpoint;
};
class SideArcBindingRef {
public:
    const SideArcBindingData& get()const noexcept{return *data_;}
private:
    explicit SideArcBindingRef(std::shared_ptr<const SideArcBindingData> p):data_(std::move(p)){}
    std::shared_ptr<const SideArcBindingData> data_;
    friend SideArcBindingRef bind_side_arc_with_work(ComplexBuilder&,const BoundaryAtomRef&);
};
/// Both operands retain their own real owners. A common original definition,
/// source, physical restriction and strict graph uniqueness prove the whole
/// trimmed image; matching just their two endpoint coordinates is insufficient.
SideArcBindingRef bind_side_arc_with_work(ComplexBuilder&,const BoundaryAtomRef&);
/// A route prefilter only. Non-Ordinary endpoint faces keep their old route;
/// qualification and first-failure retention belong to bind_side_arc_with_work.
bool endpoint_ordinary_candidate(ComplexBuilder&,const BoundaryAtomRef&);
/// Plain proof worker after actual-source and actual-target qualification.
/// It creates no persistent binding; the owning side factory alone publishes
/// the result. Its explicit inputs also permit negative-only gate tests.
std::optional<AtomMatch> match_endpoint_ordinary_with_work(ComplexBuilder&,
    const PhysicalArcBinding&,const FaceAnalysis&,const ArcClass&);
/// Reuse the exact early whole-arc certificate, never restore a second source
/// during the formal canonical-candidate enumeration.
std::optional<AtomMatch> retained_endpoint_match(ComplexBuilder&,const BoundaryAtomRef&,const ArcClass&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
