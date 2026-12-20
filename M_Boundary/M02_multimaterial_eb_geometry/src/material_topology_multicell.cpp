// SPDX-License-Identifier: GPL-3.0-only
#include "material_topology_multicell_detail.hpp"
#include "grid_storage.hpp"
#include "backend_failure_detail.hpp"
#include "ordered_grid_detail.hpp"
#include "ordered_clip_detail.hpp"
#include "single_source_material_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
void MulticellBuilder::limit(std::size_t used,std::size_t maximum,const char* code){if(used>=maximum){support_internal::latch(work,{code,"multicell scale quota before expansion","material topology"});fail(work.failure->code,work.failure->message,work.failure->location);}}
void MulticellBuilder::relation(std::size_t n){if(n>request.limits.maximum_relations-relations){support_internal::latch(work,{"TOPOLOGY_RELATION_BUDGET","multicell global relation quota before append","material topology"});fail(work.failure->code,work.failure->message,work.failure->location);}w().record(n);relations+=n;}
void MulticellBuilder::reserve_pieces(std::size_t count,AnalysisWork& task){
    if(geometry_internal::stopped(task))fail(task.failure->code,task.failure->message,task.failure->location);
    AnalysisScope scope(task);
    auto used=pieces_reserved.load(std::memory_order_relaxed);
    for(;;){
        charge_node();
        if(count>request.limits.maximum_pieces-used){
            support_internal::latch(task,{"TOPOLOGY_PIECE_BUDGET","complete grid owning-piece quota before construction","material topology"});
            fail(task.failure->code,task.failure->message,task.failure->location);
        }
        if(pieces_reserved.compare_exchange_weak(used,used+count,std::memory_order_relaxed))return;
    }
}
namespace {
void stage_report(FaceStageExecution& stage,const ParallelTaskResult& run){
    stage.effective_workers=run.effective_workers;stage.actual_workers=run.actual_workers;stage.worker_tasks=run.worker_tasks;stage.states.clear();stage.started_tasks=stage.succeeded_tasks=stage.failed_tasks=0;
    for(auto n:run.worker_tasks)stage.started_tasks+=n;
    for(std::size_t i=0;i<run.states.size();++i){auto state=run.states[i];if(state==FaceTaskState::Succeeded)++stage.succeeded_tasks;if(state==FaceTaskState::Failed)++stage.failed_tasks;if(!stage.states.empty()&&stage.states.back().state==state)++stage.states.back().count;else stage.states.push_back({i,1,state});}
}
}
void multicell_stage_with_work(MulticellBuilder& b,std::size_t count,FaceStageExecution& report,const std::function<bool(std::size_t,AnalysisWork&)>& f,const ParallelTaskOptions& options){
    if(geometry_internal::stopped(b.work))fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);
    b.w().record(b.w().sum(b.w().product(8,count),32));auto gate=std::make_shared<SharedAnalysisBudget>(b.work);std::vector<AnalysisWork> slots(count);for(auto& w:slots){w.budget=b.work.budget;w.shared=gate;}AnalysisWork coordinator{b.work.budget,{},std::nullopt,gate};ParallelTaskResult run;std::exception_ptr launch;
    report.requested_workers=b.request.worker_count;report.total_tasks=count;
    try{AnalysisScope scope(coordinator);run=run_parallel_tasks(count,b.request.worker_count,[&](std::size_t i,std::size_t){return multicell_claimed_task(slots[i],[&]{return f(i,slots[i]);});},gate->stop_signal(),options);}catch(...){launch=std::current_exception();}
    // All threads have joined; merge every task/coordinator charge BEFORE any
    // diagnostic allocation or unexpected exception is propagated.
    AnalysisConsumption total=coordinator.used;for(const auto& w:slots)add_consumption(total,w.used);gate->merge(b.work,total);report.consumption=total;
    for(const auto& error:run.errors)if(error)try{std::rethrow_exception(error);}catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});}catch(...){ }
    if(launch){std::rethrow_exception(launch);}
    stage_report(report,run);
    if(run.launch_error)std::rethrow_exception(run.launch_error);
    for(const auto& error:run.errors)if(error)std::rethrow_exception(error);
    for(const auto& w:slots)if(w.failure)fail(w.failure->code,w.failure->message,w.failure->location);
    if(b.work.failure)fail(b.work.failure->code,b.work.failure->message,b.work.failure->location);
    support_internal::require(report.succeeded_tasks==count,"TOPOLOGY_TASK_INCOMPLETE","every independent slot must complete before assembly");
}
namespace {
void prepare_cell(MulticellBuilder& b,std::size_t index,AnalysisWork& work){
    auto& output=b.cells[index];MaterialGraphBuilder local(b.definition,output.request,work);local.cell=output.cell;local.identity=b.identity;local.definition_identity=b.definition_identity;local.grid=material_grid(b.definition,output.request,local.w());
    PiecewiseMaterialRequest request;for(unsigned a=0;a<3;++a){request.lower[a]=output.request.grid.edges[a][0];request.upper[a]=output.request.grid.edges[a][1];}
    local.phase_start();auto c1=piecewise_material_with_work(b.definition,request,work);local.phase_finish(0);
    if(!c1.partition&&c1.state==PiecewiseMaterialState::NotApplicable&&!geometry_internal::stopped(work)){
        output.not_applicable=true;
        if(b.active_cells)return;
        auto root=ordered_grid_prepare_cell(b.definition,output.request,b.grid.cell_shape,work,[&]{b.reserve_pieces(1,work);},output.ordered_diagnostics);output.ordered_geometry=std::move(root.geometry);output.ordered_pieces=root.reserved_pieces;output.profile=std::move(root.profile);output.profile.seconds[0]+=local.profile.seconds[0];add_consumption(output.profile.consumption[0],local.profile.consumption[0]);return;
    }
    if(!c1.partition){rethrow_numeric_environment_failure(c1.diagnostics);if(!c1.diagnostics.empty())shared_internal::dependency(c1.diagnostics);fail("MATERIAL_TOPOLOGY_PWA_UNSUPPORTED","original bounded material partition incomplete","cell prepare");}
    local.phase_start();auto c4=piecewise_support_with_work(*c1.partition,{},work);local.phase_finish(1);if(!c4)shared_internal::dependency(c4.diagnostics);if(!c4.value->support)shared_internal::dependency(c4.value->diagnostics);
    local.w().record();local.geometry=std::make_shared<PiecewiseGeometryContext>(std::move(*c4.value->support),output.cell,b.identity,b.definition_identity);
    local.w().record();local.reserve_piece=[&b,&work]{b.reserve_pieces(1,work);};
    local.phase_start();geometry_internal::import_facts(*local.geometry,local.w());local.phase_finish(2);local.phase_start();material_groups(local);local.phase_finish(3);
    output.geometry=std::move(local.geometry);output.bindings=std::move(local.bindings);output.groups=std::move(local.groups);output.profile=std::move(local.profile);
}
std::size_t grid_copy_records(const ExactGridDescriptor& g,geometry_internal::Work& w){
    std::size_t n=w.sum(g.original.id.size(),w.sum(g.original.version.size(),256));for(const auto& axis:g.original.edges){n=w.sum(n,axis.size());for(const auto& s:axis)n=w.sum(n,s.size()+1);}for(const auto& axis:g.exact_edges){n=w.sum(n,axis.size());for(const auto& s:axis)n=w.sum(n,s.size()+1);}return w.product(4,n);
}
void enumerate(MulticellBuilder& b){
    auto& w=b.w();const auto& r=b.request;const auto& g=b.grid;
    const auto count=b.active_cells?b.active_cells->size():g.cell_count;
    require_grid_storage<MulticellCell>(count,"material cell preparation");
    w.record(count);b.cells.resize(count);std::size_t i=0;
    const auto append=[&](const std::array<std::size_t,3>& offset){
        auto& c=b.cells[i];std::size_t chars=r.version.size()+r.geometry_version.size()+r.grid.id.size()+r.grid.version.size()+16;for(unsigned a=0;a<3;++a)for(unsigned j=0;j<2;++j)chars=w.sum(chars,r.grid.edges[a][offset[a]+j].size()+1);w.record(w.product(4,chars));
        c.cell={r.grid.id,r.grid.version,r.grid.layer,{r.grid.first_cell[0]+static_cast<std::int64_t>(offset[0]),r.grid.first_cell[1]+static_cast<std::int64_t>(offset[1]),r.grid.first_cell[2]+static_cast<std::int64_t>(offset[2])}};
        c.request.version=r.version;c.request.geometry_version=r.geometry_version;c.request.budget=r.budget;c.request.limits=r.limits;c.request.worker_count=1;c.request.grid.id=r.grid.id;c.request.grid.version=r.grid.version;c.request.grid.layer=r.grid.layer;c.request.grid.first_cell=c.cell.index;
        for(unsigned a=0;a<3;++a){c.request.grid.edges[a]={r.grid.edges[a][offset[a]],r.grid.edges[a][offset[a]+1]};}
        w.record();b.cell_index.emplace(c.cell,i++);
    };
    if(b.active_cells){
        const MaterialCellIndex* previous=nullptr;
        for(const auto& index:*b.active_cells){
            w.node();
            support_internal::require(!previous||*previous<index,"ML_DIRECT_CELL_ORDER","effective direct cells must be sorted and unique");
            std::array<std::size_t,3> offset;
            for(unsigned a=0;a<3;++a){
                const auto low=r.grid.first_cell[a];
                const auto high=low+static_cast<std::int64_t>(g.cell_shape[a]);
                support_internal::require(low<=index[a]&&index[a]<high,"ML_DIRECT_CELL_SCOPE","effective direct cell is outside its physical lattice");
                offset[a]=static_cast<std::size_t>(index[a]-low);
            }
            append(offset);
            previous=&index;
        }
    }else for(std::size_t x=0;x<g.cell_shape[0];++x)for(std::size_t y=0;y<g.cell_shape[1];++y)for(std::size_t z=0;z<g.cell_shape[2];++z)
        append({x,y,z});
    for(std::size_t cell=0;cell<b.cells.size();++cell)for(unsigned axis=0;axis<3;++axis){const auto& c=b.cells[cell].cell;auto hi=r.grid.first_cell[axis]+static_cast<std::int64_t>(g.cell_shape[axis])-1;if(c.index[axis]==hi)continue;w.record(w.product(4,w.sum(c.grid.size(),w.sum(c.version.size(),128))));CellKey next=c;++next.index[axis];auto found=b.cell_index.find(next);
        if(b.active_cells&&found==b.cell_index.end())continue;
        support_internal::require(found!=b.cell_index.end(),"TOPOLOGY_CELL_GRID","complete grid neighbor missing");MulticellShared s;s.face.grid=r.grid.id;s.face.version=r.grid.version;s.face.layer=r.grid.layer;s.face.axis=static_cast<int>(axis);s.face.fixed_index=next.index[axis];unsigned t=0;for(unsigned a=0;a<3;++a)if(a!=axis)s.face.tangent_index[t++]=c.index[a];s.cells={cell,found->second};w.record(s.face.grid.size()+s.face.version.size()+1);b.shared.push_back(std::move(s));}
    std::sort(b.shared.begin(),b.shared.end(),[&](const auto& a,const auto& z){w.comparison();return a.face<z.face;});
}
bool on_shared_face(MulticellBuilder& b,const GridFaceKey& face){
    if(b.active_cells){
        const auto it=std::lower_bound(b.shared.begin(),b.shared.end(),face,[&](const auto& entry,const auto& key){
            b.w().comparison();return entry.face<key;
        });
        return it!=b.shared.end()&&it->face==face;
    }
    const auto axis=static_cast<unsigned>(face.axis);
    const auto low=b.grid.original.first_cell[axis],high=low+static_cast<std::int64_t>(b.grid.cell_shape[axis]);
    return face.fixed_index!=low&&face.fixed_index!=high;
}

void bind_active_identity(MulticellBuilder& b){
    if(!b.active_cells)return;
    auto& w=b.w();
    const auto maximum=b.request.limits.maximum_identity_characters;
    std::string signature;
    const auto add=[&](std::string_view token){
        const auto prefix=std::to_string(token.size());
        const auto length=w.sum(token.size(),prefix.size()+1);
        support_internal::require(length<=maximum-signature.size(),"ML_DIRECT_IDENTITY_BUDGET","effective direct identity exceeds its capacity");
        w.record(length);
        signature+=prefix;
        signature+=':';
        signature+=token;
    };
    add("active-cartesian-material-v1");
    add(*b.identity);
    for(const auto& index:*b.active_cells)for(const auto value:index){w.node();add(std::to_string(value));}
    w.record();
    b.identity=std::make_shared<const std::string>(std::move(signature));
}
}
PiecewiseVolumeSupportRef multicell_volume(MulticellBuilder& b,const ScopedMaterialComponent& a){
    auto found=b.volumes.find(a);if(found!=b.volumes.end())return found->second;auto& w=b.w();const auto& cell=b.cells.at(a.cell);const auto& owner=cell.geometry->support.component_owners().at(a.local.owner_slot);auto material_owner=owner.material_owner().material(owner.material_index());const auto& material=material_owner.id();w.record(w.product(4,w.sum(cell.cell.grid.size(),w.sum(cell.cell.version.size(),256))));auto cell_key=cell_address(cell.cell);auto component=material_component_key(owner,a.local.component,w);auto key=geometry_internal::owned_key({*b.identity,"fragment",cell_key,component},b.request.limits.maximum_identity_characters,w);w.record(material.value.size()+4);auto data=std::make_shared<const PiecewiseVolumeData>(PiecewiseVolumeData{owner.component(a.local.component),std::move(key),cell.cell,{a.local.owner_slot,a.local.component},material});auto ref=PiecewiseGeometryAccess::volume(std::move(data));w.record();b.volumes.emplace(a,ref);return ref;
}
void multicell_faces(MulticellBuilder& b){
    auto& w=b.w();for(std::size_t i=0;i<b.cells.size();++i){const auto& cell=b.cells[i];MaterialGraphBuilder local(b.definition,cell.request,b.work);local.cell=cell.cell;local.geometry=cell.geometry;local.identity=b.identity;local.definition_identity=b.definition_identity;local.grid.original=cell.request.grid;local.source_bindings=b.source_bindings;
        for(std::size_t gi=0;gi<cell.groups.size();++gi){const auto& group=cell.groups[gi];if(group.grid_face&&on_shared_face(b,*group.grid_face))continue;
            b.limit(b.faces.size(),b.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");MulticellFace face;face.cell=i;face.group=gi;face.role=group.role;face.grid_face=group.grid_face;w.record(group.tags.size());for(const auto& tag:group.tags)w.record(tag.value.size());face.tags=group.tags;face.original_geometry=geometry_internal::freeze_face(cell.geometry,group.geometry_face,w);w.record(face.original_geometry->key().size());face.key=face.original_geometry->key();for(unsigned k=0;k<2;++k)if(group.sides[k])face.sides[k]=ScopedMaterialComponent{i,*group.sides[k]};face.direction=material_direction(local,group,*face.original_geometry);w.record();b.faces.push_back(std::move(face));
        }b.source_bindings=local.source_bindings;
        for(std::size_t oi=0;oi<cell.geometry->support.component_owners().size();++oi)for(std::size_t ci=0;ci<cell.geometry->support.component_owners()[oi].components().size();++ci)multicell_volume(b,{i,{oi,ci}});
    }
    for(std::size_t i=0;i<b.shared.size();++i){const auto& shared=b.shared[i];for(std::size_t gi=0;gi<shared.support->groups().size();++gi){
        const auto& group=shared.support->groups()[gi];b.limit(b.faces.size(),b.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");MulticellFace face;face.shared=i;face.group=gi;face.grid_face=shared.face;face.role=group.role==SharedFaceRole::Opening?FaceRole::OrdinaryChannel:FaceRole::MaterialInterface;face.shared_geometry=shared_geometry_internal::freeze_shared_group(shared.geometry,gi,w);w.record(face.shared_geometry->key().size()+group.tags.size());face.key=face.shared_geometry->key();for(const auto& tag:group.tags)w.record(tag.value.size());face.tags=group.tags;
        if(face.role==FaceRole::MaterialInterface){std::optional<std::tuple<std::size_t,std::string,std::size_t,unsigned>> anchor;for(const auto& piece:face.shared_geometry->pieces())for(std::size_t si=0;si<piece.source_facts().size();++si){const auto& fact=piece.source_facts()[si].record();if(!fact.effective)continue;support_internal::require(fact.spatial_source_sides.has_value(),"TOPOLOGY_SHARED_ANCHOR","paired effective source lacks actual source-side map");w.record(piece.key().size()+1);auto candidate=std::make_tuple(fact.declaration_index,piece.key(),si,fact.spatial_source_sides->at(0));w.comparison();if(!anchor||candidate<*anchor)anchor=std::move(candidate);}support_internal::require(anchor.has_value(),"TOPOLOGY_SHARED_ANCHOR","nonempty physical shared face requires an original source anchor");auto negative=std::get<3>(*anchor);face.spatial_to_face[negative]=0;face.spatial_to_face[1-negative]=1;}
        for(unsigned spatial=0;spatial<2;++spatial){face.sides[face.spatial_to_face[spatial]]=ScopedMaterialComponent{shared.cells[spatial],group.components[spatial].local};}
        face.direction=shared_material_direction(*face.shared_geometry,face.spatial_to_face,face.role==FaceRole::OrdinaryChannel,w,b.source_bindings,b.request.limits.maximum_source_bindings);w.record();b.faces.push_back(std::move(face));
    }}
    std::sort(b.faces.begin(),b.faces.end(),[&](const auto& a,const auto& z){w.comparison();return a.key<z.key;});
}
static Result<ImplicitTopologyOutcome> multicell_with_work(const CheckedDefinition& definition,const MaterialTopologyRequest& request,
    AnalysisWork& work,const std::vector<MaterialCellIndex>* active,MaterialGridUse use){
    const auto before=work.used;ImplicitTopologyOutcome out;ImplicitTopologyFailure failure;failure.stage="multicell grid";
    if(geometry_internal::stopped(work)){failure.kind=ImplicitTopologyFailureKind::BudgetExhausted;failure.diagnostics.push_back(*work.failure);out.failures.push_back(std::move(failure));return success(std::move(out));}
    try{AnalysisScope scope(work);MulticellBuilder b(definition,request,work,active);auto& w=b.w();
        if(request.version.empty()||request.geometry_version.empty()||request.version.size()>256||request.geometry_version.size()>256||!request.worker_count)support_internal::reject("TOPOLOGY_INPUT_VERSION","bounded nonempty versions and positive total worker count required");
        if(definition.input().coordinates!=Coordinates::XYZ)fail("MATERIAL_TOPOLOGY_SCOPE_UNSUPPORTED","multicell backend requires XYZ","material grid");
        auto grid=shared_face_grid_with_work(request.grid,work);if(!grid){rethrow_numeric_environment_failure(grid.diagnostics);if(!work.failure&&!grid.diagnostics.empty())throw support_internal::InputError{grid.diagnostics.front()};shared_internal::dependency(grid.diagnostics);}b.grid=std::move(*grid.value);
        if(request.roi)for(unsigned a=0;a<3;++a)if(request.roi->lower[a]!=request.grid.first_cell[a]||request.roi->upper[a]!=request.grid.first_cell[a]+static_cast<std::int64_t>(b.grid.cell_shape[a]))fail("MATERIAL_TOPOLOGY_ROI_UNSUPPORTED","only absent or complete physical ROI supported","multicell grid");
        // Check the actual inventory once, before any backend can allocate
        // per-cell storage. A hierarchy donor may occupy only part of its grid.
        const auto count=active?active->size():b.grid.cell_count;
        support_internal::require(count>0&&count<=b.grid.cell_count,"ML_DIRECT_CELL_SCOPE",
            "effective direct inventory must be nonempty and lie in its owning lattice");
        const bool fits=count<=request.limits.maximum_cells;
        if(fits&&!active)
            if(auto clipped=clipped_try_with_work(definition,request,work,before,use==MaterialGridUse::Standalone))
                return std::move(*clipped);
        // Keep the existing identity-before-enumeration diagnostic order.
        b.identity=material_identity(definition,request,b.grid,w,b.definition_identity);
        b.limit(count-1,request.limits.maximum_cells,"TOPOLOGY_CELL_BUDGET");
        enumerate(b);bind_active_identity(b);w.record();b.execution=std::make_shared<FaceExecutionData>();
        auto phase=[&](unsigned index,auto fn){auto start=std::chrono::steady_clock::now();auto used=work.used;fn();b.profile.seconds[index]=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();b.profile.consumption[index]=difference(work.used,used);};
        failure.stage="independent cell preparation";phase(0,[&]{try{multicell_stage_with_work(b,b.cells.size(),b.execution->cells,[&](std::size_t i,AnalysisWork& task){prepare_cell(b,i,task);return true;});}catch(...){
            // All slots have joined and merged. Preserve the ordered source
            // interpreter causes, without letting allocation replace a stop.
            try{throw;}catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});}catch(...){ }
            if(!geometry_internal::stopped(work))for(auto& cell:b.cells){w.record(cell.ordered_diagnostics.size());for(auto& diagnostic:cell.ordered_diagnostics)failure.diagnostics.push_back(std::move(diagnostic));}
            throw;
        }});
        const auto not_applicable=[](const auto& cell){return cell.not_applicable;};
        const auto unavailable=std::find_if(b.cells.begin(),b.cells.end(),not_applicable);
        if(unavailable!=b.cells.end()){
            if(active){
                if(unavailable==b.cells.begin()&&std::all_of(b.cells.begin(),b.cells.end(),not_applicable)){
                    const ActiveMaterialWindow window{*active,b.identity};
                    if(auto original=single_source_material_try_with_work(definition,request,work,before,&window))
                        return std::move(*original);
                }
                const auto& cell=unavailable->cell;
                auto location=cell.grid;
                for(auto i:cell.index)location+="/"+std::to_string(i);
                fail("ML_DIRECT_SUPPORT_UNSUPPORTED","an irregular direct layout requires complete piecewise-affine or single-source cell support",location);
            }
            w.record(b.cells.size()*4096);std::vector<OrderedGridCell> prepared;for(const auto& cell:b.cells){support_internal::require(cell.not_applicable&&bool(cell.ordered_geometry),"ORDERED_GRID_MIXED_UNSUPPORTED","mixed PWA/ordered cell regimes are outside this slice");prepared.push_back({cell.cell,cell.request,cell.ordered_geometry,cell.profile,cell.ordered_pieces});}
            return ordered_grid_with_work(definition,request,work,before,std::move(prepared),b.execution->cells,b.profile,b.pieces_reserved.load(std::memory_order_relaxed));
        }
        failure.stage="unique shared faces";phase(1,[&]{multicell_stage_with_work(b,b.shared.size(),b.execution->faces,[&](std::size_t i,AnalysisWork& task){auto& s=b.shared[i];geometry_internal::Ledger task_ledger(task);task_ledger.w.record(task_ledger.w.sum(grid_copy_records(b.grid,task_ledger.w),request.version.size()+request.geometry_version.size()+1024));SharedFaceRequest r;r.grid=b.grid;r.face=s.face;r.version=request.version;r.geometry_version=request.geometry_version;std::array<SharedFaceCellOwner,2> owners{{{b.cells[s.cells[0]].cell,b.cells[s.cells[0]].geometry->support},{b.cells[s.cells[1]].cell,b.cells[s.cells[1]].geometry->support}}};auto result=build_shared_face_with_work(definition,owners,r,task);if(!result)shared_internal::dependency(result.diagnostics);if(!result.value->support)shared_internal::dependency(result.value->diagnostics);b.reserve_pieces(result.value->support->atoms().size(),task);s.support=std::move(*result.value->support);s.geometry=shared_geometry_internal::import_shared_geometry(*s.support,{b.cells[s.cells[0]].geometry,b.cells[s.cells[1]].geometry},task);return true;});});
        failure.stage="complete skeleton and stars";phase(2,[&]{multicell_faces(b);multicell_skeleton(b);multicell_stars(b);});failure.stage="canonical multicell publication";w.record();auto data=std::make_shared<ImplicitTopologyData>();phase(3,[&]{multicell_publish(b,*data);});
        w.record(b.cells.size()*2+b.shared.size()+b.raw.size()+2);auto geometry=std::make_shared<MulticellGeometryData>();for(auto& c:b.cells){geometry->cells.push_back(c.geometry);geometry->cell_profiles.push_back(c.profile);}for(auto& s:b.shared)geometry->shared.push_back(s.geometry);geometry->assembly=b.assembly;for(auto& raw:b.raw){w.record(raw.children.size());geometry->coverage.push_back({raw.backing,std::move(raw.children)});}w.record(w.sum(grid_copy_records(b.grid,w),request.version.size()+request.geometry_version.size()+1024));data->input=std::make_shared<const ImplicitTopologyInput>(definition,MaterialTopologyBackend{request,b.grid,nullptr,b.profile,std::move(geometry)},b.identity);
        if(geometry_internal::stopped(work)){fail(work.failure->code,work.failure->message,work.failure->location);}
        b.execution->total=difference(work.used,before);b.execution->serial=difference(b.execution->total,b.execution->cells.consumption);b.execution->serial=difference(b.execution->serial,b.execution->faces.consumption);data->used=difference(work.used,before);out.execution_report=FacesAccess::report(b.execution);out.snapshot=ImplicitTopologyAccess::snapshot(std::move(data));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});failure.diagnostics.push_back(e.diagnostic);if(work.failure&&work.failure->code!=e.diagnostic.code)failure.diagnostics.push_back(*work.failure);failure.kind=topology_failure_kind(failure.diagnostics);if(work.failure||e.diagnostic.code.find("BUDGET")!=std::string::npos||e.diagnostic.code.find("LIMIT")!=std::string::npos)failure.kind=ImplicitTopologyFailureKind::BudgetExhausted;if(failure.kind!=ImplicitTopologyFailureKind::Input&&failure.kind!=ImplicitTopologyFailureKind::Unsupported)support_internal::latch(work,e.diagnostic);out.failures.push_back(std::move(failure));}out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<ImplicitTopologyOutcome> material_topology_multicell_with_work(const CheckedDefinition& definition,
    const MaterialTopologyRequest& request,AnalysisWork& work,MaterialGridUse use){
    return multicell_with_work(definition,request,work,nullptr,use);
}
Result<ImplicitTopologyOutcome> material_topology_active_cells_with_work(const CheckedDefinition& definition,
    const MaterialTopologyRequest& request,const std::vector<MaterialCellIndex>& active,AnalysisWork& work){
    return multicell_with_work(definition,request,work,&active,MaterialGridUse::HierarchyDonor);
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 18:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:57 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:14 +0800 | Kunpeng Zhong | edit (Codex-assisted)
