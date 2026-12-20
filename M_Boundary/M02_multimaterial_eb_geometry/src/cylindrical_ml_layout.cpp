// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_grid_detail.hpp"
#include "cylindrical_channel_detail.hpp"
#include "cylindrical_aligned_detail.hpp"
#include "cylindrical_ml_detail.hpp"
#include "cylindrical_height_detail.hpp"
#include "cylindrical_ml_refinement_detail.hpp"
#include "cylindrical_public_detail.hpp"
#include "cylindrical_skeleton_detail.hpp"
#include "hierarchy_components.hpp"
#include "hierarchy_ml_detail.hpp"
#include "implicit_topology_detail.hpp"
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <algorithm>
#include <initializer_list>
#include <map>
#include <string_view>
#include <boost/uuid/detail/sha1.hpp>

namespace algoplasma::geometry::implicit::detail {
struct CylindricalMLBandSources::Data {
    unsigned axis;
    std::array<std::shared_ptr<const CylindricalGrid>,2> hosts;
    CylindricalMLOffset ratio;
    std::vector<std::size_t> covered;
    std::vector<CylindricalMLBandSource> windows;
    std::vector<CylindricalMLBandJoin> joins;
    AnalysisConsumption consumption;
    std::vector<CylindricalMLBand> effective_coarse;
    std::vector<CylindricalMLRZJoin> rz_joins{};
    std::vector<CylindricalMLConnection> rz_witnesses{};
    std::shared_ptr<const CylindricalGrid> effective_fine{};
};
struct CylindricalMLBandSourcesAccess {
    using Data=CylindricalMLBandSources::Data;
    static CylindricalMLBandSources publish(Data data){
        return CylindricalMLBandSources(std::make_shared<const Data>(std::move(data)));
    }
    static const std::vector<CylindricalMLRZJoin>& rz_joins(const CylindricalMLBandSources& sources)noexcept{
        return sources.data_->rz_joins;
    }
    static const CylindricalMLConnection* rz_witness(const CylindricalMLBandSources& sources,std::size_t row)noexcept{
        const auto& witnesses=sources.data_->rz_witnesses;
        return row<witnesses.size()?&witnesses[row]:nullptr;
    }
    static const std::shared_ptr<const CylindricalGrid>& effective_fine(const CylindricalMLBandSources& sources)noexcept{
        return sources.data_->effective_fine;
    }
};

namespace {
using Index=std::array<std::int64_t,3>;
using Offset=CylindricalMLOffset;
using Band=CylindricalMLBand;
using Face=::algoplasma::geometry::implicit::HierarchyFaceRecord;
using Source=CylindricalMLMaterialTopologyData::ActiveSource;
constexpr unsigned radial=0,angular=1,axial=2;
constexpr const char* place="cylindrical ML axial layout";

void require(bool condition,const char* code,const char* message,const std::string& where=place){
    if(!condition)fail(code,message,where);
}
template<class T>T checked(Result<T> result){
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}
struct Plan {Band direct,effective;bool fine_high;unsigned axis=axial;};

template<class Select>
std::vector<bool> height_activity(const CylindricalGrid& host,Select selected){
    charge_record(host.cells.size());
    std::vector<bool> mask;
    mask.reserve(host.cells.size());
    for(std::size_t row=0;row<host.cells.size();++row){
        charge_node();
        mask.push_back(selected(host.cells[row],row));
    }
    return mask;
}

// Only the native grid and the complete per-parent counts established by
// cylindrical_ml_coverage reach this shared section scan.
template<class Visit>
void scan_band_sections(const CylindricalGrid& coarse,const std::vector<std::size_t>& covered,
    Band effective,unsigned axis,const char* incomplete_section,Visit visit){
    require(axis==radial||axis==axial,"CYLINDRICAL_ML_BAND_AXIS","an active band axis must be radial or axial",coarse.request.id);
    const auto count=coarse.shape[axis],nz=coarse.shape[axial];
    require(effective.lower<=effective.upper&&effective.upper<=count,"CYLINDRICAL_ML_CHILD_SCOPE",
        "the effective parent interval must be a half-open range in the actual host",coarse.request.id);
    const bool along_radius=axis==radial;
    const auto radial_stride=coarse.cells.size()/coarse.shape[radial];
    const auto section_size=along_radius?radial_stride:coarse.cells.size()/nz;
    const auto* code=along_radius?"CYLINDRICAL_ML_RADIAL_LAYOUT":"CYLINDRICAL_ML_AXIAL_LAYOUT";
    for(std::size_t k=0;k<count;++k){
        const auto first=along_radius?k*radial_stride:k;
        const auto step=along_radius?1:nz;
        const bool full=covered[first]!=0;
        for(std::size_t n=0;n<section_size;++n){
            charge_node();
            const auto row=first+n*step; // Bounded by the canonical host cell count.
            if((covered[row]!=0)!=full)
                fail(code,incomplete_section,cell_address(coarse.cells[row].key));
        }
        if(effective.lower<=k&&k<effective.upper)visit(k,first,full,code);
        else if(full)fail("CYLINDRICAL_ML_CHILD_SCOPE","the covered parent lies outside the actual effective parent layer",
            cell_address(coarse.cells[first].key));
    }
}

void collect_band_windows(CylindricalMLBandWindows& out,const CylindricalGrid& coarse,const std::vector<std::size_t>& covered,
    const Offset& ratios,Band effective,unsigned axis,bool sections_certified){
    const auto start=out.windows.size();
    const auto add=[&](std::size_t k,bool full){
        // Nesting bounds the multiplication by the actual fine host size.
        const auto ratio=ratios[axis];
        if(out.windows.size()!=start&&out.windows.back().fine.has_value()==full){
            auto& prior=out.windows.back();
            prior.parent.upper=k+1;
            if(prior.fine)prior.fine->upper=(k+1)*ratio;
            return;
        }
        if(out.windows.size()!=start){
            charge_record();
            out.transitions.push_back({k,k*ratio,full,out.windows.size()-1});
        }
        charge_record();
        out.windows.push_back({{k,k+1},full?std::optional<Band>{{k*ratio,(k+1)*ratio}}:std::nullopt});
    };
    if(sections_certified){
        // The two-host inventory already checked each complete tangential
        // section in the full parent domain. Only its anchors are needed here.
        const auto stride=axis==radial?coarse.cells.size()/coarse.shape[radial]:1;
        for(auto k=effective.lower;k<effective.upper;++k){charge_node();add(k,covered[k*stride]!=0);}
    }else scan_band_sections(coarse,covered,effective,axis,"a covered interval must include every tangential cell",
        [&](std::size_t k,std::size_t,bool full,const char*){add(k,full);});
}
CylindricalMLBandWindows plan_band_windows(const CylindricalGrid& coarse,const std::vector<std::size_t>& covered,
    const Offset& ratios,Band effective,unsigned axis,bool sections_certified=false){
    CylindricalMLBandWindows out;
    collect_band_windows(out,coarse,covered,ratios,effective,axis,sections_certified);
    return out;
}

Plan partition_end_band(const CylindricalGrid& coarse,Band effective,Band occupied,const Offset& ratio,unsigned axis){
    if(occupied.empty())return {effective,{0,0},false,axis};
    if(occupied.lower!=effective.lower&&occupied.upper!=effective.upper){
        const bool along_radius=axis==radial;
        const auto first=along_radius?occupied.lower*(coarse.cells.size()/coarse.shape[radial]):occupied.lower;
        fail(along_radius?"CYLINDRICAL_ML_RADIAL_LAYOUT":"CYLINDRICAL_ML_AXIAL_LAYOUT",
            "the covered band must meet a physical end of the effective window",cell_address(coarse.cells[first].key));
    }
    const bool high=occupied.lower!=effective.lower;
    return {high?Band{effective.lower,occupied.lower}:Band{occupied.upper,effective.upper},
        {occupied.lower*ratio[axis],occupied.upper*ratio[axis]},high,axis};
}
Plan band_plan(const CylindricalGrid& coarse,const std::vector<std::size_t>& covered,const Offset& ratio,
    Band effective,unsigned axis){
    Band occupied{effective.upper,effective.upper};
    scan_band_sections(coarse,covered,effective,axis,"an end band must cover every tangential cell in each selected host interval",
        [&](std::size_t k,std::size_t first,bool full,const char* code){
            if(!full)return;
            if(occupied.empty())occupied.lower=k;
            else if(occupied.upper!=k)fail(code,"covered intervals along the band axis must be contiguous",cell_address(coarse.cells[first].key));
            occupied.upper=k+1;
        });
    return partition_end_band(coarse,effective,occupied,ratio,axis);
}
Plan certified_end_band_plan(const CylindricalGrid& coarse,const std::vector<std::size_t>& covered,const Offset& ratio,
    Band effective,unsigned axis,const CylindricalMLCoverageBands& sections){
    if(!sections.any)return {effective,{0,0},false,axis};
    const auto extent=coarse.shape[axis];
    const auto occupied=sections.full?Band{0,extent}:sections.envelope;
    const auto boundary_cuts=std::size_t(occupied.lower!=0)+(occupied.upper!=extent);
    if((sections.full||sections.axis==axis)&&sections.cuts==boundary_cuts&&
        effective.lower<=occupied.lower&&occupied.upper<=effective.upper)
        return partition_end_band(coarse,effective,occupied,ratio,axis);
    // Keep the detailed per-cell diagnostics for coverage outside the actual
    // window, incomplete tangential sections or noncontiguous coverage.
    return band_plan(coarse,covered,ratio,effective,axis);
}
bool radial_end_candidate(const CylindricalGrid& grid,const std::vector<std::size_t>& covered){
    const auto stride=grid.shape[1]*grid.shape[axial];
    return grid.shape[radial]>1&&((covered.front()!=0)!=(covered[(grid.shape[radial]-1)*stride]!=0));
}
CylindricalGridRequest window(const CylindricalGridRequest& source,Band band,const CylindricalGridRequest* witness=nullptr,
    const std::string& proof_id={},unsigned split_axis=axial){
    const auto copy=[&](const auto& data,std::size_t low,std::size_t upper){
        using Vector=std::decay_t<decltype(data)>;
        if(data.empty())return Vector{};
        charge_record(upper-low);
        if constexpr(std::is_same_v<typename Vector::value_type,std::string>)
            for(auto i=low;i<upper;++i){charge_node();charge_record(data[i].size());}
        return Vector(data.begin()+low,data.begin()+upper);
    };
    const auto& id=witness?proof_id:source.id;
    charge_record(id.size()+source.version.size()+1);
    const auto& selected=witness?*witness:source;
    auto first=source.first_cell;
    first[split_axis]=selected.first_cell[split_axis]+static_cast<std::int64_t>(band.lower);
    const auto& r=split_axis==radial?selected:source;
    const auto& z=split_axis==axial?selected:source;
    const auto nr=r.radial_edges.empty()?r.radial_binary_edges.size():r.radial_edges.size();
    const auto nz=z.axial_edges.empty()?z.axial_binary_edges.size():z.axial_edges.size();
    const auto rlo=split_axis==radial?band.lower:0,rhi=split_axis==radial?band.upper+1:nr;
    const auto zlo=split_axis==axial?band.lower:0,zhi=split_axis==axial?band.upper+1:nz;
    return {id,source.version,source.layer,
        copy(r.radial_edges,rlo,rhi),copy(z.axial_edges,zlo,zhi),
        source.sectors,first,source.maximum_cells,source.maximum_faces,source.maximum_incidences,source.maximum_axis_segments,
        copy(r.radial_binary_edges,rlo,rhi),copy(z.axial_binary_edges,zlo,zhi)};
}
const CylindricalTopologyBackend& cylinder(const ImplicitTopologySnapshot& source){
    return std::get<CylindricalTopologyBackend>(ImplicitTopologyAccess::get(source).input->backend);
}
bool material_channel(const ImplicitTopologySnapshot& snapshot){
    const auto& skeleton=*cylinder(snapshot).geometry;
    return bool(std::get<std::shared_ptr<const CylindricalPureTopology>>(skeleton.geometry)->channel);
}
std::string proof_identity(const ImplicitTopologySnapshot& coarse,const ImplicitTopologySnapshot& fine,
    std::string_view middle={},unsigned axis=axial){
    boost::uuids::detail::sha1 digest;
    const auto add=[&](std::string_view key){
        const auto length=std::to_string(key.size());
        charge_node();
        digest.process_bytes(length.data(),length.size());
        digest.process_byte(':');
        digest.process_bytes(key.data(),key.size());
    };
    add(coarse.identity_key());add(fine.identity_key());
    if(!middle.empty())add(middle);
    boost::uuids::detail::sha1::digest_type words;
    digest.get_digest(words);
    std::string id=axis==radial?"cylindrical radial proof ":"cylindrical axial proof ";
    constexpr char hex[]="0123456789abcdef";
    for(const auto word:words)for(int shift=28;shift>=0;shift-=4)id+=hex[(word>>shift)&15u];
    charge_record(id.size());
    return id;
}
CylindricalMLConnection short_proof(const ImplicitTopologySnapshot& coarse,const ImplicitTopologySnapshot& fine,
    std::int64_t active_cell,Offset ratio,unsigned axis,const MaterialTopologyOptions& options,AnalysisWork& work){
    std::vector<FineCellPresence> valid;
    for(const auto& cell:fine.cells()){
        charge_node();
        if(cell.cell.index[axis]==active_cell){charge_record();valid.push_back({cell.cell.index,true});}
    }
    ratio[axis]=1;
    const auto donors=axis==radial?CylindricalMLDonors::RadialProof:CylindricalMLDonors::AxialProof;
    return connect_cylindrical_ml_with_work(coarse,fine,{ratio,valid},options.limits,work,donors);
}
bool ordinary_only(const CylindricalMLConnection& proof){
    return std::all_of(proof.interface_pieces().begin(),proof.interface_pieces().end(),[](const auto& face){
        charge_node();return face.role==FaceRole::OrdinaryChannel;
    });
}
struct ProofHost {
    const CylindricalGridRequest& request;
    Offset ratio; ///< To the preceding host, unused for the coarsest host.
};
struct ProofWindow {
    std::size_t cut;
    bool fine_high;
    unsigned axis;
};
template<class Hosts>
std::vector<CylindricalMLConnection> adjacent_window_proofs(const CheckedDefinition& definition,
    const Hosts& hosts,const ImplicitTopologySnapshot& direct,const ImplicitTopologySnapshot& effective,
    ProofWindow end,const MaterialTopologyOptions& options,AnalysisWork& work,std::string_view middle={},
    const std::vector<Rational>& supplied_splits={},bool retry_ordinary_ends=true){
    const auto& physical=(hosts.end()-1)->request;
    // Every witness spans precisely the two actual finest intervals beside
    // the interface. Its other coordinates come from its own host.
    const Band local{end.cut-1,end.cut+1};
    const auto wanted=physical.first_cell[end.axis]+static_cast<std::int64_t>(end.cut-!end.fine_high);
    const auto support_axis=end.axis==radial?axial:radial;
    const auto id=proof_identity(direct,effective,middle,end.axis);
    const auto build=[&](const std::vector<Rational>& splits){
        const auto key=splits.empty()?id:id+" ordinary end partition";
        charge_record(hosts.size()-1);
        std::vector<CylindricalMLConnection> proofs;
        proofs.reserve(hosts.size()-1);
        std::optional<ImplicitTopologySnapshot> before;
        for(const auto& host:hosts){
            charge_node();
            const auto scope=window(host.request,local,&physical,key,end.axis);
            auto witness=splits.empty()?publish_cylindrical_ml_window(definition,scope,options,work):
                publish_cylindrical_ml_refined_window(definition,scope,splits,options,work,support_axis);
            if(before)proofs.push_back(short_proof(*before,witness,wanted,host.ratio,end.axis,options,work));
            before=std::move(witness);
        }
        return proofs;
    };
    auto proofs=build(supplied_splits);
    if(end.axis==radial||!retry_ordinary_ends)return proofs;
    const auto strict_ordinary=[](const auto& proof){
        return !material_channel(proof.coarse())&&!material_channel(proof.fine())&&ordinary_only(proof);
    };
    if(!std::all_of(proofs.begin(),proofs.end(),strict_ordinary))return proofs;
    const auto splits=cylindrical_ml_ordinary_end_splits(direct,effective,end.fine_high,end.axis);
    if(splits.empty())return proofs;
    auto refined=build(splits);
    require(std::all_of(refined.begin(),refined.end(),ordinary_only),"CYLINDRICAL_ML_ROLE",
        "refining an existing ordinary end cannot change its certified material role",physical.id);
    return refined;
}

std::vector<CylindricalMLConnection> window_short_proofs(const CheckedDefinition& definition,
    std::initializer_list<ProofHost> hosts,const ImplicitTopologySnapshot& direct,const ImplicitTopologySnapshot& effective,
    ProofWindow end,const MaterialTopologyOptions& options,AnalysisWork& work,std::string_view middle={},
    const std::vector<Rational>& supplied_splits={}){
    return adjacent_window_proofs(definition,hosts,direct,effective,end,options,work,middle,supplied_splits);
}

CylindricalMLBandJoin connect_band_windows(const CheckedDefinition& definition,const CylindricalGridRequest& coarse_host,
    const CylindricalGridRequest& fine_host,const ImplicitTopologySnapshot& direct,const ImplicitTopologySnapshot& effective,
    CylindricalMLBandTransition transition,const Offset& ratio,unsigned axis,const MaterialTopologyOptions& options,AnalysisWork& work){
    if(!material_channel(direct)&&!material_channel(effective))
        return {transition,connect_pure_cylindrical_windows(direct,effective,ratio,axis,transition.fine_high,options.limits,work),{},{}};
    const ProofWindow end{transition.fine_knot,transition.fine_high,axis};
    const auto before_proof=work.used;
    std::optional<CylindricalMLConnection> proof;
    AnalysisConsumption proof_consumption;
    const auto certify=[&](const std::vector<Rational>& splits){
        const auto before=work.used;
        try{
            auto proofs=window_short_proofs(definition,{{coarse_host,{}},{fine_host,ratio}},direct,effective,end,options,work,{},splits);
            proof=std::move(proofs.front());
        }catch(const Failure&){
            add_consumption(proof_consumption,difference(work.used,before));
            throw;
        }
        add_consumption(proof_consumption,difference(work.used,before));
    };
    const auto bind=[&]{
        return bind_cylindrical_ml_window_proof(direct,effective,*proof,ratio,axis,transition.fine_high,
            options.limits,work,before_proof);
    };
    try{
        certify({});
        return {transition,bind(),std::move(proof),proof_consumption};
    }catch(const Failure& e){
        if(axis!=radial||work.failure||e.diagnostic.code!="CYLINDRICAL_ML_FINE_CLIP_REQUIRED"||
            (proof&&!ordinary_only(*proof)))throw;
        // Include the actual native tangential cuts in both proof lattices.
        const auto splits=cylindrical_ml_ordinary_end_splits(direct,effective,transition.fine_high,radial);
        if(splits.empty())throw;
        certify(splits);
        if(!ordinary_only(*proof))throw;
        return {transition,bind(),std::move(proof),proof_consumption};
    }
}

CylindricalMLOuterJoin connect_outer_band(const CylindricalMLActiveWindows& plan,const ImplicitTopologySnapshot& coarse,
    const ImplicitTopologySnapshot& fine,ProofWindow end,bool coincident,std::string_view middle_identity,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    const auto before=work.used;
    const ProofHost c{plan.hosts[0]->request,{}},m{plan.hosts[1]->request,plan.ratios[0]};
    const auto prove=[&](const std::vector<Rational>& splits){
        if(!coincident)return window_short_proofs(plan.definition,{c,m},coarse,fine,end,options,work,{},splits);
        return window_short_proofs(plan.definition,{c,m,{plan.hosts[2]->request,plan.ratios[1]}},
            coarse,fine,end,options,work,middle_identity,splits);
    };
    auto ratio=plan.ratios[0];
    if(coincident)for(std::size_t d=0;d<ratio.size();++d)
        ratio[d]=plan.hosts[2]->shape[d]/plan.hosts[0]->shape[d];
    std::vector<CylindricalMLConnection> proofs;
    const auto bind=[&]()->CylindricalMLOuterJoin{
        auto& first=proofs.front();
        if(!coincident){
            auto active=bind_cylindrical_ml_window_proof(coarse,fine,first,ratio,end.axis,end.fine_high,options.limits,work,before);
            return {std::move(active),std::move(first),std::nullopt,{}};
        }
        auto& second=proofs[1];
        auto composed=compose_cylindrical_ml_window_proofs(first,second,options.limits,work);
        auto active=bind_cylindrical_ml_window_proof(coarse,fine,composed.connection,ratio,end.axis,end.fine_high,options.limits,work,before);
        return {std::move(active),std::move(first),std::move(second),std::move(composed.middle_pieces)};
    };
    try{
        proofs=prove({});
        return bind();
    }catch(const Failure& e){
        if(end.axis!=radial||work.failure||e.diagnostic.code!="CYLINDRICAL_ML_FINE_CLIP_REQUIRED"||
            !std::all_of(proofs.begin(),proofs.end(),ordinary_only))throw;
        const auto splits=cylindrical_ml_ordinary_end_splits(coarse,fine,end.fine_high,end.axis);
        if(splits.empty())throw;
        proofs=prove(splits);
        if(!std::all_of(proofs.begin(),proofs.end(),ordinary_only))throw;
        return bind();
    }
}

template<class Windows>
std::shared_ptr<const std::string> band_identity(const CheckedDefinition& definition,const CylindricalGrid& coarse,
    const CylindricalGrid& fine,unsigned axis,const MaterialTopologyOptions& options,const MaterialTopologyLimits& limits,
    const char* role,Windows windows){
    const auto max=limits.maximum_identity_characters;
    std::string out;
    const auto write=[&](std::string_view token){
        const auto length=std::to_string(token.size());
        const auto remaining=max-out.size();
        require(length.size()+1<=remaining&&token.size()<=remaining-length.size()-1,
            "CYLINDRICAL_ML_BUDGET","logical layer identity exceeds its byte quota",coarse.request.id);
        charge_record(length.size()+1+token.size());
        out+=length;out+=':';out+=token;
    };
    write(role);
    if(axis==radial)write("radial band");
    write(*source_identity(definition,max));
    write(options.geometry_version);write(options.version);
    for(const auto* grid:{&coarse,&fine}){
        const auto& r=grid->request;
        write(r.id);write(r.version);write(std::to_string(r.layer.ml));write(std::to_string(r.sectors));
        for(const auto i:r.first_cell)write(std::to_string(i));
        for(const auto* edges:{&grid->radial_edges,&grid->axial_edges}){
            write(std::to_string(edges->size()));
            for(const auto& edge:*edges){charge_node();write(text(edge));}
        }
    }
    windows(write);
    charge_record();return std::make_shared<const std::string>(std::move(out));
}
std::shared_ptr<const std::string> identity(const CheckedDefinition& definition,const CylindricalGrid& coarse,
    const CylindricalGrid& fine,const Plan& plan,const MaterialTopologyOptions& options,bool is_fine,std::string_view child={}){
    return band_identity(definition,coarse,fine,plan.axis,options,options.limits,
        is_fine?"cylindrical effective fine v1":"cylindrical logical coarse v1",[&](const auto& write){
            write(std::to_string(plan.effective.lower));write(std::to_string(plan.effective.upper));
            if(!child.empty())write(child);
        });
}

class MaterialRows {
public:
    static CylindricalMLTopParentRows native(const CylindricalMLStackLayer& layer,const MaterialTopologyLimits& limits){
        MaterialRows rows(limits);
        CylindricalMLTopParentRows result;
        const auto& original=*layer.original;
        const auto& geometry=cylinder(original).geometry;
        charge_record();
        result.coarse=std::make_shared<HierarchyLevelData>();
        auto& level=*result.coarse;
        level.cylindrical_root=layer.host;
        level.cylindrical=std::shared_ptr<const CylindricalGrid>(geometry,&cylindrical_host_grid(*geometry));
        level.identity=std::make_shared<const std::string>(checked_key(
            {"cylindrical adjacent stack leaf v1",original.identity_key()},limits.maximum_identity_characters));
        charge_record(level.identity->size());
        for(const auto& physical:original.cells())rows.cell(level,physical.cell,false);
        rows.register_direct(level,original,result.direct_coarse);
        return result;
    }
protected:
    explicit MaterialRows(const MaterialTopologyLimits& limits):limits(limits){}
    void relation(const std::string& where){
        require(links<limits.maximum_relations,"CYLINDRICAL_ML_BUDGET","logical layout relation quota exhausted",where);
        ++links;charge_record();
    }
    void cell(HierarchyLevelData& level,const CellKey& key,bool full){
        charge_node();charge_record(3+2*key.grid.size()+2*key.version.size());
        require(level.cell_rows.emplace(key.index,level.cells.size()).second,"CYLINDRICAL_ML_CHILD_DUPLICATE",
            "logical layout has a duplicate physical cell",key.grid);
        level.cells.push_back({key,full,{}});
    }
    HierarchyFragmentId body(HierarchyLevelData& level,std::size_t cell,const MaterialId& material){
        const auto& host=level.cells[cell].key;
        require(level.fragments.size()<limits.maximum_fragments,"CYLINDRICAL_ML_BUDGET",
            "logical fragment quota exhausted",host.grid);
        auto id=ImplicitTopologyAccess::id<HierarchyFragmentTag>(level.identity,level.fragments.size());
        relation(host.grid);charge_record(2+material.value.size());
        level.fragments.push_back({id,cell,material,{},{},{}});
        level.cells[cell].fragments.push_back(id);
        return id;
    }
    void root(HierarchyLevelData& level,const HierarchyFragmentId& owner,HierarchyOriginalFragment fragment){
        relation(fragment.volume.key());
        level.fragments[owner.ordinal()].roots.push_back(std::move(fragment));
    }
    void register_direct(HierarchyLevelData& level,const ImplicitTopologySnapshot& original,std::vector<HierarchyFragmentId>& rows){
        level.cylindrical_material_axis|=cylindrical_material_axis(*cylinder(original).geometry);
        charge_record(original.fragments().size());
        rows.reserve(original.fragments().size());
        for(const auto& fragment:original.fragments()){
            charge_node();
            const auto site=level.cell_rows.at(fragment.volume.scope().cell.index);
            if(level.cells[site].covered)fail("CYLINDRICAL_ML_CHILD_SCOPE","actual direct source overlaps an inherited cell",fragment.volume.key());
            auto id=body(level,site,fragment.material);
            root(level,id,{fragment.id,fragment.volume});
            rows.push_back(std::move(id));
        }
    }
    void direct_bodies(HierarchyLevelData& coarse,const ImplicitTopologySnapshot& source,
        std::vector<HierarchyFragmentAddress>& rows){
        charge_record(source.fragments().size());rows.reserve(source.fragments().size());
        for(const auto& fragment:source.fragments()){
            charge_node();
            const auto site=coarse.cell_rows.at(fragment.volume.scope().cell.index);
            require(!coarse.cells[site].covered,"CYLINDRICAL_ML_CHILD_SCOPE","direct source overlapped inherited parent",fragment.volume.key());
            auto id=body(coarse,site,fragment.material);
            root(coarse,id,{fragment.id,fragment.volume});
            rows.push_back({coarse.physical_layer(),std::move(id)});
        }
    }
    static void reserve_fine_bodies(std::size_t n,std::vector<HierarchyFragmentAddress>& rows,
        std::vector<HierarchyFragmentId>& parents){
        charge_record(n);rows.reserve(n);
        charge_record(n);parents.reserve(n);
    }
    template<class FineCell>
    void fine_bodies(HierarchyLevelData& coarse,HierarchyLevelData& fine,const ImplicitTopologySnapshot& source,
        const std::vector<std::size_t>& mapping,FineCell fine_cell,std::vector<HierarchyFragmentAddress>& rows,
        std::vector<HierarchyFragmentId>& parents){
        const auto parent_of=[&](std::size_t ordinal){return mapping.at(fine_cell(source.fragments().at(ordinal)));};
        const auto n=source.fragments().size();
        HierarchyComponents connected(n);
        for(const auto& face:source.faces()){
            charge_node();
            if(face.role!=FaceRole::OrdinaryChannel||!face.sides[0].fragment||!face.sides[1].fragment)continue;
            const auto a=face.sides[0].fragment->ordinal(),b=face.sides[1].fragment->ordinal();
            if(parent_of(a)==parent_of(b))connected.join(a,b);
        }
        charge_record(n);
        std::vector<HierarchyFragmentId> groups(n);
        for(const auto& fragment:source.fragments()){
            charge_node();
            const auto child=body(fine,fine_cell(fragment),fragment.material);
            root(fine,child,{fragment.id,fragment.volume});
            rows.push_back({fine.physical_layer(),child});
            const auto site=parent_of(fragment.id.ordinal());
            auto& id=groups[connected.root(fragment.id.ordinal())];
            if(!id.valid())id=body(coarse,site,fragment.material);
            auto& inherited=coarse.fragments[id.ordinal()];
            require(inherited.material==fragment.material,"CYLINDRICAL_ML_AXIAL_SUPPORT",
                "inherited component joins unlike actual fine materials",cell_address(coarse.cells[site].key));
            relation(fragment.volume.key());
            inherited.children.push_back({fine.physical_layer(),child});
            root(coarse,id,{fragment.id,fragment.volume});
            parents.push_back(id);
        }
    }
private:
    const MaterialTopologyLimits& limits;
    std::size_t links=0;
};

std::vector<std::size_t> parent_cells(const HierarchyLevelData& coarse,const std::vector<HierarchyCellRecord>& children,
    const CylindricalGrid& fine,const Offset& ratio,const std::vector<std::size_t>& covered){
    charge_record(children.size());charge_record(coarse.cells.size());
    std::vector<std::size_t> rows,counts(coarse.cells.size(),0);
    rows.reserve(children.size());
    const auto& host=*coarse.cylindrical;
    for(const auto& child:children){
        charge_node();
        const auto& where=child.key;
        Index parent=host.request.first_cell;
        for(std::size_t a=0;a<parent.size();++a){
            const auto first=fine.request.first_cell[a];
            if(where.index[a]<first||where.index[a]>=first+static_cast<std::int64_t>(fine.shape[a]))
                fail("CYLINDRICAL_ML_CHILD_SCOPE","effective child is outside the original fine allocation",cell_address(where));
            parent[a]+=(where.index[a]-first)/static_cast<std::int64_t>(ratio[a]);
        }
        const auto site=coarse.cell_rows.find(parent);
        if(site==coarse.cell_rows.end()||!coarse.cells[site->second].covered)
            fail("CYLINDRICAL_ML_CHILD_SCOPE","effective child escaped its inherited parent",cell_address(where));
        rows.push_back(site->second);
        ++counts[site->second];
    }
    for(std::size_t i=0;i<counts.size();++i){
        charge_node();
        if(counts[i]!=covered[i])fail("CYLINDRICAL_ML_NEED_SOURCE_DATA","inherited cell lacks actual fine children",cell_address(coarse.cells[i].key));
    }
    return rows;
}

class Merge : private MaterialRows {
public:
    Merge(const CheckedDefinition& d,std::shared_ptr<const CylindricalGrid> c,std::shared_ptr<const CylindricalGrid> f,
        const Plan& plan,const std::vector<std::size_t>& covered,const Offset& ratio,const MaterialTopologyOptions& options,
        AnalysisWork& work):
        MaterialRows(options.limits),definition(d),coarse_host(std::move(c)),fine_host(std::move(f)),plan(plan),covered(covered),ratio(ratio),options(options),work(work){}
    CylindricalMLMaterialTopology run(){
        const auto joins=!plan.direct.empty()&&!plan.effective.empty();
        const auto publish=[&](const CylindricalGridRequest& request){
            if(joins)return publish_cylindrical_ml_end_window(definition,request,plan.axis,options,work);
            return publish_cylindrical_ml_window(definition,request,options,work);
        };
        try{
            if(!plan.direct.empty())direct=publish(window(coarse_host->request,plan.direct,nullptr,{},plan.axis));
            if(!plan.effective.empty())effective=publish(window(fine_host->request,plan.effective,nullptr,{},plan.axis));
        }catch(const Failure& error){
            // The full-host cap certificate for this end band needs two physical slabs
            // on each host. Other failed layouts retain the original path.
            if(!joins||plan.axis!=axial||coarse_host->shape[axial]!=2||fine_host->shape[axial]!=2||
                work.failure||error.diagnostic.code!="CYLINDRICAL_ML_AXIAL_SUPPORT")throw;
            publish_cap_windows(error.diagnostic);
        }
        return assemble();
    }
    CylindricalMLMaterialTopology run_with_sources(const std::optional<ImplicitTopologySnapshot>& direct_source,
        const std::optional<ImplicitTopologySnapshot>& effective_source,std::array<std::shared_ptr<HierarchyLevelData>,2>& drafts){
        direct=direct_source;effective=effective_source;
        require(direct.has_value()!=plan.direct.empty()&&effective.has_value()!=plan.effective.empty(),
            "CYLINDRICAL_ML_NEED_SOURCE_DATA","actual active source windows disagree with the logical plan",coarse_host->request.id);
        auto topology=assemble();
        drafts={c,f};
        return topology;
    }
private:
    void publish_cap_windows(const Diagnostic& original_error){
        const auto publish=[&](const CylindricalGrid& host,Band span){
            const auto mask=height_activity(host,[span](const auto& cell,std::size_t){
                return span.lower<=cell.offset[axial]&&cell.offset[axial]<span.upper;
            });
            return publish_cylindrical_ml_active_height_window(definition,host.request,mask,options,work,HeightContact::CompleteCaps);
        };
        try{
            direct=publish(*coarse_host,plan.direct);
            effective=publish(*fine_host,plan.effective);
        }catch(const Failure& error){
            const auto& d=error.diagnostic;
            if(work.failure||d.code!="CYLINDRICAL_HEIGHT_ACTIVE_SUPPORT")throw;
            fail(original_error.code,original_error.message+"; actual cap height host "+d.location+": "+d.message,
                original_error.location);
        }
        const auto cropped=window(fine_host->request,plan.effective);
        charge_record();
        cap_fine=std::make_shared<const CylindricalGrid>(
            checked(build_inherited_cylindrical_grid_with_work(cropped,*fine_host,work)));
    }

