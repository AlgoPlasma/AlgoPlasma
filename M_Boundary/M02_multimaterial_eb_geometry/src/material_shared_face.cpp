// SPDX-License-Identifier: GPL-3.0-only
#include "material_shared_face_internal.hpp"
#include "backend_failure_detail.hpp"
#include "boundary_preparation_detail.hpp"
#include <chrono>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
bool operator==(const SharedComponentAddress& a,const SharedComponentAddress& b){return a.cell_side==b.cell_side&&a.local.owner_slot==b.local.owner_slot&&a.local.component==b.local.component;}
bool operator<(const SharedComponentAddress& a,const SharedComponentAddress& b){return std::tie(a.cell_side,a.local.owner_slot,a.local.component)<std::tie(b.cell_side,b.local.owner_slot,b.local.component);}
namespace shared_internal {
void dependency(const std::vector<Diagnostic>& ds){require(!ds.empty(),"SHARED_DEPENDENCY","incomplete dependency lacks diagnostics");fail(ds.front().code,ds.front().message,ds.front().location);}
const MaterialId& material(const SharedFaceData& d,const SharedComponentAddress& p){return d.owners.at(p.cell_side).support.material_owner().material(p.local.owner_slot).id();}
bool same_pair(const std::array<SharedComponentAddress,2>& a,const std::array<SharedComponentAddress,2>& b){return a[0]==b[0]&&a[1]==b[1];}
std::vector<std::size_t> face_vertices(const ChartRecord& c,std::size_t f,Work& w){
    std::set<std::size_t> ids;const auto& face=c.faces.at(f);
    auto append=[&](std::size_t v){w.comparison();if(!ids.count(v)){w.record();ids.insert(v);}};
    for(const auto* cycles:{&face.outer_cycles,&face.inner_cycles})for(auto cy:*cycles)for(auto h:c.cycles[cy].halfedges){w.node();append(c.halfedges[h].source);}
    for(auto v:face.isolated_vertices){w.node();append(v);}w.record(ids.size());return {ids.begin(),ids.end()};
}
}
namespace {
using namespace shared_internal;
void input(bool b,const char* code,const char* message){if(!b)reject(code,message);}
ExactGridDescriptor grid_descriptor(const CartesianGrid3& in,geometry_internal::Work& parent){
    // Axis parsing is input work. Charge the same analysis ledger, but do
    // not consume a local arrangement's per-face proof table for grid axes.
    geometry_internal::Ledger axes(parent.work);
    axes.limits=parent.limits;
    axes.limits.proof_records=std::numeric_limits<std::size_t>::max();
    auto& w=axes.w;
    input(!in.id.empty()&&!in.version.empty()&&in.id.size()<=256&&in.version.size()<=256,"SHARED_GRID_VERSION","bounded nonempty grid identities required");
    input(!in.periodic&&!in.halo&&in.layer.ml==0&&in.layer.mg==0,"SHARED_GRID_SCOPE","complete nonperiodic ML0/MG0 physical grid required");
    // A descriptor stores axes, not one record per cell. Its carrier may
    // contain a sparse active set. Only the topology owner knows that set.
    std::size_t copies=w.sum(in.id.size(),in.version.size()),cells=1;
    for(unsigned a=0;a<3;++a){
        input(in.edges[a].size()>=2,"SHARED_GRID_SIZE","each axis requires at least two edges");
        const auto n=in.edges[a].size()-1;
        constexpr auto last=std::numeric_limits<std::int64_t>::max();
        input(n<=static_cast<std::size_t>(last)&&in.first_cell[a]<=last-static_cast<std::int64_t>(n),
            "SHARED_GRID_INDEX","cell index range overflows");
        input(cells<=std::numeric_limits<std::size_t>::max()/n,"SHARED_GRID_SIZE","cell count overflows size_t");
        cells*=n;
        for(const auto& s:in.edges[a])copies=w.sum(copies,w.sum(s.size(),1));
    }
    w.record(copies);ExactGridDescriptor out;out.original=in;out.cell_count=cells;
    for(unsigned a=0;a<3;++a){
        out.cell_shape[a]=in.edges[a].size()-1;w.record(in.edges[a].size());std::optional<Q> last;
        for(const auto& s:in.edges[a]){auto q=geometry_internal::decimal_number(s,w);input(!last||*last<q,"SHARED_GRID_ORDER","strictly increasing original decimal edges required");out.exact_edges[a].push_back(w.text(q));last=std::move(q);}
        auto n=cells/out.cell_shape[a];out.face_count=w.sum(out.face_count,w.product(out.cell_shape[a]+1,n));
    }return out;
}
void validate_request(const CheckedDefinition& definition,const std::array<SharedFaceCellOwner,2>& owners,const SharedFaceRequest& request,geometry_internal::Work& w){
    input(definition.input().coordinates==Coordinates::XYZ,"SHARED_COORDINATES","XYZ definition required");
    input(!request.geometry_version.empty()&&!request.version.empty()&&request.geometry_version.size()<=256&&request.version.size()<=256,"SHARED_VERSION","bounded explicit geometry/support versions required");
    input(request.limits.input_bits<=65536&&request.limits.derived_bits<=65536,"SHARED_LIMIT_INPUT","exact bit limits must fit the65536-bit cached query domain");
    const auto grid=grid_descriptor(request.grid.original,w);const auto& g=request.grid;
    input(g.exact_edges==grid.exact_edges&&g.cell_shape==grid.cell_shape&&g.cell_count==grid.cell_count&&g.face_count==grid.face_count,"SHARED_GRID_DESCRIPTOR","exact descriptor differs from original decimal grid");
    const auto& f=request.face;input(f.axis>=0&&f.axis<3,"SHARED_FACE_AXIS","invalid face axis");
    input(f.grid==g.original.id&&f.version==g.original.version&&f.layer.ml==g.original.layer.ml&&f.layer.mg==g.original.layer.mg,"SHARED_FACE_OWNER","face grid/version/layer mismatch");
    const unsigned axis=static_cast<unsigned>(f.axis);std::array<unsigned,2> tangent{};unsigned t=0;
    for(unsigned k=0;k<3;++k)if(k!=axis)tangent[t++]=k;
    input(f.fixed_index>g.original.first_cell[axis]&&f.fixed_index<g.original.first_cell[axis]+static_cast<std::int64_t>(g.cell_shape[axis]),"SHARED_FACE_SCOPE","shared face must have both physical cells");
    for(unsigned j=0;j<2;++j){auto a=tangent[j];input(f.tangent_index[j]>=g.original.first_cell[a]&&f.tangent_index[j]<g.original.first_cell[a]+static_cast<std::int64_t>(g.cell_shape[a]),"SHARED_FACE_SCOPE","face tangent index out of grid");}
    bool low=false,high=false;
    for(const auto& o:owners){
        w.node();input(o.cell.grid==f.grid&&o.cell.version==f.version&&o.cell.layer.ml==f.layer.ml&&o.cell.layer.mg==f.layer.mg,"SHARED_CELL_OWNER","cell grid/version/layer mismatch");
        input(&SupportAccess::definition(o.support.material_owner().definition())==&SupportAccess::definition(definition),"SHARED_DEFINITION_OWNER","donor must retain the same actual checked definition");
        input(o.cell.index[axis]==f.fixed_index-1||o.cell.index[axis]==f.fixed_index,"SHARED_ADJACENCY","donor is not adjacent to selected face");
        bool negative=o.cell.index[axis]==f.fixed_index-1;input(negative?!low:!high,"SHARED_ADJACENCY","duplicate spatial donor side");if(negative)low=true;else high=true;
        const auto& d=PiecewiseSupportAccess::get(o.support);
        for(unsigned k=0;k<3;++k){
            if(k!=axis){unsigned j=tangent[0]==k?0:1;input(o.cell.index[k]==f.tangent_index[j],"SHARED_ADJACENCY","donor tangent index mismatch");}
            auto off=static_cast<std::size_t>(o.cell.index[k]-g.original.first_cell[k]);
            input(off<g.cell_shape[k],"SHARED_CELL_SCOPE","cell is outside descriptor");
            auto lo=w.derived(g.exact_edges[k][off]),hi=w.derived(g.exact_edges[k][off+1]);
            input(d.geometry.lower[k]==lo&&d.geometry.upper[k]==hi,"SHARED_CELL_BOX","actual donor C1 box differs from indexed physical cell");
        }
    }
    input(low&&high&&!owners[0].support.same_owner(owners[1].support),"SHARED_CELL_OWNER","two distinct actual adjacent C4 owners required");
}
void validate_window(const CheckedDefinition& definition,const std::array<SharedFaceCellOwner,2>& owners,
    const SharedFaceRequest& request,unsigned fine_side,geometry_internal::Work& w){
    input(fine_side<2&&request.face.axis>=0&&request.face.axis<3,"SHARED_WINDOW_AXIS","actual fine cell side and Cartesian axis required");
    input(definition.input().coordinates==Coordinates::XYZ&&!request.geometry_version.empty()&&!request.version.empty()&&
        request.geometry_version.size()<=256&&request.version.size()<=256,"SHARED_VERSION","bounded explicit XYZ geometry/support versions required");
    input(request.limits.input_bits<=65536&&request.limits.derived_bits<=65536,"SHARED_LIMIT_INPUT","exact bit limits must fit the65536-bit cached query domain");
    const auto grid=grid_descriptor(request.grid.original,w);
    const auto& f=request.face;const auto& fine=owners[fine_side];const auto& coarse=owners[1-fine_side];
    input(request.grid.exact_edges==grid.exact_edges&&request.grid.cell_shape==grid.cell_shape&&
        request.grid.cell_count==1&&grid.cell_count==1&&request.grid.face_count==grid.face_count,
        "SHARED_WINDOW_GRID","one actual exact fine cell descriptor required");
    input(fine.cell.grid==f.grid&&fine.cell.version==f.version&&fine.cell.layer.ml==f.layer.ml&&fine.cell.layer.mg==f.layer.mg&&
        f.grid==grid.original.id&&f.version==grid.original.version&&f.layer.ml==grid.original.layer.ml&&f.layer.mg==grid.original.layer.mg&&
        fine.cell.index==grid.original.first_cell,"SHARED_WINDOW_OWNER","window and fine owner must name the actual indexed cell");
    input(!fine.support.same_owner(coarse.support),"SHARED_WINDOW_OWNER","two distinct actual donor supports required");
    for(const auto& owner:owners){
        w.node();input(&SupportAccess::definition(owner.support.material_owner().definition())==&SupportAccess::definition(definition),
            "SHARED_DEFINITION_OWNER","donor must retain the same actual checked definition");
    }
    const auto axis=static_cast<unsigned>(f.axis);
    input(f.fixed_index==fine.cell.index[axis]+(fine_side==0),"SHARED_WINDOW_OWNER","window does not name the actual oriented fine face");
    const auto& small=PiecewiseSupportAccess::get(fine.support).geometry;
    const auto& large=PiecewiseSupportAccess::get(coarse.support).geometry;
    for(unsigned k=0,t=0;k<3;++k){
        auto lo=w.derived(grid.exact_edges[k][0]),hi=w.derived(grid.exact_edges[k][1]);
        input(small.lower[k]==lo&&small.upper[k]==hi,"SHARED_WINDOW_BOX","fine support differs from its actual indexed cell");
        if(k==axis){
            input(fine_side==0?hi==large.lower[k]:lo==large.upper[k],"SHARED_WINDOW_PLANE","actual donors are not on opposite sides of one physical plane");
        }else{
            input(f.tangent_index[t++]==fine.cell.index[k]&&large.lower[k]<=lo&&hi<=large.upper[k],
                "SHARED_WINDOW_BOUNDS","fine window escapes the real coarse face");
        }
    }
}

std::optional<std::array<Q,2>> window_parameters(const Geometry& g,const SharedC4Origin& origin,unsigned axis,Work& w){
    std::array<Q,2> interval{Q(0),Q(1)};
    for(unsigned k=0;k<3;++k){
        if(k==axis)continue;
        w.node();
        const auto delta=w.add(origin.target[k],-origin.source[k]);
        if(delta==0){
            if(origin.source[k]<g.lower[k]||origin.source[k]>g.upper[k])return std::nullopt;
            continue;
        }
        auto a=w.div(w.add(g.lower[k],-origin.source[k]),delta);
        auto b=w.div(w.add(g.upper[k],-origin.source[k]),delta);
        if(a>b)std::swap(a,b);
        interval[0]=std::max(interval[0],a);
        interval[1]=std::min(interval[1],b);
        if(interval[0]>interval[1])return std::nullopt;
    }
    return interval;
}

void import_overlay(SharedFaceData& d,std::optional<unsigned> fine_side,Work& w){
    auto& g=d.geometry;const auto axis=static_cast<unsigned>(d.request.face.axis);const auto window_side=fine_side.value_or(0);
    const auto& first=PiecewiseSupportAccess::get(d.owners[window_side].support).geometry;
    g.lower=first.lower;g.upper=first.upper;g.lower[axis]=window_side?first.lower[axis]:first.upper[axis];g.upper[axis]=g.lower[axis];
    A3 plane{0,0,0,-g.lower[axis]};plane[axis]=1;add_plane(g,plane,w);w.record(2);g.charts.resize(1);g.runtime.resize(1);g.charts[0].plane=0;
    std::map<std::pair<P3,P3>,std::size_t> wires;std::set<P3> points;
    std::map<std::size_t,std::array<Q,2>> window_spans;
    auto append=[&](SharedC4Origin origin){
        std::optional<std::array<P3,2>> clipped;
        if(fine_side&&origin.cell_side!=*fine_side){
            const auto window=window_parameters(g,origin,axis,w);
            if(!window)return;
            if(!origin.point&&((*window)[0]!=0||(*window)[1]!=1)){
                w.record();
                window_spans.emplace(d.origins.size(),*window);
                const auto delta=add3(origin.target,scale3(origin.source,Q(-1),w),w);
                clipped=std::array<P3,2>{add3(origin.source,scale3(delta,(*window)[0],w),w),
                    add3(origin.source,scale3(delta,(*window)[1],w),w)};
            }
        }
        w.record();d.origins.push_back(std::move(origin));
        const auto& original=d.origins.back();
        const auto& source=clipped?(*clipped)[0]:original.source;
        const auto& target=clipped?(*clipped)[1]:original.target;
        if(source==target){w.comparison();if(!points.count(source)){w.record();points.insert(source);}}
        else{auto pair=std::minmax(source,target);w.comparison();if(!wires.count(pair)){w.record();wires.emplace(pair,0);}}
    };
    for(unsigned side=0;side<2;++side){
        const auto& owner=d.owners[side].support;const auto& data=PiecewiseSupportAccess::get(owner);std::optional<std::size_t> chart_id;
        for(std::size_t c=0;c<owner.planes().size();++c){w.comparison();if(owner.planes()[c].canonical==plane){input(!chart_id,"SHARED_CHART_OWNER","duplicate donor plane");chart_id=c;}}
        input(bool(chart_id),"SHARED_CHART_OWNER","actual donor has no selected box-face chart");d.donor_charts[side]=*chart_id;
        input(std::find(owner.planes()[*chart_id].box_faces.begin(),owner.planes()[*chart_id].box_faces.end(),2*axis+(side==0?1:0))!=owner.planes()[*chart_id].box_faces.end(),"SHARED_CHART_OWNER","selected donor chart lacks the actual box-face provenance");
        const auto& c=data.geometry.charts[*chart_id];
        for(std::size_t h=0;h<c.halfedges.size();++h){
            w.node();const auto& e=c.halfedges[h];SharedC4Origin o;o.cell_side=side;o.original_chart=*chart_id;o.original_atom=h;o.source=c.vertices[e.source].point3;o.target=c.vertices[e.target].point3;
            for(auto f:{e.face,c.halfedges[e.twin].face})if(c.faces[f].surface_cell){w.record();o.original_surface_cells.push_back(*c.faces[f].surface_cell);}
            append(std::move(o));
        }
        for(std::size_t v=0;v<c.vertices.size();++v){
            w.node();SharedC4Origin o;o.cell_side=side;o.original_chart=*chart_id;o.original_atom=v;o.atom_kind=SharedDonorAtomKind::Vertex;o.point=true;o.source=c.vertices[v].point3;o.target=o.source;
            std::set<std::size_t> cells;for(auto h:c.vertices[v].outgoing_halfedges)if(c.faces[c.halfedges[h].face].surface_cell){w.record();cells.insert(*c.faces[c.halfedges[h].face].surface_cell);}for(auto f:c.vertices[v].isolated_in_faces)if(c.faces[f].surface_cell){w.record();cells.insert(*c.faces[f].surface_cell);}w.record(cells.size());o.original_surface_cells={cells.begin(),cells.end()};append(std::move(o));
        }
        for(std::size_t i=0;i<owner.native_occurrences().size();++i){
            w.node();const auto& n=owner.native_occurrences()[i];if(owner.native_uses()[n.use].plane!=*chart_id)continue;
            SharedC4Origin o;o.cell_side=side;o.original_chart=*chart_id;o.original_atom=i;o.atom_kind=SharedDonorAtomKind::NativeOccurrence;o.original_use=n.use;o.original_cycle=n.cycle;o.original_occurrence=n.occurrence;o.point=n.kind==PatchOccurrenceKind::IsolatedPoint;o.source=n.source;o.target=n.target;append(std::move(o));
        }
    }
    for(const auto& x:wires){SplitOrigin o;o.kind=SplitOriginKind::NativeEdge;o.source=x.first.first;o.target=x.first.second;add_origin(g,0,std::move(o),w);}
    for(const auto& p:points){SplitOrigin o;o.kind=SplitOriginKind::NativePoint;o.point=true;o.source=p;o.target=p;add_origin(g,0,std::move(o),w);}
    initial_arrangements(g,w);freeze_chart(g,0,w);w.stats.planes=1;
    const auto& c=g.charts[0];w.record(c.vertices.size());d.vertex_origins.resize(c.vertices.size());
    for(std::size_t oi=0;oi<d.origins.size();++oi){
        const auto& o=d.origins[oi];SharedOccurrenceCoverage cover;cover.origin=oi;
        auto a=project(g.planes[0],o.source,w),b=project(g.planes[0],o.target,w);
        const auto restricted=window_spans.find(oi);
        const std::array<Q,2> whole{Q(0),Q(1)};
        const auto& span=restricted==window_spans.end()?whole:restricted->second;
        const auto point_contact=o.point||span[0]==span[1];
        if(!point_contact)for(std::size_t h=0;h<c.halfedges.size();++h){
            w.node();const auto& e=c.halfedges[h];if(h>e.twin)continue;
            auto t0=parameter(c.vertices[e.source].point2,a,b,w),t1=parameter(c.vertices[e.target].point2,a,b,w);
            if(t0>=span[0]&&t0<=span[1]&&t1>=span[0]&&t1<=span[1]&&t0!=t1){w.record();cover.segments.push_back({{0,h},t0,t1});}
        }
        for(std::size_t v=0;v<c.vertices.size();++v){
            w.node();auto t=o.point?(c.vertices[v].point3==o.source?Q(0):Q(-1)):parameter(c.vertices[v].point2,a,b,w);
            if(t<span[0]||t>span[1])continue;
            w.record();d.vertex_origins[v].donors.push_back({oi,t});if(point_contact){w.record();cover.overlay_vertices.push_back(v);}
        }
        if(point_contact)require(cover.overlay_vertices.size()==1,"SHARED_POINT_COVERAGE","donor point must map exactly once");
        else{std::vector<std::pair<Q,Q>> intervals;w.record(cover.segments.size());for(const auto& s:cover.segments)intervals.push_back(std::minmax(s.t0,s.t1));std::sort(intervals.begin(),intervals.end(),[&](const auto& x,const auto& y){w.comparison();return x<y;});Q next=span[0];for(const auto& i:intervals){w.comparison();require(i.first==next&&i.second>i.first,"SHARED_EDGE_COVERAGE","donor occurrence interval gap/overlap");next=i.second;}require(next==span[1],"SHARED_EDGE_COVERAGE","incomplete donor occurrence");}
        w.record();d.coverage.push_back(std::move(cover));
    }
    for(const auto& v:d.vertex_origins)require(!v.donors.empty(),"SHARED_POINT_PROVENANCE","overlay vertex has no actual donor occurrence/parameter");
}
void certify_atoms(SharedFaceData& d,Work& w){
    auto& g=d.geometry;const auto& chart=g.charts[0];w.record(chart.faces.size());d.face_atoms.resize(chart.faces.size());
    for(std::size_t f=0;f<chart.faces.size();++f){
        w.node();if(chart.faces[f].unbounded)continue;auto p=face_seed(g,0,f,w);
        require(!outside_box(g,p,w),"SHARED_FINITE_DOMAIN","overlay bounded face escapes selected rectangle");
        SharedPairedCertificate cert;cert.overlay_face=f;
        for(unsigned side=0;side<2;++side){
            const auto& donor=PiecewiseSupportAccess::get(d.owners[side].support);const auto ci=d.donor_charts[side];
            auto hit=locate(donor.geometry,ci,p,w);require(hit.dimension==2,"SHARED_DONOR_REFINEMENT","whole overlay face seed lies on an unimported donor break");
            auto cell=donor.geometry.charts[ci].faces[hit.ordinal].surface_cell;require(cell&&donor.cells[*cell].kind==SurfaceCellKind::BoxBoundary,"SHARED_DONOR_DOMAIN","overlay face has no real donor box-face domain");cert.original_surface_cells[side]=*cell;
            auto base=native_membership(donor.geometry,p,w);cert.donor_germs[side]=side_certificate(donor,ci,p,base,w);
            const auto& germ=cert.donor_germs[side].sides[side];require(germ.kind==SideKind::MaterialComponent&&germ.component,"SHARED_GERM","expected inward germ is not a real3D donor component");cert.components[side]={side,*germ.component};
        }
        SharedFaceAtom atom;atom.overlay_face=f;atom.seed=p;atom.certificate=d.certificates.size();atom.components=cert.components;
        atom.role=material(d,atom.components[0])==material(d,atom.components[1])?SharedFaceRole::Opening:SharedFaceRole::MaterialInterface;
        paired_sources(d,cert,w);
        if(atom.role==SharedFaceRole::MaterialInterface){
            require(cert.rule_support.has_value(),"SHARED_UNREADY_INTERFACE","different actual materials lack paired C3");
            for(const auto& source:cert.sources)if(source.effective){
                const auto& map=*source.source_negative_positive_cell_sides;
                const auto& neg=material(d,atom.components[map[0]]);const auto& pos=material(d,atom.components[map[1]]);
                for(const auto& selection:d.owners[0].support.material_owner().definition().input().surfaces){
                    w.node();if(selection.source!=source.source||(selection.negative_material&&*selection.negative_material!=neg)||(selection.positive_material&&*selection.positive_material!=pos))continue;
                    if(std::find(atom.tags.begin(),atom.tags.end(),selection.tag)==atom.tags.end()){w.record(w.sum(selection.tag.value.size(),1));atom.tags.push_back(selection.tag);}
                }
            }
            std::sort(atom.tags.begin(),atom.tags.end(),[&](const auto& a,const auto& b){w.comparison();return a.value<b.value;});
        }
        w.record(2);d.face_atoms[f]=d.atoms.size();d.atoms.push_back(std::move(atom));d.certificates.push_back(std::move(cert));
    }
    require(!d.atoms.empty(),"SHARED_FINITE_DOMAIN","complete shared rectangle has no2D atom");
}
}
Result<ExactGridDescriptor> shared_face_grid_with_work(const CartesianGrid3& grid,AnalysisWork& work){
    if(support_internal::stopped(work))return {std::nullopt,{*work.failure}};
    try{AnalysisScope scope(work);geometry_internal::Ledger ledger(work);return success(grid_descriptor(grid,ledger.w));}
    catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const Failure& e){return failure<ExactGridDescriptor>(e);}
}
static Result<SharedFaceOutcome> build_shared_face_impl(const CheckedDefinition& definition,
    const std::array<SharedFaceCellOwner,2>& owners,const SharedFaceRequest& request,std::optional<unsigned> fine_side,AnalysisWork& work){
    using namespace shared_internal;const auto before=work.used;SharedFaceOutcome out;PiecewiseSupportProgress progress;PiecewiseSupportStatistics statistics;
    auto stop=[&](const Diagnostic& diag){latch(work,diag);SharedFaceOutcome s;s.state=SharedFaceState::Stopped;s.consumption=difference(work.used,before);s.statistics=statistics;s.diagnostics.push_back(*work.failure);return success(std::move(s));};
    if(stopped(work))return stop(*work.failure);
    try{
        AnalysisScope scope(work);
        try{
            geometry_internal::Work validation{work,request.limits,statistics,progress};
            if(fine_side)validate_window(definition,owners,request,*fine_side,validation);
            else validate_request(definition,owners,request,validation);
            Work w{work,request.limits,statistics,progress};std::size_t owner_chars=4;for(const auto& o:owners){owner_chars=w.sum(owner_chars,w.sum(o.cell.grid.size(),o.cell.version.size()));}w.record(owner_chars);
            auto canonical=owners;if(!fine_side&&canonical[0].cell.index[request.face.axis]>canonical[1].cell.index[request.face.axis])std::swap(canonical[0],canonical[1]);
            std::size_t copy=w.sum(owner_chars,1024);for(const auto& a:request.grid.original.edges)for(const auto& x:a)copy=w.sum(copy,w.sum(x.size(),1));for(const auto& a:request.grid.exact_edges)for(const auto& x:a)copy=w.sum(copy,w.sum(x.size(),1));copy=w.sum(copy,w.sum(request.grid.original.id.size(),request.grid.original.version.size()));copy=w.sum(copy,w.sum(request.face.grid.size(),request.face.version.size()));copy=w.sum(copy,w.sum(request.geometry_version.size(),request.version.size()));w.record(copy);
            auto data=std::make_shared<SharedFaceData>(request,canonical);
            std::size_t text_bound=1024;const auto& in=definition.input();auto count=[&](const std::string& s){text_bound=w.sum(text_bound,w.sum(s.size(),64));};for(const auto& x:in.parameters){count(x.name);count(x.value);}for(const auto& x:in.functions){count(x.id.value);count(x.expression);}for(const auto& x:in.materials)count(x.value);for(const auto& x:in.rules){count(x.region.value);count(x.material.value);count(x.expression);}for(const auto& x:in.surfaces){count(x.tag.value);count(x.source.value);if(x.negative_material)count(x.negative_material->value);if(x.positive_material)count(x.positive_material->value);}w.record(text_bound);
            auto identity=source_identity(definition,4194304);
            auto add=[&](const std::string& s){auto n=w.sum(s.size(),32);require(n<=4194304-data->identity.size(),"SHARED_IDENTITY_LIMIT","identity bound before append");w.record(n);data->identity+=std::to_string(s.size())+":"+s;};
            add("shared-finite-face-v1");add(*identity);add(request.geometry_version);add(request.version);add(request.face.grid);add(request.face.version);add(std::to_string(request.face.layer.ml));add(std::to_string(request.face.layer.mg));add(std::to_string(request.face.axis));add(std::to_string(request.face.fixed_index));for(auto i:request.face.tangent_index)add(std::to_string(i));for(unsigned a=0;a<3;++a){add(std::to_string(request.grid.original.first_cell[a]));for(const auto& q:request.grid.exact_edges[a])add(q);}
            if(fine_side){
                add("cross-level-window-v1");add(std::to_string(*fine_side));
                for(const auto& owner:canonical){
                    add(cell_address(owner.cell));
                    const auto& box=PiecewiseSupportAccess::get(owner.support).geometry;
                    for(unsigned a=0;a<3;++a){add(w.text(box.lower[a]));add(w.text(box.upper[a]));}
                }
            }
            auto phase=[&](std::size_t index,auto action){auto start=std::chrono::steady_clock::now();auto used=work.used;action();out.seconds[index]=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();out.phase_consumption[index]=difference(work.used,used);};
            phase(0,[&]{import_overlay(*data,fine_side,w);});phase(1,[&]{certify_atoms(*data,w);});phase(2,[&]{group_shared_face(*data,w);validate_shared_face(*data,w);});
            w.record();data->statistics=statistics;out.support=SharedFaceAccess::freeze(std::move(data));out.state=SharedFaceState::Complete;out.consumption=difference(work.used,before);out.statistics=statistics;return success(std::move(out));
        }catch(const InputError& e){return {std::nullopt,{e.diagnostic}};}
        catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});if(stopped(work)||e.diagnostic.code.find("LIMIT")!=std::string::npos||e.diagnostic.code=="SUPPORT_BITS"||e.diagnostic.code=="SUPPORT_SIZE")return stop(e.diagnostic);out.state=SharedFaceState::Unresolved;out.diagnostics.push_back(e.diagnostic);out.consumption=difference(work.used,before);out.statistics=statistics;return success(std::move(out));}
    }catch(const Failure& e){if(stopped(work))return stop(*work.failure);return failure<SharedFaceOutcome>(e);}
}
Result<SharedFaceOutcome> build_shared_face_with_work(const CheckedDefinition& definition,
    const std::array<SharedFaceCellOwner,2>& owners,const SharedFaceRequest& request,AnalysisWork& work){
    return build_shared_face_impl(definition,owners,request,std::nullopt,work);
}
Result<SharedFaceOutcome> build_shared_face_window_with_work(const CheckedDefinition& definition,
    const std::array<SharedFaceCellOwner,2>& owners,const SharedFaceRequest& request,unsigned fine_side,AnalysisWork& work){
    return build_shared_face_impl(definition,owners,request,fine_side,work);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | edit (Codex-assisted)
