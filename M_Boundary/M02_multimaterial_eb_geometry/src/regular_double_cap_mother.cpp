// SPDX-License-Identifier: GPL-3.0-only
#include "regular_double_cap_mother.hpp"
#include "adaptive_mother_skeleton.hpp"
#include "local_cell_analysis_detail.hpp"
#include "mother_topology_detail.hpp"
#include "single_source_material_quota.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {
using Point=std::array<std::string,3>;
using BoxAddress=std::array<Point,2>;

std::string box_address(const BoxAddress& box){
    std::string text="original refinement box";
    for(int a=0;a<3;++a)text+=" ["+box[0][a]+","+box[1][a]+"]";
    return text;
}

bool strict(const Bounds& d){return d.lower>0||d.upper<0;}
bool oriented(const Bounds& d){return d.lower>=0||d.upper<=0;}
bool lateral_fiber(const std::array<Bounds,3>& d,int axis){
    return strict(d[axis])&&oriented(d[(axis+1)%3])&&oriented(d[(axis+2)%3]);
}

bool split_capability(const CellPartition& cell){
    const auto& issues=cell.diagnostics();
    if(issues.size()<2||issues.front().code!="CELL_PROJECTION_UNSUPPORTED")return false;
    return std::all_of(issues.begin()+1,issues.end(),[](const auto& cause){
        return cause.code=="PLANAR_NONMONOTONE_UNSUPPORTED"||cause.code=="PLANAR_PROJECTION_PARTIAL"||
            cause.code=="PLANAR_BOUNDARY_PARTIAL"||cause.code=="REGULAR_CELL_ONE_STRICT_CAP"||
            cause.code=="REGULAR_CELL_CAP_CUT"||cause.code=="REGULAR_CELL_CAP_INCIDENCE"||
            cause.code=="REGULAR_CELL_CAP_RIM";
    });
}

template<class T>T take(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){
        const auto& e=result.diagnostics.front();fail(e.code,e.message,e.location);
    }
    return std::move(*result.value);
}

bool both_caps_cut(const CellContext& root,int axis,AnalysisWork& work){
    const auto& d=*root.range->derivative;
    Point low=root.request.lower,high=root.request.upper;
    for(int a=0;a<3;++a)if(a!=axis&&d[a].upper<=0)std::swap(low[a],high[a]);
    for(const auto* cap:{&root.request.lower,&root.request.upper}){
        low[axis]=high[axis]=(*cap)[axis];
        if(cell_sign(root,low,work)!=Sign::Negative||cell_sign(root,high,work)!=Sign::Positive)return false;
    }
    return true;
}

struct BoxLess{
    bool operator()(const BoxAddress& a,const BoxAddress& b)const{charge_comparison();return a<b;}
};

// Changing an interval produces two actual narrower closed cells. Accepted
// cells survive a later grid cut precisely when their entire closed box survives.
class TensorCover {
public:
    TensorCover(const CheckedDefinition& definition,const CellContext& root,int axis,std::size_t depth,
        AnalysisWork& work,SingleSourceMaterialQuota* quota)
        :definition_(definition),root_(root),maximum_depth_(depth),work_(work),quota_(quota){
        for(int a=0,t=0;a<3;++a)if(a!=axis)tangents_[t++]=a;
        current_={root.request.lower,root.request.upper};
    }