    CylindricalMLMaterialTopology assemble(){
        charge_record(2);
        c=std::make_shared<HierarchyLevelData>();f=std::make_shared<HierarchyLevelData>();
        c->cylindrical=c->cylindrical_root=coarse_host;
        f->cylindrical_root=fine_host;
        if(effective){
            const auto& native=cylinder(*effective).geometry;
            f->cylindrical=cap_fine?cap_fine:std::shared_ptr<const CylindricalGrid>(native,&cylindrical_host_grid(*native));
            f->cylindrical_material_axis=cylindrical_material_axis(*native);
        }else f->cylindrical=fine_host;
        c->cylindrical_material_axis=f->cylindrical_material_axis||
            (direct&&cylindrical_material_axis(*cylinder(*direct).geometry));
        c->identity=identity(definition,*coarse_host,*fine_host,plan,options,false);
        f->identity=identity(definition,*coarse_host,*fine_host,plan,options,true);
        for(std::size_t i=0;i<coarse_host->cells.size();++i)cell(*c,coarse_host->cells[i].key,covered[i]!=0);
        if(effective)for(const auto& entry:effective->cells())cell(*f,entry.cell,false);
        if(direct)register_direct();
        if(effective)register_fine();
        if(direct&&effective)connect_windows();
        if(proof)mixed_faces();
        else{
            if(direct)direct_faces();
            if(effective)fine_faces();
            if(connection)for(const auto& piece:connection->interface_pieces()){
                charge_node();
                publish_face_source(piece,piece.sides[0].original_face.ordinal(),piece.sides[1].original_face.ordinal());
            }
        }
        for(const auto& entry:c->cells){
            charge_node();
            require(!entry.fragments.empty(),"CYLINDRICAL_ML_NEED_SOURCE_DATA",
                "logical coarse cell has no actual material body",cell_address(entry.key));
        }
        f->used=effective?effective->consumption():AnalysisConsumption{};
        c->used=work.used;
        const auto fine=HierarchyTopologyAccess::level(f);
        if(effective)c->source=fine;
        charge_record();
        auto result=std::make_shared<CylindricalMLMaterialTopologyData>(CylindricalMLMaterialTopologyData{
            HierarchyTopologyAccess::level(c),fine,std::move(connection),std::move(active),work.used});
        return CylindricalMLAccess::topology(std::move(result));
    }
    const CheckedDefinition& definition;
    std::shared_ptr<const CylindricalGrid> coarse_host,fine_host;
    const Plan& plan;
    const std::vector<std::size_t>& covered;
    const Offset& ratio;
    const MaterialTopologyOptions& options;
    AnalysisWork& work;
    std::optional<ImplicitTopologySnapshot> direct,effective;
    std::optional<CylindricalMLConnection> connection,proof;
    std::shared_ptr<const CylindricalGrid> cap_fine;
    std::shared_ptr<HierarchyLevelData> c,f;
    std::array<std::optional<Source>,2> active;
    std::vector<HierarchyFragmentId> parents;
    std::map<std::size_t,HierarchyFragmentId> direct_end,fine_end;
    std::size_t incidences=0;

    void publish_face_source(const CylindricalMLInterfacePiece& piece,std::size_t coarse,std::size_t fine){
        const auto& same_side=active[0]->bodies.at(piece.sides[0].fragment.ordinal()).fragment;
        add_immediate_face_source(*c,coarse,{fine,piece.geometry,immediate_face_sign(c->faces.at(coarse),f->faces.at(fine),same_side)});
    }

