// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_complex_detail.hpp"
#include "implicit_logic_detail.hpp"
#include <algoplasma/geometry/implicit_topology.hpp>
#include <string_view>
namespace algoplasma::geometry::implicit::detail {
struct ObliquePlane;
struct ObliqueFeature;
struct FragmentVolumeData {
    std::string key;
    FragmentCellScope scope;
    std::variant<VolumeSupport,PiecewiseVolumeSupportRef,OrderedVolumeRef,CylindricalVolumeRef> support;
    std::shared_ptr<const ObliquePlane> oblique=nullptr;
};
struct FeatureGeometryData {
    std::string key;
    std::variant<BoundaryVertexRef,BoundaryCurveRef,PiecewiseFeatureRef,AssembledFeatureSupportRef,OrderedFeatureRef,
        std::shared_ptr<const CylindricalFeatureRef>> support;
    std::shared_ptr<const ObliqueFeature> oblique=nullptr;
};
struct LegacyTopologyBackend {ImplicitTopologyRequest request;BoundaryComplex complex;};
struct MotherTopologyBackend {
    MotherTopologyRequest request;
    std::shared_ptr<const MotherTopologyMapping> data;
    std::shared_ptr<const std::variant<ImplicitTopologyRequest,MaterialTopologyRequest>> two_cell_request=nullptr;
};
struct SingleSourceMaterialBackend {
    MaterialTopologyRequest request;
    ImplicitTopologyRequest geometry_request;
    BoundaryComplex complex;
    std::size_t pieces=0,source_bindings=0;
    bool oblique=false;
};
class SingleSourceMaterialQuota;
struct MaterialTopologyProfile {
    // Same construction, sequential phases: C1, C4, facade import, grouping,
    // formal publication. Fixed final owner/report bookkeeping is not timed.
    std::array<double,5> seconds{};
    std::array<AnalysisConsumption,5> consumption{};
};
struct MulticellGeometryData;
struct MaterialTopologyBackend {
    MaterialTopologyRequest request;ExactGridDescriptor grid;
    std::shared_ptr<const PiecewiseGeometryContext> geometry;
    MaterialTopologyProfile profile;
    std::shared_ptr<const MulticellGeometryData> multicell=nullptr;
};
struct OrderedTopologyBackend {MaterialTopologyRequest request;ExactGridDescriptor grid;std::shared_ptr<const OrderedRootContext> geometry;MaterialTopologyProfile profile;};
struct TransverseTopologyBackend {MaterialTopologyRequest request;ExactGridDescriptor grid;std::shared_ptr<const TransverseContext> geometry;MaterialTopologyProfile profile;};
struct TransverseUnionTopologyBackend {MaterialTopologyRequest request;ExactGridDescriptor grid;std::shared_ptr<const TransverseUnionContext> geometry;MaterialTopologyProfile profile;};
struct ClippedTopologyBackend {MaterialTopologyRequest request;ExactGridDescriptor grid;std::shared_ptr<const OrderedClipContext> geometry;MaterialTopologyProfile profile;};
struct CylindricalTopologyBackend { MaterialTopologyOptions request; std::shared_ptr<const CylindricalSkeleton> geometry; };
struct ImplicitTopologyInput {
    CheckedDefinition definition;
    std::shared_ptr<const std::string> identity;
    std::variant<LegacyTopologyBackend,SingleSourceMaterialBackend,MaterialTopologyBackend,OrderedTopologyBackend,ClippedTopologyBackend,TransverseTopologyBackend,TransverseUnionTopologyBackend,MotherTopologyBackend,CylindricalTopologyBackend> backend;
    ImplicitTopologyInput(CheckedDefinition d,CylindricalTopologyBackend b,std::shared_ptr<const std::string> i)
        :definition(std::move(d)),identity(std::move(i)),backend(std::move(b)){}
    ImplicitTopologyInput(CheckedDefinition d,ImplicitTopologyRequest r,BoundaryComplex c,std::shared_ptr<const std::string> i)
        :definition(std::move(d)),identity(std::move(i)),backend(LegacyTopologyBackend{std::move(r),std::move(c)}){}
    ImplicitTopologyInput(CheckedDefinition d,MotherTopologyBackend b,std::shared_ptr<const std::string> i)
        :definition(std::move(d)),identity(std::move(i)),backend(std::move(b)){}
    ImplicitTopologyInput(CheckedDefinition d,SingleSourceMaterialBackend b,std::shared_ptr<const std::string> i)
        :definition(std::move(d)),identity(std::move(i)),backend(std::move(b)){}
    ImplicitTopologyInput(CheckedDefinition d,TransverseUnionTopologyBackend b,std::shared_ptr<const std::string> i)
        :definition(std::move(d)),identity(std::move(i)),backend(std::move(b)){}
    ImplicitTopologyInput(CheckedDefinition d,TransverseTopologyBackend b,std::shared_ptr<const std::string> i)
        :definition(std::move(d)),identity(std::move(i)),backend(std::move(b)){}
    ImplicitTopologyInput(CheckedDefinition d,ClippedTopologyBackend b,std::shared_ptr<const std::string> i)
        :definition(std::move(d)),identity(std::move(i)),backend(std::move(b)){}
    ImplicitTopologyInput(CheckedDefinition d,OrderedTopologyBackend b,std::shared_ptr<const std::string> i)
        :definition(std::move(d)),identity(std::move(i)),backend(std::move(b)){}
    ImplicitTopologyInput(CheckedDefinition d,MaterialTopologyBackend b,std::shared_ptr<const std::string> i)
        :definition(std::move(d)),identity(std::move(i)),backend(std::move(b)){}
};
struct ImplicitTopologyData {
    std::shared_ptr<const ImplicitTopologyInput> input;
    std::vector<ImplicitCellRecord> cells;
    std::vector<ImplicitFragmentRecord> fragments;
    std::vector<ImplicitFaceRecord> faces;
    std::vector<ImplicitFeatureRecord> features;
    std::vector<ImplicitIncidenceRecord> incidences;
    std::vector<ImplicitEdgeUseRecord> edge_uses;
    std::vector<ImplicitPointUseRecord> point_uses;
    std::string signature;
    AnalysisConsumption used;
};
struct ImplicitTopologyAccess {
    template<class Tag> static ImplicitId<Tag> id(std::shared_ptr<const std::string> owner,std::size_t ordinal) {
        return ImplicitId<Tag>(std::move(owner),ordinal);
    }
    static FragmentVolumeRef volume(std::shared_ptr<const FragmentVolumeData> p){return FragmentVolumeRef(std::move(p));}
    static const FragmentVolumeData& get(const FragmentVolumeRef& p){return *p.data_;}
    static FeatureGeometryRef feature(std::shared_ptr<const FeatureGeometryData> p){return FeatureGeometryRef(std::move(p));}
    static auto owned(const FeatureGeometryRef& p){return p.data_;}
    static const FeatureGeometryData& get(const FeatureGeometryRef& p){return *p.data_;}
    static ImplicitTopologySnapshot snapshot(std::shared_ptr<const ImplicitTopologyData> p){return ImplicitTopologySnapshot(std::move(p));}
    static const ImplicitTopologyData& get(const ImplicitTopologySnapshot& p){return *p.data_;}
    static PiecewiseFaceDirectionRef direction(std::shared_ptr<const PiecewiseDirectionData> p){return PiecewiseFaceDirectionRef(std::move(p));}
    static const PiecewiseDirectionData& get(const PiecewiseFaceDirectionRef& p){return *p.data_;}
    static SharedFaceDirectionRef direction(std::shared_ptr<const SharedDirectionData> p){return SharedFaceDirectionRef(std::move(p));}
    static const SharedDirectionData& get(const SharedFaceDirectionRef& p){return *p.data_;}
};
struct TopologyBuilder {
    ImplicitTopologyData& out;
    AnalysisWork& work;
    ImplicitTopologyFailure location;
    std::size_t relations=0;
    std::map<CellKey,std::size_t> cells;
    std::map<std::pair<CellKey,std::size_t>,std::size_t> regions;
    std::map<Sign,MaterialQuery> materials;
    std::vector<std::size_t> face_map,curve_map,vertex_map;
    SingleSourceMaterialQuota* quota=nullptr; // Build-local, never stored in geometry.
    TopologyBuilder(ImplicitTopologyData& data,AnalysisWork& ledger,SingleSourceMaterialQuota* q=nullptr):out(data),work(ledger),quota(q){}
    const SingleSourceMaterialBackend* single_source()const{return std::get_if<SingleSourceMaterialBackend>(&out.input->backend);}
    const ImplicitTopologyRequest& request() const{if(auto p=single_source())return p->geometry_request;return std::get<LegacyTopologyBackend>(out.input->backend).request;}
    const BoundaryComplex& complex() const{if(auto p=single_source())return p->complex;return std::get<LegacyTopologyBackend>(out.input->backend).complex;}
    std::string key(std::initializer_list<std::string_view>)const;
    void source_binding_materialized();
    const CheckedDefinition& definition() const{return out.input->definition;}
    template<class Tag> ImplicitId<Tag> id(std::size_t ordinal) const {
        return ImplicitTopologyAccess::id<Tag>(out.input->identity,ordinal);
    }
    void relation();
    void limit(std::size_t used,std::size_t maximum,const char* code) const;
    void require(bool,const char*,const char*) const;
};
ImplicitTopologyFailureKind topology_failure_kind(const std::vector<Diagnostic>&);
std::shared_ptr<const std::string> topology_identity(const CheckedDefinition&,const ImplicitTopologyRequest&,const BoundaryComplex&);
void topology_signature(TopologyBuilder&);
void topology_materials(TopologyBuilder&);
void topology_faces(TopologyBuilder&);
void topology_publish(TopologyBuilder&);
void topology_validate(TopologyBuilder&);
FragmentVolumeRef fragment_volume(std::shared_ptr<const std::string>,const CellKey&,const VolumeSupport&,std::size_t maximum=4194304,bool metered=false);
FeatureGeometryRef feature_geometry(std::shared_ptr<const std::string>,const BoundaryVertexRef&,std::size_t maximum=4194304,bool metered=false);
FeatureGeometryRef feature_geometry(std::shared_ptr<const std::string>,const BoundaryCurveRef&,std::size_t maximum=4194304,bool metered=false);
Result<FragmentPointQuery> fragment_query_with_work(const FragmentVolumeRef&,const PhysicalPoint&,AnalysisWork&);
Result<MaterialComponentsOutcome> components_with_work(const ImplicitTopologyData&,const MaterialComponentsRequest&,AnalysisWork&);
Result<ImplicitTopologyOutcome> topology_with_work(const CheckedDefinition&,ImplicitTopologyRequest,AnalysisWork&,const CartesianLeafSourceRef* =nullptr);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 11:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)
