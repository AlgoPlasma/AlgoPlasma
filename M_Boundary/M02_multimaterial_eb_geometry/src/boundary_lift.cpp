// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_preparation_detail.hpp"
#include "regular_cell_section.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
struct Vertex {std::optional<std::array<BoundaryCoordinate,2>> point;BoundaryPointEvidence evidence;std::vector<TraceSign> signs;};
const StratifiedCell& stratum(const AreaBoundaryRef& b,std::size_t entity){
    if(auto p=b.product_partition())return p->strata().at(entity);
    if(auto p=b.affine_partition())return p->strata().at(entity);
    if(auto p=b.algebraic_partition())return p->strata().at(entity);
    fail("BOUNDARY_D_OWNER","D boundary requires an actual accepted owner","D lift");
}
Vertex vertex(BoundaryBuilder& b,const AreaBoundaryRef& boundary,std::size_t id){
    Vertex out;out.evidence.area_boundary=boundary;out.evidence.stratum=id;const auto& s=stratum(boundary,id);if(s.dimension!=0)fail("BOUNDARY_D_POINT","D vertex must be an original zero-dimensional stratum","D lift");charge_record(s.signs.size());out.signs=s.signs;
    if(auto p=boundary.product_partition()){out.evidence.product=*p;out.evidence.kind=BoundaryOriginKind::ProductStratum;out.point=b.product_point(*p,id,out.evidence);}
    else if(auto p=boundary.affine_partition()){out.evidence.affine=*p;out.evidence.kind=BoundaryOriginKind::AffineStratum;const auto& coords=p->supports().at(id).vertices;if(coords.size()!=1)fail("BOUNDARY_D_POINT","original affine point must have one exact vertex","D lift");std::array<BoundaryCoordinate,2> q;for(int a=0;a<2;++a)q[a]=b.rational(coords.front().coordinates[a]);out.point=std::move(q);}
    else {out.evidence.algebraic=*boundary.algebraic_partition();out.evidence.kind=BoundaryOriginKind::AlgebraicStratum;}
    return out;
}
std::optional<TraceKey> zero_endpoint(const std::vector<TraceSign>& signs){std::optional<TraceKey> out;for(const auto& s:signs)if((s.trace==TraceKey{"cell_min"}||s.trace==TraceKey{"cell_max"})&&s.sign==Sign::Zero){if(out)fail("BOUNDARY_D_ENDPOINT_INVARIANT","strictly monotone fiber cannot have both endpoint values zero","D lift");out=s.trace;}return out;}
}
PhysicalRectangle endpoint_rectangle(const GeometricFaceRef& face,TraceKey trace){
    const auto& cell=*face.owning_cell();auto mono=*cell.monotonicity();bool upper=(trace==TraceKey{"cell_max"})==mono.increasing;auto rect=cell_rectangle(face,mono.axis,upper);bool found=false;
    auto verify=[&](const auto& planes){for(const auto& p:planes)if(p.spec.key==trace){if(p.spec.source!=cell.request().source||!same_coordinate(p.spec.fixed,rect.chart.fixed))fail("BOUNDARY_D_ENDPOINT_ADDRESS","accepted endpoint role differs from actual physical endpoint","D lift");found=true;}};
    if(cell.product_partition())verify(cell.product_partition()->planes());else if(cell.affine_partition())verify(cell.affine_partition()->planes());else if(cell.algebraic_partition())verify(cell.algebraic_partition()->planes());
    if(!found)fail("BOUNDARY_D_ENDPOINT_ADDRESS","root cell lacks its actual accepted endpoint role","D lift");
    return rect;
}
namespace {
BoundaryPointRef lift_vertex(BoundaryBuilder& b,const GeometricFaceRef& face,const AreaBoundaryRef& boundary,std::size_t id){
    auto v=vertex(b,boundary,id);const auto& cell=*face.owning_cell();auto axes=cell.projection_axes();auto fiber=cell.monotonicity()->axis;v.evidence.lifted_surface=*face.cell_root();
    if(auto trace=zero_endpoint(v.signs)){
        auto rect=endpoint_rectangle(face,*trace);v.evidence.kind=BoundaryOriginKind::EndpointLift;v.evidence.endpoint_trace=*trace;
        if(v.evidence.algebraic){v.evidence.joint=b.adopt_joint(boundary,id,rect.chart,*trace);auto p=b.joint_coordinates(*v.evidence.joint);auto carrier=joint_carrier(rect,*v.evidence.joint);return b.point(face,std::move(p),std::move(carrier),std::move(v.evidence));}
        if(!v.point)fail("BOUNDARY_D_POINT","original endpoint coordinates are missing","D lift");
        auto p=embed_coordinates(b,rect.chart,*v.point);auto carrier=point_carrier(rect,p);return b.point(face,std::move(p),std::move(carrier),std::move(v.evidence));
    }
    // Original D vertices outside the endpoint zero sets are true projection
    // corners. Later cross-chart auxiliary cuts belong to common refinement.
    if(v.evidence.algebraic){std::array<int,2> sides{-1,-1};const auto& p=*v.evidence.algebraic;for(auto edge:p.supports().at(id).request_edges){auto [axis,upper]=edge_coordinate(edge);sides[axis]=upper?1:0;}
        if(sides[0]<0||sides[1]<0)fail("BOUNDARY_D_CORNER","original non-endpoint algebraic D vertex lacks literal corner evidence","D lift");
        std::array<BoundaryCoordinate,2> q;for(int a=0;a<2;++a)q[a]=b.rational(original_coordinate(sides[a]?p.request().upper[a]:p.request().lower[a]));v.point=std::move(q);}
    if(!v.point)fail("BOUNDARY_D_CORNER","projection corner coordinates are missing","D lift");
    std::array<bool,2> upper{};for(int a=0;a<2;++a){auto q=(*v.point)[a].rational();if(!q)fail("BOUNDARY_D_CORNER","non-endpoint D vertex must be a literal projection corner","D lift");Rational x(*q);if(x==original_rational(cell.request().lower[axes[a]],4096))upper[a]=false;else if(x==original_rational(cell.request().upper[axes[a]],4096))upper[a]=true;else fail("BOUNDARY_D_CORNER","interior D vertex has no supported lifting certificate","D lift");}
    Sign minimum=Sign::Unresolved,maximum=Sign::Unresolved;for(const auto& s:v.signs){if(s.trace==TraceKey{"cell_min"})minimum=s.sign;if(s.trace==TraceKey{"cell_max"})maximum=s.sign;}if(minimum!=Sign::Negative||maximum!=Sign::Positive)fail("BOUNDARY_D_CORNER_SIGNS","corner fiber needs actual ordered strict endpoint evidence","D lift");
    const auto& key=*face.cell();GridEdgeKey edge{key.grid,key.version,key.layer,fiber,key.index[fiber],{key.index[axes[0]]+(upper[0]?1:0),key.index[axes[1]]+(upper[1]?1:0)}};b.location.edge=edge;auto found=b.edge_cache.find(edge_address(edge));if(found==b.edge_cache.end())fail("BOUNDARY_D_CORNER_EDGE","canonical fiber edge is missing","D lift");auto analysis=b.out.edges.at(found->second).analysis;if(analysis.partition().roots().size()!=1)fail("BOUNDARY_D_CORNER_ROOT","accepted monotone corner fiber requires exactly one complete original edge root","D lift");auto root=b.root(analysis,0);const auto& record=analysis.partition().roots()[0];if(record.request_lower||record.request_upper)fail("BOUNDARY_D_CORNER_ROOT","strict endpoint signs cannot have an endpoint root","D lift");
    std::array<BoundaryCoordinate,3> p;for(int a=0;a<2;++a)p[axes[a]]=(*v.point)[a];p[fiber]=b.coordinate(root);v.evidence.kind=BoundaryOriginKind::FiberCornerLift;charge_record();v.evidence.roots.push_back(root);auto point=b.point(face,std::move(p),edge,std::move(v.evidence));b.location.edge.reset();return point;
}
int parameter_axis(const AreaBoundaryRef& b,const CellPartition& cell){
    if(auto p=b.product_partition()){const auto& parts=b.product_support()->axis_parts;for(int a=0;a<2;++a)if(p->axes()[a].parts[parts[a]].dimension==1)return cell.projection_axes()[a];}
    else if(b.affine_partition()){const auto& points=b.affine_support()->vertices;for(int a=0;a<2;++a)if(points[0].coordinates[a]!=points[1].coordinates[a])return cell.projection_axes()[a];}
    else if(auto p=b.algebraic_partition()){const auto& arc=p->supports().at(b.entity()).arc;if(arc)return p->request().axes[arc->vertical?1:0];}
    fail("BOUNDARY_D_PARAMETER","one-dimensional D stratum has no varying parameter axis","D lift");
}
std::array<std::size_t,2> endpoint_ids(const AreaBoundaryRef& b){
    if(auto p=b.algebraic_partition()){const auto& arc=p->supports().at(b.entity()).arc;if(!arc)fail("BOUNDARY_D_BOUNDARY","original D arc support is missing","D lift");return arc->endpoints;}
    const auto& s=*b.stratum();if(s.boundary.size()!=2)fail("BOUNDARY_D_BOUNDARY","original D edge requires two actual endpoints","D lift");return {s.boundary[0],s.boundary[1]};
}

BoundaryPointRef ordinary_lift_point(BoundaryBuilder& b,const GeometricFaceRef& face,const AreaBoundaryRef& boundary,
    const RegularCellLiftPoint& lift,const RegularCellSection& section,const PhysicalRectangle& cap){
    const auto& plane=section.caps[section.cut_end()];
    const auto& original=plane.boundary_points().at(lift.planar_point);
    const auto axis=section.fiber.axis;
    const auto axes=cap.chart.axes;
    BoundaryPointEvidence evidence;
    evidence.area_boundary=boundary;evidence.ordinary=plane;evidence.ordinary_point=original.id;
    evidence.lifted_surface=*face.cell_root();evidence.endpoint_trace=lift.endpoint;
    charge_record(original.curves.size());evidence.branches=original.curves;
    std::array<BoundaryCoordinate,3> physical;
    for(auto tangent:axes){
        const auto& coordinate=lift.coordinates[tangent];
        if(coordinate.decimal){
            physical[tangent]=b.rational(original_coordinate(*coordinate.decimal));
            continue;
        }
        std::optional<ScalarRootRef> lifted_root;
        for(const auto& root:original.roots)for(const auto& trace:plane.boundary_traces()){
            charge_node();
            if(trace.trace==root.trace&&trace.partition.request().binding.axis==tangent)
                lifted_root=b.root(b.adopt(trace.partition),root.root.id);
        }
        if(!coordinate.root||!lifted_root)
            fail("BOUNDARY_D_ORDINARY_POINT","the B1 cap point lacks its original physical side root","D ordinary lift");
        charge_record();evidence.roots.push_back(*lifted_root);
        physical[tangent]=b.coordinate(*lifted_root);
    }
    if(lift.endpoint){
        if(!lift.coordinates[axis].decimal||!same_coordinate(*lift.coordinates[axis].decimal,cap.chart.fixed))
            fail("BOUNDARY_D_ORDINARY_POINT","an endpoint lift must be on its actual physical cap","D ordinary lift");
        physical[axis]=b.rational(original_coordinate(*lift.coordinates[axis].decimal));
        evidence.kind=BoundaryOriginKind::EndpointLift;
        const auto carrier=point_carrier(cap,physical);
        return b.point(face,std::move(physical),carrier,std::move(evidence));
    }
    std::array<bool,2> upper;
    for(std::size_t i=0;i<axes.size();++i){
        const auto& coordinate=lift.coordinates[axes[i]].decimal;
        if(!coordinate)fail("BOUNDARY_D_ORDINARY_CORNER","an open fiber corner requires literal original projection coordinates","D ordinary lift");
        upper[i]=same_coordinate(*coordinate,cap.chart.upper[i]);
        if(!upper[i]&&!same_coordinate(*coordinate,cap.chart.lower[i]))
            fail("BOUNDARY_D_ORDINARY_CORNER","an open fiber corner must be on the original grid boundary","D ordinary lift");
    }
    const auto& cell=*face.cell();
    const GridEdgeKey edge{cell.grid,cell.version,cell.layer,axis,cell.index[axis],
        {cell.index[axes[0]]+upper[0],cell.index[axes[1]]+upper[1]}};
    b.location.edge=edge;
    const auto found=b.edge_cache.find(edge_address(edge));
    if(found==b.edge_cache.end())
        fail("BOUNDARY_D_CORNER_EDGE","original physical corner fiber is missing from the grid edge inventory","D ordinary lift");
    const auto& analysis=b.out.edges.at(found->second).analysis;
    const auto& roots=analysis.partition().roots();
    if(roots.size()!=1||roots[0].request_lower||roots[0].request_upper)
        fail("BOUNDARY_D_CORNER_ROOT","original strictly bracketed corner fiber must own one interior root","D ordinary lift");
    const auto root=b.root(analysis,0);
    physical[axis]=b.coordinate(root);
    charge_record();evidence.roots.push_back(root);evidence.kind=BoundaryOriginKind::FiberCornerLift;
    auto point=b.point(face,std::move(physical),edge,std::move(evidence));
    b.location.edge.reset();
    return point;
}

BoundaryLiftKind ordinary_lift_kind(const std::optional<TraceKey>& endpoint) {
    return endpoint?(*endpoint==TraceKey{"cell_min"}?BoundaryLiftKind::MinimumEndpoint:BoundaryLiftKind::MaximumEndpoint):
        BoundaryLiftKind::CornerRoot;
}

void lift_ordinary_boundaries(BoundaryBuilder& b,const GeometricFaceRef& face,const CellContext& cell){
    const auto& section=*cell.ordinary;
    const auto cap=cell_rectangle(face,section.fiber.axis,section.cut_end()==1);
    const auto root=face.cell_root();
    std::size_t index=0;
    for(const auto& boundary:root->projection_boundary()){
        b.location.stage="D ordinary boundary lift";b.location.original_boundary=index++;
        const auto lift=regular_cell_lift_with_work(cell,section,boundary,b.work,false);
        auto first=ordinary_lift_point(b,face,boundary,*lift.points[0],section,cap);
        if(boundary.dimension()==0){
            b.atom({{},face,0,first.carrier(),boundary,{},*root,ordinary_lift_kind(lift.endpoint),lift.endpoint,{},{},first});
            continue;
        }
        auto last=ordinary_lift_point(b,face,boundary,*lift.points[1],section,cap);
        std::array ends{std::move(first),std::move(last)};
        if(lift.side){
            const auto [tangent,upper]=edge_coordinate(*lift.side);
            const auto side=cell_rectangle(face,cap.chart.axes[tangent],upper);
            auto evidence=side_evidence(b,face,boundary,side,lift.parameter_axis,ends);
            b.atom({{},face,1,side.key,boundary,{},*root,BoundaryLiftKind::SideRoot,{},lift.parameter_axis,
                std::move(ends),{},0,std::move(evidence)});
        }else{
            b.atom({{},face,1,cap.key,boundary,{},*root,ordinary_lift_kind(lift.endpoint),lift.endpoint,
                lift.parameter_axis,std::move(ends),{}});
        }
    }
}
}
void lift_root_boundaries(BoundaryBuilder& b,const GeometricFaceRef& face){
    const auto& cell=*face.owning_cell();if(!cell.monotonicity())fail("BOUNDARY_D_MONOTONE","root lifting requires actual accepted cell monotonicity","D lift");auto root=face.cell_root();b.location.cell=*face.cell();std::size_t index=0;
    const auto& context=*CellAccess::get(cell).context;
    if(context.ordinary){
        lift_ordinary_boundaries(b,face,context);
        b.location.cell.reset();
        return;
    }
    for(const auto& boundary:root->projection_boundary()){
        b.location.stage="D boundary lift";b.location.original_boundary=index++;const auto& s=*boundary.stratum();auto trace=zero_endpoint(s.signs);
        if(s.dimension==0){auto p=lift_vertex(b,face,boundary,s.id);auto kind=p.evidence().endpoint_trace?(*p.evidence().endpoint_trace==TraceKey{"cell_min"}?BoundaryLiftKind::MinimumEndpoint:BoundaryLiftKind::MaximumEndpoint):BoundaryLiftKind::CornerRoot;b.atom({{},face,0,p.carrier(),boundary,{},*root,kind,p.evidence().endpoint_trace,{},{},p});continue;}
        if(s.dimension!=1)fail("BOUNDARY_D_BOUNDARY","D boundary must contain true point/open-edge strata","D lift");
        auto ids=endpoint_ids(boundary);auto a=lift_vertex(b,face,boundary,ids[0]),z=lift_vertex(b,face,boundary,ids[1]);BoundaryCarrier carrier;BoundaryLiftKind kind;auto axis=parameter_axis(boundary,cell);std::optional<PhysicalRectangle> side;
        if(trace){auto rect=endpoint_rectangle(face,*trace);carrier=interval_carrier(rect,boundary.request_edges());kind=*trace==TraceKey{"cell_min"}?BoundaryLiftKind::MinimumEndpoint:BoundaryLiftKind::MaximumEndpoint;if(a.evidence().endpoint_trace!=trace||z.evidence().endpoint_trace!=trace)fail("BOUNDARY_D_ENDPOINT_CONTINUITY","endpoint-zero open edge must keep its role in the closure","D lift");}
        else {if(boundary.request_edges().size()!=1)fail("BOUNDARY_D_SIDE","non-endpoint D open boundary must be a projection request edge","D lift");auto [fixed,upper]=edge_coordinate(boundary.request_edges().front());side=cell_rectangle(face,cell.projection_axes()[fixed],upper);carrier=side->key;kind=BoundaryLiftKind::SideRoot;}
        PreparationAtomData atom{{},face,1,std::move(carrier),boundary,{},*root,kind,trace,axis,std::array<BoundaryPointRef,2>{a,z},{}};
        if(side)atom.side=side_evidence(b,face,boundary,*side,axis,*atom.endpoints);
        b.atom(std::move(atom));
    }
    b.location.cell.reset();
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