    std::vector<FaceAssemblyCell> complete(FaceAssemblyRequest& request){
        // Reserve the bounded diagnostic box before visiting any child. It
        // must still name the current cell when a subsequent charge fails.
        mother_record(work_,6*(Limits::numeric_bytes+1));
        for(auto a:tangents_)depths_[a].push_back(0);
        std::array<std::size_t,3> index{};
        split(request,index);
        for(;;){
            const auto& edges=request.grid.edges;
            const std::array<std::size_t,3> shape{edges[0].size()-1,edges[1].size()-1,edges[2].size()-1};
            const auto count=shape[tangents_[0]]*shape[tangents_[1]];
            mother_record(work_,count);
            std::vector<FaceAssemblyCell> cells;cells.reserve(count);
            for(std::size_t id=0;id<count;++id){
                index={id/(shape[1]*shape[2]),(id/shape[2])%shape[1],id%shape[2]};
                for(int a=0;a<3;++a){
                    current_[0][a]=edges[a][index[a]];current_[1][a]=edges[a][index[a]+1];
                }
                charge_node();
                auto found=paid_.find(current_);
                if(found==paid_.end()){
                    for(const auto& point:current_)for(const auto& token:point)mother_string(work_,token);
                    mother_record(work_,4);
                    auto child=root_.request;child.lower=current_[0];child.upper=current_[1];
                    auto partition=take(cell_with_work(definition_,std::move(child),work_,quota_));
                    if(partition.completeness()!=LineCompleteness::Complete){
                        issues=partition.diagnostics();
                        if(work_.failure||!split_capability(partition))return {};
                        split(request,index);break;
                    }
                    for(const auto& point:current_)for(const auto& token:point)mother_string(work_,token);
                    mother_record(work_,4);found=paid_.emplace(current_,std::move(partition)).first;
                }else record_cache_hit(work_);
                mother_string(work_,request.grid.id);mother_string(work_,request.grid.version);
                cells.push_back({id,{request.grid.id,request.grid.version,request.grid.layer,
                    {static_cast<std::int64_t>(index[0]),static_cast<std::int64_t>(index[1]),static_cast<std::int64_t>(index[2])}},found->second});
            }
            if(cells.size()==count){issues.clear();return cells;}
        }
    }

    std::string address()const{return box_address(current_);}
    std::vector<Diagnostic> issues;

private:
    const CheckedDefinition& definition_;
    const CellContext& root_;
    std::size_t maximum_depth_;
    AnalysisWork& work_;
    SingleSourceMaterialQuota* quota_;
    std::array<int,2> tangents_;
    std::array<std::vector<std::size_t>,3> depths_;
    BoxAddress current_;
    std::map<BoxAddress,CellPartition,BoxLess> paid_;

    void split(FaceAssemblyRequest& request,const std::array<std::size_t,3>& index){
        auto& edges=request.grid.edges;
        std::array<bool,2> cut{};
        std::array<std::size_t,2> size{};
        for(std::size_t t=0;t<2;++t){
            const auto a=tangents_[t];
            const auto& derivative=(*root_.range->derivative)[a];
            cut[t]=(derivative.lower!=0||derivative.upper!=0)&&depths_[a][index[a]]<maximum_depth_;
            size[t]=mother_sum(edges[a].size()-1,cut[t]);
        }
        if(!cut[0]&&!cut[1])fail("REGULAR_DOUBLE_CAP_DEPTH","original closed child remains incomplete at the local refinement depth","local double cap");
        if(size[0]>request.maximum_cells/size[1])fail("REGULAR_DOUBLE_CAP_CELL_BUDGET","local tensor cell capacity exhausted before placing another split","local double cap");
        const auto minimum_records=mother_sum(size[0]*size[1],2*(cut[0]+cut[1]));
        if(minimum_records>remaining_resource(work_,AnalysisResource::Records))charge_record(minimum_records);
        geometry_internal::Ledger ledger(work_);ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
        for(std::size_t t=0;t<2;++t)if(cut[t]){
            const auto a=tangents_[t];const auto i=index[a];
            const auto lo=geometry_internal::decimal_number(edges[a][i],ledger.w);
            const auto hi=geometry_internal::decimal_number(edges[a][i+1],ledger.w);
            auto middle=local_cell_internal::midpoint(lo,hi,ledger.w);
            mother_record(work_,2);mother_string(work_,middle);
            edges[a].insert(edges[a].begin()+i+1,std::move(middle));
            const auto depth=++depths_[a][i];depths_[a].insert(depths_[a].begin()+i+1,depth);
        }
    }
};

