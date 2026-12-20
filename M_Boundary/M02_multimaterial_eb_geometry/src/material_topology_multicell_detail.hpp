// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "material_topology_detail.hpp"
#include "assembled_geometry_detail.hpp"
#include "parallel_tasks.hpp"
#include "shared_analysis_budget.hpp"
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
using MaterialCellIndex=std::array<std::int64_t,3>;
// A task can already have been claimed when a sibling exhausts the gate.
// Preserve that first cause before this thread establishes a numeric scope.
template<class Function>bool multicell_claimed_task(AnalysisWork& work,Function&& function){
    if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
    AnalysisScope scope(work);
    return std::forward<Function>(function)();
}
struct ScopedMaterialComponent {
    std::size_t cell=0;ComponentAddress local;
    friend bool operator<(const ScopedMaterialComponent& a,const ScopedMaterialComponent& b){return std::tie(a.cell,a.local.owner_slot,a.local.component)<std::tie(b.cell,b.local.owner_slot,b.local.component);}
    friend bool operator==(const ScopedMaterialComponent& a,const ScopedMaterialComponent& b){return a.cell==b.cell&&support_internal::same_component(a.local,b.local);}
};
struct MulticellCell {
    MaterialTopologyRequest request;CellKey cell;
    std::shared_ptr<PiecewiseGeometryContext> geometry;
    std::vector<MaterialCellBinding> bindings;std::vector<MaterialFaceGroup> groups;
    MaterialTopologyProfile profile;
    bool not_applicable=false;
    std::shared_ptr<const OrderedRootContext> ordered_geometry;
    std::size_t ordered_pieces=0;
    std::vector<Diagnostic> ordered_diagnostics;
};
struct MulticellShared {
    GridFaceKey face;std::array<std::size_t,2> cells{};
    std::optional<SharedFaceRef> support;
    std::shared_ptr<SharedGeometryContext> geometry;
};
struct MulticellRawChild {SupportQ t0,t1;std::size_t feature=0,occurrence=0;};
struct MulticellRawOccurrence {
    AssembledBacking backing;SupportPoint3 source,target;
    std::optional<std::size_t> cell,shared;
    std::size_t original_ordinal=0;bool point=false;
    std::vector<SupportQ> cuts;
    std::vector<MulticellRawChild> children;
};
struct MulticellRawCycle {std::vector<std::size_t> occurrences;bool inner=false,reverse=false;};
struct MulticellFace {
    std::optional<std::size_t> cell,shared;std::size_t group=0;
    std::string key;FaceRole role=FaceRole::MaterialInterface;
    std::optional<GridFaceKey> grid_face;
    std::optional<PiecewiseFaceSupportRef> original_geometry;
    std::optional<SharedFaceSupportRef> shared_geometry;
    std::array<std::optional<ScopedMaterialComponent>,2> sides;
    std::array<unsigned,2> spatial_to_face{0,1};
    std::vector<SurfaceTag> tags;ImplicitFaceDirection direction;
    std::vector<MulticellRawCycle> cycles;std::vector<std::size_t> isolated,internal_raw;
};
struct MulticellCoverage {
    AssembledBacking original;
    std::vector<MulticellRawChild> children;
};
struct MulticellGeometryData {
    std::vector<std::shared_ptr<const PiecewiseGeometryContext>> cells;
    std::vector<std::shared_ptr<const SharedGeometryContext>> shared;
    std::shared_ptr<const AssemblyContext> assembly;
    std::vector<MulticellCoverage> coverage;
    std::vector<MaterialTopologyProfile> cell_profiles;
};
struct MulticellBuilder {
    const CheckedDefinition& definition;const MaterialTopologyRequest& request;AnalysisWork& work;
    const std::vector<MaterialCellIndex>* active_cells;
    geometry_internal::Ledger ledger;ExactGridDescriptor grid;
    std::shared_ptr<const std::string> identity,definition_identity;
    std::vector<MulticellCell> cells;std::vector<MulticellShared> shared;
    std::vector<MulticellFace> faces;std::vector<MulticellRawOccurrence> raw;
    std::map<std::pair<std::size_t,std::size_t>,std::size_t> original_raw,shared_raw;
    std::map<CellKey,std::size_t> cell_index;
    std::shared_ptr<AssemblyContext> assembly;
    std::vector<bool> visible;
    std::map<std::string,std::size_t> point_features,segment_features;
    std::map<ScopedMaterialComponent,PiecewiseVolumeSupportRef> volumes;
    std::map<ScopedMaterialComponent,std::size_t> fragments;
    std::vector<std::vector<std::size_t>> feature_faces;
    MaterialTopologyProfile profile;std::shared_ptr<FaceExecutionData> execution;
    std::size_t relations=0,source_bindings=0;
    std::atomic<std::size_t> pieces_reserved{0}; // Distinct local context pieces plus unique shared atoms.
    MulticellBuilder(const CheckedDefinition& d,const MaterialTopologyRequest& r,AnalysisWork& w,
        const std::vector<MaterialCellIndex>* active=nullptr):definition(d),request(r),work(w),active_cells(active),ledger(w){
        // G.T metadata spans the complete grid. Keep local C4 caps local and
        // align this facade-copy ceiling with the actual finite global ledger.
        ledger.limits.proof_records=w.budget.maximum_records;
    }
    geometry_internal::Work& w(){return ledger.w;}
    void limit(std::size_t,std::size_t,const char*);
    void relation(std::size_t=1);
    void reserve_pieces(std::size_t,AnalysisWork&);
};
/// A hierarchy must keep compatible carriers across one-cell, dense and sparse donors.
enum class MaterialGridUse {Standalone,HierarchyDonor};
Result<ImplicitTopologyOutcome> material_topology_with_work(const CheckedDefinition&,
    const MaterialTopologyRequest&,AnalysisWork&,MaterialGridUse);
Result<ImplicitTopologyOutcome> material_topology_multicell_with_work(const CheckedDefinition&,
    const MaterialTopologyRequest&,AnalysisWork&,MaterialGridUse);
/// Native piecewise-affine build over exactly the sorted unique effective grid cells.
Result<ImplicitTopologyOutcome> material_topology_active_cells_with_work(const CheckedDefinition&,
    const MaterialTopologyRequest&,const std::vector<MaterialCellIndex>&,AnalysisWork&);
// Private launcher injection; production uses the real default thread factory.
void multicell_stage_with_work(MulticellBuilder&,std::size_t,FaceStageExecution&,const std::function<bool(std::size_t,AnalysisWork&)>&,const ParallelTaskOptions& ={});
void multicell_faces(MulticellBuilder&);
void multicell_skeleton(MulticellBuilder&);
void multicell_stars(MulticellBuilder&);
void multicell_publish(MulticellBuilder&,ImplicitTopologyData&);
PiecewiseVolumeSupportRef multicell_volume(MulticellBuilder&,const ScopedMaterialComponent&);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:57 +0800 | Kunpeng Zhong | edit (Codex-assisted)
