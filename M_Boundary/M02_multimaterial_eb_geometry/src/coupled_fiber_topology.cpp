// SPDX-License-Identifier: GPL-3.0-only
#include "coupled_fiber_topology.hpp"
#include "piecewise_geometry_detail.hpp"
#include "planar_algebraic_detail.hpp"
#include "stratified_selection_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {

using Maybe=std::optional<std::size_t>;
using Sides=std::array<Maybe,2>;
using Strata=std::vector<std::size_t>;
struct Atom {
    std::optional<std::size_t> trace;
    Sign requested;
    Sign certified=Sign::Zero;
};

constexpr std::size_t plane_trace=0;

void require(bool condition,const char* message){
    if(!condition)fail("COUPLED_FIBER_INVARIANT",message,"coupled fiber topology");
}
void limit(std::size_t count,std::size_t maximum,const char* code){
    if(count>=maximum)fail(code,"coupled fiber topology capacity exhausted","coupled fiber topology");
}
[[noreturn]] void dependency(const std::vector<Diagnostic>& issues){
    rethrow_numeric_environment_failure(issues);
    require(!issues.empty(),"an incomplete coupled fiber dependency needs a diagnostic");
    const auto& first=issues.front();
    fail(first.code,first.message,first.location);
}
Sign phase_sign(unsigned positive){return positive?Sign::Positive:Sign::Negative;}

template<class Contains,class Publish>
void line_components(const AlgebraicPartition& partition,Contains contains,Publish publish){
    const auto& strata=partition.strata();
    charge_record(strata.size());
    std::vector<bool> retained(strata.size());
    for(const auto& stratum:strata){
        charge_node();
        retained[stratum.id]=stratum.dimension<=1&&contains(stratum);
    }
    for(const auto& seed:strata)if(retained[seed.id]){
        charge_record();
        Strata component{seed.id};
        retained[seed.id]=false;
        bool length=false;
        for(std::size_t i=0;i<component.size();++i){
            charge_node();
            const auto& stratum=strata[component[i]];
            length|=stratum.dimension==1;
            const auto append=[&](const Strata& neighbors){
                for(auto id:neighbors){
                    charge_node();
                    if(!retained[id])continue;
                    charge_record();component.push_back(id);retained[id]=false;
                }
            };
            append(stratum.boundary);append(stratum.cofaces);
        }
        require(length,"a face supported by open x fibers needs positive projected line length");
        std::sort(component.begin(),component.end(),[](auto a,auto b){charge_comparison();return a<b;});
        publish(std::move(component));
    }
}

class FiberBuilder {
public:
    FiberBuilder(CoupledFiberTopology result,const MaterialTopologyLimits& limits,bool increasing,bool plane_positive_above,
        AnalysisWork& work):result_(std::move(result)),limits_(limits),increasing_(increasing),
        plane_positive_above_(plane_positive_above),work_(work){}

    CoupledFiberTopology build(const AnalysisConsumption& before){
        auto& out=result_;
        const auto [root,profile,axial]=out.proof.axes;
        charge_record(out.grid.cell_count*5);
        out.hosts.reserve(out.grid.cell_count);out.projections.resize(out.grid.cell_count);
        for(std::size_t y=0;y<profile_cells();++y)for(std::size_t x=0;x<root_cells();++x)for(std::size_t z=0;z<axial_cells();++z){
            auto index=out.grid.original.first_cell;
            index[root]+=static_cast<std::int64_t>(x);
            index[profile]+=static_cast<std::int64_t>(y);
            index[axial]+=static_cast<std::int64_t>(z);
            charge_record(out.grid.original.id.size()+out.grid.original.version.size()+6);
            out.hosts.push_back({out.grid.original.id,out.grid.original.version,out.grid.original.layer,index});
        }
        bodies();root_faces();plane_faces();root_grid_faces();transverse_grid_faces();transverse_exterior();
        out.consumption=difference(work_.used,before);
        return std::move(out);
    }

private:
    CoupledFiberTopology result_;
    const MaterialTopologyLimits& limits_;
    bool increasing_;
    bool plane_positive_above_;
    AnalysisWork& work_;
    std::size_t relations_=0;