ImplicitTopologyRequest donor_request(const ImplicitTopologyRequest& policy,const ExactGridDescriptor& grid,
    const CellKey& root,AnalysisWork& work){
    local_cell_internal::account_grid(policy.boundary.preparation.faces.grid);mother_record(work,48);
    auto r=policy;
    r.version="finite double-cap analysis";r.maximum_local_depth=0;
    const auto records=work.budget.maximum_records;
    auto& b=r.boundary.preparation;
    auto& f=b.faces;
    f.grid.id=local_cell_internal::private_grid_name(grid,root,f.geometry_version,"regular-double-cap");
    f.grid.first_cell={};f.roi.reset();f.worker_count=1;
    f.maximum_cells=std::min<std::size_t>(65536,records);
    f.maximum_faces=f.maximum_patches=records;
    b.maximum_edges=b.maximum_analyses=b.maximum_faces=records;
    // The donor keeps its actual original atom, point, event and native walk
    // inventories as provenance. Their original preparation limits still apply.
    auto& c=r.boundary;
    c.maximum_vertices=c.maximum_curves=c.maximum_charts=c.maximum_restrictions=c.maximum_uses=
        c.maximum_point_uses=c.maximum_candidates=c.maximum_proofs=records;
    r.maximum_fragments=r.maximum_faces=r.maximum_features=r.maximum_incidences=r.maximum_relations=
        r.maximum_identity_characters=r.maximum_signature_characters=records;
    return r;
}

void original_report(ImplicitTopologyOutcome& out,const FaceExecutionReport& original,AnalysisWork& work,
    const AnalysisConsumption& before){
    auto report=std::make_shared<FaceExecutionData>();
    report->cells=original.cell_stage();report->faces=original.face_stage();report->failures=original.failures();
    report->total=difference(work.used,before);
    report->serial=difference(difference(report->total,report->cells.consumption),report->faces.consumption);
    out.execution_report=FacesAccess::report(std::move(report));
    out.consumption=out.execution_report->consumption();
}

}

void reserve_tensor_execution_report(const FaceExecutionReport& original,AnalysisWork& work){
    const auto diagnostics=[&](const auto& list){
        mother_record(work,list.size());
        for(const auto& d:list){mother_string(work,d.code);mother_string(work,d.location);mother_string(work,d.message);}
    };
    mother_record(work,9);
    for(const auto* stage:{&original.cell_stage(),&original.face_stage()})
        mother_record(work,mother_sum(stage->worker_tasks.size(),stage->states.size()));
    for(const auto& failure:original.failures()){
        mother_record(work,8);mother_string(work,failure.stage);diagnostics(failure.diagnostics);
        if(failure.cell){mother_string(work,failure.cell->grid);mother_string(work,failure.cell->version);}
        for(const auto& attempt:failure.cell_attempts){mother_record(work,4);diagnostics(attempt.diagnostics);}
    }
}

