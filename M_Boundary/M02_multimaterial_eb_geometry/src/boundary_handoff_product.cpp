// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_handoff_product.hpp"
#include "cartesian_cell_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
void require(bool yes,const char* code,const char* message){
    charge_node();if(!yes)fail(code,message,"Product root fan");
}
bool same_cell(const RootSurfaceSupport& a,const RootSurfaceSupport& b){
    return CellAccess::owned(a)==CellAccess::owned(b)&&a.id()==b.id();
}
bool has(const std::vector<std::size_t>& list,std::size_t id){
    for(auto value:list){charge_node();if(value==id)return true;}return false;
}
void same_ids(const std::vector<std::size_t>& actual,const std::array<std::size_t,4>& expected,
              std::size_t count){
    require(actual.size()==count,"HANDOFF_PRODUCT_INCIDENCE","complete tensor incidence cardinality required");
    for(std::size_t i=0;i<count;++i){
        require(std::count(actual.begin(),actual.end(),expected[i])==1,
                "HANDOFF_PRODUCT_INCIDENCE","each actual boundary/coface must occur exactly once");
    }
}
bool equal(ComplexBuilder& b,const std::array<BoundaryCoordinate,3>& a,
           const std::array<BoundaryCoordinate,3>& c){
    for(int axis=0;axis<3;++axis){
        auto order=b.roots.compare(a[axis],c[axis]);
        if(order==RootOrder::Unresolved)fail("HANDOFF_PRODUCT_POINT","original endpoint equality is unproved","Product root fan");
        if(order!=RootOrder::Equal)return false;
    }return true;
}
BoundaryCoordinate exact_constant(const std::string& original_decimal){
    // BoundaryCoordinate literals are canonical exact fractions, unlike request tokens.
    charge_record(2+2*original_decimal.size());
    return BoundaryAccess::rational(text(original_rational(original_decimal,4096)));
}
}
ProductRootRectangleProof product_root_rectangle_with_work(
    const RootSurfaceSupport& root,const CellPartition& cell,RefinementExecution& e){
    e.check();
    require(current_analysis_work()==&e.work(),"HANDOFF_EXECUTION","same installed parent work required");
    charge_record(16); // Persistent proof plus fixed transient owning views, before copying handles.
    const auto context=CellAccess::owned(root);
    require(context==CellAccess::get(cell).context&&context->completeness==LineCompleteness::Complete&&
            context->route==CellRoute::MonotoneProduct&&context->monotone&&context->product&&context->selections[2],
            "HANDOFF_PRODUCT_OWNER","real complete Product root and owning cell required");
    require(root.id()<context->surfaces.size(),"HANDOFF_PRODUCT_OWNER","root ordinal must address its original cell surface");
    const auto& actual=context->surfaces[root.id()];const auto& area=root.projection();
    require(AreaAccess::owned(area)==AreaAccess::owned(actual.area)&&area.backend()==AreaBackend::Product,
            "HANDOFF_PRODUCT_OWNER","root projection must be its actual retained area");
    const auto partition=*context->product;const auto selection=*context->selections[2];
    const auto base=ProductAccess::owned(partition);const auto selected=SelectionAccess::owned(selection);
    const auto* selection_owner=std::get_if<std::shared_ptr<const SelectionData>>(&AreaAccess::owned(area)->owner);
    const auto* product_owner=std::get_if<std::shared_ptr<const ProductData>>(&selected->base);
    require(selection_owner&&*selection_owner==selected&&product_owner&&*product_owner==base&&
            partition.completeness()==LineCompleteness::Complete&&selection.completeness()==LineCompleteness::Complete,
            "HANDOFF_PRODUCT_OWNER","area, root selection and partition must share their true owner");
    const auto fiber=*context->monotone;const auto axes=context->axes;
    require(fiber.axis>=0&&fiber.axis<3&&axes[0]>=0&&axes[0]<3&&axes[1]>=0&&axes[1]<3&&
            axes[0]!=axes[1]&&axes[0]!=fiber.axis&&axes[1]!=fiber.axis&&axes==area.axes()&&axes==partition.request().axes,
            "HANDOFF_PRODUCT_AXES","actual projection axes must complement the strict fiber");
    require(fiber.increasing?fiber.derivative.lower>0:fiber.derivative.upper<0,
            "HANDOFF_PRODUCT_FIBER","original closed-cell derivative must be strictly signed");
    for(int i=0;i<2;++i){
        require(compare_parameters(area.lower()[i],context->request.lower[axes[i]])==0&&
                compare_parameters(area.upper()[i],context->request.upper[axes[i]])==0&&
                area.lower()==partition.request().lower&&area.upper()==partition.request().upper,
                "HANDOFF_PRODUCT_DOMAIN","actual projection must equal the complete cell rectangle");
    }
    require(partition.planes().size()==2,"HANDOFF_PRODUCT_ENDPOINTS","exactly the original cell_min/cell_max analyses required");
    std::array<std::size_t,2> endpoints{};std::array<bool,2> seen{};
    for(std::size_t i=0;i<partition.planes().size();++i){
        const auto& plane=partition.planes()[i];int which=plane.spec.key==TraceKey{"cell_min"}?0:plane.spec.key==TraceKey{"cell_max"}?1:-1;
        require(which>=0&&!seen[which]&&plane.analysis<partition.analyses().size(),
                "HANDOFF_PRODUCT_ENDPOINTS","ordered endpoint roles must be unique and real");
        seen[which]=true;endpoints[which]=i;const auto& analysis=partition.analyses()[plane.analysis];
        const bool physical_lower=which==0?fiber.increasing:!fiber.increasing;
        const auto& fixed=physical_lower?context->request.lower[fiber.axis]:context->request.upper[fiber.axis];
        require(plane.spec.source==context->request.source&&analysis.source==context->request.source&&
                compare_parameters(plane.spec.fixed,fixed)==0&&compare_parameters(analysis.fixed,fixed)==0,
                "HANDOFF_PRODUCT_ENDPOINTS","function-value endpoint roles must map to their actual physical planes");
        require(analysis.entire_sign==(which==0?Sign::Negative:Sign::Positive),
                "HANDOFF_PRODUCT_STRICT_ENDPOINTS","both entire closed endpoint planes must be strictly negative/positive");
    }
    // Strict entire-plane analyses yield the exact unsplit 3x3 closed tensor.
    // Validate every point/edge/coface; a lone selected 2D stratum is insufficient.
    for(const auto& axis:partition.axes()){
        require(!axis.overlay&&axis.parts.size()==3,"HANDOFF_PRODUCT_RECTANGLE","no internal zero/analysis subdivision is admitted here");
        for(std::size_t i=0;i<3;++i){const auto& part=axis.parts[i];
            require(part.id==i&&part.dimension==(i==1?1:0)&&part.request_boundary==(i!=1)&&
                    part.lower.kind==(i==2?EndpointKind::RequestUpper:EndpointKind::RequestLower)&&
                    part.upper.kind==(i==0?EndpointKind::RequestLower:EndpointKind::RequestUpper),
                    "HANDOFF_PRODUCT_RECTANGLE","all axis parts must retain the true rectangle ends");
        }
    }
    require(partition.strata().size()==9&&partition.supports().size()==9&&partition.zero_layers().empty(),
            "HANDOFF_PRODUCT_RECTANGLE","complete closed rectangle tensor required");
    for(std::size_t u=0;u<3;++u)for(std::size_t v=0;v<3;++v){
        const auto id=3*u+v;const auto& stratum=partition.strata()[id];const auto& support=partition.supports()[id];
        const int dimension=int(u==1)+int(v==1);
        require(stratum.id==id&&stratum.dimension==dimension&&stratum.request_interior==(dimension==2)&&
                support.stratum==id&&support.axis_parts==std::array<std::size_t,2>{u,v},
                "HANDOFF_PRODUCT_RECTANGLE","every true point/edge/interior record must be present once");
        require(stratum.signs.size()==2,"HANDOFF_PRODUCT_ENDPOINTS","all closed strata require both original endpoint signs");
        std::array<std::size_t,2> roles{};
        for(const auto& sign:stratum.signs)require((sign.trace==TraceKey{"cell_min"}&&sign.sign==Sign::Negative)||
                (sign.trace==TraceKey{"cell_max"}&&sign.sign==Sign::Positive),
                "HANDOFF_PRODUCT_STRICT_ENDPOINTS","no zero or unresolved lower-dimensional trace may be omitted");
        for(const auto& sign:stratum.signs){charge_node();++roles[sign.trace==TraceKey{"cell_min"}?0:1];}
        require(roles[0]==1&&roles[1]==1,"HANDOFF_PRODUCT_ENDPOINTS","both distinct original endpoint roles must be retained");
        std::array<std::size_t,4> boundary{},cofaces{};std::size_t nb=0,nc=0;
        if(u==1){boundary[nb++]=id-3;boundary[nb++]=id+3;}else cofaces[nc++]=3+v;
        if(v==1){boundary[nb++]=id-1;boundary[nb++]=id+1;}else cofaces[nc++]=3*u+1;
        same_ids(stratum.boundary,boundary,nb);same_ids(stratum.cofaces,cofaces,nc);
    }
    require(area.component()==actual.component&&selection.components().size()==1&&area.component()==0&&
            selection.components()[0].strata.size()==1&&selection.components()[0].strata[0]==4&&selected->membership.size()==9&&
            selected->membership[4]==0&&selection.boundary().size()==8,
            "HANDOFF_PRODUCT_SELECTION","one complete interior and all eight true closure cells required");
    for(std::size_t id=0;id<9;++id)if(id!=4){
        require(!selected->membership[id],"HANDOFF_PRODUCT_SELECTION","request boundary is closure, not an internal seam");
        std::size_t count=0;for(const auto& b:selection.boundary()){charge_node();if(b.stratum==id){++count;require(b.components.size()==1&&b.components[0]==0,"HANDOFF_PRODUCT_SELECTION","all closed strata associate this actual component");}}
        require(count==1,"HANDOFF_PRODUCT_SELECTION","no omitted or duplicated closure stratum allowed");
    }
    require(actual.negative<context->regions.size()&&actual.positive<context->regions.size()&&
            context->regions[actual.negative].sign==Sign::Negative&&context->regions[actual.positive].sign==Sign::Positive,
            "HANDOFF_PRODUCT_SIDES","root retains its two true original sign regions");
    const int determinant=((axes[0]==0&&axes[1]==1&&fiber.axis==2)||
                           (axes[0]==1&&axes[1]==2&&fiber.axis==0)||
                           (axes[0]==2&&axes[1]==0&&fiber.axis==1))?1:-1;
    return {root,partition,selection,area.component(),endpoints,axes,fiber,determinant*(fiber.increasing?1:-1)};
}
std::shared_ptr<const ProductRootFanData> product_root_fan_with_work(
    ComplexBuilder& b,const GeometricFaceRef& face,const BoundaryVertexRef& vertex,
    const std::vector<FacePointBranch>& branches,const std::vector<HandoffAtomEnd>* supplied){
    auto& context=*b.handoff;auto& e=context.execution;e.check();
    require(context.ledger&&face.kind()==GeometricFaceKind::CellRoot&&face.cell_root()&&face.owning_cell()&&
            BoundaryAccess::get(face).input==BoundaryAccess::input(b.preparation()),
            "HANDOFF_PRODUCT_OWNER","this construction's actual CellRoot owner required");
    auto rectangle=product_root_rectangle_with_work(*face.cell_root(),*face.owning_cell(),e);
    const auto base=ProductAccess::owned(rectangle.partition);std::optional<std::size_t> corner;
    for(const auto& origin:vertex.origins()){
        charge_node();if(BoundaryAccess::owned(origin.face())!=BoundaryAccess::owned(face))continue;
        const auto& fact=origin.evidence();
        require(fact.kind==BoundaryOriginKind::FiberCornerLift&&fact.product&&ProductAccess::owned(*fact.product)==base&&
                fact.stratum&&*fact.stratum<9&&fact.lifted_surface&&same_cell(*fact.lifted_surface,rectangle.root),
                "HANDOFF_PRODUCT_CORNER","real same-owner Product corner lift evidence required");
        const auto id=*fact.stratum;require(rectangle.partition.strata()[id].dimension==0&&
                (!corner||*corner==id),"HANDOFF_PRODUCT_CORNER","all aliases must name the same true rectangle corner");
        corner=id;
    }
    require(corner.has_value(),"HANDOFF_PRODUCT_CORNER","no genuine same-face lifted corner origin");
    const auto uv=rectangle.partition.supports()[*corner].axis_parts;
    for(int i=0;i<2;++i){const auto expected=exact_constant(uv[i]==0?rectangle.root.projection().lower()[i]:rectangle.root.projection().upper()[i]);
        require(b.roots.compare(vertex.coordinates()[rectangle.axes[i]],expected)==RootOrder::Equal,
                "HANDOFF_PRODUCT_CORNER","actual physical point must lie on both exact rectangle ends");}
    const std::array<std::size_t,2> edges{3+uv[1],3*uv[0]+1};
    struct End {const BoundaryAtomRef* atom=nullptr;std::size_t end=0;};std::array<End,2> expected{};
    for(const auto& atom:b.preparation().atoms()){
        charge_node();if(BoundaryAccess::owned(atom.face())!=BoundaryAccess::owned(face)||atom.dimension()!=1)continue;
        const auto* boundary=atom.area_boundary();
        require(atom.lift()==BoundaryLiftKind::SideRoot&&atom.endpoints()&&atom.side_lift()&&atom.parameter_axis()&&boundary&&
                boundary->product_partition()&&ProductAccess::owned(*boundary->product_partition())==base&&
                boundary->product_support()&&has(boundary->associated_components(),rectangle.component),
                "HANDOFF_PRODUCT_ATOM","each original rectangle edge must retain its actual Product SideRoot support");
        const auto stratum=boundary->product_support()->stratum;
        if(stratum!=edges[0]&&stratum!=edges[1])continue;
        const auto slot=std::size_t(stratum==edges[1]);
        require(!expected[slot].atom&&same_cell(atom.side_lift()->surface,rectangle.root)&&
                *atom.parameter_axis()==rectangle.axes[slot],
                "HANDOFF_PRODUCT_ATOM","each incident full edge must have one real native parameter and root owner");
        std::size_t hits=0,end=0;for(std::size_t i=0;i<2;++i){e.reserve(RefinementCapacity::Candidates);
            if(equal(b,(*atom.endpoints())[i].coordinates(),vertex.coordinates())){++hits;end=i;}}
        require(hits==1&&end==(uv[slot]==0?0u:1u),"HANDOFF_PRODUCT_ENDPOINT","exact native end must be the real corner occurrence");
        for(std::size_t i=0;i<2;++i)require(b.roots.compare((*atom.endpoints())[i].coordinates()[rectangle.axes[slot]],
                exact_constant(i?rectangle.root.projection().upper()[slot]:rectangle.root.projection().lower()[slot]))==RootOrder::Equal,
                "HANDOFF_PRODUCT_EDGE_DOMAIN","native edge must cover the complete positive-length rectangle side");
        expected[slot]={&atom,end};
    }
    require(expected[0].atom&&expected[1].atom,"HANDOFF_PRODUCT_COVERAGE","both true incident native edge ends required");
    if(supplied){
        require(supplied->size()==2,"HANDOFF_PRODUCT_COVERAGE","complete native endpoint occurrence set required");
        for(const auto& x:expected){std::size_t count=0;for(const auto& row:*supplied){e.reserve(RefinementCapacity::Candidates);count+=row.input==0&&row.atom==x.atom->id().value&&row.end==x.end;}
            require(count==1,"HANDOFF_PRODUCT_COVERAGE","native ends must have exactly one occurrence each");}
    }
    require(branches.size()==2,"HANDOFF_PRODUCT_BRANCH","one complete corner sector requires two formal branch occurrences");
    e.reserve(RefinementCapacity::Proofs);
    charge_record(3);auto proof=std::make_shared<ProductRootFanData>(ProductRootFanData{std::move(rectangle),*corner,{}});
    e.reserve(RefinementCapacity::PointUses,2);proof->ends.reserve(2);std::array<bool,2> seen{};
    const auto& ledger=HandoffAccess::get(*context.ledger);
    for(const auto& branch:branches){
        e.reserve(RefinementCapacity::Candidates);
        require(branch.use.value<b.out.uses.size()&&branch.end_occurrence<2,"HANDOFF_PRODUCT_BRANCH","formal branch address must be real");
        const auto& use=b.out.uses[branch.use.value];const auto& ends=use.curve.end_occurrences();
        require(BoundaryAccess::owned(use.face)==BoundaryAccess::owned(face)&&ends&&
                ComplexAccess::get((*ends)[branch.end_occurrence].vertex).input==b.out.input&&
                (*ends)[branch.end_occurrence].vertex.id()==vertex.id()&&use.pieces.size()==1,
                "HANDOFF_PRODUCT_BRANCH","same-owner complete single-native-edge formal occurrence required");
        const auto& piece=use.pieces[0];const auto& atom=piece.atom();
        std::size_t slot=2;for(std::size_t i=0;i<2;++i)if(BoundaryAccess::owned(atom)==BoundaryAccess::owned(*expected[i].atom))slot=i;
        require(slot<2&&!seen[slot],"HANDOFF_PRODUCT_COVERAGE","formal branches must bijectively cover both real native ends");seen[slot]=true;
        require(atom.id().value<ledger.side_by_atom.size()&&ledger.side_by_atom[atom.id().value],
                "HANDOFF_PRODUCT_SIDE","actual full canonical side binding is required");
        const auto side=ledger.sides.at(*ledger.side_by_atom[atom.id().value]);const auto& binding=side.get();
        require(BoundaryAccess::owned(binding.original)==BoundaryAccess::owned(atom)&&
                BoundaryAccess::input(binding.owner)==BoundaryAccess::input(b.preparation())&&binding.match.certificate&&
                binding.canonical_face.source()==proof->rectangle.root.gradient_source()&&
                binding.canonical_face.ordinary_partition()&&binding.canonical_face.ordinary_partition()->completeness()==LineCompleteness::Complete&&
                binding.canonical_face.ordinary_partition()->monotonicity(),
                "HANDOFF_PRODUCT_SIDE","retain the existing whole-image same-source canonical strict-fiber proof");
        const auto native_end=expected[slot].end;const int direction=piece.parameter_direction();
        require((direction==1||direction==-1)&&(piece.chart().direction()==1||piece.chart().direction()==-1)&&
                piece.curve().id()==use.curve.id()&&piece.correspondence(),
                "HANDOFF_PRODUCT_DIRECTION","actual restriction/native/chart direction proof required");
        const auto chart_end=direction==1?native_end:1-native_end;
        require((*ends)[branch.end_occurrence].chart==piece.chart_index()&&
                ((*ends)[branch.end_occurrence].end==ChartEnd::Upper)==bool(chart_end),
                "HANDOFF_PRODUCT_DIRECTION","canonical complete endpoint must match its transported real native end");
        for(std::size_t i=0;i<2;++i)require(b.roots.compare(piece.original_domain()[i],(*atom.endpoints())[i].coordinates()[*atom.parameter_axis()])==RootOrder::Equal,
                "HANDOFF_PRODUCT_EDGE_DOMAIN","formal restriction covers the entire original finite edge");
        const int ccw=slot==0?(uv[1]==0?1:-1):(uv[0]==2?1:-1);
        const int oriented=ccw*proof->rectangle.orientation;
        proof->ends.push_back({branch,atom,native_end,edges[slot],side,oriented,oriented*direction*piece.chart().direction()});
    }
    require(seen[0]&&seen[1],"HANDOFF_PRODUCT_COVERAGE","complete formal/native endpoint inverse required");
    const auto& a=proof->ends[0];const auto& c=proof->ends[1];
    require(a.boundary_direction*(a.atom_end?1:-1)==-c.boundary_direction*(c.atom_end?1:-1),
            "HANDOFF_PRODUCT_SECTOR","one true rectangle sector must have one incoming and one outgoing occurrence");
    return proof;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