    void register_direct(){
        auto& rows=active[0].emplace(Source{*direct,{}}).bodies;
        direct_bodies(*c,*direct,rows);
    }
    void register_fine(){
        auto& rows=active[1].emplace(Source{*effective,{}}).bodies;
        reserve_fine_bodies(effective->fragments().size(),rows,parents);
        const auto mapping=parent_cells(*c,f->cells,*fine_host,ratio,covered);
        fine_bodies(*c,*f,*effective,mapping,[](const auto& fragment){return fragment.cell.ordinal();},rows,parents);
    }
    void connect_windows(){
        const auto cut=plan.fine_high?plan.effective.lower:plan.effective.upper;
        if(cap_fine){
            const auto end=[](const CylindricalGrid& host,std::size_t knot){
                return CylindricalMLWindowEnd{knot,{{{0,host.shape[radial]},{0,host.shape[angular]}}}};
            };
            const auto coarse_end=end(*coarse_host,cut/ratio[axial]),fine_end=end(*fine_host,cut);
            connection=connect_cylindrical_height_windows(*direct,*effective,ratio,axial,plan.fine_high,options.limits,work,
                &coarse_end,&fine_end);
            return;
        }
        const auto height=[](const ImplicitTopologySnapshot& source){
            return bool(std::get<std::shared_ptr<const CylindricalPureTopology>>(cylinder(source).geometry->geometry)->height);
        };
        if(height(*direct)||height(*effective)){
            connection=connect_cylindrical_height_windows(*direct,*effective,ratio,plan.axis,plan.fine_high,options.limits,work);
            return;
        }
        auto joined=connect_band_windows(definition,coarse_host->request,fine_host->request,*direct,*effective,
            {cut/ratio[plan.axis],cut,plan.fine_high},ratio,plan.axis,options,work);
        connection=std::move(joined.connection);
        proof=std::move(joined.witness);
    }
    static bool at_layer(const std::optional<LayerKey>& a,LayerKey b){return a&&a->ml==b.ml&&a->mg==b.mg;}
    void add_face(HierarchyLevelData& level,Face face){
        const auto physical=level.physical_layer();
        const auto row=level.faces.size();
        const auto& where=face.geometry.key();
        require(row<options.limits.maximum_faces,"CYLINDRICAL_ML_BUDGET","logical face quota exhausted",where);
        for(std::size_t s=0;s<face.sides.size();++s){
            const auto& end=face.sides[s];
            if(!end.fragment)continue;
            require(incidences<options.limits.maximum_incidences,"CYLINDRICAL_ML_BUDGET","logical incidence quota exhausted",where);
            ++incidences;relation(where);
            if(at_layer(end.layer,physical)&&(s==0||end.fragment!=face.sides[0].fragment))
                level.fragments.at(end.fragment->ordinal()).faces.push_back(row);
        }
        charge_record();
        level.faces.push_back(std::move(face));
    }
    Face donor(const ImplicitFaceRecord& source,unsigned window)const{
        const auto& lookup=active[window]->bodies;
        std::array<HierarchyFaceSideRecord,2> ends;
        for(std::size_t s=0;s<ends.size();++s){
            const auto& side=source.sides[s];
            ends[s].sigma=side.sigma;
            if(side.fragment){
                const auto& active=lookup[side.fragment->ordinal()];
                ends[s].fragment=active.fragment;
                ends[s].layer=active.layer;
            }
        }
        return {source.id,source.geometry,source.role,source.direction,std::move(ends),false,std::nullopt};
    }
    void bind(Face& face,const HierarchyFragmentId& other,LayerKey layer){
        const auto missing=face.sides[0].fragment?1:0;
        require(face.role==FaceRole::PhysicalExterior&&!face.sides[missing].fragment&&face.sides[1-missing].fragment,
            "CYLINDRICAL_ML_SIDE","active join must replace a genuine one-sided window end",face.geometry.key());
        face.sides[missing].fragment=other;
        face.sides[missing].layer=layer;
        face.role=FaceRole::OrdinaryChannel;
        face.ml_interface=true;
    }
    void direct_faces(){
        if(connection){
            for(const auto& piece:connection->interface_pieces()){
                charge_node();charge_record(2);
                const auto fine_body=piece.sides[1].fragment.ordinal();
                const auto [it,added]=direct_end.emplace(piece.sides[0].original_face.ordinal(),parents[fine_body]);
                require((added||it->second==parents[fine_body])&&fine_end.emplace(piece.sides[1].original_face.ordinal(),
                    active[0]->bodies[piece.sides[0].fragment.ordinal()].fragment).second,
                    "CYLINDRICAL_ML_SIDE","paired end has conflicting actual owners",piece.geometry.key());
            }
        }
        for(const auto& source:direct->faces()){
            charge_node();
            auto face=donor(source,0);
            if(const auto it=direct_end.find(source.id.ordinal());it!=direct_end.end())bind(face,it->second,c->physical_layer());
            add_face(*c,std::move(face));
        }
    }
    bool retained_periodic_self(const Face& face)const{
        if(coarse_host->shape[1]!=1)return false;
        const auto* carrier=face.geometry.grid_face();
        return carrier&&carrier->axis==1&&carrier->fixed_index==fine_host->request.first_cell[1];
    }
    void inherit_face(Face face,std::size_t original){
        if(face.role==FaceRole::OrdinaryChannel){
            const auto a=parents[face.sides[0].fragment->ordinal()],b=parents[face.sides[1].fragment->ordinal()];
            if(a==b&&!retained_periodic_self(face)){
                relation(face.geometry.key());relation(face.geometry.key());
                c->internalized_source_faces.push_back(original);
                c->internalized_by_fragment[a.ordinal()].push_back(original);
                return;
            }
        }
        for(auto& side:face.sides)if(side.fragment){
            side.fragment=parents[side.fragment->ordinal()];
            side.layer=c->physical_layer();
        }
        face.source_face=original;
        add_face(*c,std::move(face));
    }
    void fine_faces(){
        for(const auto& source:effective->faces()){
            charge_node();
            auto face=donor(source,1);
            if(const auto it=fine_end.find(source.id.ordinal());it!=fine_end.end())
                bind(face,it->second,c->physical_layer());
            else inherit_face(face,f->faces.size());
            add_face(*f,std::move(face));
        }
    }
    static Face joined_face(const ImplicitFaceId& origin,const ImplicitFaceRecord& witness,std::size_t selected,
        const HierarchyFragmentAddress& a,const HierarchyFragmentAddress& b){
        Face result{origin,witness.geometry,witness.role,witness.direction,{},true,std::nullopt};
        result.sides[selected]={a.fragment,witness.sides[selected].sigma,a.layer};
        result.sides[1-selected]={b.fragment,witness.sides[1-selected].sigma,b.layer};
        return result;
    }
    void mixed_faces(){
        std::map<std::size_t,Face> coarse_rows,fine_rows;
        std::map<std::size_t,std::size_t> coarse_formal,fine_formal;
        std::map<std::size_t,std::vector<std::size_t>> fine_rows_by_donor;
        std::set<std::size_t> replaced_coarse;
        const auto& common=connection->interface_pieces();
        const auto& certified=proof->interface_pieces();
        require(common.size()==certified.size(),"CYLINDRICAL_ML_COVERAGE","active join lost its exact proof pieces");
        for(std::size_t i=0;i<common.size();++i){
            charge_node();
            const auto& piece=common[i];
            const auto& finite=certified[i];
            const auto& ca=active[0]->bodies.at(piece.sides[0].fragment.ordinal());
            const auto& fa=active[1]->bodies.at(piece.sides[1].fragment.ordinal());
            const HierarchyFragmentAddress parent{c->physical_layer(),parents.at(piece.sides[1].fragment.ordinal())};
            const auto* cface=checked(proof->coarse().face(finite.sides[0].original_face));
            const auto* fface=checked(proof->fine().face(finite.sides[1].original_face));
            const auto cslot=checked(proof->coarse().incidence(finite.sides[0].occurrence))->side;
            const auto fslot=checked(proof->fine().incidence(finite.sides[1].occurrence))->side;
            require(cslot<2&&fslot<2,"CYLINDRICAL_ML_SIDE","the finite proof has invalid side occurrences",piece.geometry.key());
            const auto& raw_coarse=piece.sides[0].original_face;
            const auto& raw_fine=piece.sides[1].original_face;
            charge_record(3);
            replaced_coarse.insert(raw_coarse.ordinal());
            const auto [old,added]=coarse_rows.try_emplace(cface->id.ordinal(),joined_face(raw_coarse,*cface,cslot,ca,parent));
            require(added||(old->second.original_face==raw_coarse&&old->second.sides[cslot].fragment==ca.fragment&&
                old->second.sides[1-cslot].fragment==parent.fragment),"CYLINDRICAL_ML_FINE_CLIP_REQUIRED",
                "one logical coarse proof would need a further partition between different real bodies",piece.geometry.key());
            const auto frow=fface->id.ordinal();
            const auto [fine_old,fine_added]=fine_rows.try_emplace(frow,joined_face(raw_fine,*fface,fslot,fa,ca));
            require(fine_added||(fine_old->second.original_face==raw_fine&&fine_old->second.sides[fslot].fragment==fa.fragment&&
                fine_old->second.sides[1-fslot].fragment==ca.fragment),"CYLINDRICAL_ML_FINE_CLIP_REQUIRED",
                "one finite fine proof would need different active donor faces or sides",piece.geometry.key());
            if(fine_added){charge_record(2);fine_rows_by_donor[raw_fine.ordinal()].push_back(frow);}
        }
        for(const auto& source:direct->faces()){
            charge_node();
            if(!replaced_coarse.count(source.id.ordinal()))add_face(*c,donor(source,0));
        }
        for(auto& [ordinal,face]:coarse_rows){
            charge_node();charge_record();
            coarse_formal.emplace(ordinal,c->faces.size());
            add_face(*c,std::move(face));
        }
        for(const auto& source:effective->faces()){
            charge_node();
            const auto roles=fine_rows_by_donor.find(source.id.ordinal());
            if(roles!=fine_rows_by_donor.end()){
                for(const auto row:roles->second){
                    charge_node();charge_record();
                    fine_formal.emplace(row,f->faces.size());
                    add_face(*f,std::move(fine_rows.at(row)));
                }
            }else{
                auto old=donor(source,1);
                inherit_face(old,f->faces.size());
                add_face(*f,std::move(old));
            }
        }
        for(std::size_t i=0;i<common.size();++i){
            charge_node();
            publish_face_source(common[i],coarse_formal.at(certified[i].sides[0].original_face.ordinal()),
                fine_formal.at(certified[i].sides[1].original_face.ordinal()));
        }
    }
};

template<class View>
std::shared_ptr<const CylindricalGrid> describe(View input,const MaterialTopologyOptions& options,AnalysisWork& work){
    // Effective inventories establish activity. Halos belong only to the
    // external descriptor, not to the exact physical grid used for nesting.
    input.halo=false;
    auto request=read_cylindrical_grid(input,options.limits);
    charge_record();
    return std::make_shared<const CylindricalGrid>(checked(build_cylindrical_grid_with_work(request,work)));
}
void validate_halo(bool halo,const CylindricalGrid& fine,Band effective,unsigned axis=axial){
    require(!halo||effective.upper-effective.lower<fine.shape[axis],"CYLINDRICAL_ML_AXIAL_LAYOUT",
        "declared halo requires actual inactive fine storage",fine.request.id);
}
struct TwoHostCoverage {
    std::array<std::shared_ptr<const CylindricalGrid>,2> grids;
    std::vector<std::size_t> covered;
};
template<class View>
TwoHostCoverage describe_pair(const View& coarse,const View& fine,const CylindricalMLCoverageView& layout,
    const MaterialTopologyOptions& options,AnalysisWork& work,CylindricalMLCoverageBands* bands=nullptr){
    require(!coarse.halo,"CYLINDRICAL_ML_AXIAL_LAYOUT","coarse physical layout may not contain halo cells",coarse.id);
    auto c=describe(coarse,options,work),f=describe(fine,options,work);
    validate_cylindrical_ml_nesting(*c,*f,layout.refinement_ratio,options.limits);
    auto covered=cylindrical_ml_coverage(*c,*f,layout,options.limits,bands);
    return {{std::move(c),std::move(f)},std::move(covered)};
}
template<class View>
CylindricalMLActiveWindows describe_three(const CheckedDefinition& d,const std::array<View,3>& views,
    const std::array<CylindricalMLCoverageView,2>& layouts,const MaterialTopologyOptions& options,AnalysisWork& work,
    std::array<CylindricalMLCoverageBands,2>* bands=nullptr){
    require(!views[0].halo,"CYLINDRICAL_ML_AXIAL_LAYOUT","coarse physical layout may not contain halo cells",views[0].id);
    CylindricalMLActiveWindows out{d};
    for(std::size_t i=0;i<views.size();++i)out.hosts[i]=describe(views[i],options,work);
    for(std::size_t i=0;i<layouts.size();++i){
        const auto& coarse=*out.hosts[i];
        const auto& fine=*out.hosts[i+1];
        const auto& layout=layouts[i];
        validate_cylindrical_ml_nesting(coarse,fine,layout.refinement_ratio,options.limits);
        out.ratios[i]=layout.refinement_ratio;
        out.covered[i]=cylindrical_ml_coverage(coarse,fine,layout,options.limits,bands?&(*bands)[i]:nullptr);
    }
    return out;
}
template<class View>
void prepare_end_windows(CylindricalMLActiveWindows& out,const std::array<View,3>& views){
    if(radial_end_candidate(*out.hosts[0],out.covered[0])||
        (radial_end_candidate(*out.hosts[1],out.covered[1])&&
            std::all_of(out.covered[0].begin(),out.covered[0].end(),[](auto count){charge_node();return count!=0;})))
        out.axis=radial;
    out.effective[0]={0,out.hosts[0]->shape[out.axis]};
    for(std::size_t i=0;i<out.ratios.size();++i){
        const auto plan=band_plan(*out.hosts[i],out.covered[i],out.ratios[i],out.effective[i],out.axis);
        out.direct[i]=plan.direct;
        out.effective[i+1]=plan.effective;
        validate_halo(views[i+1].halo,*out.hosts[i+1],plan.effective,out.axis);
    }
    out.direct.back()=out.effective.back();
}
void publish_end_windows(CylindricalMLActiveWindows& out,const MaterialTopologyOptions& options,AnalysisWork& work,
    bool* expression_unsupported=nullptr){
    for(std::size_t i=out.hosts.size();i>0;--i){
        const auto layer=i-1;
        if(out.direct[layer].empty())continue;
        const auto request=window(out.hosts[layer]->request,out.direct[layer],nullptr,{},out.axis);
        out.sources[layer]=publish_cylindrical_ml_window(out.definition,request,options,work,expression_unsupported);
    }
}
template<class View>
Result<CylindricalMLActiveWindows> build_active_windows(const CheckedDefinition& d,const std::array<View,3>& views,
    const std::array<CylindricalMLCoverageView,2>& layouts,const MaterialTopologyOptions& options,AnalysisWork& work){
    try{
        NumericExecutionScope execution;
        AnalysisScope scope(work);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        auto out=describe_three(d,views,layouts,options,work);
        prepare_end_windows(out,views);
        publish_end_windows(out,options,work);
        return success(std::move(out));
    }catch(const Failure& e){return failure<CylindricalMLActiveWindows>(e);}
}
void validate_active_sources(const CylindricalMLActiveWindows& active,const MaterialTopologyOptions& options){
    const auto equal=[](const Rational& a,const Rational& b){charge_comparison();return a==b;};
    const auto& original=SupportAccess::definition(active.definition);
    const auto axis=active.axis;
    require(axis==radial||axis==axial,"CYLINDRICAL_ML_CHILD_SCOPE","invalid host band axis");
    for(std::size_t i=0;i<active.hosts.size();++i){
        charge_node();
        require(bool(active.hosts[i]),"CYLINDRICAL_ML_NEED_SOURCE_DATA","missing actual host for an active source window");
        const auto& host=*active.hosts[i];
        const auto where=host.request.id+"/"+host.request.version+"/ML"+std::to_string(host.request.layer.ml);
        const auto& band=active.direct[i];
        require(band.lower<=band.upper&&band.upper<=host.shape[axis]&&active.sources[i].has_value()!=band.empty(),
            "CYLINDRICAL_ML_NEED_SOURCE_DATA","actual source inventory does not agree with its certified host window",where);
        if(band.empty())continue;
        const auto& snapshot=*active.sources[i];
        const auto& input=*ImplicitTopologyAccess::get(snapshot).input;
        const auto* backend=std::get_if<CylindricalTopologyBackend>(&input.backend);
        require(backend&&backend->geometry,"CYLINDRICAL_ML_BACKEND","active window requires an original cylindrical snapshot",where);
        const auto* material=std::get_if<std::shared_ptr<const CylindricalPureTopology>>(&backend->geometry->geometry);
        require(material&&*material&&!(*material)->angular&&!(*material)->aligned&&!(*material)->height,"CYLINDRICAL_ML_AXIAL_SUPPORT",
            "active source window does not carry its certified material support",where);
        const auto& channel=(*material)->channel;
        require(&SupportAccess::definition(input.definition)==&original&&
            &SupportAccess::definition(cylindrical_definition(*backend->geometry))==&original&&
            (!channel||&SupportAccess::definition(channel->proof.definition)==&original),
            "CYLINDRICAL_ML_DEFINITION","active window has a different checked original definition",where);
        require(backend->request.geometry_version==options.geometry_version&&backend->request.version==options.version,
            "CYLINDRICAL_ML_VERSION","active window has a different original geometry or topology version",where);
        const auto& actual=cylindrical_host_grid(*backend->geometry);
        auto first=host.request.first_cell;
        first[axis]+=static_cast<std::int64_t>(band.lower);
        const auto edges_match=[&](const auto& a,const auto& b,unsigned coordinate){
            if(coordinate==axis)return std::equal(a.begin(),a.end(),b.begin()+band.lower,b.begin()+band.upper+1,equal);
            return std::equal(a.begin(),a.end(),b.begin(),b.end(),equal);
        };
        require(actual.request.id==host.request.id&&actual.request.version==host.request.version&&
            actual.request.layer.ml==host.request.layer.ml&&actual.request.layer.mg==host.request.layer.mg&&
            actual.request.first_cell==first&&actual.shape[1]==host.shape[1]&&
            edges_match(actual.radial_edges,host.radial_edges,radial)&&edges_match(actual.axial_edges,host.axial_edges,axial),"CYLINDRICAL_ML_CHILD_SCOPE",
            "active window is not the exact signed physical subset of its declared host",where);
        const auto& published=snapshot.cells();
        require(published.size()==actual.cells.size(),"CYLINDRICAL_ML_NEED_SOURCE_DATA",
            "active source is missing actual published cells",where);
        for(std::size_t row=0;row<published.size();++row){
            charge_node();
            if(!(published[row].cell==actual.cells[row].key))
                fail("CYLINDRICAL_ML_CHILD_SCOPE","active published cell has a different physical owner",cell_address(actual.cells[row].key));
        }
    }
}
std::shared_ptr<const CylindricalGrid> read_band(const CylindricalGrid& host,Band band,unsigned axis,AnalysisWork& work){
    charge_record();
    return std::make_shared<const CylindricalGrid>(checked(build_inherited_cylindrical_grid_with_work(
        window(host.request,band,nullptr,{},axis),host,work)));
}
TwoHostCoverage crop_pair(const CylindricalMLActiveWindows& active,AnalysisWork& work,bool verify_scope=false){
    const auto valid=active.effective[1];
    const auto axis=active.axis;
    const auto ratio=active.ratios[1][axis];
    const auto& original=*active.hosts[1];
    auto coarse=read_band(original,valid,axis,work);
    auto fine=read_band(*active.hosts[2],{valid.lower*ratio,valid.upper*ratio},axis,work);
    charge_record(coarse->cells.size());
    std::vector<std::size_t> covered;
    covered.reserve(coarse->cells.size());
    for(std::size_t i=0;i<original.cells.size();++i){
        charge_node();
        const auto k=original.cells[i].offset[axis];
        if(valid.lower<=k&&k<valid.upper)covered.push_back(active.covered[1][i]);
        else if(verify_scope&&active.covered[1][i])fail("CYLINDRICAL_ML_CHILD_SCOPE",
            "the covered parent lies outside the actual effective parent layer",cell_address(original.cells[i].key));
    }
    return {{std::move(coarse),std::move(fine)},std::move(covered)};
}
std::optional<CylindricalMLMaterialTopology> middle_layers(const CylindricalMLActiveWindows& active,
    const MaterialTopologyOptions& options,AnalysisWork& work,std::array<std::shared_ptr<HierarchyLevelData>,2>& drafts){
    if(active.effective[1].empty())return {};
    const auto& ratio=active.ratios[1];
    const auto axis=active.axis;
    auto pair=crop_pair(active,work);
    auto& [coarse,fine]=pair.grids;
    const auto plan=band_plan(*coarse,pair.covered,ratio,{0,coarse->shape[axis]},axis);
    return Merge(active.definition,std::move(coarse),std::move(fine),plan,pair.covered,ratio,options,work)
        .run_with_sources(active.sources[1],active.sources[2],drafts);
}
struct ParentHosts {
    const CheckedDefinition& definition;
    const std::shared_ptr<const CylindricalGrid>& coarse;
    const std::shared_ptr<const CylindricalGrid>& fine;
    const std::vector<std::size_t>& covered;
    const Offset& ratio;
    const std::optional<ImplicitTopologySnapshot>& original;
    Plan plan;
    std::optional<Band> effective;
};

class TopParents : private MaterialRows {
public:
    TopParents(const CylindricalMLActiveWindows& active,const MaterialTopologyOptions& options):
        TopParents(ParentHosts{active.definition,active.hosts[0],active.hosts[1],active.covered[0],active.ratios[0],
            active.sources[0],{active.direct[0],active.effective[1],active.effective[1].lower!=0,active.axis},{}},options){}
    TopParents(ParentHosts hosts,const MaterialTopologyOptions& options):
        MaterialRows(options.limits),hosts(std::move(hosts)),options(options){}
    template<class Draft>
    void assemble(Draft& out,const HierarchyLevel* source,AnalysisWork& work,
        const std::vector<ImplicitTopologySnapshot>* originals=nullptr,
        std::vector<std::vector<HierarchyFragmentId>>* direct_windows=nullptr){
        const auto& host=*hosts.coarse;
        const auto& mid=*hosts.fine;
        charge_record();
        out.coarse=std::make_shared<HierarchyLevelData>();
        auto& level=*out.coarse;
        level.cylindrical=level.cylindrical_root=hosts.coarse;
        if(originals){
            level.identity=band_identity(hosts.definition,host,mid,hosts.plan.axis,options,options.limits,
                "cylindrical multiple middle coarse v1",[&](const auto& write){write(source->identity_key());});
        }else if(hosts.effective){
            level.identity=band_identity(hosts.definition,host,mid,hosts.plan.axis,options,options.limits,
                "cylindrical adjacent stack parent v1",[&](const auto& write){
                    write(std::to_string(hosts.effective->lower));write(std::to_string(hosts.effective->upper));
                    write(source->identity_key());
                });
        }else{
            level.identity=identity(hosts.definition,host,mid,hosts.plan,options,false,source?source->identity_key():std::string_view{});
        }
        // These counts are indexed by the registered cells, not by the allocation
        // when the formal layer itself has an effective window.
        std::vector<std::size_t> selected;
        for(std::size_t i=0;i<host.cells.size();++i){
            if(hosts.effective){
                charge_node();
                const auto offset=host.cells[i].offset[hosts.plan.axis];
                if(offset<hosts.effective->lower||offset>=hosts.effective->upper)continue;
                charge_record();
                selected.push_back(hosts.covered[i]);
            }
            cell(level,host.cells[i].key,hosts.covered[i]!=0);
        }
        if(originals){
            charge_record(originals->size());
            direct_windows->resize(originals->size());
            for(std::size_t i=0;i<originals->size();++i){
                charge_node();
                register_direct(level,(*originals)[i],(*direct_windows)[i]);
            }
        }else if(hosts.original)register_direct(level,*hosts.original,out.direct_coarse);
        if(source){
            level.source=*source;
            level.cylindrical_material_axis|=HierarchyTopologyAccess::data(*source).cylindrical_material_axis;
            inherit(out,*source,hosts.effective?selected:hosts.covered);
        }
        for(const auto& cell:level.cells){
            charge_node();
            if(cell.fragments.empty())fail("CYLINDRICAL_ML_NEED_SOURCE_DATA","logical parent lacks actual material bodies",cell_address(cell.key));
        }
        if(hosts.effective&&hosts.effective->upper-hosts.effective->lower!=host.shape[hosts.plan.axis])
            level.cylindrical=read_band(host,*hosts.effective,hosts.plan.axis,work);
        level.used=work.used;
    }
private:
    ParentHosts hosts;
    const MaterialTopologyOptions& options;
    template<class Draft>
    void inherit(Draft& out,const HierarchyLevel& source,const std::vector<std::size_t>& covered){
        auto& level=*out.coarse;
        const auto map=parent_cells(level,source.cells(),*hosts.fine,hosts.ratio,covered);
        const auto& fragments=source.fragments();
        HierarchyComponents connected(fragments.size());
        for(const auto& face:source.faces()){
            charge_node();
            if(face.role!=FaceRole::OrdinaryChannel||!face.sides[0].fragment||!face.sides[1].fragment)continue;
            const auto* a=checked(source.fragment(*face.sides[0].fragment));
            const auto* b=checked(source.fragment(*face.sides[1].fragment));
            if(map[a->cell]!=map[b->cell])continue;
            if(a->material!=b->material)
                fail("CYLINDRICAL_ML_AXIAL_SUPPORT","ordinary child face joins different actual materials",face.geometry.key());
            connected.join(a->id.ordinal(),b->id.ordinal());
        }
        charge_record(2*fragments.size());
        std::vector<HierarchyFragmentId> groups(fragments.size());
        out.middle_parents.reserve(fragments.size());
        for(const auto& fragment:fragments){
            charge_node();
            const auto parent_site=map[fragment.cell];
            auto& id=groups[connected.root(fragment.id.ordinal())];
            if(!id.valid())id=body(level,parent_site,fragment.material);
            relation(cell_address(source.cells()[fragment.cell].key));
            level.fragments[id.ordinal()].children.push_back({source.layer(),fragment.id});
            for(const auto& original:fragment.roots){charge_node();root(level,id,original);}
            out.middle_parents.push_back(id);
        }
    }
};
CylindricalMLStackContact stack_contact(const std::vector<CylindricalMLStackLayer>& layers,std::size_t coarse_rank,
    std::size_t fine_rank,CylindricalMLBandTransition transition,unsigned axis,const CheckedDefinition& definition,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    const auto& first=layers[coarse_rank];
    const auto& last=layers[fine_rank];
    const auto& coarse=*first.original;
    const auto& fine=*last.original;
    if(fine_rank==coarse_rank+1){
        auto joined=connect_band_windows(definition,first.host->request,last.host->request,coarse,fine,transition,
            first.ratio,axis,options,work);
        CylindricalMLStackContact contact{coarse_rank,fine_rank,std::move(joined.connection),{}};
        if(joined.witness)contact.witness=std::move(*joined.witness);
        return contact;
    }
    const auto before=work.used;
    const bool fine_high=transition.fine_high;
    const ProofWindow end{transition.fine_knot,fine_high,axis};
    Offset ratio{};
    for(std::size_t d=0;d<ratio.size();++d)ratio[d]=last.host->shape[d]/first.host->shape[d];

    // Each witness is shared by both of its actual neighbours. Its namespace
    // includes the nested chain, without owning any of the caller's view data.
    charge_record(fine_rank-coarse_rank+1);
    std::vector<ProofHost> hosts;
    hosts.reserve(fine_rank-coarse_rank+1);
    std::string middle;
    for(auto i=coarse_rank;i<=fine_rank;++i){
        charge_node();
        const auto& grid=*layers[i].host;
        hosts.push_back({grid.request,i==coarse_rank?Offset{}:layers[i-1].ratio});
        const auto append=[&](std::string_view token){
            const auto count=std::to_string(token.size());
            const auto size=count.size()+1+token.size();
            require(size<=options.limits.maximum_identity_characters-middle.size(),"CYLINDRICAL_ML_BUDGET",
                "adjacent witness identity exceeds its byte quota",grid.request.id);
            charge_record(size);
            middle+=count;middle+=':';middle+=token;
        };
        append(grid.request.id);append(grid.request.version);append(std::to_string(grid.request.layer.ml));
        for(const auto offset:grid.request.first_cell)append(std::to_string(offset));
        for(const auto shape:grid.shape)append(std::to_string(shape));
        for(const auto* edges:{&grid.radial_edges,&grid.axial_edges})
            for(const auto& edge:*edges){charge_node();append(text(edge));}
    }

    const auto prove=[&](const std::vector<Rational>& splits){
        auto adjacent=adjacent_window_proofs(definition,hosts,coarse,fine,end,options,work,middle,splits);
        if(!splits.empty())require(std::all_of(adjacent.begin(),adjacent.end(),ordinary_only),"CYLINDRICAL_ML_ROLE",
            "refining an existing ordinary end cannot change its certified material role",last.host->request.id);
        return checked(fold_cylindrical_ml_window_proofs_with_work(adjacent,options.limits,work));
    };
    std::optional<CylindricalMLWindowProofChain> proof;
    const auto bind=[&]{
        return bind_cylindrical_ml_window_proof(coarse,fine,proof->connection(),ratio,axis,fine_high,options.limits,work,before);
    };
    const auto connect=[&]{
        try{
            proof=prove({});
            return bind();
        }catch(const Failure& e){
            if(axis!=radial||work.failure||e.diagnostic.code!="CYLINDRICAL_ML_FINE_CLIP_REQUIRED"||
                (proof&&!ordinary_only(proof->connection())))throw;
            const auto splits=cylindrical_ml_ordinary_end_splits(coarse,fine,fine_high,axis);
            if(splits.empty())throw;
            proof=prove(splits);
            return bind();
        }
    };
    auto active=connect();
    return {coarse_rank,fine_rank,std::move(active),std::move(*proof)};
}

template<class View>
CylindricalMLStack build_stack(const CheckedDefinition& definition,const std::vector<View>& views,
    const std::vector<CylindricalMLCoverageView>& coverage,const MaterialTopologyOptions& options,AnalysisWork& work){
    require(!views.front().halo,"CYLINDRICAL_ML_AXIAL_LAYOUT","coarse physical layout may not contain halo cells",views.front().id);
    charge_record(views.size());
    std::vector<CylindricalMLStackLayer> layers(views.size());
    for(std::size_t i=0;i<views.size();++i){
        charge_node();
        layers[i].host=describe(views[i],options,work);
    }
    unsigned axis=axial;
    charge_record(layers.size());
    std::vector<std::size_t> order(layers.size());
    std::size_t low=0,high=order.size();
    for(std::size_t i=0;i<coverage.size();++i){
        auto& layer=layers[i];
        auto& next=layers[i+1];
        const auto& host=*layer.host;
        layer.ratio=coverage[i].refinement_ratio;
        validate_cylindrical_ml_nesting(host,*next.host,layer.ratio,options.limits);
        CylindricalMLCoverageBands sections;
        layer.covered=cylindrical_ml_coverage(host,*next.host,coverage[i],options.limits,&sections);
        if(i==0){
            require(sections.axis&&sections.cuts==1,"CYLINDRICAL_ML_STACK_SUPPORT",
                "an adjacent source chain requires a complete first end band",host.request.id);
            axis=*sections.axis;
            layer.effective={0,host.shape[axis]};
        }
        const auto plan=certified_end_band_plan(host,layer.covered,layer.ratio,layer.effective,axis,sections);
        require(!plan.effective.empty(),"CYLINDRICAL_ML_STACK_SUPPORT",
            "each adjacent stack layer needs an effective end band",host.request.id);
        layer.direct=plan.direct;
        if(!plan.direct.empty()){
            if(plan.fine_high)order[low++]=i;
            else order[--high]=i;
        }
        next.effective=plan.effective;
        validate_halo(views[i+1].halo,*next.host,next.effective,axis);
    }
    layers.back().direct=layers.back().effective;
    // Each validated parent peels at most one end of its effective band,
    // leaving exactly the middle interval for its child under exact nesting.
    // Windows peeled below visit in parent order, while those peeled above
    // visit in reverse. The final effective window fills the middle.
    order[low++]=layers.size()-1;
    const auto active_count=low+order.size()-high;
    const auto active=[&](std::size_t i){return order[i<low?i:high+i-low];};
    for(std::size_t i=0;i<active_count;++i){
        charge_node();
        auto& layer=layers[active(i)];
        const auto request=window(layer.host->request,layer.direct,nullptr,{},axis);
        layer.original=publish_cylindrical_ml_window(definition,request,options,work);
    }
    charge_record(active_count-1);
    std::vector<CylindricalMLStackContact> contacts;
    contacts.reserve(active_count-1);
    std::size_t total=0;
    const auto max=std::min({options.limits.maximum_pieces,options.limits.maximum_incidences/2,options.limits.maximum_relations/2});
    for(std::size_t i=1;i<active_count;++i){
        charge_node();
        const auto left=active(i-1),right=active(i);
        const auto coarse=std::min(left,right),fine=std::max(left,right);
        const auto finer_high=right==fine;
        const CylindricalMLBandTransition end{finer_high?layers[coarse].direct.upper:layers[coarse].direct.lower,
            finer_high?layers[fine].direct.lower:layers[fine].direct.upper,finer_high};
        auto contact=stack_contact(layers,coarse,fine,end,axis,definition,options,work);
        const auto count=contact.active.interface_pieces().size();
        require(count<=max-total,"CYLINDRICAL_ML_BUDGET","combined stack interfaces exceed the finite piece quota",views[fine].id);
        total+=count;
        contacts.push_back(std::move(contact));
    }
    return {definition,axis,std::move(layers),std::move(contacts)};
}

CylindricalMLMaterialTopology complete_end_band(const CheckedDefinition& definition,TwoHostCoverage pair,bool halo,
    const Offset& ratio,const MaterialTopologyOptions& options,AnalysisWork& work){
    auto& [coarse,fine]=pair.grids;
    const auto axis=radial_end_candidate(*coarse,pair.covered)?radial:axial;
    const auto plan=band_plan(*coarse,pair.covered,ratio,{0,coarse->shape[axis]},axis);
    validate_halo(halo,*fine,plan.effective,axis);
    return Merge(definition,std::move(coarse),std::move(fine),plan,pair.covered,ratio,options,work).run();
}

template<class View>
Result<CylindricalMLMaterialTopology> build(const CheckedDefinition& d,const View& coarse,const View& fine,
    const CylindricalMLCoverageView& layout,const MaterialTopologyOptions& options){
    AnalysisWork work{options.budget,{}};
    try{
        NumericExecutionScope execution;
        AnalysisScope scope(work);
        return success(complete_end_band(d,describe_pair(coarse,fine,layout,options,work),fine.halo,
            layout.refinement_ratio,options,work));
    }catch(const Failure& e){return failure<CylindricalMLMaterialTopology>(e);}
}

CylindricalMLBandSources complete_band_sources(const CheckedDefinition& definition,TwoHostCoverage pair,bool halo,
    const Offset& ratio,unsigned axis,const MaterialTopologyOptions& options,AnalysisWork& work,
    const AnalysisConsumption& before,bool sections_certified,std::vector<Band> effective_coarse={},
    CylindricalCapProbe* cap_probe=nullptr){
    const auto& c=*pair.grids[0];
    const auto& f=*pair.grids[1];
    CylindricalMLBandWindows plan;
    // Sparse ranges have already been checked against the complete inventories.
    // A gap has no local pair of windows and must not produce an inner join.
    if(effective_coarse.empty())collect_band_windows(plan,c,pair.covered,ratio,{0,c.shape[axis]},axis,sections_certified);
    else for(const auto band:effective_coarse){
        charge_node();
        collect_band_windows(plan,c,pair.covered,ratio,band,axis,sections_certified);
    }
    if(plan.windows.size()==1&&plan.windows.front().fine)validate_halo(halo,f,*plan.windows.front().fine,axis);
    CylindricalMLBandSourcesAccess::Data result{axis,std::move(pair.grids),ratio,std::move(pair.covered),{},{},{},std::move(effective_coarse)};
    charge_record(plan.windows.size());charge_record(plan.transitions.size());
    result.windows.reserve(plan.windows.size());
    result.joins.reserve(plan.transitions.size());
    for(const auto& part:plan.windows){
        charge_node();
        const auto start=work.used;
        const auto& host=part.fine?f:c;
        const auto request=window(host.request,part.fine.value_or(part.parent),nullptr,{},axis);
        auto snapshot=publish_cylindrical_ml_window(definition,request,options,work,nullptr,cap_probe);
        result.windows.push_back({part,std::move(snapshot),difference(work.used,start)});
    }
    std::size_t total=0;
    const auto max_pieces=std::min({options.limits.maximum_pieces,options.limits.maximum_incidences/2,options.limits.maximum_relations/2});
    for(const auto& cut:plan.transitions){
        charge_node();
        const auto& direct=result.windows[cut.first_window+!cut.fine_high].snapshot;
        const auto& effective=result.windows[cut.first_window+cut.fine_high].snapshot;
        auto join=connect_band_windows(definition,c.request,f.request,direct,effective,cut,result.ratio,axis,options,work);
        const auto count=join.connection.interface_pieces().size();
        if(count>max_pieces-total){
            const auto row=axis==radial?cut.coarse_knot*(c.cells.size()/c.shape[radial]):cut.coarse_knot;
            fail("CYLINDRICAL_ML_BUDGET","active band common pieces exhaust the combined interface quota",cell_address(c.cells[row].key));
        }
        total+=count;
        result.joins.push_back(std::move(join));
    }
    result.consumption=difference(work.used,before);
    return CylindricalMLBandSourcesAccess::publish(std::move(result));
}

struct RZBlock {
    Band r,z;
    Band along(unsigned axis)const{return axis==radial?r:z;}
    bool contains(const Offset& offsets)const{
        return r.lower<=offsets[radial]&&offsets[radial]<r.upper&&z.lower<=offsets[axial]&&offsets[axial]<z.upper;
    }
};
Band refine_interval(Band interval,std::size_t ratio){
    return {interval.lower*ratio,interval.upper*ratio};
}
RZBlock refine_rz(const RZBlock& parent,const Offset& ratio){
    return {refine_interval(parent.r,ratio[radial]),refine_interval(parent.z,ratio[axial])};
}
CylindricalMLWindowEnd rz_window_end(const CylindricalGrid& host,unsigned axis,std::size_t knot,Band span){
    const Band turn{0,host.shape[angular]};
    return {knot,axis==radial?std::array<Band,2>{turn,span}:std::array<Band,2>{span,turn}};
}

std::optional<RZBlock> covered_rectangle(const CylindricalGrid& coarse,const std::vector<std::size_t>& covered){
    RZBlock bounds{{coarse.shape[radial],0},{coarse.shape[axial],0}};
    std::size_t count=0;
    const auto offset=[&](const CellKey& cell,unsigned axis){
        return static_cast<std::size_t>(cell.index[axis]-coarse.request.first_cell[axis]);
    };
    for(std::size_t row=0;row<covered.size();++row){
        charge_node();
        if(!covered[row])continue;
        ++count;
        const auto& cell=coarse.cells[row].key;
        const auto r=offset(cell,radial),z=offset(cell,axial);
        bounds.r={std::min(bounds.r.lower,r),std::max(bounds.r.upper,r+1)};
        bounds.z={std::min(bounds.z.lower,z),std::max(bounds.z.upper,z+1)};
    }
    if(!count)return std::nullopt;
    // Distinct covered parents are inside this full-turn envelope. Its size
    // is bounded by the validated host lattice, and equality rules out holes.
    const auto expected=(bounds.r.upper-bounds.r.lower)*coarse.shape[angular]*(bounds.z.upper-bounds.z.lower);
    if(count!=expected)return std::nullopt;
    return bounds;
}

ImplicitTopologySnapshot publish_rz_window(const CheckedDefinition& definition,const CylindricalGridRequest& request,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    try{
        return publish_cylindrical_ml_window(definition,request,options,work);
    }catch(const Failure& error){
        const auto& d=error.diagnostic;
        if(!work.failure&&d.code=="CYLINDRICAL_ML_AXIAL_SUPPORT"){
            const auto grid_origin=cell_address({request.id,request.version,request.layer,request.first_cell});
            fail(d.code,d.message,grid_origin+"/"+d.location);
        }
        throw;
    }
}

void publish_rz_active_coarse(const CheckedDefinition& definition,CylindricalMLBandSourcesAccess::Data& result,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    const auto& coarse=*result.hosts[0];
    result.windows.clear();
    charge_record(result.covered.size());
    std::vector<bool> direct;
    direct.reserve(result.covered.size());
    for(const auto count:result.covered){charge_node();direct.push_back(!count);}
    const auto start=work.used;
    auto raw=publish_cylindrical_ml_active_window(definition,coarse.request,direct,options,work);
    charge_record();
    result.windows.push_back({{{0,coarse.shape[radial]},{}},std::move(raw),difference(work.used,start)});
}

std::shared_ptr<const CylindricalGrid> crop_rz_host(const CylindricalGrid& host,const RZBlock& crop,AnalysisWork& work){
    charge_record();
    const auto request=window(window(host.request,crop.r,nullptr,{},radial),crop.z);
    return std::make_shared<const CylindricalGrid>(checked(build_inherited_cylindrical_grid_with_work(request,host,work)));
}

template<class Bind,class Collect>
auto bind_rz_contact(Bind bind,Collect collect,AnalysisWork& work){
    try{
        return bind({});
    }catch(const Failure& e){
        if(work.failure||e.diagnostic.code!="CYLINDRICAL_ML_FINE_CLIP_REQUIRED")throw;
        auto splits=collect();
        if(splits.empty())throw;
        sort_cylindrical_ml_end_splits(splits);
        return bind(splits);
    }
}

CylindricalMLBandSources complete_material_rz_block(const CheckedDefinition& definition,
    CylindricalMLBandSourcesAccess::Data& result,const RZBlock& covered,const MaterialTopologyOptions& options,
    AnalysisWork& work,const AnalysisConsumption& before){
    const auto& coarse=*result.hosts[0];
    const auto& fine=*result.hosts[1];
    const auto& ratio=result.ratio;
    const auto entire=covered.r.lower==0&&covered.r.upper==coarse.shape[radial]&&
        covered.z.lower==0&&covered.z.upper==coarse.shape[axial];
    if(entire)result.windows.clear();
    else publish_rz_active_coarse(definition,result,options,work);
    const auto fine_r=refine_interval(covered.r,ratio[radial]);
    const auto fine_z=refine_interval(covered.z,ratio[axial]);
    const auto start=work.used;
    const auto radial_window=window(fine.request,fine_r,nullptr,{},radial);
    auto native=publish_rz_window(definition,window(radial_window,fine_z),options,work);
    charge_record();
    result.windows.push_back({{covered.r,fine_r},std::move(native),difference(work.used,start)});
    if(entire){
        result.consumption=difference(work.used,before);
        return CylindricalMLBandSourcesAccess::publish(std::move(result));
    }
    const auto& actual_coarse=result.windows[0].snapshot;
    const auto& actual_fine=result.windows[1].snapshot;
    std::size_t total=0;
    const auto maximum=std::min({options.limits.maximum_pieces,options.limits.maximum_incidences/2,options.limits.maximum_relations/2});
    for(const auto axis:{radial,axial}){
        const auto normal=axis==radial?covered.r:covered.z;
        const auto tangent=axis==radial?axial:radial;
        const auto span=axis==radial?covered.z:covered.r;
        const auto c=window(coarse.request,span,nullptr,{},tangent);
        const auto f=window(fine.request,refine_interval(span,ratio[tangent]),nullptr,{},tangent);
        const std::array<ProofHost,2> hosts{{{c,{}},{f,ratio}}};
        const Band turn{0,coarse.shape[angular]};
        const auto tangential=axis==radial?std::array<Band,2>{turn,span}:std::array<Band,2>{span,turn};
        for(const auto fine_high:{true,false}){
            charge_node();
            const auto knot=fine_high?normal.lower:normal.upper;
            if(knot==0||knot==coarse.shape[axis])continue;
            const auto certify=[&](const std::vector<Rational>& splits){
                auto evidence=adjacent_window_proofs(definition,hosts,actual_coarse,actual_fine,
                    {knot*ratio[axis],fine_high,axis},options,work,{},splits,false);
                auto proof=std::move(evidence.front());
                auto bound=bind_cylindrical_ml_active_end(actual_coarse,actual_fine,proof,axis,fine_high,knot,tangential,options.limits,work);
                return std::pair{std::move(bound),std::move(proof)};
            };
            const auto native_cuts=[&]{
                std::vector<Rational> splits;
                const CylindricalMLWindowEnd coarse_end{knot,tangential};
                const std::size_t near=fine_high?0:1;
                append_cylindrical_ml_end_splits(splits,actual_coarse,axis,near,&coarse_end);
                append_cylindrical_ml_end_splits(splits,actual_fine,axis,1-near);
                return splits;
            };
            auto [bound,proof]=bind_rz_contact(certify,native_cuts,work);
            const auto count=bound.interface_pieces().size();
            require(count<=maximum-total,"CYLINDRICAL_ML_BUDGET","r-z common pieces exceed the combined interface quota",
                actual_fine.identity_key());
            total+=count;
            charge_record(2);
            result.rz_joins.push_back({{0,1},std::move(bound),false});
            result.rz_witnesses.push_back(std::move(proof));
        }
    }
    result.consumption=difference(work.used,before);
    return CylindricalMLBandSourcesAccess::publish(std::move(result));
}

CylindricalMLBandSources complete_orthogonal_rz_block(const CheckedDefinition& definition,CylindricalMLBandSourcesAccess::Data& result,
    const RZBlock& covered,const MaterialTopologyOptions& options,AnalysisWork& work,const AnalysisConsumption& before,
    bool shell_only){
    const auto& coarse=*result.hosts[0];
    const auto& fine=*result.hosts[1];
    const auto& ratio=result.ratio;
    const std::array<Band,3> radial_parts{{{0,covered.r.lower},covered.r,{covered.r.upper,coarse.shape[radial]}}};
    const std::array<Band,3> axial_parts{{{0,covered.z.lower},covered.z,{covered.z.upper,coarse.shape[axial]}}};
    std::array<std::array<std::optional<std::size_t>,3>,3> windows;
    std::optional<MaterialId> material;
    std::optional<std::string> unproved_window;
    const auto certify_material=[&]{
        if(!shell_only)return complete_material_rz_block(definition,result,covered,options,work,before);
        publish_rz_active_coarse(definition,result,options,work);
        result.consumption=difference(work.used,before);
        return CylindricalMLBandSourcesAccess::publish(std::move(result));
    };
    for(std::size_t r=0;r<radial_parts.size();++r)for(std::size_t z=0;z<axial_parts.size();++z){
        charge_node();
        const auto& part_r=radial_parts[r];
        const auto& part_z=axial_parts[z];
        if(part_r.empty()||part_z.empty())continue;
        const auto inner=r==1&&z==1;
        if(inner&&shell_only)continue;
        const auto& host=inner?fine:coarse;
        const auto actual_r=inner?refine_interval(part_r,ratio[radial]):part_r;
        const auto actual_z=inner?refine_interval(part_z,ratio[axial]):part_z;
        const auto start=work.used;
        const auto radial_window=window(host.request,actual_r,nullptr,{},radial);
        auto native=publish_rz_window(definition,window(radial_window,actual_z,nullptr,{},axial),options,work);
        require(!native.cells().empty(),"CYLINDRICAL_ML_RZ_SUPPORT","a nonempty r-z window needs actual native cells",host.request.id);
        const auto& first_cell=native.cells().front().cell;
        if(native.fragments().size()!=native.cells().size())
            return certify_material();
        const auto& window_material=native.fragments().front().material;
        for(const auto& body:native.fragments()){
            charge_node();
            if(body.material!=window_material)
                return certify_material();
        }
        if(!material){charge_record(1+window_material.value.size());material=window_material;}
        if(*material!=window_material)
            return certify_material();
        if(!unproved_window&&material_channel(native)){
            unproved_window=cell_address(first_cell);
            charge_record(1+unproved_window->size());
        }
        charge_record(2);
        windows[r][z]=result.windows.size();
        result.windows.push_back({{part_r,inner?std::optional<Band>{actual_r}:std::nullopt},std::move(native),difference(work.used,start)});
    }
    if(unproved_window)
        return certify_material();

    std::size_t cross_pieces=0;
    const auto maximum=std::min({options.limits.maximum_pieces,options.limits.maximum_incidences/2,options.limits.maximum_relations/2});
    const auto join=[&](std::optional<std::size_t> low,std::optional<std::size_t> high,unsigned axis){
        charge_node();
        if(!low||!high)return;
        const auto low_fine=result.windows[*low].scope.fine.has_value();
        const auto high_fine=result.windows[*high].scope.fine.has_value();
        const auto same=low_fine==high_fine;
        const auto first=low_fine?*high:*low;
        const auto second=low_fine?*low:*high;
        auto connection=connect_pure_cylindrical_windows(result.windows[first].snapshot,result.windows[second].snapshot,
            same?Offset{1,1,1}:ratio,axis,!low_fine,options.limits,work);
        if(!same){
            const auto count=connection.interface_pieces().size();
            require(count<=maximum-cross_pieces,"CYLINDRICAL_ML_BUDGET","r-z common pieces exceed the combined interface quota",
                cell_address(result.windows[second].snapshot.cells().front().cell));
            cross_pieces+=count;
        }
        charge_record();
        result.rz_joins.push_back({{first,second},std::move(connection),same});
    };
    for(std::size_t r=0;r<radial_parts.size();++r)for(std::size_t z=0;z<axial_parts.size();++z){
        if(r)join(windows[r-1][z],windows[r][z],radial);
        if(z)join(windows[r][z-1],windows[r][z],axial);
    }
    result.consumption=difference(work.used,before);
    return CylindricalMLBandSourcesAccess::publish(std::move(result));
}

CylindricalMLBandSources complete_height_rz_block(const CheckedDefinition& definition,
    CylindricalMLBandSourcesAccess::Data& result,const RZBlock& covered,const MaterialTopologyOptions& options,
    AnalysisWork& work,const AnalysisConsumption& before,const Diagnostic& orthogonal_error){
    const auto& coarse=*result.hosts[0];
    const auto& fine=*result.hosts[1];
    const auto& ratio=result.ratio;
    const auto refined=refine_rz(covered,ratio);
    result.windows.clear();
    result.rz_joins.clear();
    result.rz_witnesses.clear();
    charge_record(coarse.cells.size()+fine.cells.size());
    charge_record(2);
    std::vector<bool> direct,fine_block;
    direct.reserve(coarse.cells.size());
    fine_block.reserve(fine.cells.size());
    for(const auto count:result.covered){charge_node();direct.push_back(!count);}
    for(const auto& cell:fine.cells){
        charge_node();
        fine_block.push_back(refined.contains(cell.offset));
    }
    try{
        const auto coarse_start=work.used;
        auto direct_raw=publish_cylindrical_ml_active_height_window(definition,coarse.request,direct,options,work,
            HeightContact::RectangularBlock);
        result.windows.push_back({{{0,coarse.shape[radial]},{}},std::move(direct_raw),difference(work.used,coarse_start)});
        const auto fine_start=work.used;
        auto fine_raw=publish_cylindrical_ml_active_height_window(definition,fine.request,fine_block,options,work,
            HeightContact::RectangularBlock);
        result.windows.push_back({{covered.r,refined.r},std::move(fine_raw),difference(work.used,fine_start)});
    }catch(const Failure& error){
        const auto& d=error.diagnostic;
        if(work.failure||d.code!="CYLINDRICAL_HEIGHT_ACTIVE_SUPPORT")throw;
        fail(orthogonal_error.code,orthogonal_error.message+"; actual height host "+d.location+": "+d.message,
            orthogonal_error.location);
    }
    result.effective_fine=crop_rz_host(fine,refined,work);
    const auto& direct_raw=result.windows[0].snapshot;
    const auto& fine_raw=result.windows[1].snapshot;
    const auto maximum=std::min({options.limits.maximum_pieces,options.limits.maximum_incidences/2,options.limits.maximum_relations/2});
    std::size_t total=0;
    for(const auto axis:{radial,axial}){
        const auto normal=axis==radial?covered.r:covered.z;
        const auto range=axis==radial?covered.z:covered.r;
        const auto children=axis==radial?refined.z:refined.r;
        for(const auto fine_high:{true,false}){
            charge_node();
            const auto knot=fine_high?normal.lower:normal.upper;
            if(knot==0||knot==coarse.shape[axis])continue;
            const auto coarse_end=rz_window_end(coarse,axis,knot,range);
            const auto fine_end=rz_window_end(fine,axis,knot*ratio[axis],children);
            auto join=connect_cylindrical_height_windows(direct_raw,fine_raw,ratio,axis,fine_high,options.limits,work,
                &coarse_end,&fine_end);
            const auto count=join.interface_pieces().size();
            require(count<=maximum-total,"CYLINDRICAL_ML_BUDGET","r-z height pieces exceed the combined interface quota",
                cell_address(fine_raw.cells().front().cell));
            total+=count;
            charge_record();
            result.rz_joins.push_back({{0,1},std::move(join),false});
        }
    }
    result.consumption=difference(work.used,before);
    return CylindricalMLBandSourcesAccess::publish(std::move(result));
}

enum class RZBlockSupport {Orthogonal,OuterShell,HeightFallback};

CylindricalMLBandSources complete_rz_block(const CheckedDefinition& definition,TwoHostCoverage pair,const Offset& ratio,
    const RZBlock& covered,const MaterialTopologyOptions& options,AnalysisWork& work,const AnalysisConsumption& before,
    RZBlockSupport support=RZBlockSupport::Orthogonal){
    CylindricalMLBandSourcesAccess::Data result{radial,std::move(pair.grids),ratio,std::move(pair.covered),{},{},{},{}};
    try{
        return complete_orthogonal_rz_block(definition,result,covered,options,work,before,support==RZBlockSupport::OuterShell);
    }catch(const Failure& error){
        const auto& code=error.diagnostic.code;
        if(support!=RZBlockSupport::HeightFallback||work.failure||
            (code!="CYLINDRICAL_ML_AXIAL_SUPPORT"&&code!="CYLINDRICAL_RZ_EXPRESSION"))throw;
        return complete_height_rz_block(definition,result,covered,options,work,before,error.diagnostic);
    }
}

template<class View>
Result<CylindricalMLBandSources> build_band_sources(const CheckedDefinition& definition,const View& coarse,const View& fine,
    const CylindricalMLCoverageView& layout,unsigned axis,const MaterialTopologyOptions& options,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure){const auto& d=*work.failure;fail(d.code,d.message,d.location);}
        const auto before=work.used;
        require(axis==radial||axis==axial,"CYLINDRICAL_ML_BAND_AXIS","an active band axis must be radial or axial",coarse.id);
        return success(complete_band_sources(definition,describe_pair(coarse,fine,layout,options,work),fine.halo,
            layout.refinement_ratio,axis,options,work,before,false));
    }catch(const Failure& e){return failure<CylindricalMLBandSources>(e);}
}