namespace {
std::string donor_address(const CartesianGrid3& grid,const CellKey& key){
    BoxAddress box;
    for(int a=0;a<3;++a){
        const auto i=static_cast<std::size_t>(key.index[a]-grid.first_cell[a]);
        box[0][a]=grid.edges[a].at(i);box[1][a]=grid.edges[a].at(i+1);
    }
    return box_address(box);
}
std::string donor_address(const CartesianGrid3& grid,const GridFaceKey& key){
    const auto fixed=static_cast<std::size_t>(key.fixed_index-grid.first_cell[key.axis]);
    std::string address="original donor finite face axis "+std::to_string(key.axis)+"="+grid.edges[key.axis].at(fixed);
    for(int a=0,t=0;a<3;++a)if(a!=key.axis){
        const auto i=static_cast<std::size_t>(key.tangent_index[t++]-grid.first_cell[a]);
        address+=" ["+grid.edges[a].at(i)+","+grid.edges[a].at(i+1)+"]";
    }
    return address;
}
std::string donor_address(const CartesianGrid3& grid,const GridEdgeKey& key){
    const auto i=static_cast<std::size_t>(key.interval_index-grid.first_cell[key.axis]);
    std::string address="original donor finite edge axis "+std::to_string(key.axis)+
        " ["+grid.edges[key.axis].at(i)+","+grid.edges[key.axis].at(i+1)+"]";
    for(int a=0,t=0;a<3;++a)if(a!=key.axis){
        const auto j=static_cast<std::size_t>(key.fixed_index[t++]-grid.first_cell[a]);
        address+=" "+std::to_string(a)+"="+grid.edges[a].at(j);
    }
    return address;
}
std::string donor_address(const CartesianGrid3& grid,const GridVertexKey& key){
    std::string address="original donor finite vertex";
    for(int a=0;a<3;++a){
        const auto i=static_cast<std::size_t>(key.index[a]-grid.first_cell[a]);
        address+=" "+std::to_string(a)+"="+grid.edges[a].at(i);
    }
    return address;
}
void donor_diagnostics(const ImplicitTopologyOutcome& source,const CartesianGrid3& grid,std::vector<Diagnostic>& out){
    auto keep=[&](const std::vector<Diagnostic>& reasons,const std::string& stage,std::string address={}){
        for(const auto& reason:reasons)
            if(std::none_of(out.begin(),out.end(),[&](const auto& old){
                return old.code==reason.code&&old.location==reason.location&&old.message==reason.message;
            }))out.push_back(reason);
        if(!address.empty())out.push_back({"ADAPTIVE_LOCAL_ADDRESS",std::move(address),stage});
    };
    if(source.boundary_failure){
        for(const auto& stop:source.boundary_failure->face_failures){
            std::string address;
            if(stop.face)address=donor_address(grid,*stop.face);
            else if(stop.cell)address=donor_address(grid,*stop.cell);
            const bool quota_wrapper=std::any_of(stop.diagnostics.begin(),stop.diagnostics.end(),[](const auto& d){
                return d.code=="FACE_ANALYSIS_BUDGET";
            });
            if(quota_wrapper)for(const auto& attempt:stop.face_attempts)
                if(backend_resource_failure(attempt.diagnostics))keep(attempt.diagnostics,stop.stage);
            keep(stop.diagnostics,stop.stage,std::move(address));
        }
        for(const auto& stop:source.boundary_failure->preparation_failures){
            std::string address;
            if(stop.edge)address=donor_address(grid,*stop.edge);
            else if(stop.face)address=donor_address(grid,*stop.face);
            else if(stop.cell)address=donor_address(grid,*stop.cell);
            keep(stop.diagnostics,stop.stage,std::move(address));
        }
        for(const auto& stop:source.boundary_failure->failures){
            std::string address;
            if(stop.carrier)address=std::visit([&](const auto& key){return donor_address(grid,key);},*stop.carrier);
            keep(stop.diagnostics,stop.stage,std::move(address));
        }
    }
    for(const auto& stop:source.failures){
        auto address=stop.cell?donor_address(grid,*stop.cell):std::string{};
        if(!address.empty()&&stop.region)address+=" local region "+std::to_string(*stop.region);
        keep(stop.diagnostics,stop.stage,std::move(address));
    }
}
}

std::optional<int> regular_double_cap_axis(const CellPartition& seed){
    if(!split_capability(seed)||!seed.source_range())return {};
    const auto& range=*seed.source_range();
    if(range.domain!=Domain::Valid||range.smoothness!=Smoothness::Smooth||!range.derivative)return {};
    const auto& d=*range.derivative;
    if(const auto preferred=seed.request().preferred_axis;preferred&&lateral_fiber(d,*preferred))return preferred;
    for(int a=0;a<3;++a)if(lateral_fiber(d,a))return a;
    return {};
}

