// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_preparation_detail.hpp"
#include "adaptive_mother_skeleton.hpp"
#include <algorithm>
#include <limits>
namespace algoplasma::geometry::implicit::detail {
namespace {
std::array<int,2> tangents(int axis){std::array<int,2> out{};int n=0;for(int a=0;a<3;++a)if(a!=axis)out[n++]=a;return out;}
std::size_t product_size(std::size_t a,std::size_t b){if(b&&a>std::numeric_limits<std::size_t>::max()/b)fail("BOUNDARY_EDGE_BUDGET","edge count overflows before allocation","edge registry");return a*b;}
int position(const BoundaryCoordinate& p,int axis,const std::string& lower,const std::string& upper){
    if(auto q=p.rational()){Rational v(*q),lo=original_rational(lower,4096),hi=original_rational(upper,4096);if(v<lo||v>hi)fail("BOUNDARY_CARRIER_RANGE","exact coordinate is outside its physical grid interval","carrier");return v==lo?0:v==hi?1:-1;}
    if(p.joint())fail("BOUNDARY_JOINT_CARRIER","joint coordinates require their original rectangle evidence","carrier");
    const auto& ref=*p.root();auto analysis=ref.analysis();if(analysis.binding().axis!=axis||!same_coordinate(analysis.binding().lower,lower)||!same_coordinate(analysis.binding().upper,upper))fail("BOUNDARY_CARRIER_ROOT","coordinate root must have this physical axis and exact full interval","carrier");
    const auto& root=analysis.partition().roots().at(ref.ordinal());return root.request_lower?0:root.request_upper?1:-1;
}
BoundaryPointRef ordinary_point(BoundaryBuilder& b,const GeometricFaceRef& face,const AreaBoundaryRef& boundary,const PlanarPartition& plane,std::size_t id){
    const auto& p=plane.boundary_points().at(id);BoundaryPointEvidence evidence;evidence.kind=BoundaryOriginKind::OrdinaryPoint;evidence.area_boundary=boundary;evidence.ordinary=plane;evidence.ordinary_point=id;charge_record(p.curves.size());evidence.branches=p.curves;std::array<BoundaryCoordinate,2> coords;
    for(int a=0;a<2;++a){if(p.coordinates[a].decimal){coords[a]=b.rational(original_coordinate(*p.coordinates[a].decimal));continue;}
        bool found=false;for(const auto& original:p.roots)for(const auto& trace:plane.boundary_traces())if(trace.trace==original.trace&&trace.partition.request().binding.axis==plane.request().axes[a]){
            auto analysis=b.adopt(trace.partition);auto root=b.root(analysis,original.root.id);coords[a]=b.coordinate(root);charge_record();evidence.roots.push_back(root);found=true;break;}
        if(!found)fail("BOUNDARY_ORDINARY_POINT","point coordinate lacks its matching original axis/trace analysis","ordinary point");
    }
    // Keep all original roots, including corner roots with literal coordinates.
    for(const auto& original:p.roots)for(const auto& trace:plane.boundary_traces())if(trace.trace==original.trace){auto root=b.root(b.adopt(trace.partition),original.root.id);charge_record();evidence.roots.push_back(root);break;}
    auto rect=face_rectangle(face);auto physical=embed_coordinates(b,rect.chart,coords);auto carrier=point_carrier(rect,physical);return b.point(face,std::move(physical),std::move(carrier),std::move(evidence));
}
BoundaryPointRef interval_point(BoundaryBuilder& b,const GeometricFaceRef& face,const AreaBoundaryRef& boundary,EndpointRef endpoint){
    const auto& trace=*boundary.ordinary_trace();auto analysis=b.adopt(trace.partition);auto edge=edge_coordinate(trace.edge);int active=1-edge.first;std::array<BoundaryCoordinate,2> p;auto rect=face_rectangle(face);
    p[edge.first]=b.rational(original_coordinate(edge.second?rect.chart.upper[edge.first]:rect.chart.lower[edge.first]));p[active]=b.endpoint(analysis,endpoint);
    BoundaryPointEvidence evidence;evidence.kind=BoundaryOriginKind::IntervalEndpoint;evidence.area_boundary=boundary;evidence.line=trace.partition;evidence.line_endpoint=endpoint;if(endpoint.kind==EndpointKind::Root){charge_record();evidence.roots.push_back(b.root(analysis,endpoint.root));}
    auto physical=embed_coordinates(b,rect.chart,p);auto carrier=point_carrier(rect,physical);return b.point(face,std::move(physical),std::move(carrier),std::move(evidence));
}
BoundaryPointRef rectangle_point(BoundaryBuilder& b,const GeometricFaceRef& face,const FaceRectangleBoundary& boundary,std::size_t vertex){
    std::array<BoundaryCoordinate,3> p;for(int a=0;a<3;++a)p[a]=b.rational(original_coordinate(boundary.vertices.at(vertex)[a]));BoundaryPointEvidence evidence;evidence.kind=BoundaryOriginKind::WholeZeroBoundary;evidence.whole_zero=*face.whole_zero();evidence.rectangle=boundary;evidence.rectangle_vertex=vertex;
    auto carrier=point_carrier(face_rectangle(face),p);return b.point(face,std::move(p),std::move(carrier),std::move(evidence));
}
}
PhysicalRectangle face_rectangle(const GeometricFaceRef& face){if(auto p=face.grid_patch())return {p->key(),p->chart()};if(auto p=face.whole_zero())return {p->key(),p->chart()};fail("BOUNDARY_FACE_CHART","cell root needs a proved physical boundary chart","carrier");}
PhysicalRectangle cell_rectangle(const GeometricFaceRef& face,int axis,bool upper){
    if(!face.cell()||!face.owning_cell())fail("BOUNDARY_CELL_CHART","root face lacks its owning cell","carrier");
    const auto& cell=*face.cell();const auto& r=face.owning_cell()->request();auto t=tangents(axis);
    GridFaceKey key{cell.grid,cell.version,cell.layer,axis,cell.index[axis]+(upper?1:0),{cell.index[t[0]],cell.index[t[1]]}};return {key,{axis,t,upper?r.upper[axis]:r.lower[axis],{r.lower[t[0]],r.lower[t[1]]},{r.upper[t[0]],r.upper[t[1]]}}};
}
GridEdgeKey rectangle_edge(const PhysicalRectangle& r,RectangleEdge edge){auto [fixed,upper]=edge_coordinate(edge);int axis=r.chart.axes[1-fixed];std::array<std::int64_t,3> index{};index[r.chart.normal_axis]=r.key.fixed_index;index[r.chart.axes[fixed]]=r.key.tangent_index[fixed]+(upper?1:0);index[axis]=r.key.tangent_index[1-fixed];auto t=tangents(axis);return {r.key.grid,r.key.version,r.key.layer,axis,index[axis],{index[t[0]],index[t[1]]}};}
BoundaryCarrier interval_carrier(const PhysicalRectangle& r,const std::vector<RectangleEdge>& edges){if(edges.empty())return r.key;if(edges.size()!=1)fail("BOUNDARY_INTERVAL_CARRIER","open one-dimensional boundary cannot lie on two rectangle edges","carrier");return rectangle_edge(r,edges.front());}
BoundaryCarrier point_carrier(const PhysicalRectangle& r,const std::array<BoundaryCoordinate,3>& p){
    for(const auto& coordinate:p)if(auto joint=coordinate.joint())return joint_carrier(r,joint->point);
    auto normal=p[r.chart.normal_axis].rational();if(!normal||Rational(*normal)!=original_rational(r.chart.fixed,4096))fail("BOUNDARY_POINT_PLANE","joint point must lie on its proved exact physical face","carrier");
    std::array<int,2> boundary{};for(int a=0;a<2;++a)boundary[a]=position(p[r.chart.axes[a]],r.chart.axes[a],r.chart.lower[a],r.chart.upper[a]);
    if(boundary[0]>=0&&boundary[1]>=0){std::array<std::int64_t,3> index{};index[r.chart.normal_axis]=r.key.fixed_index;for(int a=0;a<2;++a)index[r.chart.axes[a]]=r.key.tangent_index[a]+boundary[a];return GridVertexKey{r.key.grid,r.key.version,r.key.layer,index};}
    for(int a=0;a<2;++a)if(boundary[a]>=0)return rectangle_edge(r,static_cast<RectangleEdge>(2*a+boundary[a]));
    return r.key;
}
std::array<BoundaryCoordinate,3> embed_coordinates(BoundaryBuilder& b,const FaceChart& r,const std::array<BoundaryCoordinate,2>& p){std::array<BoundaryCoordinate,3> out;out[r.normal_axis]=b.rational(original_coordinate(r.fixed));for(int a=0;a<2;++a)out[r.axes[a]]=p[a];return out;}
void register_edges(BoundaryBuilder& b,const AdaptiveMotherEdgeInventory* physical){
    const auto& assembly=b.out.input->assembly;
    const auto& input=*FacesAccess::get(assembly).input;
    const auto& grid=assembly.descriptor();const auto& r=grid.original;
    const auto n=grid.cell_shape;
    const auto append=[&](int axis,std::size_t i,std::size_t j,std::size_t k){
        const auto t=tangents(axis);
        GridEdgeKey key{r.id,r.version,r.layer,axis,r.first_cell[axis]+static_cast<std::int64_t>(i),{r.first_cell[t[0]]+static_cast<std::int64_t>(j),r.first_cell[t[1]]+static_cast<std::int64_t>(k)}};b.location.stage="canonical edge";b.location.edge=key;
        LineBinding binding;binding.axis=axis;binding.lower=r.edges[axis][i];binding.upper=r.edges[axis][i+1];binding.fixed[t[0]]=r.edges[t[0]][j];binding.fixed[t[1]]=r.edges[t[1]][k];
        const auto resolve=[&]{
            LineRequest request{{b.request().faces.source},binding,{}};
            if(physical){
                const auto& policy=physical->request;
                const auto address=scalar_address(request,policy.maximum_address_characters,policy.maximum_coordinate_bits);
                charge_comparison();const auto found=physical->lines.find(address);
                if(found!=physical->lines.end()){record_cache_hit(b.work);return success(found->second.line);}
            }
            charge_line_analysis();request.budget=remaining_line_budget(b.work);
            return partition_line(b.definition(),std::move(request));
        };
        auto line=resolve();
        if(!line){rethrow_numeric_environment_failure(line.diagnostics);fail(line.diagnostics.front().code,line.diagnostics.front().message,"edge analysis");}
        if(line.value->completeness()!=LineCompleteness::Complete){if(!line.value->diagnostics().empty())fail(line.value->diagnostics().front().code,line.value->diagnostics().front().message,"edge analysis");fail("BOUNDARY_EDGE_PARTIAL","canonical original source edge analysis is incomplete","edge analysis");}
        auto ref=b.adopt(*line.value);charge_record(2);b.edge_cache.emplace(edge_address(key),b.out.edges.size());b.out.edges.push_back({b.out.edges.size(),key,ref});
        for(auto endpoint:{EndpointRef{EndpointKind::RequestLower,0},EndpointRef{EndpointKind::RequestUpper,0}})b.event({{},key,EdgeEventKind::RequestEndpoint,b.endpoint(ref,endpoint),{},{},{}});
        for(std::size_t root=0;root<ref.partition().roots().size();++root){auto original=b.root(ref,root);b.event({{},key,EdgeEventKind::OriginalRoot,b.coordinate(original),original,{},{}});}
    };
    const auto check_count=[&](std::size_t count){
        if(count>b.request().maximum_edges)fail("BOUNDARY_EDGE_BUDGET","canonical edge count exceeds stage quota before allocation","edge registry");
    };
    if(input.active){
        check_count(input.active->edges.size());
        const auto offset=[&](int axis,std::int64_t physical){return static_cast<std::size_t>(physical-r.first_cell[axis]);};
        for(const auto& [axis,interval,fixed]:input.active->edges){
            charge_node();
            const auto t=tangents(axis);
            append(axis,offset(axis,interval),offset(t[0],fixed[0]),offset(t[1],fixed[1]));
        }
    }else{
        std::size_t count=0;
        for(int axis=0;axis<3;++axis){
            const auto t=tangents(axis);
            const auto size=product_size(product_size(n[axis],n[t[0]]+1),n[t[1]]+1);
            if(size>std::numeric_limits<std::size_t>::max()-count)fail("BOUNDARY_EDGE_BUDGET","edge sum overflows before allocation","edge registry");
            count+=size;
        }
        check_count(count);
        for(int axis=0;axis<3;++axis){
            const auto t=tangents(axis);
            for(std::size_t i=0;i<n[axis];++i)for(std::size_t j=0;j<=n[t[0]];++j)for(std::size_t k=0;k<=n[t[1]];++k)
                append(axis,i,j,k);
        }
    }
    b.location.edge.reset();
}
void register_edges(BoundaryBuilder& b){register_edges(b,nullptr);}
void register_faces(BoundaryBuilder& b){
    const auto& a=b.out.input->assembly;auto append=[&](std::string key,std::variant<FacePatchSupport,WholeZeroFaceSupport,RootSurfaceSupport,PiecewiseFaceSupportRef,SharedFaceSupportRef> support,std::optional<GridFaceKey> grid,std::optional<CellKey> cell,std::optional<CellPartition> owner){if(b.out.faces.size()>=b.request().maximum_faces)fail("BOUNDARY_FACE_BUDGET","geometric face count exceeds quota before append","face registry");key=std::to_string(b.request().faces.geometry_version.size())+":"+b.request().faces.geometry_version+key;charge_record(2);b.out.faces.push_back(BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{b.out.input,{b.out.faces.size()},std::move(key),std::move(support),std::move(grid),std::move(cell),std::move(owner),b.out.input->identity})));};
    for(const auto& p:a.patches())append(face_address(p.support.key())+":patch:"+std::to_string(p.support.area().component())+":"+std::to_string(static_cast<int>(p.sign)),p.support,p.support.key(),{},{});
    for(const auto& p:a.whole_zero_faces())append(face_address(p.support.key())+":whole-zero",p.support,p.support.key(),{},{});
    for(const auto& c:a.cells())for(const auto& p:c.partition.root_surfaces())append(cell_address(c.key)+":root:"+std::to_string(p.id),p.support,{},c.key,c.partition);
}
BoundaryPointRef embedded_stratum_point(BoundaryBuilder& b,const GeometricFaceRef& face,const AreaBoundaryRef& boundary,std::size_t entity){
    BoundaryPointEvidence evidence;evidence.area_boundary=boundary;evidence.stratum=entity;std::array<BoundaryCoordinate,2> p;
    if(auto algebraic=boundary.algebraic_partition()){
        auto rect=face_rectangle(face);evidence.kind=BoundaryOriginKind::AlgebraicStratum;evidence.algebraic=*algebraic;evidence.joint=b.adopt_joint(boundary,entity,rect.chart);
        auto coordinates=b.joint_coordinates(*evidence.joint);auto carrier=joint_carrier(rect,*evidence.joint);return b.point(face,std::move(coordinates),std::move(carrier),std::move(evidence));
    }
    if(auto product=boundary.product_partition()){evidence.kind=BoundaryOriginKind::ProductStratum;evidence.product=*product;p=b.product_point(*product,entity,evidence);}
    else if(auto affine=boundary.affine_partition()){if(affine->strata().at(entity).dimension!=0||affine->supports().at(entity).vertices.size()!=1)fail("BOUNDARY_AFFINE_POINT","affine point requires actual vertex stratum","point");evidence.kind=BoundaryOriginKind::AffineStratum;evidence.affine=*affine;for(int a=0;a<2;++a)p[a]=b.rational(affine->supports()[entity].vertices.front().coordinates[a]);}
    else fail("BOUNDARY_STRATUM_OWNER","stratum point requires actual original product/affine owner","point");
    auto r=face_rectangle(face);auto physical=embed_coordinates(b,r.chart,p);auto carrier=point_carrier(r,physical);return b.point(face,std::move(physical),std::move(carrier),std::move(evidence));
}
std::array<BoundaryPointRef,2> embedded_stratum_endpoints(BoundaryBuilder& b,const GeometricFaceRef& face,const AreaBoundaryRef& boundary){
    if(auto owner=boundary.algebraic_partition()){const auto& arc=owner->supports().at(boundary.entity()).arc;if(!arc)fail("BOUNDARY_ALGEBRAIC_ARC","original one-dimensional stratum lacks an arc","boundary");return {embedded_stratum_point(b,face,boundary,arc->endpoints[0]),embedded_stratum_point(b,face,boundary,arc->endpoints[1])};}
    auto s=boundary.stratum();if(!s||s->dimension!=1||s->boundary.size()!=2)fail("BOUNDARY_STRATUM_ENDPOINTS","one-dimensional original stratum must have two actual vertex endpoints","boundary");return {embedded_stratum_point(b,face,boundary,s->boundary[0]),embedded_stratum_point(b,face,boundary,s->boundary[1])};}