template<class View>
CylindricalMLTwoHosts build_two_hosts(const CheckedDefinition& definition,const View& coarse,const View& fine,
    const CylindricalMLCoverageView& layout,const MaterialTopologyOptions& options,AnalysisWork& work){
    const auto before=work.used;
    CylindricalMLCoverageBands bands;
    auto pair=describe_pair(coarse,fine,layout,options,work,&bands);
    if(bands.any&&!bands.full&&!bands.axis){
        if(const auto bounds=covered_rectangle(*pair.grids[0],pair.covered))
            return complete_rz_block(definition,std::move(pair),layout.refinement_ratio,*bounds,options,work,before,
                RZBlockSupport::HeightFallback);
    }
    if(bands.axis&&bands.cuts>1)
        return complete_band_sources(definition,std::move(pair),fine.halo,layout.refinement_ratio,*bands.axis,options,work,before,true);
    return complete_end_band(definition,std::move(pair),fine.halo,layout.refinement_ratio,options,work);
}

template<class View>
std::pair<Plan,CylindricalMLBandSources> split_inner_windows(CylindricalMLActiveWindows& active,
    const std::array<View,3>& views,const CylindricalMLCoverageBands& leaf,unsigned axis,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    active.axis=axis;
    active.effective[0]={0,active.hosts[0]->shape[axis]};
    const auto plan=band_plan(*active.hosts[0],active.covered[0],active.ratios[0],active.effective[0],axis);
    active.direct[0]=plan.direct;
    active.effective[1]=plan.effective;
    validate_halo(views[1].halo,*active.hosts[1],plan.effective,axis);
    validate_halo(views[2].halo,*active.hosts[2],
        {leaf.envelope.lower*active.ratios[1][axis],leaf.envelope.upper*active.ratios[1][axis]},axis);
    const auto inner_start=work.used;
    auto inner=complete_band_sources(active.definition,crop_pair(active,work),views[2].halo,active.ratios[1],
        axis,options,work,inner_start,true);
    return {plan,std::move(inner)};
}
void publish_top_direct(CylindricalMLActiveWindows& active,const MaterialTopologyOptions& options,AnalysisWork& work){
    const auto request=window(active.hosts[0]->request,active.direct[0],nullptr,{},active.axis);
    active.sources[0]=publish_cylindrical_ml_window(active.definition,request,options,work);
}

