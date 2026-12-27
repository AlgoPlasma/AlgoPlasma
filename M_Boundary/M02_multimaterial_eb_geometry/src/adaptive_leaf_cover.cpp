// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_leaf_cover.hpp"
#include "implicit_equivalence.hpp"
#include "local_cell_analysis_detail.hpp"
#include "implicit_logic_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveLeafCoverData {
    CheckedDefinition definition;
    AdaptiveLeafCoverRequest request;
    ExactGridDescriptor physical;
    std::string local_grid;
    std::vector<AdaptiveLeafNode> nodes;
    std::vector<AdaptiveLeaf> leaves;
    AdaptiveLeafCoverStatistics statistics;
    bool complete=false;

    AdaptiveLeafCoverData(const CheckedDefinition& def,const AdaptiveLeafCoverRequest& req,ExactGridDescriptor grid)
        :definition(def),request(req),physical(std::move(grid)),
         local_grid(local_cell_internal::private_grid_name(physical,req.root,req.faces.geometry_version,"adaptive-cell-cover-v1")){
        if(local_grid==req.root.grid)local_grid+="/split";
    }
};

struct AdaptiveLeafCoverAccess {
    static AdaptiveLeafCoverRef make(std::shared_ptr<const AdaptiveLeafCoverData> data){return AdaptiveLeafCoverRef(std::move(data));}
};

const CheckedDefinition& AdaptiveLeafCoverRef::definition()const noexcept{return data_->definition;}
const AdaptiveLeafCoverRequest& AdaptiveLeafCoverRef::request()const noexcept{return data_->request;}
const ExactGridDescriptor& AdaptiveLeafCoverRef::physical_grid()const noexcept{return data_->physical;}
const std::vector<AdaptiveLeafNode>& AdaptiveLeafCoverRef::nodes()const noexcept{return data_->nodes;}
const std::vector<AdaptiveLeaf>& AdaptiveLeafCoverRef::leaves()const noexcept{return data_->leaves;}
const AdaptiveLeafCoverStatistics& AdaptiveLeafCoverRef::statistics()const noexcept{return data_->statistics;}
bool AdaptiveLeafCoverRef::complete()const noexcept{return data_->complete;}

