// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_channel_detail.hpp"
#include "cylindrical_aligned_detail.hpp"
#include "implicit_logic_detail.hpp"
#include <algorithm>
#include <limits>
#include <numeric>
#include <tuple>

namespace algoplasma::geometry::implicit::detail {
std::shared_ptr<const Prepared> numerical(std::shared_ptr<const Definition>);
namespace {
using Offset=std::array<std::size_t,3>;
using Sides=std::array<std::optional<std::size_t>,2>;
using Edge=std::pair<std::size_t,Offset>;
constexpr const char* location="cylindrical material channel";
constexpr int radial=0,angular=1,axial=2;
constexpr auto no_fragment=std::numeric_limits<std::size_t>::max();
template<class T>T take(Result<T> result){
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}
std::vector<Rational> with_knots(const std::vector<Rational>& edges,const std::vector<Rational>& knots){
    charge_record(edges.size()+knots.size());
    std::vector<Rational> out;
    out.reserve(edges.size()+knots.size());
    std::set_union(edges.begin(),edges.end(),knots.begin(),knots.end(),std::back_inserter(out),
        [](const auto& a,const auto& b){charge_comparison();return a<b;});
    return out;
}
std::vector<std::size_t> parents(const std::vector<Rational>& host,const std::vector<Rational>& native){
    charge_record(native.size()-1);
    std::vector<std::size_t> parent;
    parent.reserve(native.size()-1);
    std::size_t next=1;
    for(std::size_t i=0;i+1<native.size();++i){
        charge_node();
        if(native[i]==host[next])++next;
        parent.push_back(next-1);
    }
    return parent;
}
std::size_t flatten(const Offset& shape,const Offset& cell){
    return (cell[0]*shape[1]+cell[1])*shape[2]+cell[2];
}
CylindricalRZPoint midpoint(const CylindricalGrid& grid,std::size_t r,std::size_t z){
    return {(grid.radial_edges[r]+grid.radial_edges[r+1])/Rational(2),
        (grid.axial_edges[z]+grid.axial_edges[z+1])/Rational(2)};
}
template<class Each>void each_edge(const CylindricalGrid& grid,const CylindricalFace& f,Each visit){
    const auto axis=static_cast<unsigned>(f.key.axis);
    Offset base{};
    base[axis]=f.knot;
    std::array<std::size_t,2> varying{};
    for(std::size_t i=0,j=0;i<base.size();++i)if(i!=axis){
        varying[j]=i;
        base[i]=f.tangential_cells[j++];
    }
    for(std::size_t i=0;i<varying.size();++i)for(std::size_t end:{0,1}){
        charge_node();
        const auto tangent=varying[i];
        auto edge=base;
        edge[varying[1-i]]+=end;
        edge[angular]%=grid.shape[angular];
        if(grid.radial_edges[edge[radial]]==0){
            if(tangent==angular)continue;
            if(tangent==axial)edge[angular]=0;
        }
        visit(Edge{tangent,edge});
    }
}
class Components {
public:
    explicit Components(std::size_t size){
        charge_record(size);parent.resize(size);
        std::iota(parent.begin(),parent.end(),std::size_t(0));
    }
    std::size_t root(std::size_t i){
        while(parent[i]!=i){
            charge_node();
            parent[i]=parent[parent[i]];
            i=parent[i];
        }
        return i;
    }
    void join(std::size_t a,std::size_t b){
        a=root(a);b=root(b);
        parent[std::max(a,b)]=std::min(a,b);
    }
private:
    std::vector<std::size_t> parent;
};
struct Exposure {
    SourceId source;
    int orientation;
    std::vector<SurfaceTag> tags;
};
struct Candidate {
    CylindricalChannelPiece piece;
    std::optional<std::size_t> host;
    Sides fragments;
    std::optional<Exposure> exposure;
};
using FaceGroup=std::tuple<std::optional<std::size_t>,Sides,bool,std::vector<std::string>>;
class Builder {
public:
    Builder(const CylindricalGrid& native,CylindricalChannelSupport& channel,AnalysisWork& work,
        const std::vector<bool>* active):
        grid(native),channel(channel),work(work),active_hosts(active){}
    void build(){
        sample_cells();
        if(active_hosts)validate_active_axis();
        build_fragments();
        collect_faces();
        connect_faces();
    }
private:
    const CylindricalGrid& grid;
    CylindricalChannelSupport& channel;
    AnalysisWork& work;
    const std::vector<bool>* active_hosts;
    std::vector<CylindricalRZPointEvidence> chambers;
    std::vector<std::size_t> host_cells,fragment_rows;
    std::vector<Candidate> candidates;
    std::map<std::tuple<int,std::size_t,std::size_t>,std::optional<Exposure>> facet_proofs;

