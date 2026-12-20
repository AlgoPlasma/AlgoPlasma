// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "cylindrical_support_refs.hpp"
#include "cartesian_faces_detail.hpp"
#include "ordered_root_fwd.hpp"
#include "root_budget_detail.hpp"
#include <algoplasma/geometry/boundary_preparation.hpp>
#include <map>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
struct PreparationInput {BoundaryPreparationRequest request;CartesianFaceAssembly assembly;std::shared_ptr<const std::string> identity;};
struct ScalarAnalysisData {ScalarAnalysisKey key;LinePartition partition;std::array<std::string,3> fixed;std::string lower,upper;};
using PreparationFaceSupport=std::variant<FacePatchSupport,WholeZeroFaceSupport,RootSurfaceSupport,PiecewiseFaceSupportRef,SharedFaceSupportRef,OrderedFaceRef,CylindricalFaceRef>;
inline const CylindricalFaceRef* cylindrical_face(const GeometricFaceRef&) noexcept;
template<class T>PreparationFaceSupport preparation_face_support(T value){return PreparationFaceSupport(std::move(value));}
template<class... T>PreparationFaceSupport preparation_face_support(std::variant<T...> value){return std::visit([](auto&& source)->PreparationFaceSupport{return PreparationFaceSupport(std::move(source));},std::move(value));}
struct ObliqueRing;
struct PreparationFaceData {
    std::shared_ptr<const PreparationInput> input;PreparationFaceId id;std::string key;
    PreparationFaceSupport support;
    std::shared_ptr<const ObliqueRing> oblique=nullptr;
    std::optional<GridFaceKey> grid_face;std::optional<CellKey> cell;std::optional<CellPartition> owner;
    std::shared_ptr<const std::string> definition_identity;
    template<class Support>PreparationFaceData(std::shared_ptr<const PreparationInput> input_,PreparationFaceId id_,std::string key_,Support support_,std::optional<GridFaceKey> grid_,std::optional<CellKey> cell_,std::optional<CellPartition> owner_,std::shared_ptr<const std::string> identity_)
        :input(std::move(input_)),id(id_),key(std::move(key_)),support(preparation_face_support(std::move(support_))),grid_face(std::move(grid_)),cell(std::move(cell_)),owner(std::move(owner_)),definition_identity(std::move(identity_)){}
};
struct JointSourceContext;struct JointDerivationData;struct AtlasEventLeaf;struct FragmentPointLeaf;
struct JointPointData {
    std::shared_ptr<const JointSourceContext> context;
    std::variant<AlgebraicPlanarJointView,std::shared_ptr<const JointDerivationData>,
        std::shared_ptr<const AtlasEventLeaf>,std::shared_ptr<const FragmentPointLeaf>> provenance;
};
struct OriginalBoundaryData {GeometricFaceRef face;PlanarAreaSupport area;StratifiedSelection selection;AlgebraicPartition algebraic;std::vector<OriginalAncestorBoundary> ancestors;int direction=1;};
struct PreparationPointData {PreparationPointId id;GeometricFaceRef face;std::array<BoundaryCoordinate,3> coordinates;BoundaryCarrier carrier;BoundaryPointEvidence evidence;};
struct PreparationAtomData {
    PreparationAtomId id;GeometricFaceRef face;int dimension;BoundaryCarrier carrier;
    std::optional<AreaBoundaryRef> area;std::optional<FaceRectangleBoundary> rectangle;std::optional<RootSurfaceSupport> surface;
    BoundaryLiftKind lift=BoundaryLiftKind::Embedded;std::optional<TraceKey> endpoint_trace;
    std::optional<int> axis;std::optional<std::array<BoundaryPointRef,2>> endpoints;std::optional<BoundaryPointRef> point;
    std::size_t original=0;std::optional<SideLiftEvidence> side=std::nullopt;
};
struct PreparationData {
    std::shared_ptr<const PreparationInput> input;
    std::vector<ScalarAnalysisRef> analyses;std::vector<CanonicalEdgeAnalysis> edges;std::vector<GeometricFaceRef> faces;
    std::vector<BoundaryPointRef> points;std::vector<BoundaryAtomRef> atoms;std::vector<ImportedEdgeEvent> events;
    AnalysisConsumption used;
    std::vector<JointPointRef> joints;std::vector<OriginalBoundaryRef> originals;
    std::size_t walks=0,walk_uses=0;
};
struct BoundaryAccess {
    static ScalarAnalysisRef analysis(std::shared_ptr<const ScalarAnalysisData> p){return ScalarAnalysisRef(std::move(p));}
    static std::shared_ptr<const ScalarAnalysisData> owned(const ScalarAnalysisRef& p){return p.data_;}
    static ScalarRootRef root(std::shared_ptr<const ScalarAnalysisData> p,std::size_t n){return ScalarRootRef(std::move(p),n);}
    static JointPointRef joint(std::shared_ptr<const JointPointData> p){return JointPointRef(std::move(p));}
    static const JointPointData& get(const JointPointRef& p){return *p.data_;}
    static const void* joint_owner(const JointPointRef& p){return p.data_.get();}
    static std::shared_ptr<const PreparationAtomData> owned(const BoundaryAtomRef& p){return p.data_;}
    static BoundaryCoordinate coordinate(JointCoordinateView p){return BoundaryCoordinate(std::move(p));}
    static OriginalBoundaryRef original(std::shared_ptr<const OriginalBoundaryData> p){return OriginalBoundaryRef(std::move(p));}
    static BoundaryCoordinate rational(std::string p){return BoundaryCoordinate(std::move(p));}
    static BoundaryCoordinate coordinate(ScalarRootRef p){return BoundaryCoordinate(std::move(p));}
    static GeometricFaceRef face(std::shared_ptr<const PreparationFaceData> p){return GeometricFaceRef(std::move(p));}
    static const PreparationFaceData& get(const GeometricFaceRef& p){return *p.data_;}
    static std::shared_ptr<const PreparationFaceData> owned(const GeometricFaceRef& p){return p.data_;}
    static BoundaryPointRef point(std::shared_ptr<const PreparationPointData> p){return BoundaryPointRef(std::move(p));}
    static BoundaryAtomRef atom(std::shared_ptr<const PreparationAtomData> p){return BoundaryAtomRef(std::move(p));}
    static BoundaryPreparation preparation(std::shared_ptr<const PreparationData> p){return BoundaryPreparation(std::move(p));}
    static std::shared_ptr<const PreparationInput> input(const BoundaryPreparation& p){return p.data_->input;}
};
inline const CylindricalFaceRef* cylindrical_face(const GeometricFaceRef& face) noexcept {
    return std::get_if<CylindricalFaceRef>(&BoundaryAccess::get(face).support);
}
/// Streaming raw-source importer. No physical owner or atom is fabricated.
/// The production sink attaches its actual atom occurrences; a test sink can
/// retain just the real source indices. Caller establishes the same work scope.
struct OriginalAreaImportSink {
    virtual ~OriginalAreaImportSink()=default;
    virtual void ancestor(std::size_t ordinal,std::size_t source_face)=0;
    virtual void walk(std::size_t ordinal)=0;
    virtual void use(std::size_t ordinal,std::size_t stratum,int direction,bool target_boundary)=0;
    virtual void isolated(std::size_t ordinal,std::size_t point,bool target_boundary)=0;
};
void import_original_area_occurrences(const AlgebraicPartition&,const StratifiedSelection&,
    std::size_t component,const PlanarAreaSupport&,OriginalAreaImportSink&,AnalysisWork&);