std::shared_ptr<const std::string> band_level_identity(const CylindricalMLBandSources& sources,
    const MaterialTopologyLimits& limits,const char* role){
    const auto& windows=sources.windows();
    const auto& native=cylinder(windows.front().snapshot);
    const auto& definition=cylindrical_definition(*native.geometry);
    return band_identity(definition,*sources.hosts()[0],*sources.hosts()[1],sources.axis(),native.request,limits,role,
        [&](const auto& write){
            write(std::to_string(windows.size()));
            if(const auto& crop=CylindricalMLBandSourcesAccess::effective_fine(sources)){
                write("effective r-z height crop");
                for(const auto axis:{radial,axial}){
                    write(std::to_string(crop->request.first_cell[axis]));
                    write(std::to_string(crop->shape[axis]));
                }
            }
            const auto block=!cylindrical_rz_joins(sources).empty();
            if(block)write("rectangular r-z block");
            for(const auto& source:windows){
                charge_node();
                write(std::to_string(source.scope.parent.lower));
                write(std::to_string(source.scope.parent.upper));
                write(source.scope.fine?"covered":"direct");
                if(block){
                    const auto& host=cylindrical_host_grid(*cylinder(source.snapshot).geometry);
                    write(std::to_string(host.request.first_cell[axial]));
                    write(std::to_string(host.shape[axial]));
                }
            }
        });
}