void import_face_boundaries(BoundaryBuilder& b,const GeometricFaceRef& face){
    b.location.geometric_face=face.id();b.location.face=face.grid_face()?std::optional<GridFaceKey>(*face.grid_face()):std::nullopt;
    if(face.cell_root()){lift_root_boundaries(b,face);return;}
    auto rect=face_rectangle(face);
    if(auto zero=face.whole_zero()){
        for(const auto& boundary:zero->boundary()){b.location.original_boundary=boundary.id;
            if(boundary.dimension==0){auto p=rectangle_point(b,face,boundary,0);b.atom({{},face,0,p.carrier(),{},boundary,{},BoundaryLiftKind::WholeZeroRectangle,{},{},{},p});}
            else {if(boundary.vertices.size()!=2||boundary.edges.size()!=1)fail("BOUNDARY_RECTANGLE_EDGE","whole-zero edge must retain actual endpoints","boundary");auto a=rectangle_point(b,face,boundary,0),z=rectangle_point(b,face,boundary,1);auto edge=rectangle_edge(rect,boundary.edges.front());b.atom({{},face,1,edge,{},boundary,{},BoundaryLiftKind::WholeZeroRectangle,{},edge.axis,std::array<BoundaryPointRef,2>{a,z},{}});}
        }return;
    }
    std::size_t index=0;for(const auto& boundary:face.grid_patch()->area().boundary()){
        b.location.original_boundary=index++;if(boundary.dimension()==0){BoundaryPointRef p=boundary.ordinary_partition()?ordinary_point(b,face,boundary,*boundary.ordinary_partition(),boundary.entity()):embedded_stratum_point(b,face,boundary,boundary.entity());b.atom({{},face,0,p.carrier(),boundary,{},{},BoundaryLiftKind::Embedded,{},{},{},p});continue;}
        if(boundary.dimension()!=1)fail("BOUNDARY_DIMENSION","area boundary must have dimension zero or one","boundary");
        if(auto curve=boundary.ordinary_curve()){auto plane=boundary.ordinary_partition();auto a=ordinary_point(b,face,boundary,*plane,curve->endpoints[0]),z=ordinary_point(b,face,boundary,*plane,curve->endpoints[1]);b.atom({{},face,1,rect.key,boundary,{},{},BoundaryLiftKind::Embedded,{},curve->support.parameter_axis(),std::array<BoundaryPointRef,2>{a,z},{}});}
        else if(auto interval=boundary.ordinary_interval()){auto a=interval_point(b,face,boundary,interval->lower),z=interval_point(b,face,boundary,interval->upper);auto edge=rectangle_edge(rect,boundary.ordinary_trace()->edge);b.atom({{},face,1,edge,boundary,{},{},BoundaryLiftKind::Embedded,{},edge.axis,std::array<BoundaryPointRef,2>{a,z},{}});}
        else {
            auto endpoints=embedded_stratum_endpoints(b,face,boundary);int axis=-1;
            if(auto p=boundary.product_partition()){const auto& parts=boundary.product_support()->axis_parts;for(int a=0;a<2;++a)if(p->axes()[a].parts[parts[a]].dimension==1)axis=p->request().axes[a];}
            else if(auto owner=boundary.algebraic_partition()){const auto& arc=*owner->supports().at(boundary.entity()).arc;axis=owner->request().axes[arc.vertical?1:0];}
            else {const auto& affine=*boundary.affine_partition();const auto& v=boundary.affine_support()->vertices;for(int a=0;a<2;++a)if(v[0].coordinates[a]!=v[1].coordinates[a]){axis=affine.request().axes[a];break;}}
            if(axis<0)fail("BOUNDARY_PARAMETER_AXIS","original line stratum has no varying parameter axis","boundary");
            b.atom({{},face,1,interval_carrier(rect,boundary.request_edges()),boundary,{},{},BoundaryLiftKind::Embedded,{},axis,std::move(endpoints),{}});
        }
    }
}
void import_events(BoundaryBuilder& b){
    const auto& assembly=b.out.input->assembly;
    const auto& active=FacesAccess::get(assembly).input->active;
    const auto& desc=assembly.descriptor();const auto& g=desc.original;
    for(const auto& atom:b.out.atoms){
        b.location.geometric_face=atom.face().id();
        b.location.original_boundary=atom.original_boundary();
        b.location.face=atom.face().grid_face()?std::optional<GridFaceKey>(*atom.face().grid_face()):std::nullopt;
        b.location.cell=atom.face().cell()?std::optional<CellKey>(*atom.face().cell()):std::nullopt;
        b.location.edge.reset();
        const auto add=[&](const BoundaryPointRef& p){
            const auto emit=[&](const GridEdgeKey& edge){
                b.location.edge=edge;
                if(!b.edge_cache.count(edge_address(edge)))fail("BOUNDARY_EDGE_CARRIER","point carrier edge was not registered","edge import");
                b.event({{},edge,EdgeEventKind::ImportedTrim,p.coordinates()[edge.axis],{},atom,p});
            };
            if(auto edge=std::get_if<GridEdgeKey>(&p.carrier()))emit(*edge);
            else if(auto vertex=std::get_if<GridVertexKey>(&p.carrier()))for(int axis=0;axis<3;++axis){
                const auto t=tangents(axis);
                const std::array<std::int64_t,2> fixed{vertex->index[t[0]],vertex->index[t[1]]};
                const auto branch=[&](std::int64_t interval){
                    if(active&&!active->edges.count({axis,interval,fixed}))return;
                    emit({g.id,g.version,g.layer,axis,interval,fixed});
                };
                const auto first=g.first_cell[axis],last=first+static_cast<std::int64_t>(desc.cell_shape[axis]);
                if(vertex->index[axis]>first)branch(vertex->index[axis]-1);
                if(vertex->index[axis]<last)branch(vertex->index[axis]);
            }
        };
        if(atom.dimension()==0)add(*atom.point());else for(const auto& p:*atom.endpoints())add(p);
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
