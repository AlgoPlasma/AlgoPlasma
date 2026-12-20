// SPDX-License-Identifier: GPL-3.0-only
#include "material_connectivity_detail.hpp"
#include "quadratic_connectivity.hpp"
#include "implicit_logic_detail.hpp"
#include "local_cell_analysis_detail.hpp"
#include "material_shared_face_detail.hpp"
#include "single_source_material_detail.hpp"
#include <algorithm>
#include <cmath>

namespace algoplasma::geometry::implicit::detail {
std::shared_ptr<const Prepared> numerical(std::shared_ptr<const Definition>);
namespace {
template<class T> T checked(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}
void require(bool ok,const char* message){mother_require(ok,"CONNECTIVITY_UNRESOLVED",message);}
void limit(std::size_t n,std::size_t maximum,const char* code){
    mother_require(n<=maximum,code,"material connectivity capacity exceeded");
}

// Reserve the bounded sign table before interpretation. A rule can be
// confirmed at most once in each row. Charge source names for temporary
// evidence, duplicate detection, declaration order and assignment.
void reserve_label_table(const Input& input,std::size_t rows,AnalysisWork& work){
    geometry_internal::Ledger ledger(work);
    auto& w=ledger.w;
    std::size_t bytes=0;
    for(const auto& f:input.functions)bytes=w.sum(bytes,w.product(4,w.sum(f.id.value.size(),1)));
    for(const auto& rule:input.rules){
        bytes=w.sum(bytes,w.sum(2,w.sum(rule.region.value.size(),rule.material.value.size())));
    }
    mother_record(work,w.product(rows,bytes));
}

// A box can enclose zero for a constant divisor such as 1+x-x. The exact
// adapter can prove these divisions, but cannot overrule a power-domain
// failure. Inspect every unresolved operand, including cancelled terms.
bool only_uncertain_divisions(const Definition& ast,const Workspace& box,
                              std::size_t root,AnalysisWork& work){
    mother_record(work,root+1);
    std::vector<bool> active(root+1,false);
    active[root]=true;
    for(std::size_t end=root+1;end;){
        const auto i=--end;
        charge_node();
        if(!active[i]||box.values[i].domain==Domain::Valid)continue;
        if(box.values[i].domain==Domain::Invalid)return false;
        const auto& node=ast.nodes[i];
        switch(node.op){
        case Op::Negate:case Op::Reference:active[node.a]=true;continue;
        case Op::Power:{
            const auto& y=box.values[node.b];
            if(!ast.nodes[node.b].constant||y.domain!=Domain::Valid||y.value.lb()!=y.value.ub()||
               y.value.lb()<0||y.value.ub()>Limits::maximum_integer_power||
               std::trunc(y.value.lb())!=y.value.lb())return false;
            break;
        }
        case Op::Add:case Op::Subtract:case Op::Multiply:case Op::Divide:break;
        default:return false;
        }
        const auto& a=box.values[node.a];
        const auto& b=box.values[node.b];
        if(a.domain==Domain::Valid&&b.domain==Domain::Valid&&
           !(node.op==Op::Divide&&b.value.lb()<=0&&b.value.ub()>=0))return false;
        active[node.a]=active[node.b]=true;
    }
    return true;
}

// One closed-box proof can cover an entire host block, including functions
// of all three coordinates. An interval containing zero proves nothing here.
enum class BoxProof {Uniform,NotStrict,CheckDivisors,UnresolvedDomain};
BoxProof uniform_block(const CheckedDefinition& definition,const RuleSources& sources,
        const std::array<std::string,3>& lower,const std::array<std::string,3>& upper,
        ConnectivityData& data,const MaterialTopologyLimits& limits,AnalysisWork& work){
    const auto& ast=SupportAccess::definition(definition);
    geometry_internal::Ledger ledger(work);
    auto& w=ledger.w;
    w.record(w.product(16,ast.nodes.size()));
    Workspace values(numerical(std::shared_ptr<const Definition>(std::make_shared<CheckedDefinition>(definition),&ast)));
    charge_evaluation();values.evaluate(checked(decimal_box(lower,upper)));
    std::vector<SourceEvidence> signs;
    for(const auto& source:sources.sources){
        w.node();
        const auto root=ast.roots[ast.functions.at(source.value)];
        const auto& v=values.values[root];
        if(v.domain!=Domain::Valid){
            if(sources.sources.size()==1&&only_uncertain_divisions(ast,values,root,work))
                return BoxProof::CheckDivisors;
            return BoxProof::UnresolvedDomain;
        }
        if(!(v.value.lb()>0||v.value.ub()<0))return BoxProof::NotStrict;
        mother_string(work,source.value);w.record();
        signs.push_back({source,v.value.lb()>0?Sign::Positive:Sign::Negative,Domain::Valid,{}});
    }
    reserve_label_table(definition.input(),1,work);
    auto label=checked(interpret_with_work(definition,signs,work));
    require(label.complete&&label.query.state==MaterialState::Interior&&label.query.material.has_value(),
            "strict block does not resolve to a unique material");
    auto& stats=data.stats;
    stats.fragments=stats.cells;
    stats.faces=stats.derived_faces=data.grid.face_count;
    stats.incidences=w.product(6,stats.cells);
    limit(stats.incidences,limits.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");
    limit(1,limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
    w.record(2);
    data.labels.push_back(std::move(label.query));
    data.cells.push_back({0,1,63,0});
    stats.template_cells=1;
    data.uniform=true;
    return BoxProof::Uniform;
}
}

// Keep one slice for a singleton run, two for a longer run. The latter
// retain a genuine interior shared face. Its children repeat at all other
// interior knots. No knot on either side of an active cut is removed.
ExactGridDescriptor SectionRuns::representatives(const ExactGridDescriptor& full,
        const SeparableSectionProof& proof,const IndependentSectionAxis* independent,AnalysisWork& work){
    axis=proof.axis;
    const auto n=full.cell_shape[axis];
    geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    const auto& z=full.exact_edges[axis];
    std::size_t left=n,right=n;
    if(proof.cut||independent){
        const auto q=independent?w.derived(independent->cut):geometry_internal::decimal_number(proof.cut->coordinate,w);
        require(w.derived(z.front())<q&&q<w.derived(z.back()),"axial cut outside domain");
        right=1;
        while(w.derived(z[right])<q){charge_node();++right;}
        left=w.derived(z[right])==q?right:right-1;
    }
    mother_record(work,w.product(n+1,5));
    cells.resize(n);knots.resize(n+1);
    std::vector<std::size_t> selected{0};
    auto run=[&](std::size_t begin,std::size_t end){
        if(begin==end)return;
        const auto first=selected.size()-1;
        if(end-begin>1)selected.push_back(begin+1);
        selected.push_back(end);
        for(auto i=begin;i<end;++i){
            charge_node();
            cells[i]=knots[i]=first+(i!=begin);
        }
    };
    if(left==right&&right<n){
        // The last slice below a cap and the first above it own the EB
        // perimeter. Never repeat those lateral wall records away from it.
        run(0,left-1);run(left-1,left);
        aligned=selected.size()-1;
    }else{
        run(0,left);run(left,right);
    }
    run(right,n);
    knots[n]=selected.size()-1;
    cell_repeats.resize(selected.size()-1);knot_repeats.resize(selected.size());
    for(auto i:cells)++cell_repeats[i];
    for(auto i:knots)++knot_repeats[i];
    // Only copy participating knots. The physical grid stays in the snapshot.
    mother_string(work,full.original.id);mother_string(work,full.original.version);
    ExactGridDescriptor reduced;
    reduced.original.id=full.original.id;reduced.original.version=full.original.version;
    reduced.original.first_cell=full.original.first_cell;
    reduced.original.layer=full.original.layer;
    reduced.cell_shape=full.cell_shape;
    reduced.cell_shape[axis]=selected.size()-1;
    reduced.cell_count=full.cell_count/n*(selected.size()-1);
    reduced.face_count=0;
    for(auto count:reduced.cell_shape)
        reduced.face_count=mother_sum(reduced.face_count,w.product(reduced.cell_count/count,count+1));
    for(int a=0;a<3;++a){
        for(std::size_t j=0;j<=reduced.cell_shape[a];++j){
            const auto i=a==axis?selected[j]:j;
            mother_string(work,full.exact_edges[a][i]);mother_string(work,full.original.edges[a][i]);
            reduced.exact_edges[a].push_back(full.exact_edges[a][i]);
            reduced.original.edges[a].push_back(full.original.edges[a][i]);
        }
    }
    return reduced;
}

void ConnectivityAssembly::fragment(const MaterialQuery& label,std::size_t local){
    auto& labels=data.labels;
    auto row=std::find_if(labels.begin(),labels.end(),[&](const auto& old){
        charge_comparison();
        return old.material==label.material&&old.confirmed_regions==label.confirmed_regions;
    });
    body_labels.push_back(static_cast<std::size_t>(row-labels.begin()));
    if(row==labels.end()){
        mother_record(work,1+label.confirmed_regions.size());
        mother_string(work,label.material->value);
        for(const auto& tag:label.confirmed_regions)mother_string(work,tag.value);
        labels.push_back(label);
    }
    body_local.push_back(local);
}

void ConnectivityAssembly::classify(const SectionSweepGeometry& sweep){
    const auto& atlas=sweep.atlas;
    const auto count=sweep.cell_bodies.size();
    auto& stats=data.stats;
    stats.template_cells=count;
    mother_record(work,mother_sum(count,count));
    data.cells.resize(count);strict.resize(count);
    // A conservative certificate for omitting all wall support records.
    // Test the entire closed footprint, including tangencies at its rim.
    mother_record(work,atlas.atlases.size());
    std::vector<unsigned char> clean(atlas.atlases.size(),1);
    for(std::size_t i=0;i<clean.size();++i){
        const auto& tile=atlas.atlases[i];
        for(const auto& stratum:tile.partition.strata()){
            charge_node();
            const auto sign=stratum.signs.front().sign;
            if(sign!=Sign::Negative&&sign!=Sign::Positive)clean[i]=0;
        }
        for(const auto& wall:tile.walls)if(wall.size()!=1)clean[i]=0;
    }
    for(std::size_t row=0;row<count;++row){
        charge_node();
        auto& cell=data.cells[row];
        const auto& bodies=sweep.cell_bodies[row];
        require(!bodies.empty(),"missing cell owner");
        const auto at=data.index(row);
        const auto copies=data.runs.cell_repeats[at[data.runs.axis]];
        cell.count=bodies.size();
        for(auto body:bodies){
            stats.fragments=mother_sum(stats.fragments,copies);
            limit(stats.fragments,limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
            if(cell.count==1)cell.first=body_labels[body];
            else{
                if(body==bodies.front())cell.first=data.multiple.size();
                mother_record(work,1);data.multiple.push_back(body_labels[body]);
            }
        }
        const auto& atoms=sweep.bodies[bodies.front()];
        const auto footprint=at[atlas.axes[0]]*atlas.shape[1]+at[atlas.axes[1]];
        if(cell.count==1&&atoms.size()==1&&clean[footprint]){
            strict[row]=7;
            const auto& runs=data.runs;
            const auto z=at[runs.axis];
            if(runs.aligned&&(z==*runs.aligned||z+1==*runs.aligned)&&
               (sweep.independent||atlas.areas[atoms.front().area].cap)){
                // Even an otherwise full lateral wall meets the axial EB
                // along its rim. Retain its finite patches and endpoints.
                strict[row]=1u<<runs.axis;
            }
        }
        if(!strict[row]){
            auto& volumes=data.volumes[row];
            for(auto body:bodies){
                mother_record(work,1+sweep.bodies[body].size());
                volumes.push_back(sweep.bodies[body]);
            }
        }
    }
}

void count_connectivity_face(ConnectivityData& data,const MaterialTopologyLimits& limits,
                const LocalIndex& p,int axis,FaceRole role,bool derived){
    const auto& runs=data.runs;
    const auto copies=(axis==runs.axis?runs.knot_repeats:runs.cell_repeats)[p[runs.axis]];
    auto& stats=data.stats;
    stats.faces=mother_sum(stats.faces,copies);
    limit(stats.faces,limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");
    const auto uses=role==FaceRole::PhysicalExterior?copies:mother_sum(copies,copies);
    stats.incidences=mother_sum(stats.incidences,uses);
    limit(stats.incidences,limits.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");
    if(derived)stats.derived_faces+=copies;
    else ++stats.stored_faces;
}
namespace {
// Mark all owners. A missing mark is a failed proof, never a default.
SectionFaceKey mark(ConnectivityData& data,const SectionSweepGeometry& sweep,
                    const std::optional<GridFaceKey>& wall,const ConnectivityAssembly::Owners& owners,
                    bool derived,bool& reversed){
    const auto axis=wall?wall->axis:3;
    auto p=data.index(sweep.body_cells[owners[0]?*owners[0]:*owners[1]]);
    if(wall)p[axis]=static_cast<std::size_t>(wall->fixed_index-data.grid.original.first_cell[axis]);
    for(unsigned s=0;s<2;++s)if(owners[s]){
        const auto row=sweep.body_cells[*owners[s]];
        auto& cell=data.cells[row];
        if(!wall){cell.special|=64;continue;}
        auto q=data.index(row);
        const bool low=q[axis]+1==p[axis];
        require(low||q[axis]==p[axis],"nonadjacent face owner");
        q[axis]=p[axis];
        require(q==p,"mismatched tangential owner");
        if(s==0)reversed=!low;
        else require(low==reversed,"inconsistent owner orientation");
        const auto bit=1u<<(2*axis+low);
        if(derived){
            require(!((cell.derived|cell.special)&bit),"nonunique derived wall");
            cell.derived|=bit;
        }else{
            require(!(cell.derived&bit),"incomplete derived wall");
            cell.special|=bit;
        }
    }
    return {p,axis};
}

// Classification certifies a full wall separately for each normal axis.
// Check both owners before touching the coverage masks or face counts.
bool recoverable_wall(const ConnectivityAssembly& assembly,const SectionSweepGeometry& sweep,
                      FaceRole role,const std::optional<GridFaceKey>& wall,
                      const ConnectivityAssembly::Owners& owners){
    if(!wall||role==FaceRole::MaterialInterface)return false;
    for(const auto& owner:owners)
        if(owner&&!(assembly.strict[sweep.body_cells[*owner]]&(1u<<wall->axis)))return false;
    return !owners[0]||!owners[1]||assembly.body_labels[*owners[0]]==assembly.body_labels[*owners[1]];
}
}

bool ConnectivityAssembly::derive(const SectionSweepGeometry& sweep,FaceRole role,
                                   const std::optional<GridFaceKey>& wall,const Owners& owners){
    if(!recoverable_wall(*this,sweep,role,wall,owners))return false;
    bool reversed=false;
    const auto key=mark(data,sweep,wall,owners,true,reversed);
    require(!reversed,"ordinary face must follow increasing grid index");
    count_connectivity_face(data,limits,key.first,key.second,role,true);
    return true;
}

void ConnectivityAssembly::collect(const SectionSweepGeometry& sweep,FaceRole role,
        const std::optional<GridFaceKey>& wall,const Owners& owners,const std::vector<std::size_t>& patches){
    SectionFace face{role,{},{},{},{}};
    const auto key=mark(data,sweep,wall,owners,false,face.reversed);
    count_connectivity_face(data,limits,key.first,key.second,role,false);
    require(!face.reversed||role==FaceRole::MaterialInterface,"reversed grid direction");
    mother_record(work,mother_sum(8,patches.size()));
    face.patches=patches;
    for(unsigned s=0;s<2;++s)if(owners[s])face.local[s]=body_local[*owners[s]];
    if(role==FaceRole::MaterialInterface){
        // Source and ordered material labels completely determine surface
        // selectors. Store tag text once even for a very long aligned cap.
        const auto& patch=sweep.patches[patches.front()];
        const std::array pair{body_labels[*owners[0]],body_labels[*owners[1]]};
        auto& pool=data.surfaces;
        auto match=std::find_if(pool.begin(),pool.end(),[&](const auto& item){
            charge_comparison();
            return item.independent==patch.independent_axis&&item.labels==pair;
        });
        face.surface=static_cast<std::size_t>(match-pool.begin());
        if(match==pool.end()){
            const auto& source=sweep_patch_source(sweep,patch);
            const auto& definition=sweep.proof->definition;
            for(const auto& selector:definition.input().surfaces)
                if(selector.source==source)mother_string(work,selector.tag.value);
            const auto side=[&](unsigned s){
                const auto& id=data.labels[pair[s]].material;
                mother_string(work,id->value);
                return SurfaceSideEvidence{SurfaceSideKind::KnownMaterial,id};
            };
            mother_record(work,4);
            auto tags=checked(surfaces_with_work(definition,source,side(0),side(1),work));
            require(tags.complete,"unresolved surface labels");
            pool.push_back({patch.independent_axis,pair,std::move(tags.tags)});
        }
    }
    data.exceptions[key].push_back(std::move(face));
}

void ConnectivityAssembly::finish(std::shared_ptr<SectionSweepGeometry> sweep){
    for(const auto& cell:data.cells){
        charge_node();
        require(((cell.derived|cell.special)&63)==63,"missing grid wall classification");
    }
    // Release the temporary representative numbering. Exception pieces
    // retain exact atlas addresses, branches and levels.
    decltype(sweep->bodies){}.swap(sweep->bodies);
    decltype(sweep->body_cells){}.swap(sweep->body_cells);
    decltype(sweep->cell_bodies){}.swap(sweep->cell_bodies);
    data.geometry=std::move(sweep);
}

std::shared_ptr<const ConnectivityData> build_connectivity(const CheckedDefinition& definition,
        const MaterialTopologyRequest& request,AnalysisWork& work){
    AnalysisScope scope(work);
    const auto& grid=request.grid;
    if(request.version.empty()||request.geometry_version.empty()||request.version.size()>256||
       request.geometry_version.size()>256||!request.worker_count)
        support_internal::reject("TOPOLOGY_INPUT_VERSION","bounded versions and positive worker count required");
    if(definition.input().coordinates!=Coordinates::XYZ||grid.periodic||grid.halo||grid.layer.ml||grid.layer.mg)
        fail("MATERIAL_TOPOLOGY_SCOPE_UNSUPPORTED","requires nonperiodic Cartesian3 at the base level","connectivity");
    auto data=std::make_shared<ConnectivityData>();
    data->grid=checked(shared_face_grid_with_work(grid,work));
    data->stats.cells=data->grid.cell_count;
    const auto& limits=request.limits;
    limit(data->grid.cell_count,limits.maximum_cells,"TOPOLOGY_CELL_BUDGET");
    limit(data->grid.cell_count,limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
    limit(data->grid.face_count,limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");
    limit(data->grid.cell_count,limits.maximum_incidences/6,"TOPOLOGY_INCIDENCE_BUDGET");
    std::array<std::string,3> lower,upper;
    for(int a=0;a<3;++a){
        if(request.roi&&(request.roi->lower[a]!=grid.first_cell[a]||
            request.roi->upper[a]!=grid.first_cell[a]+static_cast<std::int64_t>(data->grid.cell_shape[a])))
            fail("MATERIAL_TOPOLOGY_ROI_UNSUPPORTED","requires a full physical domain","connectivity");
        mother_string(work,grid.edges[a].front());mother_string(work,grid.edges[a].back());
        lower[a]=grid.edges[a].front();upper[a]=grid.edges[a].back();
    }
    for(const auto& f:definition.input().functions)mother_string(work,f.id.value);
    auto sources=checked(rule_sources_with_work(definition,work));
    mother_check(work);
    require(sources.complete,"incomplete material evidence");
    const auto box=uniform_block(definition,sources,lower,upper,*data,limits,work);
    if(box==BoxProof::Uniform){
        mother_check(work);data->stats.work=work.used;return data;
    }
    std::optional<SeparableSectionProof> fit;
    std::optional<IndependentSectionAxis> independent;
    std::optional<SectionMaterials> labels;
    if(sources.sources.size()==1){
        reserve_label_table(definition.input(),2,work);
        const auto& source=sources.sources.front();
        fit=prove_section_axis_cut(definition,source,lower,upper,work);
        if(!fit)fit=prove_strict_section(definition,source,lower,upper,work,true);
        // Rational simplification must preserve the original domain, even
        // for a variable exponent like (-1)^(x-x) hidden by an outer zero.
        if(!fit&&box!=BoxProof::UnresolvedDomain&&try_quadratic_connectivity(definition,source,request,*data,work)){
            mother_check(work);data->stats.work=work.used;return data;
        }
    }else if(sources.sources.size()==2){
        reserve_label_table(definition.input(),4,work);
        auto proof=checked(prove_independent_section_with_work(definition,lower,upper,work));
        fit=std::move(proof.transverse);
        independent=std::move(proof.axial);
        labels=std::move(proof.materials);
    }
    mother_check(work);
    if(!fit)fail("CONNECTIVITY_SECTION_UNSUPPORTED","no exact connectivity certificate for this input","connectivity");
    local_cell_internal::account_grid(grid);
    mother_string(work,request.version);mother_string(work,request.geometry_version);
    mother_string(work,fit->source.value);
    auto policy=material_mother_policy(request,fit->source);
    const auto cost=mother_sum(fit->zero_branches.size(),fit->cut?fit->cut->caps.size():0);
    limit(cost,policy.boundary.maximum_proofs,"COMPLEX_PROOF_BUDGET");
    auto reduced=data->runs.representatives(data->grid,*fit,independent?&*independent:nullptr,work);
    auto atlas=make_section_grid(*fit,data->grid,policy.boundary.maximum_candidates,
                                 policy.boundary.maximum_proofs-cost,work,request.worker_count);
    assemble_connectivity(std::make_shared<const SeparableSectionProof>(std::move(*fit)),std::move(atlas),
        std::move(reduced),policy,request,work,std::move(independent),std::move(labels),*data);
    mother_check(work);
    data->stats.work=work.used;
    return data;
}
} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
Result<MaterialConnectivity> build_material_topology(const CheckedDefinition& definition,
        const MaterialTopologyRequest& request,ConnectivityOnly){
    detail::AnalysisWork work{request.budget,{}};
    try{
        return detail::success(MaterialConnectivity(detail::build_connectivity(definition,request,work)));
    }catch(const detail::support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const detail::Failure& e){return {std::nullopt,{work.failure?*work.failure:e.diagnostic}};}
}
}

// 2026-12-17 15:44 +0800 | Kunpeng Zhong | create (Codex-assisted)
// 2026-12-17 15:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 15:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 16:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 16:25 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 16:32 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 16:35 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 17:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 16:12 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:51 +0800 | Kunpeng Zhong | edit (Codex-assisted)