template<class View>
CylindricalMLCoincidentBandProofs complete_coincident_bands(CylindricalMLActiveWindows active,
    const std::array<View,3>& views,const CylindricalMLCoverageBands& leaf,unsigned axis,std::size_t knot,
    const MaterialTopologyOptions& options,AnalysisWork& work,const AnalysisConsumption& start){
    auto [plan,inner]=split_inner_windows(active,views,leaf,axis,options,work);
    const auto edge=plan.fine_high?0:inner.windows().size()-1;
    const auto& native=inner.windows()[edge];
    const auto finest_knot=knot*active.ratios[1][axis];
    require(native.scope.fine&&finest_knot>0&&finest_knot<active.hosts[2]->shape[axis],
        "CYLINDRICAL_ML_NEED_SOURCE_DATA","the coincident interface lacks its actual finest boundary source",views[2].id);
    publish_top_direct(active,options,work);
    const auto middle_identity=band_level_identity(inner,options.limits,"cylindrical multiple window coarse v1");
    auto outer=connect_outer_band(active,*active.sources[0],native.snapshot,{finest_knot,plan.fine_high,axis},
        true,*middle_identity,options,work);
    return {std::move(active),std::move(inner),std::move(outer),edge,difference(work.used,start)};
}

template<class View>
CylindricalMLMultipleMiddleWindows complete_multiple_middle(CylindricalMLActiveWindows active,const std::array<View,3>& views,
    unsigned axis,const MaterialTopologyOptions& options,AnalysisWork& work){
    active.axis=axis;
    const auto& coarse=*active.hosts[0];
    const auto& middle=*active.hosts[1];
    const auto ratio=active.ratios[0][axis];
    const auto lower=plan_band_windows(coarse,active.covered[0],active.ratios[0],{0,coarse.shape[axis]},axis,true);
    const auto stride=axis==radial?middle.cells.size()/middle.shape[radial]:1;
    std::vector<Band> effective;
    // Translate the true middle parent intervals before any source expression
    // is used. The complement must contribute no effective finest child.
    for(const auto& part:lower.windows){
        charge_node();
        if(part.fine){charge_record();effective.push_back(*part.fine);continue;}
        for(auto k=part.parent.lower*ratio;k<part.parent.upper*ratio;++k){
            charge_node();
            if(active.covered[1][k*stride]!=0)fail("CYLINDRICAL_ML_CHILD_SCOPE",
                "the covered parent lies outside the actual effective parent layer",cell_address(middle.cells[k*stride].key));
        }
    }
    const auto inner_start=work.used;
    TwoHostCoverage pair{{active.hosts[1],active.hosts[2]},std::move(active.covered[1])};
    auto inner=complete_band_sources(active.definition,std::move(pair),views[2].halo,active.ratios[1],axis,
        options,work,inner_start,true,std::move(effective));
    CylindricalMLMultipleMiddleWindows out{std::move(active),std::move(inner),{}, {}};
    charge_record(lower.windows.size());
    std::vector<std::size_t> direct_rows(lower.windows.size());
    for(std::size_t i=0;i<lower.windows.size();++i){
        charge_node();
        const auto& part=lower.windows[i];
        if(part.fine)continue;
        const auto request=window(coarse.request,part.parent,nullptr,{},axis);
        direct_rows[i]=out.direct.size();
        charge_record();
        out.direct.push_back(publish_cylindrical_ml_window(out.top.definition,request,options,work));
    }
    const auto& windows=out.inner.windows();
    std::shared_ptr<const std::string> middle_identity;
    for(const auto& cut:lower.transitions){
        charge_node();
        const auto k=cut.fine_knot;
        const auto boundary=[&](const auto& w){return cut.fine_high?w.scope.parent.lower:w.scope.parent.upper;};
        const auto neighbor=std::lower_bound(windows.begin(),windows.end(),k,[&](const auto& w,std::size_t knot){
            charge_comparison();return boundary(w)<knot;
        });
        if(neighbor==windows.end()||boundary(*neighbor)!=k)fail("CYLINDRICAL_ML_NEED_SOURCE_DATA",
            "the outer interface lacks its actual adjacent inner window",cell_address(middle.cells[k*stride].key));
        const auto direct=direct_rows[cut.first_window+!cut.fine_high];
        const auto& native=out.direct[direct];
        const auto prove=[&]()->decltype(CylindricalMLMultipleMiddleWindows::OuterEnd::join){
            if(!neighbor->scope.fine)return connect_band_windows(out.top.definition,coarse.request,middle.request,native,
                neighbor->snapshot,cut,out.top.ratios[0],axis,options,work);
            if(!middle_identity)middle_identity=band_level_identity(out.inner,options.limits,"cylindrical multiple window coarse v1");
            return connect_outer_band(out.top,native,neighbor->snapshot,{k*out.top.ratios[1][axis],cut.fine_high,axis},
                true,*middle_identity,options,work);
        };
        charge_record();
        out.outer.push_back({direct,static_cast<std::size_t>(neighbor-windows.begin()),prove()});
    }
    return out;
}

CylindricalMLMultipleMiddleWindows complete_height_nested_rz(CylindricalMLActiveWindows,
    const RZBlock&,const RZBlock&,const MaterialTopologyOptions&,AnalysisWork&,const Diagnostic&,HeightContact);

template<class View>
CylindricalMLThreeHosts complete_mixed_axes(CylindricalMLActiveWindows active,const std::array<View,3>& views,
    unsigned axis,const MaterialTopologyOptions& options,AnalysisWork& work){
    const auto tangent=axis==radial?axial:radial;
    active.axis=axis;
    active.effective[0]={0,active.hosts[0]->shape[axis]};
    const auto outside=band_plan(*active.hosts[0],active.covered[0],active.ratios[0],active.effective[0],axis);
    active.direct[0]=outside.direct;
    active.effective[1]=outside.effective;
    validate_halo(views[1].halo,*active.hosts[1],outside.effective,axis);
    const auto inner_start=work.used;
    auto pair=crop_pair(active,work,true);
    const auto inside=band_plan(*pair.grids[0],pair.covered,active.ratios[1],{0,pair.grids[0]->shape[tangent]},tangent);
    require(!inside.direct.empty()&&!inside.effective.empty(),"CYLINDRICAL_ML_NEED_SOURCE_DATA",
        "an axis change needs both a direct middle window and an effective finest window",views[1].id);
    const auto middle_knot=outside.fine_high?outside.effective.lower:outside.effective.upper;
    std::optional<CylindricalCapProbe> cap_probe;
    if(axis==axial)cap_probe.emplace(CylindricalCapProbe{active.hosts[1]->axial_edges.at(middle_knot)});
    std::optional<CylindricalMLBandSources> bands;
    try{
        bands=complete_band_sources(active.definition,std::move(pair),views[2].halo,active.ratios[1],tangent,options,work,inner_start,true,{},
            cap_probe?&*cap_probe:nullptr);
    }catch(const Failure& error){
        if(work.failure||!cap_probe||!cap_probe->possible||error.diagnostic.code!="CYLINDRICAL_ML_AXIAL_SUPPORT")throw;
        // Both band plans have certified complete, contiguous sections. Keep
        // the physical hosts for a curved cap and its straight radial cut.
        const auto& coarse=*active.hosts[0];
        const auto& middle=*active.hosts[1];
        const auto z=outside.fine_high?Band{outside.direct.upper,coarse.shape[axial]}:Band{0,outside.direct.lower};
        const auto r=inside.fine_high?Band{inside.direct.upper,middle.shape[radial]}:Band{0,inside.direct.lower};
        const RZBlock outer{{0,coarse.shape[radial]},z},leaf{r,outside.effective};
        return complete_height_nested_rz(std::move(active),outer,leaf,options,work,error.diagnostic,HeightContact::RectangularBlock);
    }
    auto inner=std::move(*bands);
    publish_top_direct(active,options,work);

    const ProofWindow end{middle_knot*active.ratios[1][axis],outside.fine_high,axis};
    const auto& direct=*active.sources[0];
    const auto& windows=inner.windows();
    const auto& finest=windows[inside.fine_high].snapshot;
    const auto middle_identity=band_level_identity(inner,options.limits,"cylindrical multiple window coarse v1");
    const auto proofs=window_short_proofs(active.definition,{{active.hosts[0]->request,{}},
        {active.hosts[1]->request,active.ratios[0]},{active.hosts[2]->request,active.ratios[1]}},
        direct,finest,end,options,work,*middle_identity);
    // Both contacts name the same first witness owner. That physical coarse
    // face can cross the change in active resolution without being split.
    charge_record(windows.size());
    std::vector<CylindricalMLConnection> first;
    first.reserve(windows.size());
    for(const auto& source:windows){
        charge_node();
        first.push_back(restrict_cylindrical_ml_window_proof(proofs[0],tangent,source.scope.parent,options.limits,work));
    }
    const auto second=restrict_cylindrical_ml_window_proof(proofs[1],tangent,inside.effective,options.limits,work);
    charge_record(windows.size());
    std::vector<CylindricalMLWindowContact> contacts;
    contacts.reserve(windows.size());
    for(std::size_t i=0;i<windows.size();++i){
        charge_node();
        const auto& source=windows[i];
        const auto& shape=cylindrical_host_grid(*cylinder(source.snapshot).geometry).shape;
        const std::array<Band,2> tangential=axis==radial?std::array<Band,2>{{{0,shape[angular]},{0,shape[axial]}}}:
            std::array<Band,2>{{{0,shape[radial]},{0,shape[angular]}}};
        contacts.push_back({source.snapshot,first[i],source.scope.fine?&second:nullptr,tangential});
    }
    auto outer=checked(bind_cylindrical_ml_window_contacts_with_work(direct,contacts,axis,outside.fine_high,options.limits,work));
    return CylindricalMLMixedAxesWindows{std::move(active),std::move(inner),std::move(outer)};
}

CylindricalMLMultipleMiddleWindows complete_height_nested_rz(CylindricalMLActiveWindows active,
    const RZBlock& covered,const RZBlock& child,const MaterialTopologyOptions& options,AnalysisWork& work,
    const Diagnostic& orthogonal_error,HeightContact mode=HeightContact::Axisymmetric){
    const auto started=work.used;
    const auto& base=*active.hosts[0];
    const auto& middle=*active.hosts[1];
    const auto& fine=*active.hosts[2];
    const auto& ratio0=active.ratios[0];
    const auto& ratio1=active.ratios[1];
    const auto effective=refine_rz(covered,ratio0);
    const auto finest=refine_rz(child,ratio1);
    CylindricalMLBandSourcesAccess::Data inner{radial,{crop_rz_host(middle,effective,work),
        crop_rz_host(fine,refine_rz(effective,ratio1),work)},ratio1,{},{},{},{},{}};
    inner.effective_fine=crop_rz_host(fine,finest,work);
    charge_record(inner.hosts[0]->cells.size());
    inner.covered.reserve(inner.hosts[0]->cells.size());
    auto mid_mask=height_activity(middle,[&](const auto& cell,std::size_t row){
        if(!effective.contains(cell.offset))return false;
        const auto count=active.covered[1][row];
        inner.covered.push_back(count);
        return count==0;
    });
    const auto base_mask=height_activity(base,[&](const auto&,std::size_t row){return active.covered[0][row]==0;});
    const auto leaf_mask=height_activity(fine,[&](const auto& cell,std::size_t){return finest.contains(cell.offset);});
    const auto publish=[&](const CylindricalGrid& host,const std::vector<bool>& mask){
        try{
            return publish_cylindrical_ml_active_height_window(active.definition,host.request,mask,options,work,mode);
        }catch(const Failure& error){
            const auto& d=error.diagnostic;
            if(work.failure||d.code!="CYLINDRICAL_HEIGHT_ACTIVE_SUPPORT")throw;
            fail(orthogonal_error.code,orthogonal_error.message+"; actual height host "+d.location+": "+d.message,
                orthogonal_error.location);
        }
    };
    auto coarse=publish(base,base_mask);
    if(std::any_of(mid_mask.begin(),mid_mask.end(),[](bool present){charge_node();return present;})){
        const auto start=work.used;
        auto snapshot=publish(middle,mid_mask);
        charge_record();
        inner.windows.push_back({{{0,inner.hosts[0]->shape[radial]},{}},std::move(snapshot),difference(work.used,start)});
    }
    const auto leaf=inner.windows.size();
    const auto start=work.used;
    auto leaves=publish(fine,leaf_mask);
    charge_record();
    inner.windows.push_back({{child.r,finest.r},leaves,difference(work.used,start)});
    for(const auto axis:{radial,axial})for(const auto high:{true,false}){
        charge_node();
        const auto tangent=axis==radial?axial:radial;
        const auto knot=high?child.along(axis).lower:child.along(axis).upper;
        if(knot==(high?effective.along(axis).lower:effective.along(axis).upper))continue;
        const auto middle_end=rz_window_end(middle,axis,knot,child.along(tangent));
        const auto fine_end=rz_window_end(fine,axis,knot*ratio1[axis],finest.along(tangent));
        const auto& direct=inner.windows[0].snapshot;
        auto join=connect_cylindrical_height_windows(direct,leaves,ratio1,axis,high,options.limits,work,&middle_end,&fine_end);
        charge_record();
        inner.rz_joins.push_back({{0,leaf},std::move(join),false});
    }
    inner.consumption=difference(work.used,started);
    CylindricalMLMultipleMiddleWindows result{std::move(active),CylindricalMLBandSourcesAccess::publish(std::move(inner)),{},{}};
    charge_record();
    result.direct.push_back(coarse);
    struct OuterEnd {unsigned axis;bool high;std::size_t knot;bool crosses;};
    std::vector<OuterEnd> ends;
    for(const auto axis:{radial,axial})for(const auto high:{true,false}){
        charge_node();
        const auto knot=high?covered.along(axis).lower:covered.along(axis).upper;
        if(!knot||knot==base.shape[axis])continue;
        const auto mid_knot=knot*ratio0[axis];
        const auto crosses=mid_knot==(high?child.along(axis).lower:child.along(axis).upper);
        charge_record();
        ends.push_back({axis,high,knot,crosses});
    }
    std::optional<ImplicitTopologySnapshot> witness;
    if(std::any_of(ends.begin(),ends.end(),[](const auto& end){charge_node();return end.crosses;})){
        // Use one original middle graph on all coincident contacts. The two
        // cells sharing each selected face supply its two real occurrences.
        const auto mask=height_activity(middle,[&](const auto& cell,std::size_t){
            for(const auto& end:ends){
                charge_node();
                if(!end.crosses)continue;
                const auto knot=end.knot*ratio0[end.axis];
                const auto tangent=end.axis==radial?axial:radial;
                const auto band=effective.along(tangent);
                const auto across=cell.offset[tangent],normal=cell.offset[end.axis];
                if(band.lower<=across&&across<band.upper&&(normal==knot-1||normal==knot))return true;
            }
            return false;
        });
        witness=publish_cylindrical_ml_active_height_window(result.top.definition,middle.request,mask,options,work,mode);
    }
    const auto& windows=result.inner.windows();
    for(std::size_t group=0;group<ends.size();++group){
        charge_node();
        const auto [axis,high,knot,crosses]=ends[group];
        const auto mid_knot=knot*ratio0[axis];
        const auto tangent=axis==radial?axial:radial;
        const auto c_end=rz_window_end(base,axis,knot,covered.along(tangent));
        const auto m_end=rz_window_end(middle,axis,mid_knot,effective.along(tangent));
        if(!crosses){
            auto adjacent=connect_cylindrical_height_windows(coarse,windows.front().snapshot,ratio0,axis,high,
                options.limits,work,&c_end,&m_end);
            charge_record();
            result.outer.push_back({0,0,CylindricalMLOuterJoin{adjacent,adjacent,{},{}},group});
            continue;
        }
        if(mode==HeightContact::RectangularBlock){
            require(axis==axial&&witness&&windows.size()==2&&covered.r.lower==0&&covered.r.upper==base.shape[radial]&&
                child.z.lower==effective.z.lower&&child.z.upper==effective.z.upper,
                "CYLINDRICAL_ML_AXIAL_SUPPORT","a split cap needs one adjacent and one inherited radial band",middle.request.id);
            auto joins=connect_cylindrical_ml_split_caps(coarse,windows.front().snapshot,*witness,leaves,result.top.ratios,
                {knot,mid_knot,mid_knot*ratio1[axis]},child.r,high,options.limits,work);
            charge_record(2);
            for(std::size_t i=0;i<joins.size();++i)result.outer.push_back({0,i,std::move(joins[i]),group});
            continue;
        }
        if(mode==HeightContact::CompleteCaps){
            require(axis==axial&&witness&&windows.size()==1&&child.r.lower==0&&child.r.upper==middle.shape[radial],
                "CYLINDRICAL_ML_AXIAL_SUPPORT","coincident caps require the complete middle end",middle.request.id);
            auto join=connect_cylindrical_ml_coincident_caps(coarse,*witness,leaves,result.top.ratios,
                {knot,mid_knot,mid_knot*ratio1[axis]},high,options.limits,work);
            charge_record();
            result.outer.push_back({0,leaf,std::move(join),group});
            continue;
        }
        const auto first=connect_cylindrical_height_windows(coarse,*witness,ratio0,axis,high,options.limits,
            work,&c_end,&m_end,CylindricalMLHeightWitnessSide::Fine);
        const auto span=child.along(tangent);
        const auto child_end=rz_window_end(middle,axis,mid_knot,span);
        const auto fine_end=rz_window_end(fine,axis,mid_knot*ratio1[axis],finest.along(tangent));
        const auto second=connect_cylindrical_height_windows(*witness,leaves,ratio1,axis,high,options.limits,
            work,&child_end,&fine_end,CylindricalMLHeightWitnessSide::Coarse);
        const auto envelope=effective.along(tangent);
        const std::array<Band,3> sections{{{envelope.lower,span.lower},span,{span.upper,envelope.upper}}};
        std::vector<CylindricalMLConnection> first_sections;
        std::vector<CylindricalMLWindowContact> contacts;
        std::vector<std::size_t> neighbors;
        charge_record(3*sections.size());
        first_sections.reserve(sections.size());
        contacts.reserve(sections.size());
        neighbors.reserve(sections.size());
        for(std::size_t i=0;i<sections.size();++i){
            charge_node();
            const auto section=sections[i];
            if(section.empty())continue;
            const auto deepest=i==1;
            const auto neighbor=deepest?leaf:0;
            const auto end=deepest?fine_end:rz_window_end(middle,axis,mid_knot,section);
            first_sections.push_back(restrict_cylindrical_ml_window_proof(first,tangent,section,options.limits,work));
            contacts.push_back({windows[neighbor].snapshot,first_sections.back(),deepest?&second:nullptr,end.tangential,end.knot});
            neighbors.push_back(neighbor);
        }
        auto bound=checked(bind_cylindrical_ml_window_contacts_with_work(coarse,contacts,axis,high,options.limits,work,&c_end));
        for(std::size_t i=0;i<bound.size();++i){
            charge_node();charge_record();
            result.outer.push_back({0,neighbors[i],std::move(bound[i]),group});
        }
    }
    return result;
}