Result<ScalarRootLocation> scalar_root_locate_with_work(const ScalarRootRef&,const std::string&,AnalysisWork&);
std::shared_ptr<const std::string> source_identity(const CheckedDefinition&,std::size_t);
std::string scalar_address(const LineRequest&,std::size_t,std::size_t);
std::string edge_address(const GridEdgeKey&);std::string face_address(const GridFaceKey&);std::string cell_address(const CellKey&);
struct BoundaryBuilder {
    PreparationData& out;AnalysisWork& work;BoundaryPreparationFailure location;
    std::map<std::string,std::size_t> scalar_cache,edge_cache;
    std::map<std::tuple<const void*,std::size_t,int,std::array<int,2>,std::string,std::string>,std::size_t> joint_cache;
    std::map<GridFaceKey,std::size_t> canonical_faces;
    explicit BoundaryBuilder(PreparationData& p,AnalysisWork& w):out(p),work(w){}
    const BoundaryPreparationRequest& request()const{return out.input->request;}
    const CheckedDefinition& definition()const{return FacesAccess::get(out.input->assembly).input->definition;}
    void point_room()const;
    JointPointRef adopt_joint(const AreaBoundaryRef&,std::size_t,const FaceChart&,std::optional<TraceKey> =std::nullopt);
    std::array<BoundaryCoordinate,3> joint_coordinates(const JointPointRef&);
    ScalarAnalysisRef adopt(const LinePartition&);
    ScalarRootRef root(const ScalarAnalysisRef&,std::size_t);
    BoundaryCoordinate rational(const std::string&);
    BoundaryCoordinate coordinate(const ScalarRootRef&);
    BoundaryCoordinate endpoint(const ScalarAnalysisRef&,EndpointRef);
    BoundaryCoordinate overlay_endpoint(const TraceOverlay&,EndpointRef,const std::string&,const std::string&,BoundaryPointEvidence* =nullptr,const ProductPartition* =nullptr,int axis=-1);
    std::array<BoundaryCoordinate,2> product_point(const ProductPartition&,std::size_t,BoundaryPointEvidence&);
    BoundaryPointRef point(const GeometricFaceRef&,std::array<BoundaryCoordinate,3>,BoundaryCarrier,BoundaryPointEvidence);
    void atom(PreparationAtomData);
    void event(ImportedEdgeEvent);
};
struct PhysicalRectangle {GridFaceKey key;FaceChart chart;};
PhysicalRectangle face_rectangle(const GeometricFaceRef&);
PhysicalRectangle cell_rectangle(const GeometricFaceRef&,int axis,bool upper);
BoundaryCarrier point_carrier(const PhysicalRectangle&,const std::array<BoundaryCoordinate,3>&);
BoundaryCarrier interval_carrier(const PhysicalRectangle&,const std::vector<RectangleEdge>&);
GridEdgeKey rectangle_edge(const PhysicalRectangle&,RectangleEdge);
std::array<BoundaryCoordinate,3> embed_coordinates(BoundaryBuilder&,const FaceChart&,const std::array<BoundaryCoordinate,2>&);
Result<BoundaryPreparationOutcome> preparation_with_work(const CheckedDefinition&,BoundaryPreparationRequest,AnalysisWork&,const CartesianLeafSourceRef* =nullptr,SingleSourceMaterialQuota* =nullptr);
void register_edges(BoundaryBuilder&);void register_faces(BoundaryBuilder&);
void import_face_boundaries(BoundaryBuilder&,const GeometricFaceRef&);
void lift_root_boundaries(BoundaryBuilder&,const GeometricFaceRef&);
void import_events(BoundaryBuilder&);void validate_preparation(BoundaryBuilder&);
void import_original_boundaries(BoundaryBuilder&);void validate_original_boundaries(BoundaryBuilder&);
void validate_joint_point(BoundaryBuilder&,const BoundaryPointRef&);
void validate_original_joint_origin(const AlgebraicPlanarJointView&);
PhysicalRectangle endpoint_rectangle(const GeometricFaceRef&,TraceKey);
BoundaryCarrier joint_carrier(const PhysicalRectangle&,const JointPointRef&);
SideLiftEvidence side_evidence(BoundaryBuilder&,const GeometricFaceRef&,const AreaBoundaryRef&,const PhysicalRectangle&,int,const std::array<BoundaryPointRef,2>&);
struct JointMetrics;
Result<JointPointLocation> joint_position_with_work(const JointPointRef&,const std::string&,AnalysisWork&,JointMetrics* =nullptr);
std::array<BoundaryPointRef,2> embedded_stratum_endpoints(BoundaryBuilder&,const GeometricFaceRef&,const AreaBoundaryRef&);
BoundaryPointRef embedded_stratum_point(BoundaryBuilder&,const GeometricFaceRef&,const AreaBoundaryRef&,std::size_t);
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)