    std::size_t profile_cells()const{return result_.grid.cell_shape[result_.proof.axes[1]];}
    std::size_t axial_cells()const{return result_.grid.cell_shape[result_.proof.axes[2]];}
    std::size_t root_cells()const{return result_.grid.cell_shape[result_.proof.axes[0]];}
    std::size_t axial_slot(std::size_t host)const{return host%axial_cells();}
    std::size_t root_slot(std::size_t host)const{return (host/axial_cells())%root_cells();}
    std::size_t profile_slot(std::size_t host)const{return host/axial_cells()/root_cells();}
    std::size_t phase_slot(unsigned phase)const{return axial_cells()==2&&(phase>=2)==plane_positive_above_;}
    bool accepts_phase(std::size_t host,unsigned phase)const{
        return result_.mosaic.shape[1]>1||axial_slot(host)==phase_slot(phase);
    }
    std::size_t host_at(std::size_t root,std::size_t window,unsigned phase)const{
        const auto columns=result_.mosaic.shape[1];
        const auto z=columns>1?window%columns:phase_slot(phase);
        return axial_cells()*(root_cells()*(window/columns)+root)+z;
    }

    const auto& restrictions()const{return result_.partition(0).planes();}
    Sign sign(const StratifiedCell& cell,std::size_t trace)const{
        charge_comparison();
        require(trace<cell.signs.size()&&cell.signs[trace].trace==restrictions()[trace].spec.key,
            "the exact stratum must retain the ordered original plane restrictions");
        return cell.signs[trace].sign;
    }
    bool accepts(const StratifiedCell& cell,const Atom& atom)const{
        return (atom.trace?sign(cell,*atom.trace):atom.certified)==atom.requested;
    }
    Atom knot_sign(std::size_t knot,unsigned positive)const{
        const auto& role=result_.mosaic.root_knots[knot];
        return {role.trace,phase_sign(positive),role.certified_sign};
    }
    // In a strictly monotone original q, each strict sign is one open x
    // interval. It exists exactly when the corresponding wall has that sign.
    Atom guard(std::size_t root,unsigned positive)const{
        return knot_sign(root+(static_cast<bool>(positive)==increasing_?1u:0u),positive);
    }
    std::optional<AlgebraicSelection> select(std::size_t profile,std::initializer_list<Atom> atoms){
        if(std::any_of(atoms.begin(),atoms.end(),[](const auto& atom){return !atom.trace&&atom.certified!=atom.requested;}))
            return {};
        StrictSelector selector;
        const auto append=[&](std::size_t trace,Sign phase){
            const auto& key=restrictions()[trace].spec.key;
            charge_record(key.value.size()+5);
            const auto atom=selector.nodes.size();
            selector.nodes.push_back({SelectorOp::Atom,key,phase,0,0});
            if(atom){charge_record(5);selector.nodes.push_back({SelectorOp::And,{},Sign::Negative,selector.root,atom});}
            selector.root=selector.nodes.size()-1;
        };
        for(const auto& atom:atoms){
            if(atom.trace)append(*atom.trace,atom.requested);
        }
        auto result=select_with_work(result_.partition(profile),std::move(selector),work_);
        if(!result)dependency(result.diagnostics);
        if(result.value->completeness()!=LineCompleteness::Complete)dependency(result.value->diagnostics());
        return std::move(*result.value);
    }
    void bodies(){
        auto& out=result_;
        for(std::size_t host=0;host<out.hosts.size();++host)for(unsigned phase=0;phase<4;++phase){
            if(!accepts_phase(host,phase))continue;
            auto selection=select(result_.window_for_host(host),{{plane_trace,phase_sign(phase/2)},guard(root_slot(host),phase%2)});
            if(!selection)continue;
            const auto first=out.bodies.size();
            const auto& material=out.proof.materials[phase].material;
            require(material.has_value(),"every strict fiber phase retains its original material");
            for(const auto& component:selection->components()){
                charge_node();
                limit(out.bodies.size(),limits_.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
                require(component.id==out.bodies.size()-first,"a projected component needs its own contiguous physical body");
                charge_record(material->value.size()+4);
                out.bodies.push_back({host,phase,component.id,*material});
            }
            charge_record(2);
            out.projections[host][phase]=CoupledFiberProjection{std::move(*selection),first};
        }
    }
    std::size_t body(std::size_t host,unsigned phase,std::size_t stratum)const{
        charge_node();
        const auto& possible=result_.projections[host][phase];
        require(possible.has_value(),"the formal face needs an actual projected body on the specified side");
        const auto& projection=*possible;
        const auto data=SelectionAccess::owned(projection.selection);
        if(const auto member=data->membership[stratum])return projection.first_body+*member;
        const auto& boundary=data->boundary;
        const auto hit=std::lower_bound(boundary.begin(),boundary.end(),stratum,[](const auto& row,auto id){
            charge_comparison();return row.stratum<id;
        });
        require(hit!=boundary.end()&&hit->stratum==stratum&&hit->components.size()==1,
            "each finite interior face stratum needs one actual closure component on the specified side");
        return projection.first_body+hit->components.front();
    }
    template<class Bind> Sides uniform(const Strata& strata,Bind bind)const{
        require(!strata.empty(),"a finite support cannot be empty");
        const auto first=bind(strata.front());
        for(std::size_t i=1;i<strata.size();++i){
            charge_node();
            require(bind(strata[i])==first,"all retained strata of a finite face need the same true body pair");
        }
        return first;
    }
    GridFaceKey grid_face(std::size_t host,int axis,std::int64_t offset)const{
        const auto& grid=result_.grid.original;
        const auto& cell=result_.hosts[host];
        std::array<std::int64_t,2> tangent{};
        for(int a=0,t=0;a<3;++a)if(a!=axis)tangent[t++]=cell.index[a];
        charge_record(grid.id.size()+grid.version.size()+7);
        return {grid.id,grid.version,grid.layer,axis,grid.first_cell[axis]+offset,tangent};
    }
    void face(FaceRole role,std::optional<SourceId> source,std::optional<GridFaceKey> wall,Sides sides,
        std::size_t strip,Strata support){
        auto& out=result_;
        const auto id=out.faces.size();
        limit(id,limits_.maximum_faces,"TOPOLOGY_FACE_BUDGET");
        const auto incidence_count=std::size_t(sides[0].has_value())+sides[1].has_value();
        require(incidence_count==(role==FaceRole::PhysicalExterior?1u:2u),
            "finite faces need exactly their real physical incidences");
        require(sides[0]!=sides[1],"a finite face cannot manufacture two identical actual incidences");
        if(incidence_count>limits_.maximum_incidences-out.incidences.size())
            fail("TOPOLOGY_INCIDENCE_BUDGET","coupled fiber incidence capacity exhausted","coupled fiber topology");
        if(support.size()>limits_.maximum_relations-relations_)
            fail("TOPOLOGY_RELATION_BUDGET","coupled fiber support capacity exhausted","coupled fiber topology");
        relations_+=support.size();
        charge_record(9+4*incidence_count);
        out.faces.push_back({role,std::move(source),std::move(wall),sides,strip,std::move(support)});
        for(unsigned side=0;side<2;++side)if(sides[side])out.incidences.push_back({id,*sides[side],side,side==0?1:-1});
    }
    Strata area_support(std::size_t strip,const SelectedComponent& component)const{
        const auto& raw=result_.partition(strip).strata();
        const auto area=std::any_of(component.strata.begin(),component.strata.end(),[&](auto id){
            charge_node();return raw[id].dimension==2;
        });
        require(area,"a projected area component must contain a positive-area exact stratum");
        charge_record(component.strata.size());
        return component.strata;
    }
    void source_face(const SourceId& source,Sides sides,std::size_t strip,Strata support,std::optional<GridFaceKey> wall={}){
        charge_record(source.value.size());
        face(FaceRole::MaterialInterface,source,std::move(wall),sides,strip,std::move(support));
    }
    void root_faces(){
        for(std::size_t host=0;host<result_.hosts.size();++host)for(unsigned phase=0;phase<2;++phase){
            if(!accepts_phase(host,2*phase))continue;
            const auto root=root_slot(host),strip=result_.window_for_host(host);
            const auto support=select(strip,{{plane_trace,phase_sign(phase)},guard(root,0),guard(root,1)});
            if(!support)continue;
            for(const auto& component:support->components()){
                auto area=area_support(strip,component);
                const auto sides=uniform(area,[&](auto stratum){
                    return Sides{body(host,2*phase,stratum),body(host,2*phase+1,stratum)};
                });
                source_face(result_.proof.source,sides,strip,std::move(area));
            }
        }
    }
    void plane_faces(){
        for(std::size_t strip=0;strip<result_.mosaic.strips.size();++strip)for(std::size_t root=0;root<root_cells();++root)
        for(unsigned phase=0;phase<2;++phase){
            const auto atom=guard(root,phase);
            const auto negative=host_at(root,strip,phase),positive=host_at(root,strip,phase+2);
            line_components(result_.partition(strip),[&](const StratifiedCell& stratum){
                return stratum.request_interior&&sign(stratum,plane_trace)==Sign::Zero&&accepts(stratum,atom);
            },[&](Strata line){
                const auto sides=uniform(line,[&](auto stratum){
                    return Sides{body(negative,phase,stratum),body(positive,phase+2,stratum)};
                });
                std::optional<GridFaceKey> wall;
                if(negative!=positive)wall=grid_face(negative,result_.proof.axes[2],1);
                source_face(result_.proof.plane.source,sides,strip,std::move(line),std::move(wall));
            });
        }
    }
    void root_grid_faces(){
        const auto axis=result_.proof.axes[0];
        for(std::size_t y=0;y<result_.mosaic.strips.size();++y)for(std::size_t knot=0;knot<=root_cells();++knot)
        for(unsigned phase=0;phase<4;++phase){
            const auto selected=select(y,{{plane_trace,phase_sign(phase/2)},knot_sign(knot,phase%2)});
            if(!selected)continue;
            for(const auto& component:selected->components()){
                auto area=area_support(y,component);
                const auto sides=uniform(area,[&](auto stratum){
                    Sides owners;
                    if(knot>0)owners[0]=body(host_at(knot-1,y,phase),phase,stratum);
                    if(knot<root_cells())owners[1]=body(host_at(knot,y,phase),phase,stratum);
                    return owners;
                });
                const auto role=sides[0]&&sides[1]?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior;
                auto wall=grid_face(host_at(knot?knot-1:0,y,phase),axis,static_cast<std::int64_t>(knot));
                face(role,{},std::move(wall),sides,y,std::move(area));
            }
        }
    }
    void transverse_grid_faces(){
        for(const auto& join:result_.mosaic.joins){
            const auto [first,last]=join.windows;
            const auto& low=result_.partition(first);
            charge_record(low.strata().size());std::vector<Maybe> opposite(low.strata().size());
            for(const auto* atoms:{&join.points,&join.arcs})for(const auto& atom:*atoms){
                charge_node();opposite[atom.local[0]]=atom.local[1];
            }
            const auto plane=join.axis==result_.proof.axes[2]&&
                sign(low.strata()[join.arcs.front().local[0]],plane_trace)==Sign::Zero;
            const auto offset=join.fixed_index-result_.grid.original.first_cell[join.axis];
            for(std::size_t x=0;x<root_cells();++x)for(unsigned phase=0;phase<(plane?2u:4u);++phase){
                const auto atom=guard(x,phase%2);
                const auto required=plane?Sign::Zero:phase_sign(phase/2);
                const auto left_phase=plane?phase+2*static_cast<unsigned>(!plane_positive_above_):phase;
                const auto right_phase=plane?phase+2*static_cast<unsigned>(plane_positive_above_):phase;
                const auto left=host_at(x,first,left_phase),right=host_at(x,last,right_phase);
                line_components(low,[&](const StratifiedCell& stratum){
                    const auto& support=low.supports()[stratum.id];
                    return opposite[stratum.id]&&support.request_edges.size()==1&&
                        sign(stratum,plane_trace)==required&&accepts(stratum,atom);
                },[&](Strata line){
                    auto sides=uniform(line,[&](auto stratum){
                        return Sides{body(left,left_phase,stratum),body(right,right_phase,*opposite[stratum])};
                    });
                    auto wall=grid_face(left,join.axis,offset);
                    if(plane){
                        if(!plane_positive_above_)std::swap(sides[0],sides[1]);
                        source_face(result_.proof.plane.source,sides,first,std::move(line),std::move(wall));
                    }else face(FaceRole::OrdinaryChannel,{},std::move(wall),sides,first,std::move(line));
                });
            }
        }
    }
    void transverse_exterior(){
        for(unsigned edge=0;edge<4;++edge)for(std::size_t host=0;host<result_.hosts.size();++host)for(unsigned phase=0;phase<4;++phase){
            if(!accepts_phase(host,phase))continue;
            const auto side=edge%2;
            const auto strip=result_.window_for_host(host);
            if(edge<2&&profile_slot(host)!=side*(profile_cells()-1))continue;
            if(edge>=2&&axial_slot(host)!=side*(axial_cells()-1))continue;
            const auto atom=guard(root_slot(host),phase%2);
            const auto& partition=result_.partition(strip);
            line_components(partition,[&](const StratifiedCell& stratum){
                const auto& walls=partition.supports()[stratum.id].request_edges;
                return walls.size()==1&&static_cast<unsigned>(walls.front())==edge&&
                    sign(stratum,plane_trace)==phase_sign(phase/2)&&accepts(stratum,atom);
            },[&](Strata line){
                const auto sides=uniform(line,[&](auto stratum){
                    Sides owners;owners[1-side]=body(host,phase,stratum);return owners;
                });
                const auto offset=side*(edge<2?profile_cells():axial_cells());
                auto wall=grid_face(host,result_.proof.axes[1+edge/2],static_cast<std::int64_t>(offset));
                face(FaceRole::PhysicalExterior,{},std::move(wall),sides,strip,std::move(line));
            });
        }
    }
};

} // namespace