CylindricalMLMultipleMiddleWindows complete_nested_rz(CylindricalMLActiveWindows active,
    const RZBlock& covered,const RZBlock& child,const MaterialTopologyOptions& options,AnalysisWork& work,
    const AnalysisConsumption& before){
    const auto& base=*active.hosts[0];
    const auto& middle=*active.hosts[1];
    const auto& finest=*active.hosts[2];
    const auto ratio0=active.ratios[0],ratio1=active.ratios[1];
    const RZBlock effective{refine_interval(covered.r,ratio0[radial]),refine_interval(covered.z,ratio0[axial])};
    const auto contains=[](Band a,Band b){return a.lower<=b.lower&&b.upper<=a.upper;};
    if(!(contains(effective.r,child.r)&&contains(effective.z,child.z))){
        for(std::size_t row=0;row<middle.cells.size();++row){
            charge_node();
            const auto& site=middle.cells[row];
            if(active.covered[1][row]&&!(contains(effective.r,{site.offset[radial],site.offset[radial]+1})&&
                contains(effective.z,{site.offset[axial],site.offset[axial]+1})))
                fail("CYLINDRICAL_ML_CHILD_SCOPE","the covered parent lies outside the actual effective parent layer",cell_address(site.key));
        }
    }
    const auto inner_start=work.used;
    TwoHostCoverage pair{{crop_rz_host(middle,effective,work),
        crop_rz_host(finest,{refine_interval(effective.r,ratio1[radial]),refine_interval(effective.z,ratio1[axial])},work)},{}};
    charge_record(pair.grids[0]->cells.size());
    pair.covered.reserve(pair.grids[0]->cells.size());
    for(std::size_t i=0;i<middle.cells.size();++i){
        charge_node();
        const auto& p=middle.cells[i].offset;
        if(effective.r.lower<=p[radial]&&p[radial]<effective.r.upper&&effective.z.lower<=p[axial]&&p[axial]<effective.z.upper)
            pair.covered.push_back(active.covered[1][i]);
    }
    const RZBlock nested{{child.r.lower-effective.r.lower,child.r.upper-effective.r.lower},
        {child.z.lower-effective.z.lower,child.z.upper-effective.z.lower}};
    std::optional<CylindricalMLBandSources> inner,lower;
    try{
        inner=complete_rz_block(active.definition,std::move(pair),ratio1,nested,options,work,inner_start);
        charge_record(active.covered[0].size());
        lower=complete_rz_block(active.definition,{{active.hosts[0],active.hosts[1]},active.covered[0]},ratio0,covered,
            options,work,before,RZBlockSupport::OuterShell);
    }catch(const Failure& error){
        const auto& code=error.diagnostic.code;
        if(work.failure||(code!="CYLINDRICAL_ML_AXIAL_SUPPORT"&&code!="CYLINDRICAL_RZ_EXPRESSION"))throw;
        return complete_height_nested_rz(std::move(active),covered,child,options,work,error.diagnostic);
    }
    CylindricalMLMultipleMiddleWindows result{std::move(active),std::move(*inner),{},{}};
    const auto& windows=result.inner.windows();
    charge_record(lower->windows().size());
    for(const auto& source:lower->windows()){
        charge_node();
        result.direct.push_back(source.snapshot);
    }
    const auto masked=result.direct.size()==1&&material_channel(result.direct.front());
    for(const auto& seam:cylindrical_rz_joins(*lower)){
        charge_node();charge_record();
        result.seams.push_back(seam);
    }
    const auto middle_identity=band_level_identity(result.inner,options.limits,"cylindrical multiple window coarse v1");
    std::size_t group=0;
    const auto along=[](const RZBlock& block,unsigned axis){return axis==radial?block.r:block.z;};
    const auto offsets=[](const CylindricalGrid& local,const CylindricalGrid& host,unsigned axis){
        const auto start=static_cast<std::size_t>(local.request.first_cell[axis]-host.request.first_cell[axis]);
        return Band{start,start+local.shape[axis]};
    };
    const auto contact_bounds=[](unsigned axis,Band turn,Band span){
        return axis==radial?std::array{turn,span}:std::array{span,turn};
    };
    for(const auto axis:{radial,axial})for(const auto fine_high:{true,false}){
        charge_node();
        const auto tangent=axis==radial?axial:radial;
        const auto normal=along(covered,axis);
        const auto knot=fine_high?normal.lower:normal.upper;
        if(knot==0||knot==base.shape[axis])continue;
        const auto span=along(covered,tangent);
        std::size_t direct=0;
        if(!masked){
            const auto shell=std::find_if(result.direct.begin(),result.direct.end(),[&](const auto& snapshot){
                charge_node();
                const auto& host=cylindrical_host_grid(*cylinder(snapshot).geometry);
                const auto n=offsets(host,base,axis),t=offsets(host,base,tangent);
                return (fine_high?n.upper:n.lower)==knot&&t.lower==span.lower&&t.upper==span.upper;
            });
            require(shell!=result.direct.end(),"CYLINDRICAL_ML_NEED_SOURCE_DATA",
                "outer rectangle lacks its real coarse active window",base.request.id);
            direct=static_cast<std::size_t>(shell-result.direct.begin());
        }
        const auto& shell=result.direct[direct];
        const auto middle_span=along(effective,tangent);
        const auto middle_knot=knot*ratio0[axis];
        const auto leaf_normal=along(child,axis),leaf_span=along(child,tangent);
        const auto touches_leaf=(fine_high?leaf_normal.lower:leaf_normal.upper)==middle_knot;
        const auto mid_spans=touches_leaf?std::array<Band,2>{{{middle_span.lower,leaf_span.lower},{leaf_span.upper,middle_span.upper}}}:
            std::array<Band,2>{{middle_span,{}}};
        const auto c=window(base.request,span,nullptr,{},tangent);
        const auto m=window(middle.request,refine_interval(span,ratio0[tangent]),nullptr,{},tangent);
        const auto through=refine_interval(refine_interval(span,ratio0[tangent]),ratio1[tangent]);
        const auto f=window(finest.request,through,nullptr,{},tangent);
        struct Contact {
            std::size_t row;
            Band first,second;
            std::array<Band,2> actual;
            std::size_t knot;
        };
        std::vector<Contact> selected;
        std::optional<std::size_t> leaf;
        for(std::size_t w=0;w<windows.size();++w){
            charge_node();
            const auto& native=cylindrical_host_grid(*cylinder(windows[w].snapshot).geometry);
            const auto deeper=windows[w].scope.fine.has_value();
            const auto& own=deeper?finest:middle;
            const auto r=deeper?ratio1[axis]:1;
            const auto n=offsets(native,own,axis);
            if((fine_high?n.lower:n.upper)!=middle_knot*r)continue;
            const auto scale=deeper?ratio1[tangent]:1;
            const auto actual=offsets(native,own,tangent);
            const auto candidates=deeper?std::array<Band,2>{{refine_interval(leaf_span,scale),{}}}:mid_spans;
            for(const auto candidate:candidates){
                charge_node();
                const auto first=std::max(candidate.lower,actual.lower),last=std::min(candidate.upper,actual.upper);
                if(first>=last)continue;
                const auto origin=middle_span.lower*scale;
                const auto start=first-origin,stop=last-origin;
                require(start%scale==0&&stop%scale==0,"CYLINDRICAL_ML_CHILD_SCOPE",
                    "an active window end must fit whole intermediate tangential cells",
                    cell_address(windows[w].snapshot.cells().front().cell));
                charge_record();
                selected.push_back({w,{start/scale,stop/scale},{start,stop},
                    contact_bounds(axis,{0,native.shape[angular]},{first-actual.lower,last-actual.lower}),
                    fine_high?0:native.shape[axis]});
                if(deeper)leaf=w;
            }
        }
        require(!selected.empty(),"CYLINDRICAL_ML_NEED_SOURCE_DATA","outer side lacks actual active windows",shell.identity_key());
        const auto& at=windows[leaf.value_or(selected.front().row)].snapshot;
        const auto prepare=[&](const std::vector<Rational>& splits){
            if(leaf)return adjacent_window_proofs(result.top.definition,
                std::array<ProofHost,3>{{{c,{}},{m,ratio0},{f,ratio1}}},shell,at,
                {knot*ratio0[axis]*ratio1[axis],fine_high,axis},options,work,*middle_identity,splits,false);
            return adjacent_window_proofs(result.top.definition,
                std::array<ProofHost,2>{{{c,{}},{m,ratio0}}},shell,at,
                {knot*ratio0[axis],fine_high,axis},options,work,{},splits,false);
        };
        const CylindricalMLWindowEnd coarse_end{knot,contact_bounds(axis,{0,base.shape[angular]},span)};
        const auto* mask_end=masked?&coarse_end:nullptr;
        const auto certify=[&](const std::vector<Rational>& splits){
            const auto proofs=prepare(splits);
            charge_record(3*selected.size());
            std::vector<CylindricalMLConnection> first_proofs;
            std::vector<std::optional<CylindricalMLConnection>> second_proofs;
            std::vector<CylindricalMLWindowContact> contacts;
            first_proofs.reserve(selected.size());second_proofs.reserve(selected.size());contacts.reserve(selected.size());
            for(const auto& pick:selected){
                charge_node();
                const auto& actual=windows[pick.row];
                first_proofs.push_back(restrict_cylindrical_ml_window_proof(proofs[0],tangent,pick.first,options.limits,work));
                if(actual.scope.fine)
                    second_proofs.emplace_back(restrict_cylindrical_ml_window_proof(proofs[1],tangent,pick.second,options.limits,work));
                else second_proofs.emplace_back();
                contacts.push_back({actual.snapshot,first_proofs.back(),second_proofs.back()?&*second_proofs.back():nullptr,pick.actual,pick.knot});
            }
            return checked(bind_cylindrical_ml_window_contacts_with_work(shell,contacts,axis,fine_high,options.limits,work,mask_end));
        };
        const auto native_cuts=[&]{
            std::vector<Rational> splits;
            const std::size_t near=fine_high?0:1;
            append_cylindrical_ml_end_splits(splits,shell,axis,near,mask_end);
            for(const auto& pick:selected){
                charge_node();
                const CylindricalMLWindowEnd fine_end{pick.knot,pick.actual};
                append_cylindrical_ml_end_splits(splits,windows[pick.row].snapshot,axis,1-near,&fine_end);
            }
            return splits;
        };
        auto joins=bind_rz_contact(certify,native_cuts,work);
        for(std::size_t i=0;i<joins.size();++i){
            charge_node();charge_record();
            result.outer.push_back({direct,selected[i].row,std::move(joins[i]),group});
        }
        ++group;
    }
    return result;
}

template<class View>
CylindricalMLThreeHosts build_three_hosts(const CheckedDefinition& definition,const std::array<View,3>& views,
    const std::array<CylindricalMLCoverageView,2>& layouts,const MaterialTopologyOptions& options,AnalysisWork& work){
    const auto before=work.used;
    std::array<CylindricalMLCoverageBands,2> bands;
    auto active=describe_three(definition,views,layouts,options,work,&bands);
    const auto& middle=bands[0];
    const auto& leaf=bands[1];
    if(middle.any&&!middle.full&&!middle.axis&&leaf.any&&!leaf.full&&!leaf.axis){
        const auto a=covered_rectangle(*active.hosts[0],active.covered[0]);
        const auto b=covered_rectangle(*active.hosts[1],active.covered[1]);
        if(a&&b)return complete_nested_rz(std::move(active),*a,*b,options,work,before);
    }
    if(middle.full&&leaf.cuts>1){
        const auto axis=*leaf.axis;
        active.axis=axis;
        active.effective[0]={0,active.hosts[0]->shape[axis]};
        active.direct[0]={active.effective[0].upper,active.effective[0].upper};
        active.effective[1]={0,active.hosts[1]->shape[axis]};
        validate_halo(views[1].halo,*active.hosts[1],active.effective[1],axis);
        const auto inner_start=work.used;
        TwoHostCoverage pair{{active.hosts[1],active.hosts[2]},std::move(active.covered[1])};
        auto inner=complete_band_sources(definition,std::move(pair),views[2].halo,active.ratios[1],axis,options,work,inner_start,true);
        return CylindricalMLFullMiddleWindows{std::move(active),std::move(inner)};
    }
    if(middle.cuts>1&&!leaf.any){
        const auto axis=*middle.axis;
        validate_halo(views[2].halo,*active.hosts[2],{0,0},axis);
        TwoHostCoverage lower{{active.hosts[0],active.hosts[1]},std::move(active.covered[0])};
        auto sources=complete_band_sources(definition,std::move(lower),views[1].halo,active.ratios[0],axis,options,work,before,true);
        return CylindricalMLEmptyLeafWindows{std::move(sources),std::move(active.hosts[2])};
    }
    if(middle.cuts>1&&leaf.any&&middle.axis==leaf.axis)
        return complete_multiple_middle(std::move(active),views,*middle.axis,options,work);
    if(middle.cuts==1&&leaf.any&&!leaf.axis)
        return complete_mixed_axes(std::move(active),views,*middle.axis,options,work);
    if(middle.cuts==1&&leaf.cuts>=2&&middle.axis==leaf.axis){
        const auto axis=*middle.axis;
        const auto factor=active.ratios[0][axis];
        const Band effective{middle.envelope.lower*factor,middle.envelope.upper*factor};
        const bool high=effective.lower!=0;
        const auto knot=high?effective.lower:effective.upper;
        const bool reaches_outer=knot==(high?leaf.envelope.lower:leaf.envelope.upper);
        // A global coverage transition on the boundary of the effective
        // middle window is not an internal transition of that window.
        const auto inner_cuts=leaf.cuts-static_cast<unsigned>(reaches_outer);
        if(effective.lower<=leaf.envelope.lower&&leaf.envelope.upper<=effective.upper&&inner_cuts>=2){
            if(reaches_outer)
                return complete_coincident_bands(std::move(active),views,leaf,axis,knot,options,work,before);
            auto [plan,inner]=split_inner_windows(active,views,leaf,axis,options,work);
            const auto edge=plan.fine_high?0:inner.windows().size()-1;
            const auto& neighbor=inner.windows()[edge];
            require(!neighbor.scope.fine,"CYLINDRICAL_ML_NEED_SOURCE_DATA",
                "a separated leaf band must leave its actual middle window at the outer interface",views[1].id);
            const auto& coarse=active.hosts[0]->request;
            const auto& host=active.hosts[1]->request;
            publish_top_direct(active,options,work);
            const CylindricalMLBandTransition cut{plan.fine_high?plan.direct.upper:plan.direct.lower,
                plan.fine_high?plan.effective.lower:plan.effective.upper,plan.fine_high};
            auto outer=connect_band_windows(definition,coarse,host,*active.sources[0],neighbor.snapshot,
                cut,active.ratios[0],axis,options,work);
            return CylindricalMLSplitLeafWindows{std::move(active),std::move(inner),std::move(outer),edge};
        }
    }
    prepare_end_windows(active,views);
    bool expression_unsupported=false;
    try{
        publish_end_windows(active,options,work,&expression_unsupported);
    }catch(const Failure& error){
        // A contact on the same complete cap can use the uncut host to certify its height.
        // Keep the original end-band validation, including coverage and both halo checks.
        if(work.failure||!expression_unsupported||error.diagnostic.code!="CYLINDRICAL_ML_AXIAL_SUPPORT"||active.axis!=axial||
            middle.cuts!=1||leaf.cuts!=1||middle.axis!=axial||leaf.axis!=axial||!active.direct[1].empty())throw;
        const RZBlock covered{{0,active.hosts[0]->shape[radial]},middle.envelope};
        const auto child=refine_rz(covered,active.ratios[0]);
        if(child.z.lower!=leaf.envelope.lower||child.z.upper!=leaf.envelope.upper)throw;
        active.sources={};
        return complete_height_nested_rz(std::move(active),covered,child,options,work,error.diagnostic,HeightContact::CompleteCaps);
    }
    return active;
}

