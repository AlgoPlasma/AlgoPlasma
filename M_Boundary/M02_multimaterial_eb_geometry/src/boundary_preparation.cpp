// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_preparation_detail.hpp"
#include "quadratic_domain.hpp"
#include "implicit_equivalence.hpp"
#include "snapshot_charts.hpp"
#include "section_height.hpp"
#include "regular_cell_section.hpp"
#include "regular_double_cap_mother.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
void validate_preparation(BoundaryBuilder& b){
    charge_record(b.out.faces.size());std::vector<std::vector<bool>> occurrences(b.out.faces.size());
    for(const auto& f:b.out.faces){std::size_t n=f.grid_patch()?f.grid_patch()->area().boundary().size():f.whole_zero()?f.whole_zero()->boundary().size():f.cell_root()->projection_boundary().size();charge_record(n);occurrences.at(f.id().value).resize(n,false);}
    for(const auto& atom:b.out.atoms){charge_node();b.location.geometric_face=atom.face().id();b.location.original_boundary=atom.original_boundary();auto& seen=occurrences.at(atom.face().id().value);if(atom.original_boundary()>=seen.size()||seen[atom.original_boundary()])fail("BOUNDARY_OCCURRENCE","each original face boundary occurrence must be imported exactly once","boundary validation");seen[atom.original_boundary()]=true;
        if(atom.dimension()==0){if(!atom.point()||atom.endpoints()||atom.parameter_axis())fail("BOUNDARY_POINT_ATOM","zero-dimensional atom must have a real point and no interval fields","boundary validation");}
        else if(atom.dimension()==1){if(atom.point()||!atom.endpoints()||!atom.parameter_axis()||*atom.parameter_axis()<0||*atom.parameter_axis()>2)fail("BOUNDARY_INTERVAL_ATOM","one-dimensional atom requires its actual parameter and ordered endpoints","boundary validation");for(const auto& p:*atom.endpoints())if(p.face().id()!=atom.face().id())fail("BOUNDARY_ENDPOINT_OWNER","atom endpoint belongs to a different original face occurrence","boundary validation");}
        else fail("BOUNDARY_ATOM_DIMENSION","original boundary atoms have dimension zero or one","boundary validation");
        if(atom.lift()==BoundaryLiftKind::SideRoot){auto side=atom.side_lift();if(!side||!atom.lifted_surface()||side->canonical_face.source()!=side->surface.gradient_source()||side->parameter_axis!=*atom.parameter_axis()||side->parameter_direction!=1||!side->canonical_face.ordinary_partition())fail("BOUNDARY_SIDE_EVIDENCE","side atom must retain its original root graph and actual B1 inventory","boundary validation");}
        if(!atom.area_boundary()&&!atom.rectangle_boundary())fail("BOUNDARY_ATOM_OWNER","atom must retain original readable support","boundary validation");
    }
    for(const auto& seen:occurrences)for(bool present:seen)if(!present)fail("BOUNDARY_COVERAGE","a required original face boundary occurrence was not imported","boundary validation");
    for(const auto& point:b.out.points){charge_node();const auto& e=point.evidence();bool valid=false;
        switch(e.kind){case BoundaryOriginKind::OrdinaryPoint:valid=e.ordinary&&e.ordinary_point&&*e.ordinary_point<e.ordinary->boundary_points().size();break;
        case BoundaryOriginKind::IntervalEndpoint:valid=e.line&&e.line_endpoint&&e.area_boundary&&e.line->completeness()==LineCompleteness::Complete;break;
        case BoundaryOriginKind::ProductStratum:valid=e.product&&e.stratum&&e.product->strata().at(*e.stratum).dimension==0;break;
        case BoundaryOriginKind::AffineStratum:valid=e.affine&&e.stratum&&e.affine->strata().at(*e.stratum).dimension==0;break;
        case BoundaryOriginKind::AlgebraicStratum:valid=e.algebraic&&e.stratum&&e.joint&&e.algebraic->strata().at(*e.stratum).dimension==0;break;
        case BoundaryOriginKind::WholeZeroBoundary:valid=e.whole_zero&&e.rectangle&&e.rectangle_vertex&&*e.rectangle_vertex<e.rectangle->vertices.size();break;
        case BoundaryOriginKind::EndpointLift:
            valid=e.lifted_surface&&e.endpoint_trace&&e.area_boundary&&
                ((e.stratum&&(e.product||e.affine||e.algebraic))||(e.ordinary&&e.ordinary_point));break;
        case BoundaryOriginKind::FiberCornerLift:
            valid=e.lifted_surface&&!e.roots.empty()&&e.area_boundary&&std::holds_alternative<GridEdgeKey>(point.carrier())&&
                (e.stratum||(e.ordinary&&e.ordinary_point));break;}
        if(!valid)fail("BOUNDARY_POINT_EVIDENCE","point lacks joint original-stratum/endpoint/lift evidence","boundary validation");
        if(e.stratum&&e.area_boundary&&(e.product||e.affine||e.algebraic)){
            const auto* parent=e.area_boundary->stratum();if(!parent||((parent->dimension==0&&parent->id!=*e.stratum)||(parent->dimension==1&&std::find(parent->boundary.begin(),parent->boundary.end(),*e.stratum)==parent->boundary.end())))fail("BOUNDARY_POINT_CLOSURE","joint point stratum is not an actual original boundary/endpoint occurrence","boundary validation");
            if(e.product&&(!e.area_boundary->product_partition()||ProductAccess::owned(*e.product).get()!=ProductAccess::owned(*e.area_boundary->product_partition()).get()))fail("BOUNDARY_POINT_OWNER","product point evidence must use the actual boundary owner","boundary validation");
            if(e.affine&&(!e.area_boundary->affine_partition()||AffineAccess::owned(*e.affine).get()!=AffineAccess::owned(*e.area_boundary->affine_partition()).get()))fail("BOUNDARY_POINT_OWNER","affine point evidence must use the actual boundary owner","boundary validation");
            if(e.algebraic&&(!e.area_boundary->algebraic_partition()||AlgebraicAccess::owned(*e.algebraic).get()!=AlgebraicAccess::owned(*e.area_boundary->algebraic_partition()).get()))fail("BOUNDARY_POINT_OWNER","algebraic point evidence must use the actual boundary owner","boundary validation");
        }
        if(e.ordinary&&(e.kind==BoundaryOriginKind::EndpointLift||e.kind==BoundaryOriginKind::FiberCornerLift)){
            const auto* cell=point.face().owning_cell();
            const auto* origin=e.area_boundary->ordinary_partition();
            if(!cell||!origin||!e.ordinary_point||PlanarAccess::owned(*origin)!=PlanarAccess::owned(*e.ordinary)||
               CellAccess::owned(*e.lifted_surface)!=CellAccess::get(*cell).context)
                fail("BOUNDARY_D_ORDINARY_OWNER","lifted ordinary point must keep the actual cell and B1 occurrence","boundary validation");
            const auto& section=CellAccess::get(*cell).context->ordinary;
            if(!section||PlanarAccess::owned(section->caps[section->cut_end()])!=PlanarAccess::owned(*origin))
                fail("BOUNDARY_D_ORDINARY_OWNER","ordinary boundary point is not from the certified physical cut cap","boundary validation");
            const auto& p=origin->boundary_points().at(*e.ordinary_point);
            const auto& fiber=point.coordinates()[section->fiber.axis];
            if(e.endpoint_trace){
                const auto role=regular_cell_endpoint_key(section->fiber,section->cut_end()==1);
                if(*e.endpoint_trace!=role||p.source_sign!=Sign::Zero||!fiber.rational()||
                   Rational(*fiber.rational())!=original_rational(origin->request().fixed,b.request().maximum_coordinate_bits))
                    fail("BOUNDARY_D_ORDINARY_ENDPOINT","original zero point must retain its signed physical cap","boundary validation");
            }else if(p.source_sign==Sign::Zero||p.edges.size()!=2||!fiber.root()||
                     fiber.root()->analysis().binding().axis!=section->fiber.axis)
                fail("BOUNDARY_D_ORDINARY_CORNER","original strict corner must retain its actual physical fiber","boundary validation");
        }

        bool joint_coordinate=false;for(const auto& coordinate:point.coordinates())joint_coordinate|=coordinate.joint()!=nullptr;
        if((joint_coordinate||(e.kind==BoundaryOriginKind::EndpointLift&&e.algebraic))&&!e.joint)fail("BOUNDARY_JOINT_EVIDENCE","joint coordinate or algebraic endpoint requires its common owner","boundary validation");
        if(e.joint)validate_joint_point(b,point);
        for(const auto& coordinate:point.coordinates())if(auto root=coordinate.root())if(!root->support().uniqueness_scope().certified||root->analysis().partition().completeness()!=LineCompleteness::Complete||*root->analysis().key().definition!=*b.out.input->identity)fail("BOUNDARY_POINT_ROOT","point root does not retain its actual complete same-definition analysis","boundary validation");
        for(const auto& t:e.transports){const auto& plane=t.owner.planes().at(t.plane);if(plane.analysis!=t.analysis||!plane.fibers[t.axis]||*plane.fibers[t.axis]!=t.fiber_trace)fail("BOUNDARY_TRANSPORT_ADDRESS","transport no longer resolves its original plane/fiber analysis","boundary validation");const auto& axis=t.owner.axes()[t.axis];if(!axis.overlay||axis.overlay->traces().empty()||t.fiber_analysis>=axis.overlay->analyses().size())fail("BOUNDARY_TRANSPORT_OWNER","transport lacks its actual original overlay owner","boundary validation");bool trace=false;for(const auto& p:axis.overlay->traces())if(p.spec.key==t.fiber_trace&&p.analysis==t.fiber_analysis)trace=true;if(!trace)fail("BOUNDARY_TRANSPORT_ADDRESS","transport fiber trace/analysis back-link is invalid","boundary validation");const auto& original=axis.overlay->analyses().at(t.fiber_analysis);auto expected=original.request();expected.binding=t.original_fiber;if(scalar_address(expected,b.request().maximum_address_characters,b.request().maximum_coordinate_bits)!=scalar_address(original.request(),b.request().maximum_address_characters,b.request().maximum_coordinate_bits))fail("BOUNDARY_TRANSPORT_BINDING","transport must preserve the actual original fiber binding","boundary validation");const auto& analysis=t.owner.analyses().at(t.analysis);if(!analysis.witness||analysis.witness->point!=t.nonzero_witness.point||analysis.witness->sign!=t.nonzero_witness.sign)fail("BOUNDARY_TRANSPORT_WITNESS","transport must preserve the actual accepted nonzero witness","boundary validation");}
    }
    for(const auto& event:b.out.events){charge_node();if(!event.edge_analysis||!b.edge_cache.count(edge_address(event.edge)))fail("BOUNDARY_EVENT_EDGE","imported point has no canonical edge analysis","boundary validation");if(event.kind==EdgeEventKind::OriginalRoot&&!event.original_root)fail("BOUNDARY_EVENT_ROOT","original root event lacks its original scalar address","boundary validation");if(event.kind==EdgeEventKind::ImportedTrim&&(!event.point||!event.atom))fail("BOUNDARY_EVENT_ORIGIN","trim event must retain original atom and joint point proof","boundary validation");}
}
Result<BoundaryPreparationOutcome> preparation_with_physical_edges(const CheckedDefinition& definition,BoundaryPreparationRequest request,AnalysisWork& work,const CartesianLeafSourceRef* leaf_source,SingleSourceMaterialQuota* quota,const AdaptiveMotherEdgeInventory* physical,const ActiveCartesianCells* active){
    const auto before=work.used;BoundaryPreparationOutcome out;BoundaryPreparationFailure failed;failed.stage="input";
    try {
        if(leaf_source)check_leaf_source_work(work);
        AnalysisScope scope(work);
        if(!request.maximum_coordinate_bits||request.maximum_coordinate_bits>4096||!request.maximum_address_characters||request.maximum_address_characters>65536)fail("BOUNDARY_INPUT_LIMITS","coordinate/address limits exceed supported [1,4096]/[1,65536]","boundary request");
        failed.stage="face assembly";
        auto field=definition;
        // The original grid has already been validated by this material
        // route. Keep leaf and physical inventories on their own proofs.
        if(quota&&!leaf_source&&!physical&&definition.input().coordinates==Coordinates::XYZ){
            const auto& edges=request.faces.grid.edges;
            std::array<std::string,3> lower,upper;
            for(int k=0;k<3;++k){
                if(edges[k].size()<2)fail("BOUNDARY_INPUT_LIMITS","missing full grid extent","boundary request");
                lower[k]=edges[k].front();
                upper[k]=edges[k].back();
            }
            const auto box=decimal_box(lower,upper);
            rethrow_numeric_environment_failure(box.diagnostics);
            if(box)field=equivalent_field(definition,request.faces.source,*box.value,work);
        }
        auto faces=faces_with_work(field,request.faces,work,{},leaf_source,quota,active);
        if(!faces)return {std::nullopt,faces.diagnostics};
        out.execution_report=faces.value->execution_report;
        if(!faces.value->assembly){
            out.face_failures=faces.value->failures;
            fail("BOUNDARY_FACES_INCOMPLETE","complete canonical face assembly is required","boundary preparation");
        }
        failed.stage="source identity";
        const auto& owned=FacesAccess::get(*faces.value->assembly).input->definition;
        auto identity=source_identity(owned,request.maximum_identity_characters);
        auto charts=std::make_shared<SnapshotCharts>();
        charts->quadratic=certify_quadratic_domain(owned,request.faces.source,work,&*faces.value->assembly,
                                                   &field.input()!=&definition.input());
        if(!charts->quadratic)charts->profile=height::snapshot(owned,request.faces.source,*faces.value->assembly,work);
        charge_record(2);
        auto input=std::make_shared<const PreparationInput>(PreparationInput{std::move(request),
            std::move(*faces.value->assembly),std::move(identity),std::move(charts)});
        auto data=std::make_shared<PreparationData>();data->input=std::move(input);BoundaryBuilder builder{*data,work};
        try {
            if(physical)register_edges(builder,physical);else register_edges(builder);
            builder.location.stage="geometric faces";register_faces(builder);
            for(const auto& f:data->faces){builder.location.stage="original face boundary";import_face_boundaries(builder,f);}
            builder.location.stage="original walk import";import_original_boundaries(builder);builder.location.stage="edge trim import";import_events(builder);builder.location.stage="validation";validate_preparation(builder);validate_original_boundaries(builder);if(work.failure)fail(work.failure->code,work.failure->message,"boundary preparation");data->used=difference(work.used,before);out.preparation=BoundaryAccess::preparation(std::move(data));
        }catch(const Failure& e){failed=std::move(builder.location);failed.diagnostics.push_back(e.diagnostic);out.failures.push_back(std::move(failed));}
    }catch(const Failure& e){failed.diagnostics.push_back(e.diagnostic);out.failures.push_back(std::move(failed));}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<BoundaryPreparationOutcome> preparation_with_work(const CheckedDefinition& definition,BoundaryPreparationRequest request,AnalysisWork& work,const CartesianLeafSourceRef* leaf_source,SingleSourceMaterialQuota* quota){
    return preparation_with_physical_edges(definition,std::move(request),work,leaf_source,quota,nullptr);
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
PreparationFaceId GeometricFaceRef::id()const noexcept{return data_->id;}GeometricFaceKind GeometricFaceRef::kind()const noexcept{return static_cast<GeometricFaceKind>(data_->support.index());}const std::string& GeometricFaceRef::key()const noexcept{return data_->key;}const std::string& GeometricFaceRef::definition_key()const noexcept{return data_->definition_identity?*data_->definition_identity:*data_->input->identity;}const GridFaceKey* GeometricFaceRef::grid_face()const noexcept{return data_->grid_face?&*data_->grid_face:nullptr;}const CellKey* GeometricFaceRef::cell()const noexcept{return data_->cell?&*data_->cell:nullptr;}std::optional<std::size_t> GeometricFaceRef::local_surface()const noexcept{return cell_root()?std::optional<std::size_t>(cell_root()->id()):std::nullopt;}const FacePatchSupport* GeometricFaceRef::grid_patch()const noexcept{return std::get_if<FacePatchSupport>(&data_->support);}const WholeZeroFaceSupport* GeometricFaceRef::whole_zero()const noexcept{return std::get_if<WholeZeroFaceSupport>(&data_->support);}const RootSurfaceSupport* GeometricFaceRef::cell_root()const noexcept{return std::get_if<RootSurfaceSupport>(&data_->support);}const CellPartition* GeometricFaceRef::owning_cell()const noexcept{return data_->owner?&*data_->owner:nullptr;}
std::optional<PreparationFaceId> GeometricFaceRef::preparation_id()const noexcept{return data_->input?std::optional<PreparationFaceId>(data_->id):std::nullopt;}
const PiecewiseFaceSupportRef* GeometricFaceRef::piecewise_support()const noexcept{return std::get_if<PiecewiseFaceSupportRef>(&data_->support);}
const SharedFaceSupportRef* GeometricFaceRef::shared_support()const noexcept{return std::get_if<SharedFaceSupportRef>(&data_->support);}
PreparationPointId BoundaryPointRef::id()const noexcept{return data_->id;}const GeometricFaceRef& BoundaryPointRef::face()const noexcept{return data_->face;}const std::array<BoundaryCoordinate,3>& BoundaryPointRef::coordinates()const noexcept{return data_->coordinates;}const BoundaryCarrier& BoundaryPointRef::carrier()const noexcept{return data_->carrier;}const BoundaryPointEvidence& BoundaryPointRef::evidence()const noexcept{return data_->evidence;}
PreparationAtomId BoundaryAtomRef::id()const noexcept{return data_->id;}const GeometricFaceRef& BoundaryAtomRef::face()const noexcept{return data_->face;}int BoundaryAtomRef::dimension()const noexcept{return data_->dimension;}std::size_t BoundaryAtomRef::original_boundary()const noexcept{return data_->original;}const BoundaryCarrier& BoundaryAtomRef::carrier()const noexcept{return data_->carrier;}const AreaBoundaryRef* BoundaryAtomRef::area_boundary()const noexcept{return data_->area?&*data_->area:nullptr;}const FaceRectangleBoundary* BoundaryAtomRef::rectangle_boundary()const noexcept{return data_->rectangle?&*data_->rectangle:nullptr;}const RootSurfaceSupport* BoundaryAtomRef::lifted_surface()const noexcept{return data_->surface?&*data_->surface:nullptr;}const SideLiftEvidence* BoundaryAtomRef::side_lift()const noexcept{return data_->side?&*data_->side:nullptr;}BoundaryLiftKind BoundaryAtomRef::lift()const noexcept{return data_->lift;}const std::optional<TraceKey>& BoundaryAtomRef::endpoint_trace()const noexcept{return data_->endpoint_trace;}std::optional<int> BoundaryAtomRef::parameter_axis()const noexcept{return data_->axis;}const std::optional<std::array<BoundaryPointRef,2>>& BoundaryAtomRef::endpoints()const noexcept{return data_->endpoints;}const BoundaryPointRef* BoundaryAtomRef::point()const noexcept{return data_->point?&*data_->point:nullptr;}
const BoundaryPreparationRequest& BoundaryPreparation::request()const noexcept{return data_->input->request;}const CartesianFaceAssembly& BoundaryPreparation::assembly()const noexcept{return data_->input->assembly;}const std::string& BoundaryPreparation::definition_key()const noexcept{return *data_->input->identity;}const std::vector<ScalarAnalysisRef>& BoundaryPreparation::analyses()const noexcept{return data_->analyses;}const std::vector<CanonicalEdgeAnalysis>& BoundaryPreparation::edges()const noexcept{return data_->edges;}const std::vector<GeometricFaceRef>& BoundaryPreparation::faces()const noexcept{return data_->faces;}const std::vector<BoundaryAtomRef>& BoundaryPreparation::atoms()const noexcept{return data_->atoms;}const std::vector<BoundaryPointRef>& BoundaryPreparation::points()const noexcept{return data_->points;}const std::vector<ImportedEdgeEvent>& BoundaryPreparation::edge_events()const noexcept{return data_->events;}const std::vector<OriginalBoundaryRef>& BoundaryPreparation::original_boundaries()const noexcept{return data_->originals;}const AnalysisConsumption& BoundaryPreparation::consumption()const noexcept{return data_->used;}
Result<BoundaryPreparationOutcome> prepare_cartesian_boundaries(const CheckedDefinition& d,BoundaryPreparationRequest r){detail::AnalysisWork work{r.faces.budget,{}};return detail::preparation_with_work(d,std::move(r),work);}
} // namespace algoplasma::geometry::implicit

// 2026-12-26 18:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)