CoupledFiberRestrictions coupled_fiber_restrictions(const CoupledSectionProof& proof,const ExactGridDescriptor& grid,AnalysisWork& work){
    const auto [root,profile,axial]=proof.axes;
    CoupledFiberRestrictions result;
    auto& request=result.request;
    request.axes={profile,axial};request.budget=work.budget;
    for(std::size_t i=0;i<request.axes.size();++i){
        const auto& edges=grid.original.edges[request.axes[i]];
        charge_record(edges.front().size()+edges.back().size()+2);
        request.lower[i]=edges.front();request.upper[i]=edges.back();
    }
    const auto add=[&](const TraceKey& key,const SourceId& source,const std::string& fixed){
        charge_record(key.value.size()+source.value.size()+fixed.size()+3);
        request.planes.push_back({key,source,fixed,{}});
    };
    const auto& edges=grid.original.edges[root];
    add({"plane"},proof.plane.source,edges.front());
    const std::array<TraceKey,3> legacy{{{"root low"},{"root common"},{"root high"}}};
    charge_record(2*edges.size());result.root_knots.reserve(edges.size());
    if(edges.size()==legacy.size()){
        // Keep the exact trace order of the previously published two-cell atlas.
        for(std::size_t i=0;i<edges.size();++i){
            result.root_knots.push_back({request.planes.size(),Sign::Zero});
            add(legacy[i],proof.source,edges[i]);
        }
        return result;
    }
    geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    const auto low=w.derived(proof.root_bounds[0]),high=w.derived(proof.root_bounds[1]);
    const bool increasing=w.derived(proof.root_slope)>0;
    for(std::size_t i=0;i<edges.size();++i){
        const auto physical=w.derived(grid.exact_edges[root][i]);
        w.comparison();w.comparison();
        if(physical<low||physical>high){
            const bool positive=(physical<low)!=increasing;
            result.root_knots.push_back({{},phase_sign(positive)});
        }else{
            // A support at either exact extremum can carry genuine closure evidence.
            const auto index=grid.original.first_cell[root]+static_cast<std::int64_t>(i);
            if(request.planes.size()==request.maximum_planes)
                fail("COUPLED_FIBER_ROOT_ROLE_UNSUPPORTED","the exact projected partition has no remaining original restriction slots",
                    grid.original.id+"/"+grid.original.version+"/axis/"+std::to_string(root)+"/face/"+std::to_string(index));
            result.root_knots.push_back({request.planes.size(),Sign::Zero});
            add({"root knot "+std::to_string(index)},proof.source,edges[i]);
        }
    }
    return result;
}