namespace {
using Stage=AdaptiveLeafCoverStage;
using CoverData=AdaptiveLeafCoverData;
using local_cell_internal::account_text;
using local_cell_internal::ObservedFailure;
constexpr std::size_t octants=8;

void require(bool condition,const char* code,const char* message){
    if(!condition)fail(code,message,"adaptive leaf cover");
}

[[noreturn]] void stop(const std::vector<Diagnostic>& diagnostics,const char* code){
    if(diagnostics.empty())fail(code,"required original result remains incomplete","adaptive leaf cover");
    throw ObservedFailure{diagnostics};
}

bool prefix(const std::vector<std::size_t>& p,const std::vector<std::size_t>& path){
    charge_node();
    return p.size()<=path.size()&&std::equal(p.begin(),p.end(),path.begin(),[](auto a,auto b){charge_node();return a==b;});
}

std::vector<const AdaptiveLeafInput*> order_inputs(const AdaptiveLeafCoverRequest& request,const std::vector<AdaptiveLeafInput>& input){
    require(!input.empty(),"ADAPTIVE_LEAF_COVERAGE","an explicitly supplied cover needs real leaves");
    require(input.size()<=request.maximum_leaves,"ADAPTIVE_LEAF_BUDGET","given cover exceeds the leaf capacity");
    charge_record(input.size());
    std::vector<const AdaptiveLeafInput*> sorted;sorted.reserve(input.size());
    for(const auto& leaf:input){
        charge_node();
        require(leaf.root==request.root,"ADAPTIVE_LEAF_ROOT","given leaf must name the exact original root");
        require(leaf.path.size()<=request.maximum_depth,"ADAPTIVE_LEAF_DEPTH","given leaf exceeds the allowed root-relative depth");
        for(auto octant:leaf.path){
            charge_node();require(octant<octants,"ADAPTIVE_LEAF_PATH","every path entry must be one of the eight octants");
        }
        sorted.push_back(&leaf);
    }
    std::sort(sorted.begin(),sorted.end(),[](auto a,auto b){
        charge_node();
        return std::lexicographical_compare(a->path.begin(),a->path.end(),b->path.begin(),b->path.end(),[](auto x,auto y){charge_node();return x<y;});
    });
    for(std::size_t i=1;i<sorted.size();++i)if(prefix(sorted[i-1]->path,sorted[i]->path)){
        const auto duplicate=sorted[i-1]->path.size()==sorted[i]->path.size();
        fail(duplicate?"ADAPTIVE_LEAF_DUPLICATE":"ADAPTIVE_LEAF_OVERLAP",
             duplicate?"a real leaf address may occur only once":"a leaf cannot overlap a declared descendant","adaptive leaf cover");
    }
    return sorted;
}

LocalCellAnalysisAddress failure_address(const AdaptiveLeafCoverRequest& request,const CoverData* data,std::optional<std::size_t> node){
    if(data&&node)return data->nodes[*node].attempt;
    LocalCellAnalysisAddress address;
    address.root.layer=request.root.layer;address.root.index=request.root.index;
    if(request.root.grid.size()<=256)address.root.grid=request.root.grid;
    if(request.root.version.size()<=256)address.root.version=request.root.version;
    for(std::size_t axis=0;axis<3;++axis){
        const auto& edges=request.faces.grid.edges[axis];
        if(edges.empty())continue;
        if(edges.front().size()<=Limits::numeric_bytes)address.lower[axis]=edges.front();
        if(edges.back().size()<=Limits::numeric_bytes)address.upper[axis]=edges.back();
    }
    return address;
}

void account_address(const LocalCellAnalysisAddress& address){
    charge_record(address.path.size());
    account_text(address.root.grid);account_text(address.root.version);
    for(std::size_t axis=0;axis<3;++axis){account_text(address.lower[axis]);account_text(address.upper[axis]);}
}

void verify_binding(const CoverData& data,const LocalCellAnalysisAttempt& attempt,const CellPartition& part){
    const auto& owner=CellAccess::get(part).context;
    require(&SupportAccess::definition(field_owner(owner->definition))==&SupportAccess::definition(field_owner(data.definition))&&part.request().source==data.request.faces.source,
        "ADAPTIVE_LEAF_OWNER","leaf partition must come from this original checked definition instance and source");
    for(std::size_t axis=0;axis<3;++axis){
        charge_node();
        require(same_coordinate(part.request().lower[axis],attempt.lower[axis])&&same_coordinate(part.request().upper[axis],attempt.upper[axis]),
            "ADAPTIVE_LEAF_BOX","owning partition does not cover this exact octant box");
    }
}

void verify_partition(const CoverData& data,const LocalCellAnalysisAttempt& attempt,const CellPartition& part){
    const auto& owner=CellAccess::get(part).context;
    require(part.completeness()==LineCompleteness::Complete,"ADAPTIVE_LEAF_PARTIAL","complete original leaf partition required");
    verify_binding(data,attempt,part);
    require(part.regions().size()==owner->regions.size()&&!part.regions().empty()&&part.root_surfaces().size()==owner->surfaces.size(),
        "ADAPTIVE_LEAF_SUPPORT","original region and root support counts must agree with their owner");
    for(std::size_t i=0;i<part.regions().size();++i){
        charge_node();const auto& r=part.regions()[i];
        require(r.id==i&&r.support.id()==i&&r.sign==owner->regions[i].sign&&r.sign==r.support.sign()&&
                r.projection_component==owner->regions[i].component&&CellAccess::owned(r.support)==owner,
            "ADAPTIVE_LEAF_SUPPORT","actual region support and identity must come from the original local partition");
    }
    for(std::size_t i=0;i<part.root_surfaces().size();++i){
        charge_node();const auto& r=part.root_surfaces()[i];const auto& orig=owner->surfaces[i];
        require(r.id==i&&r.support.id()==i&&r.negative_region==orig.negative&&r.positive_region==orig.positive&&
                r.projection_component==orig.component&&CellAccess::owned(r.support)==owner,
            "ADAPTIVE_LEAF_SUPPORT","actual root support must retain its owner and both original regions");
    }
}

const MaterialId& material_for(const CoverData& data,Sign sign,std::array<std::optional<MaterialId>,2>& materials,AnalysisWork& work){
    require(sign==Sign::Negative||sign==Sign::Positive,"ADAPTIVE_LEAF_SIGN","each accepted region needs a strict original source sign");
    const auto index=sign==Sign::Positive?1u:0u;
    auto& stored=materials[index];
    if(!stored){
        auto result=interpret_with_work(data.definition,{{data.request.faces.source,sign,Domain::Valid,{}}},work);
        if(!result)stop(result.diagnostics,"TOPOLOGY_MATERIAL_EVIDENCE");
        if(!result.value->complete||result.value->query.state!=MaterialState::Interior||!result.value->query.material)
            stop(result.value->query.diagnostics,"TOPOLOGY_MATERIAL_EVIDENCE");
        account_text(result.value->query.material->value);
        stored=std::move(result.value->query.material);
    }
    require(!materials[1-index]||*materials[1-index]!=*stored,"TOPOLOGY_SAME_MATERIAL_UNSUPPORTED","opposite actual source sides require distinct materials");
    return *stored;
}

void accept_leaf(CoverData& data,std::size_t index,std::array<std::optional<MaterialId>,2>& materials,AnalysisWork& work){
    require(data.leaves.size()<data.request.maximum_leaves,"ADAPTIVE_LEAF_BUDGET","accepted leaf count exceeds capacity");
    auto& node=data.nodes[index];
    const auto& part=*node.attempt.partition;
    charge_record(part.regions().size()+2);account_text(data.local_grid);
    charge_record(node.attempt.path.size());charge_record(6);
    std::string path="leaf/";
    for(auto octant:node.attempt.path){charge_node();path+=static_cast<char>('0'+octant);}
    CellKey donor{data.local_grid,std::move(path),data.request.root.layer,data.request.root.index};
    AdaptiveLeaf leaf{index,{data.leaves.size(),std::move(donor),part},{}};
    leaf.materials.reserve(part.regions().size());
    for(const auto& region:part.regions()){
        const auto& material=material_for(data,region.sign,materials,work);
        account_text(material.value);leaf.materials.push_back(material);
    }
    data.leaves.push_back(std::move(leaf));
    node.leaf=data.leaves.size()-1;
    add_consumption(data.statistics.leaf_history,part.consumption());
}

void subdivide(CoverData& data,std::size_t index,std::size_t& terminal_count,std::vector<std::size_t>& pending,AnalysisWork& work){
    const auto& parent=data.nodes[index].attempt;
    require(parent.depth<data.request.maximum_depth,"ADAPTIVE_LEAF_DEPTH","cannot subdivide beyond the configured depth");
    require(data.request.maximum_nodes-data.nodes.size()>=octants,"ADAPTIVE_NODE_BUDGET","eight new decoded nodes exceed the tree capacity");
    require(data.request.maximum_leaves-terminal_count>=octants-1,"ADAPTIVE_LEAF_BUDGET","subdivision would exceed the minimum number of terminal leaves");
    charge_record(octants*2);
    geometry_internal::Ledger ledger(work);
    std::array<std::string,3> middle;
    for(std::size_t axis=0;axis<3;++axis){
        const auto lo=geometry_internal::decimal_number(parent.lower[axis],ledger.w);
        const auto hi=geometry_internal::decimal_number(parent.upper[axis],ledger.w);
        middle[axis]=local_cell_internal::midpoint(lo,hi,ledger.w);
    }
    std::array<AdaptiveLeafNode,octants> children;
    for(std::size_t octant=0;octant<octants;++octant){
        charge_node();account_address(parent);charge_record();
        auto& child=children[octant].attempt;
        static_cast<LocalCellAnalysisAddress&>(child)=parent;
        child.path.push_back(octant);++child.depth;
        for(std::size_t axis=0;axis<3;++axis){
            account_text(middle[axis]);
            if(octant&(4u>>axis))child.lower[axis]=middle[axis];
            else child.upper[axis]=middle[axis];
        }
    }
    const auto first_child=data.nodes.size();
    for(auto& item:children)data.nodes.push_back(std::move(item));
    data.nodes[index].first_child=first_child;
    for(std::size_t i=octants;i>0;--i)pending.push_back(first_child+i-1);
    terminal_count+=octants-1;
    ++data.statistics.subdivisions;
}

AdaptiveLeafCoverOutcome construct(const CheckedDefinition& definition,const AdaptiveLeafCoverRequest& request,
                                   const std::vector<AdaptiveLeafInput>* supplied,AnalysisWork& work,
                                   const FaceAssemblyCell* paid_root=nullptr,SingleSourceMaterialQuota* quota=nullptr){
    const auto before=work.used;
    AdaptiveLeafCoverOutcome out;
    std::shared_ptr<CoverData> data;
    std::optional<std::size_t> current;
    Stage stage=Stage::Validation;
    auto record_failure=[&](std::vector<Diagnostic> diagnostics){
        const auto first=subblock_diagnostic(work,diagnostics.front());
        if(first.code!=diagnostics.front().code||first.location!=diagnostics.front().location||first.message!=diagnostics.front().message)
            diagnostics.insert(diagnostics.begin(),first);
        out.failure=AdaptiveLeafCoverFailure{failure_address(request,data.get(),current),stage,std::move(diagnostics)};
        if(data)out.partial=AdaptiveLeafCoverAccess::make(data);
    };
    try{
        AnalysisScope scope(work);check_leaf_source_work(work);
        require(request.maximum_nodes>0,"ADAPTIVE_NODE_BUDGET","one actual root needs a tree record");
        require(request.maximum_leaves>0,"ADAPTIVE_LEAF_BUDGET","one actual root needs the capacity for a terminal leaf");
        // The public retry owns a paid original root. Its leaves establish materials from strict original rules.
        auto physical=local_cell_internal::validate_physical_root(definition,request.faces,request.root,work,!paid_root);
        local_cell_internal::account_grid(request.faces.grid);
        account_text(request.faces.geometry_version);account_text(request.root.grid);account_text(request.root.version);
        charge_record(72);
        data=std::make_shared<CoverData>(definition,request,std::move(physical));
        stage=Stage::Coverage;
        auto given=supplied?order_inputs(request,*supplied):std::vector<const AdaptiveLeafInput*>{};
        charge_record(2);account_text(request.root.grid);account_text(request.root.version);
        for(const auto& axis:request.faces.grid.edges)for(const auto& token:axis)account_text(token);
        auto root=failure_address(request,nullptr,{});
        data->nodes.emplace_back();
        static_cast<LocalCellAnalysisAddress&>(data->nodes[0].attempt)=std::move(root);
        std::vector<std::size_t> pending{0};
        std::size_t terminal_count=1,next_input=0;
        std::array<std::optional<MaterialId>,2> materials;
        while(!pending.empty()){
            current=pending.back();stage=supplied?Stage::Coverage:Stage::Analysis;
            check_leaf_source_work(work);charge_node();pending.pop_back();
            auto& attempt=data->nodes[*current].attempt;
            if(supplied){
                require(next_input<given.size()&&prefix(attempt.path,given[next_input]->path),
                    "ADAPTIVE_LEAF_COVERAGE","a real octant branch of the original root is missing");
                if(given[next_input]->path.size()==attempt.path.size()){
                    const auto& candidate=given[next_input]->partition;
                    verify_partition(*data,attempt,candidate);
                    charge_record();attempt.partition=candidate;++next_input;
                }
            }else{
                if(*current==0&&paid_root){
                    const auto& original=paid_root->partition;
                    verify_binding(*data,attempt,original);
                    require(paid_root->id==0&&paid_root->key==request.root&&
                            original.request().preferred_axis==request.faces.preferred_cell_axis&&
                            (original.completeness()==LineCompleteness::Complete||
                             (original.completeness()==LineCompleteness::Partial&&original.diagnostics().size()==1&&
                              original.diagnostics().front().code=="CELL_MONOTONICITY")),
                        "ADAPTIVE_ROOT_EVIDENCE","reuse requires the actual original physical root, complete or with its sole monotonicity stop");
                    charge_record();attempt.partition=original;
                }else local_cell_internal::analyze(definition,request.faces,attempt,work,&data->statistics.partition_calls,quota);
                if(attempt.partition->completeness()!=LineCompleteness::Complete){
                    const auto& reasons=attempt.partition->diagnostics();
                    if(attempt.depth==request.maximum_depth||reasons.size()!=1||reasons.front().code!="CELL_MONOTONICITY")
                        stop(reasons,"ADAPTIVE_LEAF_UNRESOLVED");
                }
            }
            if(attempt.partition&&(supplied||attempt.partition->completeness()==LineCompleteness::Complete)){
                stage=Stage::Coverage;
                if(!supplied)verify_partition(*data,attempt,*attempt.partition);
                stage=Stage::Material;accept_leaf(*data,*current,materials,work);
                if(supplied)++data->statistics.imported_leaves;
            }else{
                stage=Stage::Subdivision;subdivide(*data,*current,terminal_count,pending,work);
            }
        }
        stage=Stage::Coverage;current.reset();
        require(data->leaves.size()==terminal_count&&(!supplied||next_input==given.size()),
            "ADAPTIVE_LEAF_COVERAGE","accepted leaves must cover each actual complete root branch once");
        check_leaf_source_work(work);
        data->complete=true;
        out.cover=AdaptiveLeafCoverAccess::make(data);
    }catch(ObservedFailure& failure){record_failure(std::move(failure.diagnostics));}
    catch(const support_internal::InputError& failure){record_failure({failure.diagnostic});}
    catch(const Failure& failure){record_failure({failure.diagnostic});}
    out.consumption=difference(work.used,before);
    return out;
}
}

Result<AdaptiveLeafCoverOutcome> build_adaptive_leaf_cover_with_work(
    const CheckedDefinition& definition,const AdaptiveLeafCoverRequest& request,AnalysisWork& work,
    const FaceAssemblyCell* paid_root,SingleSourceMaterialQuota* quota){
    return success(construct(definition,request,nullptr,work,paid_root,quota));
}

Result<AdaptiveLeafCoverOutcome> make_adaptive_leaf_cover_with_work(
    const CheckedDefinition& definition,const AdaptiveLeafCoverRequest& request,const std::vector<AdaptiveLeafInput>& leaves,AnalysisWork& work){
    return success(construct(definition,request,&leaves,work));
}
}

// 2026-12-26 19:05 +0800 | Kunpeng Zhong | edit (Codex-assisted)