template<class View>
Result<CylindricalMLCoincidentBandProofs> prove_coincident_bands(const CheckedDefinition& definition,
    const std::array<View,3>& views,const std::array<CylindricalMLCoverageView,2>& layouts,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    try{
        NumericExecutionScope execution;
        AnalysisScope scope(work);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        const auto start=work.used;
        std::array<CylindricalMLCoverageBands,2> bands;
        auto active=describe_three(definition,views,layouts,options,work,&bands);
        const auto& middle=bands[0];
        const auto& leaf=bands[1];
        require(middle.cuts==1&&leaf.cuts>=2&&middle.axis==leaf.axis,"CYLINDRICAL_ML_COINCIDENT_BANDS",
            "coincident separated bands require one middle end band and complete sections on the same axis",views[1].id);
        const auto axis=*middle.axis;
        const auto factor=active.ratios[0][axis];
        const auto& host=*active.hosts[1];
        const Band effective{middle.envelope.lower*factor,middle.envelope.upper*factor};
        const bool high=effective.lower!=0;
        const auto knot=high?effective.lower:effective.upper;
        require(effective.lower<=leaf.envelope.lower&&leaf.envelope.upper<=effective.upper&&
            knot==(high?leaf.envelope.lower:leaf.envelope.upper)&&
            leaf.cuts+(leaf.envelope.lower==0)+(leaf.envelope.upper==host.shape[axis])>=4,
            "CYLINDRICAL_ML_COINCIDENT_BANDS","one of several finest bands must meet the actual interior end of the middle window",
            cell_address(host.cells[axis==radial?knot*(host.cells.size()/host.shape[radial]):knot].key));
        return success(complete_coincident_bands(std::move(active),views,leaf,axis,knot,options,work,start));
    }catch(const Failure& e){return failure<CylindricalMLCoincidentBandProofs>(e);}
}

class BandParentRows : private MaterialRows {
public:
    explicit BandParentRows(const MaterialTopologyLimits& limits):MaterialRows(limits),limits_(limits){}

    CylindricalMLBandParentDraft build(const CylindricalMLBandSources& sources,AnalysisWork& work){
        const auto before=work.used;
        const auto& windows=sources.windows();
        charge_record(2);
        CylindricalMLBandParentDraft draft{sources,{std::make_shared<HierarchyLevelData>(),std::make_shared<HierarchyLevelData>()},{},{},{}};
        charge_record(windows.size());charge_record(windows.size());
        draft.active.resize(windows.size());
        draft.parents.resize(windows.size());
        auto& coarse=*draft.levels[0];
        auto& fine=*draft.levels[1];
        coarse.cylindrical=coarse.cylindrical_root=sources.hosts()[0];
        fine.cylindrical=fine.cylindrical_root=sources.hosts()[1];
        set_identities(coarse,fine,sources);

        const auto& host_cells=coarse.cylindrical->cells;
        const auto& effective=sources.effective_coarse();
        std::vector<std::size_t> sparse_covered;
        for(std::size_t i=0;i<host_cells.size();++i){
            if(!effective.empty()){
                charge_node();
                const auto a=sources.axis();
                const auto k=static_cast<std::size_t>(host_cells[i].key.index[a]-coarse.cylindrical->request.first_cell[a]);
                const auto band=std::lower_bound(effective.begin(),effective.end(),k,[](Band b,std::size_t at){
                    charge_comparison();return b.upper<=at;
                });
                if(band==effective.end()||k<band->lower)continue;
                charge_record();
                sparse_covered.push_back(sources.covered()[i]);
            }
            add_cell(coarse,host_cells[i].key,sources.covered()[i]!=0);
        }
        std::shared_ptr<const CylindricalSkeleton> first_fine;
        std::size_t fine_windows=0;
        for(const auto& source:windows){
            charge_node();
            const auto& native=cylinder(source.snapshot).geometry;
            const auto material_axis=cylindrical_material_axis(*native);
            coarse.cylindrical_material_axis|=material_axis;
            if(!source.scope.fine)continue;
            fine.cylindrical_material_axis|=material_axis;
            if(fine_windows++==0)first_fine=native;
            for(const auto& entry:source.snapshot.cells())add_cell(fine,entry.cell,false);
        }
        const auto& cropped=CylindricalMLBandSourcesAccess::effective_fine(sources);
        if(cropped)fine.cylindrical=cropped;
        else if(!effective.empty())fine.cylindrical=fine.cylindrical_root;
        else if(fine_windows==1)fine.cylindrical=std::shared_ptr<const CylindricalGrid>(first_fine,&cylindrical_host_grid(*first_fine));
        const auto mapping=parent_cells(coarse,fine.cells,*fine.cylindrical_root,sources.ratio(),effective.empty()?sources.covered():sparse_covered);
        const auto fine_cell=[&](const auto& fragment){return fine.cell_rows.at(fragment.volume.scope().cell.index);};

        for(std::size_t i=0;i<windows.size();++i){
            charge_node();
            const auto& source=windows[i];
            auto& addresses=draft.active[i];
            if(source.scope.fine){
                auto& parents=draft.parents[i];
                reserve_fine_bodies(source.snapshot.fragments().size(),addresses,parents);
                fine_bodies(coarse,fine,source.snapshot,mapping,fine_cell,addresses,parents);
            }else direct_bodies(coarse,source.snapshot,addresses);
        }
        for(const auto* level:{&coarse,&fine})for(const auto& entry:level->cells){
            charge_node();
            if(entry.fragments.empty())fail("CYLINDRICAL_ML_NEED_SOURCE_DATA","active host cell has no registered material body",cell_address(entry.key));
        }
        draft.consumption=difference(work.used,before);
        return draft;
    }
private:
    const MaterialTopologyLimits& limits_;
    void add_cell(HierarchyLevelData& level,const CellKey& key,bool covered){
        if(level.cells.size()>=limits_.maximum_cells)
            fail("CYLINDRICAL_ML_BUDGET","material parent draft exceeds its actual host cell quota",cell_address(key));
        cell(level,key,covered);
    }
    void set_identities(HierarchyLevelData& coarse,HierarchyLevelData& fine,const CylindricalMLBandSources& sources){
        coarse.identity=band_level_identity(sources,limits_,"cylindrical multiple window coarse v1");
        fine.identity=band_level_identity(sources,limits_,"cylindrical multiple window fine v1");
    }
};
}

CylindricalMLStack build_cylindrical_ml_stack_with_work(const CheckedDefinition& definition,
    const std::vector<CylindricalGridView>& views,const std::vector<CylindricalMLCoverageView>& coverage,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return build_stack(definition,views,coverage,options,work);
}
CylindricalMLStack build_cylindrical_ml_stack_with_work(const CheckedDefinition& definition,
    const std::vector<CylindricalBinaryGridView>& views,const std::vector<CylindricalMLCoverageView>& coverage,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return build_stack(definition,views,coverage,options,work);
}
CylindricalMLTopParentRows build_cylindrical_ml_stack_native_with_work(const CylindricalMLStackLayer& layer,
    const MaterialTopologyLimits& limits){
    return MaterialRows::native(layer,limits);
}
CylindricalMLTopParentRows build_cylindrical_ml_stack_parent_with_work(const CheckedDefinition& definition,unsigned axis,
    const CylindricalMLStackLayer& coarse,const CylindricalMLStackLayer& fine,const HierarchyLevel& child,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    const ParentHosts hosts{definition,coarse.host,fine.host,coarse.covered,coarse.ratio,coarse.original,
        {coarse.direct,fine.effective,false,axis},coarse.effective};
    CylindricalMLTopParentRows result;
    TopParents(hosts,options).assemble(result,&child,work);
    return result;
}

bool cylindrical_ml_mixed_rz_block(const CylindricalGrid& host,const std::vector<std::size_t>& covered){
    const auto block=covered_rectangle(host,covered);
    return block&&block->r.upper-block->r.lower<host.shape[radial]&&block->z.upper-block->z.lower<host.shape[axial];
}

Result<CylindricalMLBandWindows> cylindrical_ml_band_windows_with_work(const CylindricalGrid& coarse,
    const CylindricalGrid& fine,const CylindricalMLCoverageView& layout,Band effective,unsigned axis,
    const MaterialTopologyLimits& limits,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure){const auto& d=*work.failure;fail(d.code,d.message,d.location);}
        validate_cylindrical_ml_nesting(coarse,fine,layout.refinement_ratio,limits);
        const auto covered=cylindrical_ml_coverage(coarse,fine,layout,limits);
        return success(plan_band_windows(coarse,covered,layout.refinement_ratio,effective,axis));
    }catch(const Failure& e){return failure<CylindricalMLBandWindows>(e);}
}

Result<CylindricalMLBandSources> build_cylindrical_ml_band_sources_with_work(const CheckedDefinition& definition,
    const CylindricalGridView& coarse,const CylindricalGridView& fine,const CylindricalMLCoverageView& layout,unsigned axis,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return build_band_sources(definition,coarse,fine,layout,axis,options,work);
}
Result<CylindricalMLBandSources> build_cylindrical_ml_band_sources_with_work(const CheckedDefinition& definition,
    const CylindricalBinaryGridView& coarse,const CylindricalBinaryGridView& fine,const CylindricalMLCoverageView& layout,unsigned axis,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return build_band_sources(definition,coarse,fine,layout,axis,options,work);
}

CylindricalMLTwoHosts build_cylindrical_ml_two_hosts_with_work(const CheckedDefinition& definition,
    const CylindricalGridView& coarse,const CylindricalGridView& fine,const CylindricalMLCoverageView& layout,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return build_two_hosts(definition,coarse,fine,layout,options,work);
}
CylindricalMLTwoHosts build_cylindrical_ml_two_hosts_with_work(const CheckedDefinition& definition,
    const CylindricalBinaryGridView& coarse,const CylindricalBinaryGridView& fine,const CylindricalMLCoverageView& layout,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return build_two_hosts(definition,coarse,fine,layout,options,work);
}

unsigned CylindricalMLBandSources::axis()const noexcept{return data_->axis;}
const std::array<std::shared_ptr<const CylindricalGrid>,2>& CylindricalMLBandSources::hosts()const noexcept{return data_->hosts;}
const CylindricalMLOffset& CylindricalMLBandSources::ratio()const noexcept{return data_->ratio;}
const std::vector<std::size_t>& CylindricalMLBandSources::covered()const noexcept{return data_->covered;}
const std::vector<CylindricalMLBand>& CylindricalMLBandSources::effective_coarse()const noexcept{return data_->effective_coarse;}
const std::vector<CylindricalMLBandSource>& CylindricalMLBandSources::windows()const noexcept{return data_->windows;}
const std::vector<CylindricalMLBandJoin>& CylindricalMLBandSources::joins()const noexcept{return data_->joins;}
const std::vector<CylindricalMLRZJoin>& cylindrical_rz_joins(const CylindricalMLBandSources& sources)noexcept{
    return CylindricalMLBandSourcesAccess::rz_joins(sources);
}
const CylindricalMLConnection* cylindrical_rz_witness(const CylindricalMLBandSources& sources,std::size_t row)noexcept{
    return CylindricalMLBandSourcesAccess::rz_witness(sources,row);
}
const AnalysisConsumption& CylindricalMLBandSources::consumption()const noexcept{return data_->consumption;}
std::optional<unsigned> CylindricalMLBandSources::host_side(unsigned ml)const noexcept{
    for(unsigned side=0;side<data_->hosts.size();++side)if(data_->hosts[side]->request.layer.ml==ml)return side;
    return {};
}
std::optional<std::size_t> CylindricalMLBandSources::fragment_window(const ImplicitFragmentId& id)const noexcept{
    if(!id.valid())return {};
    for(std::size_t i=0;i<data_->windows.size();++i){
        const auto& snapshot=data_->windows[i].snapshot;
        if(snapshot.identity_key()!=*id.namespace_key())continue;
        const auto& fragments=snapshot.fragments();
        if(id.ordinal()<fragments.size()&&fragments[id.ordinal()].id==id)return i;
        return {};
    }
    return {};
}
Result<HierarchyFragmentAddress> CylindricalMLBandParentDraft::active_fragment(const ImplicitFragmentId& id)const{
    if(const auto window=sources.fragment_window(id))return success(active.at(*window).at(id.ordinal()));
    return {std::nullopt,{{"CYLINDRICAL_ML_FRAGMENT","fragment ID does not belong to an actual active original window",
        id.valid()?*id.namespace_key():sources.hosts()[0]->request.id}}};
}
Result<CylindricalMLBandParentDraft> build_cylindrical_ml_band_parents_with_work(
    const CylindricalMLBandSources& sources,const MaterialTopologyLimits& limits,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure){const auto& d=*work.failure;fail(d.code,d.message,d.location);}
        return success(BandParentRows(limits).build(sources,work));
    }catch(const Failure& e){return failure<CylindricalMLBandParentDraft>(e);}
}

Result<CylindricalMLActiveWindows> build_cylindrical_ml_active_windows_with_work(const CheckedDefinition& d,
    const std::array<CylindricalGridView,3>& views,const std::array<CylindricalMLCoverageView,2>& layouts,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return build_active_windows(d,views,layouts,options,work);
}
Result<CylindricalMLActiveWindows> build_cylindrical_ml_active_windows_with_work(const CheckedDefinition& d,
    const std::array<CylindricalBinaryGridView,3>& views,const std::array<CylindricalMLCoverageView,2>& layouts,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return build_active_windows(d,views,layouts,options,work);
}
CylindricalMLThreeHosts build_cylindrical_ml_three_hosts_with_work(const CheckedDefinition& definition,
    const std::array<CylindricalGridView,3>& views,const std::array<CylindricalMLCoverageView,2>& layouts,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return build_three_hosts(definition,views,layouts,options,work);
}
CylindricalMLThreeHosts build_cylindrical_ml_three_hosts_with_work(const CheckedDefinition& definition,
    const std::array<CylindricalBinaryGridView,3>& views,const std::array<CylindricalMLCoverageView,2>& layouts,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return build_three_hosts(definition,views,layouts,options,work);
}
Result<CylindricalMLCoincidentBandProofs> prove_cylindrical_ml_coincident_bands_with_work(const CheckedDefinition& definition,
    const std::array<CylindricalGridView,3>& views,const std::array<CylindricalMLCoverageView,2>& layouts,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return prove_coincident_bands(definition,views,layouts,options,work);
}
Result<CylindricalMLCoincidentBandProofs> prove_cylindrical_ml_coincident_bands_with_work(const CheckedDefinition& definition,
    const std::array<CylindricalBinaryGridView,3>& views,const std::array<CylindricalMLCoverageView,2>& layouts,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    return prove_coincident_bands(definition,views,layouts,options,work);
}
CylindricalMLTopParentRows build_cylindrical_ml_top_parents_with_work(const CylindricalMLActiveWindows& active,
    const HierarchyLevel& middle,const MaterialTopologyOptions& options,AnalysisWork& work,const std::vector<ImplicitTopologySnapshot>* direct){
    CylindricalMLTopParentRows out;
    TopParents(active,options).assemble(out,&middle,work,direct,direct?&out.direct_windows:nullptr);
    return out;
}
Result<CylindricalMLParentChain> build_cylindrical_ml_parent_chain_with_work(CylindricalMLActiveWindows active,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    try{
        NumericExecutionScope execution;
        AnalysisScope scope(work);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        validate_active_sources(active,options);
        std::array<std::shared_ptr<HierarchyLevelData>,2> drafts;
        auto middle=middle_layers(active,options,work,drafts);
        CylindricalMLParentChain out{std::move(active),std::move(middle),{},std::move(drafts),{},{}};
        TopParents(out.active,options).assemble(out,out.middle?&out.middle->coarse():nullptr,work);
        return success(std::move(out));
    }catch(const Failure& e){return failure<CylindricalMLParentChain>(e);}
}
Result<std::optional<CylindricalMLOuterJoin>> build_cylindrical_ml_outer_join_with_work(const CylindricalMLParentChain& chain,
    const MaterialTopologyOptions& options,AnalysisWork& work){
    using Output=std::optional<CylindricalMLOuterJoin>;
    try{
        NumericExecutionScope execution;
        AnalysisScope scope(work);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        const auto& plan=chain.active;
        validate_active_sources(plan,options);
        if(!plan.sources[0]||!chain.middle)return success(Output{});
        const auto& coarse=*plan.sources[0];
        const auto& mid=plan.effective[1];
        const auto axis=plan.axis;
        const bool high=mid.lower!=0;
        const auto end=[&](Band band){return high?band.lower:band.upper;};
        const auto& leaf=plan.effective[2];
        const bool coincident=!leaf.empty()&&end(mid)*plan.ratios[1][axis]==end(leaf);
        const std::size_t donor=coincident?2:1;
        const auto& request=plan.hosts[donor]->request;
        const auto cut=end(plan.direct[donor]);
        require(plan.sources[donor]&&cut>0&&cut<plan.hosts[donor]->shape[axis],"CYLINDRICAL_ML_NEED_SOURCE_DATA",
            "the finer active side lacks its actual finite window at the outer join",request.id);
        const auto& fine=*plan.sources[donor];
        const std::string_view identity=coincident?chain.middle->coarse().identity_key():std::string_view{};
        return success(Output{connect_outer_band(plan,coarse,fine,{cut,high,axis},coincident,identity,options,work)});
    }catch(const Failure& e){return failure<Output>(e);}
}
}

namespace algoplasma::geometry::implicit {
const HierarchyLevel& CylindricalMLMaterialTopology::coarse()const noexcept{return data_->coarse;}
const HierarchyLevel& CylindricalMLMaterialTopology::fine()const noexcept{return data_->fine;}
const CylindricalMLConnection* CylindricalMLMaterialTopology::connection()const noexcept{
    return data_->connection?&*data_->connection:nullptr;
}
const AnalysisConsumption& CylindricalMLMaterialTopology::consumption()const noexcept{return data_->used;}
Result<HierarchyFragmentAddress> CylindricalMLMaterialTopology::active_fragment(const ImplicitFragmentId& id)const{
    for(const auto& source:data_->active)
        if(source&&source->snapshot.fragment(id))return detail::success(source->bodies[id.ordinal()]);
    return {std::nullopt,{{"CYLINDRICAL_ML_FRAGMENT","fragment ID has no active body in this layout","cylindrical ML axial layout"}}};
}
Result<CylindricalMLMaterialTopology> build_ml_material_topology(const CheckedDefinition& d,const CylindricalGridView& coarse,
    const CylindricalGridView& fine,const CylindricalMLCoverageView& layout,const MaterialTopologyOptions& options){
    return detail::build(d,coarse,fine,layout,options);
}
Result<CylindricalMLMaterialTopology> build_ml_material_topology(const CheckedDefinition& d,const CylindricalBinaryGridView& coarse,
    const CylindricalBinaryGridView& fine,const CylindricalMLCoverageView& layout,const MaterialTopologyOptions& options){
    return detail::build(d,coarse,fine,layout,options);
}
}

// 2026-12-03 11:40 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-03 12:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:43 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:26 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 14:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 15:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:28 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:31 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:39 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 22:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:08 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:24 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:04 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:10 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:36 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 14:49 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 16:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 14:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 17:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)