Result<CoupledFiberTopology> build_coupled_fiber_topology_with_work(CoupledSectionProof proof,ExactGridDescriptor grid,
    const MaterialTopologyLimits& limits,AnalysisWork& work){
    const auto before=work.used;
    try{
        AnalysisScope scope(work);
        geometry_internal::Ledger ledger(work);auto& w=ledger.w;
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        const auto [root,profile,axial]=proof.axes;
        const auto valid_axis=[](int axis){return axis>=0&&axis<3;};
        if(!valid_axis(root)||!valid_axis(profile)||!valid_axis(axial)||grid.cell_shape[root]<2||
            grid.cell_shape[profile]==0||grid.cell_shape[axial]<1||
            grid.exact_edges[root].size()<3||grid.exact_edges[root].size()-1!=grid.cell_shape[root])
            fail("COUPLED_FIBER_GRID_UNSUPPORTED","the crossing proof needs multiple root cells and positive transverse cell counts",
                grid.original.id);
        const auto low=w.derived(proof.root_bounds[0]),high=w.derived(proof.root_bounds[1]);
        const auto& edges=grid.exact_edges[root];
        const bool single_wall=edges.size()==3;
        const bool reaches=std::any_of(edges.begin()+1,edges.end()-1,[&](const auto& knot){
            const auto position=w.derived(knot);
            w.comparison();w.comparison();
            // Preserve the original two-cell admission for a lone contact.
            return single_wall?(position>low&&position<high):(position>=low&&position<=high);
        });
        if(!reaches)
            fail("COUPLED_FIBER_CROSSING_UNSUPPORTED",single_wall?"the original graph must strictly cross the common physical wall":
                "the original graph does not meet a physical internal root wall",grid.original.id);
        const auto increasing=w.derived(proof.root_slope)>0;
        const auto axial_count=grid.cell_shape[axial];
        auto windows=CoupledAxialWindows::WholeInterval;
        if(axial_count>1){
            windows=CoupledAxialWindows::PhysicalCells;
            if(axial_count==2&&grid.exact_edges[axial].size()==3){
                w.comparison();
                if(w.derived(grid.exact_edges[axial][1])==w.derived(proof.plane.cut))windows=CoupledAxialWindows::WholeInterval;
            }
        }
        auto mosaic=build_coupled_fiber_mosaic_with_work(proof,grid,limits,work,windows);
        if(!mosaic)dependency(mosaic.diagnostics);
        const bool plane_positive_above=axial_count>1&&w.derived(proof.plane.slope)>0;
        charge_record(8);
        CoupledFiberTopology result{std::move(proof),std::move(grid),std::move(*mosaic.value),{},{},{},{},{},{}};
        return success(FiberBuilder(std::move(result),limits,increasing,plane_positive_above,work).build(before));
    }catch(const Failure& e){return failure<CoupledFiberTopology>(e);}
}

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-04 17:23 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 18:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:29 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:11 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:14 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