namespace {
std::optional<Result<ImplicitTopologyOutcome>> build_double_cap(const CheckedDefinition& definition,
    const FaceAssemblyRequest& physical,const FaceAssemblyCell& seed,AnalysisWork& work,const MotherPublicOptions& publication,
    AdaptiveMotherEdgeInventory* physical_edges=nullptr){
    const auto& policy=publication.policy;
    const auto& preparation=policy.boundary.preparation;
    auto* quota=publication.quota;
    const bool complete=seed.partition.completeness()==LineCompleteness::Complete;
    auto axis=regular_double_cap_axis(seed.partition);
    const auto& cell=*CellAccess::get(seed.partition).context;
    ImplicitTopologyOutcome out;
    std::string stage="regular double-cap admission";
    std::optional<TensorCover> cover;
    std::vector<Diagnostic> issued;
    try{
        AnalysisScope scope(work);
        if(!complete){
            if(!axis)return std::nullopt;
            if(!both_caps_cut(cell,*axis,work)){
                const auto previous=*axis;axis.reset();
                for(int a=0;a<3&&!axis;++a)
                    if(a!=previous&&lateral_fiber(*cell.range->derivative,a)&&both_caps_cut(cell,a,work))axis=a;
                if(!axis)return std::nullopt;
            }
        }
        const auto exact=validate_grid(definition,physical);
        if(!publication.join_context){
            if(preparation.maximum_edges<12)fail("BOUNDARY_EDGE_BUDGET","physical root has twelve genuine box edges","regular double cap");
            if(preparation.maximum_analyses<12)fail("BOUNDARY_ANALYSIS_BUDGET","physical root has twelve genuine box-edge analyses","regular double cap");
        }
        if(physical_edges){
            stage="regular double-cap physical edges";
            register_shared_tensor_edges(definition,seed,*physical_edges,work);
        }
        auto donor=donor_request(policy,exact,seed.key,work);
        stage="regular double-cap local cells";
        auto& faces=donor.boundary.preparation.faces;
        if(publication.join_context){
            local_cell_internal::account_grid(physical.grid);
            faces.grid.edges=physical.grid.edges;
        }
        std::vector<FaceAssemblyCell> cells;
        if(complete){
            // The original worker already certified this exact closed cell.
            mother_string(work,faces.grid.id);mother_string(work,faces.grid.version);mother_record(work,1);
            cells.push_back({0,{faces.grid.id,faces.grid.version,faces.grid.layer,{}},seed.partition});
        }else{
            cover.emplace(definition,cell,*axis,policy.maximum_local_depth,work,quota);
            cells=cover->complete(faces);
        }
        if(cells.empty()){
            const auto& e=cover->issues.front();fail(e.code,e.message,e.location);
        }
        stage="regular double-cap donor geometry";
        local_cell_internal::account_grid(faces.grid);mother_record(work,36);
        const auto cache=take(make_cartesian_leaf_source_with_work(definition,faces,cells,work));
        if(!cache.source){
            const auto& e=cache.diagnostics.front();fail(e.code,e.message,e.location);
        }
        auto source=take(cached_donor_topology_with_work(definition,std::move(donor),work,*cache.source,quota,physical_edges));
        if(!source.snapshot){
            donor_diagnostics(source,cache.source->descriptor().original,issued);
            if(issued.empty())fail("REGULAR_DOUBLE_CAP_DONOR_UNRESOLVED","finite donor boundary could not be certified","regular double cap");
            const auto& e=issued.front();fail(e.code,e.message,e.location);
        }
        stage="regular double-cap body aggregation";
        SubblockRequest aggregation;
        aggregation.purpose=SubblockPurpose::MotherCellAnalysis;
        mother_string(work,source.snapshot->identity_key());mother_string(work,source.snapshot->signature());
        aggregation.source_identity=source.snapshot->identity_key();aggregation.source_signature=source.snapshot->signature();
        aggregation.root={Coordinates::XYZ,seed.key,cell.request.lower,cell.request.upper};
        for(int a=0;a<3;++a)aggregation.mother.upper[a]=static_cast<std::int64_t>(cache.source->descriptor().cell_shape[a]);
        auto parts=take(aggregate_subblock_with_work(*source.snapshot,aggregation,work));
        if(!parts.result){const auto& e=parts.diagnostics.front();fail(e.code,e.message,e.location);}
        stage="regular double-cap mother geometry";
        MotherTopologyRequest request;
        request.purpose=MotherPurpose::CompleteSourceRoot;request.version="finite double-cap mother";
        request.limits.fragments=policy.maximum_fragments;
        request.limits.faces=policy.maximum_faces;
        request.limits.incidences=policy.maximum_incidences;
        request.limits.proofs=std::min(request.limits.proofs,publication.join_capacity?
            publication.join_capacity->proofs:policy.boundary.maximum_proofs);
        auto built=take(build_public_tensor_mother_with_work(*parts.result,request,work,publication));
        if(built.snapshot)out.snapshot=std::move(built.snapshot);
        else {out.failures=std::move(built.failures);}
    }catch(const support_internal::InputError& error){return Result<ImplicitTopologyOutcome>{std::nullopt,{error.diagnostic}};}
    catch(const Failure& error){
        if(is_numeric_environment_failure(error.diagnostic))return failure<ImplicitTopologyOutcome>(error);
        const auto& first=work.failure&&work.failure->code!=error.diagnostic.code?*work.failure:error.diagnostic;
        if(issued.empty()||issued.front().code!=first.code||issued.front().location!=first.location)
            issued.insert(issued.begin(),first);
        if(cover&&stage=="regular double-cap local cells"){
            for(const auto& diagnostic:cover->issues)if(diagnostic.code!=issued.front().code)issued.push_back(diagnostic);
            issued.push_back({"ADAPTIVE_LOCAL_ADDRESS",cover->address(),stage});
        }
        const auto kind=issued.front().code=="REGULAR_DOUBLE_CAP_DEPTH"?
            ImplicitTopologyFailureKind::Unsupported:topology_failure_kind(issued);
        out.failures.push_back({kind,stage,seed.key,{},{},physical.source,std::move(issued)});
    }
    for(auto& failure:out.failures){failure.cell=seed.key;failure.source=physical.source;}
    return success(std::move(out));
}
}

