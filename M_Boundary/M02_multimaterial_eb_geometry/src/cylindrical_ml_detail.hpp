// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/cylindrical_ml.hpp>
#include <map>
#include <variant>

namespace algoplasma::geometry::implicit::detail {
struct AnalysisWork;
struct CylindricalGrid;
struct CylindricalCapProbe;
struct CylindricalGridRequest;
using CylindricalMLOffset=std::array<std::size_t,3>;
struct CylindricalMLBand {
    std::size_t lower,upper; ///< Half-open offsets along the selected axis in the actual host allocation.
    bool empty()const noexcept{return lower==upper;}
};
/// Same full-turn rectangle as the active two-host path, excluding one-axis bands.
bool cylindrical_ml_mixed_rz_block(const CylindricalGrid&,const std::vector<std::size_t>& covered);
struct CylindricalMLCoverageBands {
    std::optional<unsigned> axis; ///< Only a changing, tangentially complete coverage has an axis.
    CylindricalMLBand envelope{0,0}; ///< Outermost covered section offsets in the parent host.
    std::size_t cuts=0;
    bool any=false;
    bool full=false; ///< Every parent has every actual child.
};
struct CylindricalMLBandWindow {
    CylindricalMLBand parent;
    std::optional<CylindricalMLBand> fine; ///< Present on a completely covered parent interval.
};
struct CylindricalMLBandTransition {
    std::size_t coarse_knot,fine_knot; ///< Offsets in each actual host's axial or radial knot array.
    bool fine_high;
    std::size_t first_window=0; ///< Index of the low window of the adjacent pair in a band plan.
};
struct CylindricalMLBandWindows {
    std::vector<CylindricalMLBandWindow> windows; ///< Maximal consecutive intervals in physical order.
    std::vector<CylindricalMLBandTransition> transitions; ///< Each i joins windows[i] and windows[i+1].
};
/// Inputs are native grids returned by the canonical grid builder. Nesting,
/// the validity inventory and the effective parent interval are checked here.
Result<CylindricalMLBandWindows> cylindrical_ml_band_windows_with_work(const CylindricalGrid&,const CylindricalGrid&,
    const CylindricalMLCoverageView&,CylindricalMLBand effective,unsigned axis,const MaterialTopologyLimits&,AnalysisWork&);

struct CylindricalMLBandSource {
    CylindricalMLBandWindow scope;
    ImplicitTopologySnapshot snapshot;
    AnalysisConsumption consumption; ///< Creating and publishing this original active window.
};
struct CylindricalMLBandJoin {
    CylindricalMLBandTransition transition;
    CylindricalMLConnection connection; ///< Its coarse/fine owners are the actual adjacent active windows.
    std::optional<CylindricalMLConnection> witness; ///< Local proof owner, independent of both active windows.
    AnalysisConsumption proof_consumption; ///< Narrow witness construction/certification, including retries.
};
struct CylindricalMLRZJoin {
    std::array<std::size_t,2> windows; ///< Physical owners in connection order.
    CylindricalMLConnection connection;
    bool same_level;
};
struct CylindricalMLBandSourcesAccess;
class CylindricalMLBandSources {
public:
    unsigned axis()const noexcept;
    const std::array<std::shared_ptr<const CylindricalGrid>,2>& hosts()const noexcept;
    const CylindricalMLOffset& ratio()const noexcept;
    const std::vector<std::size_t>& covered()const noexcept; ///< Checked child counts in actual coarse host order.
    const std::vector<CylindricalMLBand>& effective_coarse()const noexcept; ///< Empty for a complete coarse host.
    const std::vector<CylindricalMLBandSource>& windows()const noexcept; ///< Active original windows in physical order.
    const std::vector<CylindricalMLBandJoin>& joins()const noexcept; ///< Each joins two physically adjacent windows, coarse then fine.
    const AnalysisConsumption& consumption()const noexcept;
    std::optional<unsigned> host_side(unsigned ml)const noexcept;
    std::optional<std::size_t> fragment_window(const ImplicitFragmentId&)const noexcept;
private:
    struct Data;
    explicit CylindricalMLBandSources(std::shared_ptr<const Data> data):data_(std::move(data)){}
    std::shared_ptr<const Data> data_;
    friend struct CylindricalMLBandSourcesAccess;
};
const std::vector<CylindricalMLRZJoin>& cylindrical_rz_joins(const CylindricalMLBandSources&)noexcept;
const CylindricalMLConnection* cylindrical_rz_witness(const CylindricalMLBandSources&,std::size_t)noexcept;
Result<CylindricalMLBandSources> build_cylindrical_ml_band_sources_with_work(const CheckedDefinition&,
    const CylindricalGridView&,const CylindricalGridView&,const CylindricalMLCoverageView&,unsigned axis,
    const MaterialTopologyOptions&,AnalysisWork&);
Result<CylindricalMLBandSources> build_cylindrical_ml_band_sources_with_work(const CheckedDefinition&,
    const CylindricalBinaryGridView&,const CylindricalBinaryGridView&,const CylindricalMLCoverageView&,unsigned axis,
    const MaterialTopologyOptions&,AnalysisWork&);

using CylindricalMLTwoHosts=std::variant<CylindricalMLMaterialTopology,CylindricalMLBandSources>;
/// Dispatches after a single host/coverage validation. Ordinary end bands retain their native assembly.
CylindricalMLTwoHosts build_cylindrical_ml_two_hosts_with_work(const CheckedDefinition&,
    const CylindricalGridView&,const CylindricalGridView&,const CylindricalMLCoverageView&,const MaterialTopologyOptions&,AnalysisWork&);
CylindricalMLTwoHosts build_cylindrical_ml_two_hosts_with_work(const CheckedDefinition&,
    const CylindricalBinaryGridView&,const CylindricalBinaryGridView&,const CylindricalMLCoverageView&,const MaterialTopologyOptions&,AnalysisWork&);

/// Real cell/volume associations; neither level has published faces yet.
struct CylindricalMLBandParentDraft {
    CylindricalMLBandSources sources;
    std::array<std::shared_ptr<HierarchyLevelData>,2> levels;
    std::vector<std::vector<HierarchyFragmentAddress>> active; ///< Window/owning native fragment ordinal.
    std::vector<std::vector<HierarchyFragmentId>> parents; ///< Inherited coarse parent of each fine native fragment.
    AnalysisConsumption consumption;
    Result<HierarchyFragmentAddress> active_fragment(const ImplicitFragmentId&)const;
};
Result<CylindricalMLBandParentDraft> build_cylindrical_ml_band_parents_with_work(
    const CylindricalMLBandSources&,const MaterialTopologyLimits&,AnalysisWork&);
/// Publishes both complete logical layers from an internally owned fresh body draft.
Result<CylindricalMLHierarchy> build_cylindrical_ml_band_hierarchy_with_work(
    const CylindricalMLBandSources&,const MaterialTopologyLimits&,AnalysisWork&);

struct CylindricalMLActiveWindows {
    CheckedDefinition definition;
    unsigned axis=2; ///< One common band axis, radial (0) or axial (2).
    std::array<std::shared_ptr<const CylindricalGrid>,3> hosts{};
    std::array<CylindricalMLBand,3> effective{},direct{};
    std::array<CylindricalMLOffset,2> ratios{};
    std::array<std::vector<std::size_t>,2> covered{}; ///< Complete actual child counts indexed by parent cell.
    std::array<std::optional<ImplicitTopologySnapshot>,3> sources{}; ///< One original snapshot per nonempty active window.
};
struct CylindricalMLSplitLeafWindows {
    CylindricalMLActiveWindows top; ///< Hosts and coverage, with only the actual top direct snapshot built.
    CylindricalMLBandSources inner;
    CylindricalMLBandJoin outer;
    std::size_t outer_middle_window; ///< Actual direct inner window touching the sole outer interface.
};
struct CylindricalMLEmptyLeafWindows {
    CylindricalMLBandSources lower;
    std::shared_ptr<const CylindricalGrid> empty;
};
struct CylindricalMLFullMiddleWindows {
    CylindricalMLActiveWindows top;
    CylindricalMLBandSources inner;
};
struct CylindricalMLOuterJoin {
    CylindricalMLConnection active,first_proof;
    std::optional<CylindricalMLConnection> second_proof;
    std::vector<std::size_t> middle_pieces;
};
struct CylindricalMLCoincidentBandProofs {
    CylindricalMLActiveWindows top;
    CylindricalMLBandSources inner;
    CylindricalMLOuterJoin outer;
    std::size_t outer_fine_window;
    AnalysisConsumption consumption;
};
struct CylindricalMLMultipleMiddleWindows {
    struct OuterEnd {
        std::size_t direct,neighbor; ///< Indices into direct coarse windows and the inner active windows.
        std::variant<CylindricalMLBandJoin,CylindricalMLOuterJoin> join;
        std::optional<std::size_t> shared_coarse_scope{};
    };
    CylindricalMLActiveWindows top;
    CylindricalMLBandSources inner;
    std::vector<ImplicitTopologySnapshot> direct;
    std::vector<OuterEnd> outer;
    std::vector<CylindricalMLRZJoin> seams{};
};
struct CylindricalMLMixedAxesWindows {
    CylindricalMLActiveWindows top;
    CylindricalMLBandSources inner;
    std::vector<CylindricalMLOuterJoin> outer; ///< In the order of inner active windows.
};
using CylindricalMLThreeHosts=std::variant<CylindricalMLActiveWindows,CylindricalMLSplitLeafWindows,
    CylindricalMLCoincidentBandProofs,CylindricalMLEmptyLeafWindows,CylindricalMLFullMiddleWindows,CylindricalMLMultipleMiddleWindows,
    CylindricalMLMixedAxesWindows>;
CylindricalMLThreeHosts build_cylindrical_ml_three_hosts_with_work(const CheckedDefinition&,
    const std::array<CylindricalGridView,3>&,const std::array<CylindricalMLCoverageView,2>&,const MaterialTopologyOptions&,AnalysisWork&);
CylindricalMLThreeHosts build_cylindrical_ml_three_hosts_with_work(const CheckedDefinition&,
    const std::array<CylindricalBinaryGridView,3>&,const std::array<CylindricalMLCoverageView,2>&,const MaterialTopologyOptions&,AnalysisWork&);

struct CylindricalMLTopParentRows {
    std::shared_ptr<HierarchyLevelData> coarse;
    std::vector<HierarchyFragmentId> middle_parents,direct_coarse;
    std::vector<std::vector<HierarchyFragmentId>> direct_windows;
};
CylindricalMLTopParentRows build_cylindrical_ml_top_parents_with_work(const CylindricalMLActiveWindows&,
    const HierarchyLevel&,const MaterialTopologyOptions&,AnalysisWork&,const std::vector<ImplicitTopologySnapshot>* direct=nullptr);
Result<CylindricalMLActiveWindows> build_cylindrical_ml_active_windows_with_work(const CheckedDefinition&,
    const std::array<CylindricalGridView,3>&,const std::array<CylindricalMLCoverageView,2>&,const MaterialTopologyOptions&,AnalysisWork&);
Result<CylindricalMLActiveWindows> build_cylindrical_ml_active_windows_with_work(const CheckedDefinition&,
    const std::array<CylindricalBinaryGridView,3>&,const std::array<CylindricalMLCoverageView,2>&,const MaterialTopologyOptions&,AnalysisWork&);
struct CylindricalMLParentChain {
    CylindricalMLActiveWindows active;
    std::optional<CylindricalMLMaterialTopology> middle;
    std::shared_ptr<HierarchyLevelData> coarse; ///< Internal draft pending the exterior active connection.
    std::array<std::shared_ptr<HierarchyLevelData>,2> finer_drafts;
    std::vector<HierarchyFragmentId> middle_parents;
    std::vector<HierarchyFragmentId> direct_coarse;
};
Result<CylindricalMLParentChain> build_cylindrical_ml_parent_chain_with_work(CylindricalMLActiveWindows,
    const MaterialTopologyOptions&,AnalysisWork&);
Result<std::optional<CylindricalMLOuterJoin>> build_cylindrical_ml_outer_join_with_work(const CylindricalMLParentChain&,
    const MaterialTopologyOptions&,AnalysisWork&);

/// Actual disjoint inner windows together with a complete coincident outer proof.
Result<CylindricalMLCoincidentBandProofs> prove_cylindrical_ml_coincident_bands_with_work(const CheckedDefinition&,
    const std::array<CylindricalGridView,3>&,const std::array<CylindricalMLCoverageView,2>&,const MaterialTopologyOptions&,AnalysisWork&);
Result<CylindricalMLCoincidentBandProofs> prove_cylindrical_ml_coincident_bands_with_work(const CheckedDefinition&,
    const std::array<CylindricalBinaryGridView,3>&,const std::array<CylindricalMLCoverageView,2>&,const MaterialTopologyOptions&,AnalysisWork&);

struct CylindricalMLMaterialTopologyData {
    struct ActiveSource {
        ImplicitTopologySnapshot snapshot;
        std::vector<HierarchyFragmentAddress> bodies;
    };
    HierarchyLevel coarse,fine;
    std::optional<CylindricalMLConnection> connection;
    std::array<std::optional<ActiveSource>,2> active;
    AnalysisConsumption used;
};
struct CylindricalMLHierarchyData {
    struct TopWindow {
        ImplicitTopologySnapshot snapshot;
        std::vector<HierarchyFragmentId> bodies; ///< Actual direct body by original fragment ordinal.
    };
    std::vector<HierarchyLevel> levels;
    std::vector<std::optional<ImplicitTopologySnapshot>> sources;
    std::vector<CylindricalMLHierarchyPiece> pieces;
    AnalysisConsumption used;
    std::optional<CylindricalMLBandSources> band_sources;
    std::vector<std::vector<HierarchyFragmentAddress>> band_active; ///< Window and its original fragment ordinal.
    std::vector<TopWindow> top_windows; ///< Actual outermost active windows in physical order.
    std::map<std::size_t,std::vector<HierarchyIntermediateSource>> farther_sources; ///< Beyond the legacy first proof on a common piece.
};
struct CylindricalMLAccess {
    static CylindricalMLConnection connection(std::shared_ptr<const CylindricalMLConnectionData> data){
        return CylindricalMLConnection(std::move(data));
    }
    static CylindricalMLMaterialTopology topology(std::shared_ptr<const CylindricalMLMaterialTopologyData> data){
        return CylindricalMLMaterialTopology(std::move(data));
    }
    static const CylindricalMLMaterialTopologyData& data(const CylindricalMLMaterialTopology& topology){return *topology.data_;}
    static CylindricalMLHierarchy hierarchy(std::shared_ptr<const CylindricalMLHierarchyData> data){
        return CylindricalMLHierarchy(std::move(data));
    }
    static const CylindricalMLHierarchyData& data(const CylindricalMLHierarchy& hierarchy){return *hierarchy.data_;}
};

void validate_cylindrical_ml_nesting(const CylindricalGrid&,const CylindricalGrid&,const CylindricalMLOffset&,
    const MaterialTopologyLimits&);
struct CylindricalMLWindowEnd;
std::vector<std::size_t> cylindrical_ml_coverage(const CylindricalGrid&,const CylindricalGrid&,
    const CylindricalMLCoverageView&,const MaterialTopologyLimits&,CylindricalMLCoverageBands* bands=nullptr);
ImplicitTopologySnapshot publish_cylindrical_ml_window(const CheckedDefinition&,const CylindricalGridRequest&,
    const MaterialTopologyOptions&,AnalysisWork&,bool* expression_unsupported=nullptr,CylindricalCapProbe* cap_probe=nullptr);
ImplicitTopologySnapshot publish_cylindrical_ml_end_window(const CheckedDefinition&,const CylindricalGridRequest&,
    std::size_t axis,const MaterialTopologyOptions&,AnalysisWork&);
ImplicitTopologySnapshot publish_cylindrical_ml_active_window(const CheckedDefinition&,const CylindricalGridRequest&,
    const std::vector<bool>& active_hosts,const MaterialTopologyOptions&,AnalysisWork&);
enum class HeightContact;
ImplicitTopologySnapshot publish_cylindrical_ml_active_height_window(const CheckedDefinition&,const CylindricalGridRequest&,
    const std::vector<bool>& active_hosts,const MaterialTopologyOptions&,AnalysisWork&,HeightContact);
CylindricalMLConnection connect_pure_cylindrical_windows(const ImplicitTopologySnapshot&,const ImplicitTopologySnapshot&,
    const CylindricalMLOffset&,std::size_t axis,bool fine_high,const MaterialTopologyLimits&,AnalysisWork&);
enum class CylindricalMLHeightWitnessSide {None,Coarse,Fine};
CylindricalMLConnection connect_cylindrical_height_windows(const ImplicitTopologySnapshot&,const ImplicitTopologySnapshot&,
    const CylindricalMLOffset&,std::size_t axis,bool fine_high,const MaterialTopologyLimits&,AnalysisWork&,
    const CylindricalMLWindowEnd* coarse_end=nullptr,const CylindricalMLWindowEnd* fine_end=nullptr,
    CylindricalMLHeightWitnessSide=CylindricalMLHeightWitnessSide::None);
/// Join three full horizontal caps through the two physical sides of the same middle graph.
CylindricalMLOuterJoin connect_cylindrical_ml_coincident_caps(const ImplicitTopologySnapshot& coarse,
    const ImplicitTopologySnapshot& middle,const ImplicitTopologySnapshot& fine,
    const std::array<CylindricalMLOffset,2>& ratios,const std::array<std::size_t,3>& knots,bool fine_high,
    const MaterialTopologyLimits&,AnalysisWork&);
/// Partition one horizontal cap by complete middle radial rows. The first
/// join touches active middle cells and the second crosses the covered rows.
std::array<CylindricalMLOuterJoin,2> connect_cylindrical_ml_split_caps(
    const ImplicitTopologySnapshot& coarse,const ImplicitTopologySnapshot& direct,
    const ImplicitTopologySnapshot& witness,const ImplicitTopologySnapshot& fine,
    const std::array<CylindricalMLOffset,2>& ratios,const std::array<std::size_t,3>& knots,
    CylindricalMLBand covered,bool fine_high,const MaterialTopologyLimits&,AnalysisWork&);
CylindricalMLConnection bind_cylindrical_ml_active_end(const ImplicitTopologySnapshot&,const ImplicitTopologySnapshot&,
    const CylindricalMLConnection& proof,std::size_t axis,bool fine_high,std::size_t coarse_knot,
    const std::array<CylindricalMLBand,2>& tangential,const MaterialTopologyLimits&,AnalysisWork&);
enum class CylindricalMLDonors {PublishedSnapshots,AxialProof,RadialProof};
CylindricalMLConnection connect_cylindrical_ml_with_work(const ImplicitTopologySnapshot&,const ImplicitTopologySnapshot&,
    const CylindricalMLCoverageView&,const MaterialTopologyLimits&,AnalysisWork&,
    CylindricalMLDonors=CylindricalMLDonors::PublishedSnapshots);
struct CylindricalMLComposedProof {
    CylindricalMLConnection connection;
    std::vector<std::size_t> middle_pieces; ///< First proof piece for each finer composed piece.
};
CylindricalMLComposedProof compose_cylindrical_ml_window_proofs(const CylindricalMLConnection&,const CylindricalMLConnection&,
    const MaterialTopologyLimits&,AnalysisWork&);
/// One actual intermediate proof before its inherited formal body is assigned.
struct CylindricalMLProofStep {
    ImplicitTopologySnapshot proof;
    FiniteFacePieceRef donor;
    std::array<ImplicitIncidenceId,2> occurrences;
};
class CylindricalMLWindowProofChain {
public:
    const CylindricalMLConnection& connection()const noexcept;
    const AnalysisConsumption& consumption()const noexcept;
    std::size_t intermediate_count()const noexcept;
    /// Walk one certified predecessor, from the finest row towards the coarse
    /// row. The intermediate rank is zero-based in coarse-to-fine order.
    CylindricalMLProofStep predecessor(std::size_t intermediate,std::size_t& row)const;
    Result<std::vector<CylindricalMLProofStep>> evidence(std::size_t final_piece,AnalysisWork&)const;
private:
    struct Data;
    explicit CylindricalMLWindowProofChain(std::shared_ptr<const Data> data):data_(std::move(data)){}
    std::shared_ptr<const Data> data_;
    friend Result<CylindricalMLWindowProofChain> fold_cylindrical_ml_window_proofs_with_work(
        const std::vector<CylindricalMLConnection>&,const MaterialTopologyLimits&,AnalysisWork&);
};
/// Fold adjacent, certified relationships over the same physical support. The
/// input snapshots remain owners of all raw occurrences. No original is evaluated.
Result<CylindricalMLWindowProofChain> fold_cylindrical_ml_window_proofs_with_work(
    const std::vector<CylindricalMLConnection>&,const MaterialTopologyLimits&,AnalysisWork&);
struct CylindricalMLStackLayer {
    std::shared_ptr<const CylindricalGrid> host;
    CylindricalMLBand effective{},direct{};
    CylindricalMLOffset ratio{}; ///< To the immediately finer actual host, when present.
    std::vector<std::size_t> covered;
    std::optional<ImplicitTopologySnapshot> original;
};
struct CylindricalMLStackContact {
    std::size_t coarse,fine; ///< Physical host ranks of the two active windows.
    CylindricalMLConnection active;
    // An adjacent pure end is certified by its native windows. Other
    // adjacent ends have a short witness; a crossed intermediate has a fold.
    std::variant<std::monostate,CylindricalMLConnection,CylindricalMLWindowProofChain> witness;
};
struct CylindricalMLStack {
    CheckedDefinition definition;
    unsigned axis;
    std::vector<CylindricalMLStackLayer> layers;
    std::vector<CylindricalMLStackContact> contacts;
};
CylindricalMLStack build_cylindrical_ml_stack_with_work(const CheckedDefinition&,
    const std::vector<CylindricalGridView>&,const std::vector<CylindricalMLCoverageView>&,const MaterialTopologyOptions&,AnalysisWork&);
CylindricalMLStack build_cylindrical_ml_stack_with_work(const CheckedDefinition&,
    const std::vector<CylindricalBinaryGridView>&,const std::vector<CylindricalMLCoverageView>&,const MaterialTopologyOptions&,AnalysisWork&);
CylindricalMLTopParentRows build_cylindrical_ml_stack_native_with_work(const CylindricalMLStackLayer&,
    const MaterialTopologyLimits&);
CylindricalMLTopParentRows build_cylindrical_ml_stack_parent_with_work(const CheckedDefinition&,unsigned axis,
    const CylindricalMLStackLayer&,const CylindricalMLStackLayer&,const HierarchyLevel&,const MaterialTopologyOptions&,AnalysisWork&);
/// Selects complete proof tiles on a physical tangential interval of the fine proof grid, retaining both proof owners.
CylindricalMLConnection restrict_cylindrical_ml_window_proof(const CylindricalMLConnection&,std::size_t tangent,
    CylindricalMLBand,const MaterialTopologyLimits&,AnalysisWork&);
CylindricalMLConnection bind_cylindrical_ml_window_proof(const ImplicitTopologySnapshot&,const ImplicitTopologySnapshot&,
    const CylindricalMLConnection& proof,const CylindricalMLOffset&,std::size_t axis,bool fine_high,const MaterialTopologyLimits&,
    AnalysisWork&,const AnalysisConsumption& before_proof);

struct CylindricalMLWindowContact {
    const ImplicitTopologySnapshot& fine;
    const CylindricalMLConnection& first_proof;
    const CylindricalMLConnection* second_proof; ///< If present, shares the first proof's exact intermediate snapshot.
    std::array<CylindricalMLBand,2> tangential; ///< Half-open cell offsets on the two actual fine tangential axes.
    std::optional<std::size_t> fine_knot{}; ///< Actual normal knot when the published cells can be sparse.
};
struct CylindricalMLWindowEnd {
    std::size_t knot; ///< Normal knot offset in the actual coarse host, including an interior mask boundary.
    std::array<CylindricalMLBand,2> tangential;
};
/// Bind to the entire selected coarse end and the stated fine contact ranges. The
/// ordered output owns each actual window and proof; inputs are borrowed only here.
Result<std::vector<CylindricalMLOuterJoin>> bind_cylindrical_ml_window_contacts_with_work(const ImplicitTopologySnapshot&,
    const std::vector<CylindricalMLWindowContact>&,std::size_t axis,bool fine_high,const MaterialTopologyLimits&,AnalysisWork&,
    const CylindricalMLWindowEnd* coarse_end=nullptr);
}

// 2026-12-03 11:34 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-03 12:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 23:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:24 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 16:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 14:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 17:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)
