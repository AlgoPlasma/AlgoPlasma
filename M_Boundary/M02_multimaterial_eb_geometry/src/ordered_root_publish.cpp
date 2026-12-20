// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_root_support_detail.hpp"
#include <algorithm>
#include <map>
namespace algoplasma::geometry::implicit::detail {
void ordered_publish(OrderedBuilder& b,ImplicitTopologyData& out){
    auto& w=b.w();const auto context=std::shared_ptr<const OrderedRootContext>(b.context);const auto& c=*context;
    const auto cellid=ImplicitTopologyAccess::id<ImplicitCellTag>(c.identity,0);
    w.record(4);out.cells.push_back({cellid,b.key("cell"),c.cell,{}});
    for(std::size_t layer=0;layer<3;++layer){
        b.limit(out.fragments.size(),b.request.limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
        auto key=b.key("layer/"+std::to_string(layer));FragmentCellScope scope{Coordinates::XYZ,c.cell,c.lower,c.upper};
        w.record(8);auto volume=ImplicitTopologyAccess::volume(std::make_shared<const FragmentVolumeData>(FragmentVolumeData{key,std::move(scope),OrderedVolumeRef{context,layer}}));
        auto fid=ImplicitTopologyAccess::id<ImplicitFragmentTag>(c.identity,layer);const auto& material=c.layers[layer].interpretation.query;
        w.record(4+material.confirmed_regions.size());out.fragments.push_back({fid,key,cellid,*material.material,material.confirmed_regions,std::move(volume),std::nullopt,{}});b.relation();out.cells[0].fragments.push_back(fid);
    }
    std::map<std::size_t,std::size_t> features;
    for(std::size_t i=0;i<c.features.size();++i){const auto& feature=c.features[i];if(!feature.physical)continue;
        b.limit(out.features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
        auto fid=ImplicitTopologyAccess::id<ImplicitFeatureTag>(c.identity,out.features.size());w.record(5);auto geometry=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{feature.key,OrderedFeatureRef{context,i}}));features.emplace(i,out.features.size());out.features.push_back({fid,feature.key,feature.dimension,std::move(geometry),{},{},{},{},{},{}});
    }
    auto append=[&](auto& table,const auto& value){for(const auto& old:table){w.comparison();if(old==value)return;}b.relation();table.push_back(value);};
    for(std::size_t i=0;i<c.faces.size();++i){const auto& face=c.faces[i];
        std::optional<GridFaceKey> grid;if(face.plane)grid=c.planes[*face.plane].grid_face;
        w.record(8);auto data=std::make_shared<const PreparationFaceData>(PreparationFaceData{nullptr,{i},face.key,OrderedFaceRef{context,i},grid,c.cell,std::nullopt,c.definition_identity});auto geometry=BoundaryAccess::face(data);
        ImplicitFaceDirection direction;direction.kind=face.source?ImplicitDirectionKind::SourceGradient:ImplicitDirectionKind::GridAxis;
        if(face.source){w.record(c.sources[*face.source].id.value.size()+1);direction.source=c.sources[*face.source].id;}
        else direction.axis=c.planes[*face.plane].chart.normal_axis;
        auto fid=ImplicitTopologyAccess::id<ImplicitFaceTag>(c.identity,i);auto role=face.source?FaceRole::MaterialInterface:FaceRole::PhysicalExterior;
        ImplicitFaceRecord record{fid,face.key,geometry,role,std::move(direction),{},face.tags,{},{},{}};
        for(unsigned side=0;side<2;++side){record.sides[side].sigma=side==0?1:-1;if(!face.layers[side])continue;auto fragment=out.fragments[*face.layers[side]].id;record.sides[side].kind=ImplicitSideKind::Fragment;record.sides[side].fragment=fragment;
            b.limit(out.incidences.size(),b.request.limits.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");auto iid=ImplicitTopologyAccess::id<ImplicitIncidenceTag>(c.identity,out.incidences.size());w.record();out.incidences.push_back({iid,fragment,fid,side,record.sides[side].sigma});b.relation();out.fragments[fragment.ordinal()].incidences.push_back(iid);
        }
        auto support=geometry.finite_support();std::map<std::size_t,ImplicitEdgeUseId> uses;
        for(std::size_t cy=0;cy<face.cycles.size();++cy)for(std::size_t ui=0;ui<face.cycles[cy].size();++ui){auto oi=face.cycles[cy][ui];const auto& occurrence=c.occurrences[oi];auto feature=out.features[features.at(occurrence.feature)].id;auto uid=ImplicitTopologyAccess::id<ImplicitEdgeUseTag>(c.identity,out.edge_uses.size());w.record();out.edge_uses.push_back({uid,fid,feature,std::nullopt,std::nullopt,std::nullopt,support.cycle_use(cy,ui)});b.relation(3);record.edge_uses.push_back(uid);out.features[feature.ordinal()].edge_uses.push_back(uid);uses.emplace(oi,uid);}
        for(const auto& point:face.point_uses){const auto& occurrence=c.occurrences[point.occurrence];auto feature=out.features[features.at(occurrence.feature)].id;auto uid=ImplicitTopologyAccess::id<ImplicitPointUseTag>(c.identity,out.point_uses.size());w.record(3);auto generic=FiniteAccess::occurrence(support,3,0,point.occurrence);
            auto canonical_end=[&](std::size_t edge){const auto& curve=c.features[c.occurrences[edge].feature];for(std::size_t end=0;end<curve.endpoints.size();++end){w.comparison();if(curve.endpoints[end]==occurrence.feature)return end;}fail("ORDERED_BRANCH_ENDPOINT","actual point is not a canonical end occurrence of this complete curve","ordered publication");};
            out.point_uses.push_back({uid,fid,feature,std::nullopt,false,{{uses.at(point.incoming),canonical_end(point.incoming)},{uses.at(point.outgoing),canonical_end(point.outgoing)}},std::nullopt,std::nullopt,generic});b.relation(3);record.point_uses.push_back(uid);out.features[feature.ordinal()].point_uses.push_back(uid);
        }
        w.record();out.faces.push_back(std::move(record));
    }
    for(const auto& row:features){auto& formal=out.features[row.second];const auto& raw=c.features[row.first];
        for(auto endpoint:raw.endpoints)append(formal.boundary_features,out.features[features.at(endpoint)].id);
        for(auto use:formal.edge_uses)append(formal.faces,out.edge_uses[use.ordinal()].face);
        for(auto use:formal.point_uses)append(formal.faces,out.point_uses[use.ordinal()].face);
    }
    // A physical endpoint's closure includes the incident curves' faces; no
    // endpoint-only face is leaked into the relative interior of a curve.
    for(auto& curve:out.features)if(curve.dimension==1)for(auto endpoint:curve.boundary_features){auto& point=out.features[endpoint.ordinal()];for(auto face:curve.faces)append(point.faces,face);}
    for(auto& feature:out.features)for(auto face:feature.faces)for(const auto& side:out.faces[face.ordinal()].sides)if(side.fragment)append(feature.fragments,*side.fragment);
    for(const auto& face:out.faces){unsigned sides=0;for(const auto& side:face.sides)if(side.fragment){++sides;support_internal::require(side.fragment->ordinal()<3,"ORDERED_FORMAL_SIDE","actual ordered layer fragment side required");}support_internal::require(sides==(face.role==FaceRole::MaterialInterface?2u:1u),"ORDERED_FORMAL_FACE","formal face must have the complete real sides");for(auto u:face.edge_uses){const auto& use=out.edge_uses[u.ordinal()];support_internal::require(use.face==face.id&&use.finite_occurrence&&use.finite_occurrence->dimension()==1,"ORDERED_FORMAL_USE","actual owning curve occurrence required");}}
    for(const auto& use:out.point_uses){support_internal::require(use.finite_occurrence&&use.finite_occurrence->dimension()==0&&use.branches.size()==2,"ORDERED_FORMAL_POINT","physical point use requires actual owning point and both branch occurrences");for(const auto& branch:use.branches){const auto& edge=out.edge_uses.at(branch.use.ordinal());const auto& curve=out.features.at(edge.feature.ordinal());support_internal::require(edge.face==use.face&&branch.end_occurrence<curve.boundary_features.size()&&curve.boundary_features[branch.end_occurrence]==use.feature,"ORDERED_BRANCH_ENDPOINT","point branches must resolve their actual canonical complete-curve endpoint");}}
    auto add=[&](const std::string& text){auto bytes=w.sum(text.size(),w.sum(std::to_string(text.size()).size(),1));support_internal::require(bytes<=b.request.limits.maximum_signature_characters-out.signature.size(),"TOPOLOGY_SIGNATURE_BUDGET","signature quota before append");w.record(bytes);out.signature+=std::to_string(text.size())+":"+text;};
    add(*c.identity);for(const auto& f:out.fragments){add(f.key);add(f.material.value);for(const auto& r:f.region_tags)add(r.value);}for(const auto& f:out.faces){add(f.key);for(const auto& s:f.sides){add(s.fragment?std::to_string(s.fragment->ordinal()):"exterior");add(std::to_string(s.sigma));}}
    for(const auto& f:out.features){add(f.key);for(auto p:f.boundary_features)add(std::to_string(p.ordinal()));}for(const auto& use:out.edge_uses){add(std::to_string(use.face.ordinal()));add(std::to_string(use.feature.ordinal()));auto original=use.finite_occurrence->legacy_area_boundary();add(std::to_string(original->entity()));}for(const auto& use:out.point_uses){add(std::to_string(use.face.ordinal()));add(std::to_string(use.feature.ordinal()));}
}
Result<ImplicitTopologyOutcome> ordered_topology_with_work(const CheckedDefinition& definition,const MaterialTopologyRequest& request,AnalysisWork& work,const AnalysisConsumption& before){
    ImplicitTopologyOutcome out;ImplicitTopologyFailure failure;failure.stage="ordered original source proofs";
    if(geometry_internal::stopped(work)){failure.kind=ImplicitTopologyFailureKind::BudgetExhausted;if(work.failure)failure.diagnostics.push_back(*work.failure);out.failures.push_back(std::move(failure));out.consumption=difference(work.used,before);return success(std::move(out));}
    try{
        AnalysisScope scope(work);OrderedBuilder b(definition,request,work);auto& c=*b.context;
        b.grid=material_grid(definition,request,b.w());b.limit(0,request.limits.maximum_cells,"TOPOLOGY_CELL_BUDGET");c.cell={request.grid.id,request.grid.version,request.grid.layer,request.grid.first_cell};failure.cell=c.cell;
        for(unsigned a=0;a<3;++a){c.lower[a]=request.grid.edges[a][0];c.upper[a]=request.grid.edges[a][1];}
        auto original=material_identity(definition,request,b.grid,b.w(),c.definition_identity);b.w().record(b.w().sum(original->size(),128));c.identity=std::make_shared<const std::string>(checked_key({*original,"finite-material-support-v1"},request.limits.maximum_identity_characters));
        const auto cell_before=work.used;
        auto phase=[&](std::size_t index,const auto& function){auto start=std::chrono::steady_clock::now();auto used=work.used;function();b.profile.seconds[index]=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();b.profile.consumption[index]=difference(work.used,used);};
        phase(0,[&]{ordered_sources(b,failure.diagnostics);});failure.stage="ordered joint six-face partition";phase(1,[&]{ordered_faces(b);});failure.stage="ordered actual boundary coverage";phase(2,[&]{ordered_boundaries(b);});failure.stage="ordered canonical publication";
        b.w().record();auto data=std::make_shared<ImplicitTopologyData>();phase(3,[&]{ordered_publish(b,*data);});
        b.w().record();data->input=std::make_shared<const ImplicitTopologyInput>(definition,OrderedTopologyBackend{request,b.grid,b.context,b.profile},c.identity);
        if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
        auto cell_used=difference(work.used,cell_before);b.w().record(4);auto execution=std::make_shared<FaceExecutionData>();execution->cells.requested_workers=request.worker_count;execution->cells.effective_workers=1;execution->cells.actual_workers=1;execution->cells.total_tasks=1;execution->cells.started_tasks=1;execution->cells.succeeded_tasks=1;execution->cells.worker_tasks={1};execution->cells.states={{0,1,FaceTaskState::Succeeded}};execution->cells.consumption=cell_used;execution->total=difference(work.used,before);execution->serial=difference(execution->total,cell_used);out.execution_report=FacesAccess::report(execution);
        data->used=difference(work.used,before);out.snapshot=ImplicitTopologyAccess::snapshot(std::move(data));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});failure.diagnostics.push_back(e.diagnostic);if(work.failure&&work.failure->code!=e.diagnostic.code)failure.diagnostics.push_back(*work.failure);failure.kind=topology_failure_kind(failure.diagnostics);out.failures.push_back(std::move(failure));}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