std::optional<Result<ImplicitTopologyOutcome>> try_regular_double_cap_mother_with_work(
    const CheckedDefinition& definition,const ImplicitTopologyRequest& policy,const MaterialTopologyRequest* material,
    BoundaryComplexOutcome& initial,const FaceAssemblyCell& seed,AnalysisWork& work,const AnalysisConsumption& before,
    SingleSourceMaterialQuota* quota){
    auto out=build_double_cap(definition,policy.boundary.preparation.faces,seed,work,
        {policy,material,before,quota,&*initial.execution_report});
    if(out&&*out){
        original_report(*out->value,*initial.execution_report,work,before);
        if(!out->value->snapshot)out->value->boundary_failure=std::move(initial);
    }
    return out;
}

std::optional<Result<ImplicitTopologyOutcome>> build_regular_double_cap_join_donor_with_work(
    const CheckedDefinition& definition,const ImplicitTopologyRequest& policy,const FaceAssemblyRequest& physical,
    const FaceAssemblyCell& seed,AnalysisWork& work,SingleSourceMaterialQuota* quota,std::shared_ptr<MotherGeometryContext>& owner,
    AdaptiveMotherEdgeInventory& edges,TensorJoinCapacity& capacity){
    const auto before=work.used;
    return build_double_cap(definition,physical,seed,work,{policy,nullptr,before,quota,nullptr,&owner,&capacity},&edges);
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