    std::string address(std::size_t host,const CylindricalRZPoint& point)const{
        const auto& c=channel.host.cells[host].key;
        return c.grid+"/"+c.version+"/"+std::to_string(c.index[0])+"/"+std::to_string(c.index[1])+"/"+
            std::to_string(c.index[2])+"/(r="+text(point[0])+",z="+text(point[1])+")";
    }
    const CylindricalRZPointEvidence& chamber(std::size_t raw)const{
        const auto& c=grid.cells[raw].offset;
        return chambers[c[radial]*grid.shape[axial]+c[axial]];
    }
    const MaterialId& material(std::size_t raw)const{return *chamber(raw).material.material;}
    bool raw_active(std::size_t raw)const{return !active_hosts||(*active_hosts)[host_cells[raw]];}
    bool active_chamber(std::size_t r,std::size_t z)const{
        for(std::size_t sector=0;sector<grid.shape[angular];++sector){
            charge_node();
            if(raw_active(flatten(grid.shape,{r,sector,z})))return true;
        }
        return false;
    }
    void validate_active_axis(){
        if(grid.radial_edges.front()!=0)return;
        for(const auto& segment:grid.axis_segments){
            const auto z=segment.axial_cell;
            if(!active_chamber(0,z))continue;
            const CylindricalRZPoint point{Rational(0),midpoint(grid,0,z)[1]};
            if(take(cylindrical_rz_point_with_work(channel.proof,point,work)).material.state!=MaterialState::Interior)
                fail("CYLINDRICAL_ML_AXIAL_SUPPORT","an active open axial segment requires a unique physical material",
                    grid.request.id+"/axis/"+text(point[1]));
        }
    }
    void sample_cells(){
        const auto host_r=parents(channel.host.radial_edges,grid.radial_edges);
        const auto host_z=parents(channel.host.axial_edges,grid.axial_edges);
        charge_record(grid.cells.size()+grid.shape[radial]*grid.shape[axial]);
        host_cells.reserve(grid.cells.size());
        for(const auto& c:grid.cells){
            charge_node();
            host_cells.push_back(flatten(channel.host.shape,
                {host_r[c.offset[radial]],c.offset[angular],host_z[c.offset[axial]]}));
        }
        for(std::size_t r=0;r<grid.shape[radial];++r)for(std::size_t z=0;z<grid.shape[axial];++z){
            charge_node();
            if(active_hosts&&!active_chamber(r,z)){
                chambers.emplace_back();
                continue;
            }
            const auto point=midpoint(grid,r,z);
            auto sample=take(cylindrical_rz_point_with_work(channel.proof,point,work));
            if(sample.material.state!=MaterialState::Interior||!sample.material.material||sample.material.confirmed_regions.empty()){
                const auto host=host_cells[flatten(grid.shape,{r,0,z})];
                const auto& notes=sample.material.diagnostics;
                fail("CYLINDRICAL_RZ_MATERIAL",notes.empty()?"open RZ chamber has no unique material":notes.front().message,address(host,point));
            }
            chambers.push_back(std::move(sample));
        }
    }
    void build_fragments(){
        Components connected(grid.cells.size());
        for(const auto& face:grid.faces){
            charge_node();
            if(!face.occurrences[0]||!face.occurrences[1])continue;
            const auto a=face.occurrences[0]->cell,b=face.occurrences[1]->cell;
            if(!raw_active(a)||!raw_active(b))continue;
            if(host_cells[a]==host_cells[b]&&material(a)==material(b))connected.join(a,b);
        }
        charge_record(2*grid.cells.size());
        std::vector<std::optional<std::size_t>> fragment_ids(grid.cells.size());
        fragment_rows.reserve(grid.cells.size());
        for(std::size_t raw=0;raw<grid.cells.size();++raw){
            charge_node();
            if(!raw_active(raw)){fragment_rows.push_back(no_fragment);continue;}
            auto& id=fragment_ids[connected.root(raw)];
            if(!id){
                charge_record(5);
                id=channel.fragments.size();
                channel.fragments.push_back({host_cells[raw],material(raw),{},{},{}});
            }
            auto& fragment=channel.fragments[*id];
            for(const auto& region:chamber(raw).material.confirmed_regions){
                charge_node();
                const auto found=std::find(fragment.regions.begin(),fragment.regions.end(),region);
                if(found==fragment.regions.end()){
                    charge_record(region.value.size()+1);
                    fragment.regions.push_back(region);
                }
            }
            charge_record();
            fragment.cells.push_back(raw);
            fragment_rows.push_back(*id);
        }
    }
    std::optional<std::size_t> host_face(const CylindricalFace& native,const Sides& active)const{
        const auto axis=native.key.axis;
        const auto& use=native.occurrences;
        if(axis!=angular&&active[0]&&active[1]&&host_cells[use[0]->cell]==host_cells[use[1]->cell])return {};
        const std::size_t side=active[0]?0:1;
        return channel.host.cells[host_cells[use[side]->cell]].faces[2*axis+(side==0?1:0)];
    }
    bool same_material_completion(std::vector<SourceEvidence>& signs,const std::vector<std::size_t>& unresolved,
        std::size_t depth,const MaterialId& expected){
        charge_node();
        if(depth==unresolved.size()){
            const auto rules=take(interpret_with_work(channel.proof.definition,signs,work));
            if(!rules.complete){
                const auto& d=rules.query.diagnostics.front();
                fail(d.code,d.message,d.location);
            }
            return rules.query.state==MaterialState::Interior&&rules.query.material==expected;
        }
        auto& sign=signs[unresolved[depth]].sign;
        sign=Sign::Negative;
        const bool low=same_material_completion(signs,unresolved,depth+1,expected);
        sign=Sign::Positive;
        return low&&same_material_completion(signs,unresolved,depth+1,expected);
    }
    bool same_material_opening(CylindricalRZPointEvidence point,const MaterialId& expected){
        if(point.material.state==MaterialState::Interior)return point.material.material==expected;
        if(point.material.state!=MaterialState::BoundaryCandidate)return false;
        std::vector<std::size_t> zeros;
        for(std::size_t i=0;i<point.sources.size();++i){
            charge_node();
            const auto& source=point.sources[i];
            if(source.sign!=Sign::Zero)continue;
            // An explicitly selected same-material surface must not be
            // silently removed by a physical-material quotient.
            const auto tags=take(surfaces_with_work(channel.proof.definition,source.source,expected,expected,work));
            if(!tags.complete){
                const auto& d=tags.diagnostics.front();
                fail(d.code,d.message,d.location);
            }
            if(!tags.tags.empty())return false;
            const auto& relevant=point.material.zero_sources;
            if(std::find(relevant.begin(),relevant.end(),source.source)==relevant.end())continue;
            charge_record();zeros.push_back(i);
        }
        // Preserve all original geometry rules at their exact zero points.
        // The physical quotient is justified only if even the missing
        // strict signs cannot change the material or produce a rule gap.
        return !zeros.empty()&&same_material_completion(point.sources,zeros,0,expected);
    }
    std::optional<Exposure> prove_facet(const CylindricalFace& face){
        const auto a=face.occurrences[0]->cell,b=face.occurrences[1]->cell;
        const int axis=face.key.axis;
        const auto& offset=grid.cells[a].offset;
        auto point=midpoint(grid,offset[radial],offset[axial]);
        const std::size_t dimension=axis==radial?0:1;
        point[dimension]=axis==radial?grid.radial_edges[face.knot]:grid.axial_edges[face.knot];
        auto at=take(cylindrical_rz_point_with_work(channel.proof,point,work));
        if(material(a)==material(b)){
            if(!same_material_opening(std::move(at),material(a)))
                fail("CYLINDRICAL_RZ_OPENING","a nominal same-material opening has undefined or different material on the actual facet",address(host_cells[a],point));
            return {};
        }
        if(at.material.state!=MaterialState::BoundaryCandidate)
            fail("CYLINDRICAL_RZ_INTERFACE","different materials lack a common original boundary candidate",address(host_cells[a],point));
        const auto& low=chamber(a).sources;
        const auto& high=chamber(b).sources;
        std::optional<Exposure> result;
        for(std::size_t i=0;i<at.sources.size();++i){
            charge_node();
            if(at.sources[i].sign!=Sign::Zero||low[i].sign==high[i].sign||
               low[i].sign==Sign::Zero||high[i].sign==Sign::Zero)continue;
            const auto& id=at.sources[i].source;
            const int direction=low[i].sign==Sign::Negative?1:-1;
            if(!take(cylindrical_rz_regular_facet_with_work(channel.proof,id,point,dimension,direction,work)))continue;
            if(result)
                fail("CYLINDRICAL_RZ_MULTIPLE_SOURCES","different regular original sources coincide throughout this finite facet",address(host_cells[a],point));
            auto tags=take(surfaces_with_work(channel.proof.definition,id,
                material(direction>0?a:b),material(direction>0?b:a),work));
            if(!tags.complete){
                const auto& d=tags.diagnostics.front();
                fail(d.code,d.message,d.location);
            }
            charge_record(id.value.size()+1);
            result=Exposure{id,direction,std::move(tags.tags)};
        }
        if(!result)
            fail("CYLINDRICAL_RZ_REGULAR_FACET","material transition has no proved regular original RZ normal on its finite facet",address(host_cells[a],point));
        return result;
    }
    const std::optional<Exposure>& facet_proof(const CylindricalFace& face){
        const auto& t=face.tangential_cells;
        const auto key=std::tuple{face.key.axis,face.knot,face.key.axis==radial?t[1]:t[0]};
        charge_comparison();
        const auto prior=facet_proofs.find(key);
        if(prior!=facet_proofs.end())return prior->second;
        auto exposure=prove_facet(face);
        charge_record(3);
        return facet_proofs.emplace(key,std::move(exposure)).first->second;
    }
    void collect_faces(){
        for(std::size_t i=0;i<grid.faces.size();++i){
            charge_node();
            const auto& face=grid.faces[i];
            Sides sides;
            for(std::size_t s=0;s<sides.size();++s)if(face.occurrences[s]){
                const auto fragment=fragment_rows[face.occurrences[s]->cell];
                if(fragment!=no_fragment)sides[s]=fragment;
            }
            if(!sides[0]&&!sides[1])continue;
            const auto host=host_face(face,sides);
            const std::optional<Exposure>* exposure=nullptr;
            if(sides[0]&&sides[1]&&face.key.axis!=angular)exposure=&facet_proof(face);
            if(!host&&sides[0]==sides[1])continue;
            const int orientation=exposure&&*exposure?(*exposure)->orientation:1;
            if(orientation<0)std::swap(sides[0],sides[1]);
            charge_record(6);
            Candidate candidate{{i,orientation,std::nullopt,1},host,sides,{}};
            if(exposure)candidate.exposure=*exposure;
            candidates.push_back(std::move(candidate));
        }
    }
    void connect_faces(){
        Components connected(candidates.size());
        std::map<FaceGroup,std::size_t> groups;
        std::map<std::pair<std::size_t,Edge>,std::size_t> edges;
        for(std::size_t i=0;i<candidates.size();++i){
            charge_node();
            const auto& row=candidates[i];
            auto sides=row.fragments;
            std::vector<std::string> tags;
            if(row.exposure){
                if(sides[0]>sides[1])std::swap(sides[0],sides[1]);
                for(const auto& tag:row.exposure->tags){
                    charge_record(tag.value.size()+1);
                    tags.push_back(tag.value);
                }
            }
            charge_record(5);
            const auto group=groups.emplace(FaceGroup{row.host,sides,row.exposure.has_value(),std::move(tags)},groups.size()).first->second;
            each_edge(grid,grid.faces[row.piece.grid_face],[&](const Edge& edge){
                charge_record(6);
                const auto [prior,inserted]=edges.emplace(std::pair{group,edge},i);
                if(!inserted)connected.join(prior->second,i);
            });
        }
        charge_record(candidates.size());
        std::vector<std::optional<std::size_t>> face_ids(candidates.size());
        for(std::size_t i=0;i<candidates.size();++i){
            charge_node();
            auto& id=face_ids[connected.root(i)];
            const auto& row=candidates[i];
            if(!id){
                charge_record(6);
                id=channel.faces.size();
                channel.faces.push_back({row.host,row.fragments,
                    row.exposure?std::optional<SourceId>{row.exposure->source}:std::nullopt,
                    row.exposure?row.exposure->tags:std::vector<SurfaceTag>{},{}});
                for(std::size_t s=0;s<row.fragments.size();++s)if(row.fragments[s]&&(s==0||row.fragments[s]!=row.fragments[0])){
                    charge_record();
                    channel.fragments[*row.fragments[s]].faces.push_back(*id);
                }
            }
            auto& face=channel.faces[*id];
            auto piece=row.piece;
            if(row.exposure){
                charge_record(row.exposure->source.value.size());
                piece.source=row.exposure->source;
                piece.source_to_face=face.fragments==row.fragments?1:-1;
                piece.orientation*=piece.source_to_face;
                if(face.source!=piece.source||piece.source_to_face<0)face.source.reset();
            }
            charge_record(4);
            face.pieces.push_back(std::move(piece));
        }
    }
};
}
static Result<std::shared_ptr<const CylindricalPureTopology>> build_channel(
    const CheckedDefinition& definition,const CylindricalGridRequest& request,AnalysisWork& work,
    const std::vector<Rational>& support,unsigned support_axis,CylindricalChannelAdmission admission,
    const std::vector<bool>* active,CylindricalCapProbe* cap_probe=nullptr){
    if(cap_probe)cap_probe->possible=false;
    try{
        AnalysisScope scope(work);
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        auto host=take(build_cylindrical_grid_with_work(request,work));
        if(active&&active->size()!=host.cells.size())
            fail("CYLINDRICAL_ML_CHILD_SCOPE","the active mask must address every actual host lattice row",request.id);
        auto proof=take(prove_cylindrical_rz_with_work(definition,
            {host.radial_edges.front(),host.axial_edges.front()},{host.radial_edges.back(),host.axial_edges.back()},work,
            admission==CylindricalChannelAdmission::HostRadialSquare?&host:nullptr,cap_probe));
        const auto cap=remaining_resource(work,AnalysisResource::Records);
        const CylindricalGridRequest native_request{request.id,request.version,request.layer,{},{},
            request.sectors,{},cap,cap,cap,cap};
        auto radial_knots=with_knots(host.radial_edges,proof.knots[0]);
        auto axial_knots=with_knots(host.axial_edges,proof.knots[1]);
        if(!support.empty()){
            if(support_axis!=radial&&support_axis!=axial)
                fail("CYLINDRICAL_ML_FINE_CLIP_REQUIRED","extra proof cuts need a real radial or axial coordinate",request.id);
            const auto& edges=support_axis==radial?host.radial_edges:host.axial_edges;
            auto& knots=support_axis==radial?radial_knots:axial_knots;
            charge_comparison();
            if(support.front()<=edges.front()||support.back()>=edges.back())
                fail("CYLINDRICAL_ML_FINE_CLIP_REQUIRED","an inherited cut is outside the actual ordinary proof carrier",request.id);
            knots=with_knots(knots,support);
        }
        auto native=take(build_cylindrical_support_grid_with_work(native_request,radial_knots,axial_knots,work));
        charge_record(2);
        auto channel=std::make_shared<CylindricalChannelSupport>(CylindricalChannelSupport{std::move(host),std::move(proof),{},{}});
        Builder(native,*channel,work,active).build();
        auto original=std::make_shared<CheckedDefinition>(definition);
        const auto& ast=SupportAccess::definition(*original);
        charge_record(3*ast.nodes.size()+ast.roots.size()+1);
        const auto sources=take(rule_sources_with_work(definition,work));
        if(!sources.complete){
            const auto& d=sources.diagnostics.front();
            fail(d.code,d.message,d.location);
        }
        std::vector<std::size_t> active;
        for(const auto& source:sources.sources){charge_record();active.push_back(ast.functions.at(source.value));}
        auto prepared=numerical(std::shared_ptr<const Definition>(std::move(original),&ast));
        CylindricalPureTopology out{definition,std::move(native),std::move(prepared),std::move(active),
            std::vector<bool>(ast.roots.size(),true),{},{},0,{},std::move(channel)};
        return success(std::make_shared<const CylindricalPureTopology>(std::move(out)));
    }catch(const Failure& e){return failure<std::shared_ptr<const CylindricalPureTopology>>(e);}
}
Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_channel_with_work(
    const CheckedDefinition& definition,const CylindricalGridRequest& request,AnalysisWork& work,
    const std::vector<Rational>& support,unsigned support_axis,CylindricalChannelAdmission admission,CylindricalCapProbe* cap_probe){
    return build_channel(definition,request,work,support,support_axis,admission,nullptr,cap_probe);
}
Result<std::shared_ptr<const CylindricalPureTopology>> build_cylindrical_active_channel_with_work(
    const CheckedDefinition& definition,const CylindricalGridRequest& request,const std::vector<bool>& active,AnalysisWork& work){
    return build_channel(definition,request,work,{},0,CylindricalChannelAdmission::HostRadialSquare,&active);
}
}

// 2026-12-02 23:45 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-02 23:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 23:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 17:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)
