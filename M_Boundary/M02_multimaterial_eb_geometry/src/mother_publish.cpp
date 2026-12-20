// SPDX-License-Identifier: GPL-3.0-only
#include "mother_topology_detail.hpp"
#include "local_cell_analysis_detail.hpp"
#include "regular_double_cap_mother.hpp"
#include <algorithm>
#include <map>
namespace algoplasma::geometry::implicit::detail {
namespace {
void signature(std::string& out,const std::string& value,MotherBuilder& b){
    const auto cost=mother_sum(value.size(),24);const auto prefix=std::to_string(value.size());
    if(b.public_options&&!b.public_options->join_context)b.limit(mother_sum(mother_sum(out.size(),value.size()),prefix.size()+1),
        b.public_options->policy.maximum_signature_characters,"TOPOLOGY_SIGNATURE_BUDGET");
    else b.limit(mother_sum(out.size(),cost),b.request.limits.signature_bytes,"MOTHER_SIGNATURE_BUDGET");
    mother_record(b.work,cost);out+=prefix;out+=':';out+=value;
}
ImplicitTopologyFailureKind mother_failure_kind(const std::vector<Diagnostic>& diagnostics){
    const auto kind=topology_failure_kind(diagnostics);
    if(kind!=ImplicitTopologyFailureKind::GeometryInvariant||diagnostics.empty())return kind;
    const auto& code=diagnostics.front().code;
    if(code=="MOTHER_PURPOSE"||code=="MOTHER_VERSION"||code=="MOTHER_ROOT_SCOPE")return ImplicitTopologyFailureKind::Input;
    if(code=="MOTHER_SCOPE_OUTSIDE")return ImplicitTopologyFailureKind::Unsupported;
    return kind;
}
}
void mother_publish(MotherBuilder& b,const AnalysisConsumption& before){
    mother_check(b.work);const auto context=std::shared_ptr<const MotherGeometryContext>(b.geometry);const auto& c=*context;
    const auto* entry=b.public_options;
    if(entry)b.limit(c.faces.size(),entry->policy.boundary.preparation.maximum_faces,"BOUNDARY_FACE_BUDGET");
    std::size_t relations=0;
    const auto relation=[&](std::size_t count=1){
        if(!entry)return;
        relations=mother_sum(relations,count);
        b.limit(relations,entry->policy.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
    };
    const auto append=[&](auto& values,const auto& value){
        for(const auto& old:values){charge_node();if(old==value)return;}
        relation();mother_record(b.work,1);values.push_back(value);
    };
    mother_record(b.work,2);auto data=std::make_shared<ImplicitTopologyData>();auto& out=*data;
    auto cell=ImplicitTopologyAccess::id<ImplicitCellTag>(c.identity,0);mother_record(b.work,24);out.cells.push_back({cell,"mother-cell",c.root.cell,{}});
    for(std::size_t i=0;i<c.volumes.size();++i){
        const auto& raw=c.volumes[i];const auto& source=b.source.bodies()[i];mother_string(b.work,raw.key);mother_record(b.work,8);
        auto volume=ImplicitTopologyAccess::volume(std::make_shared<const FragmentVolumeData>(FragmentVolumeData{raw.key,c.root,OrderedVolumeRef(MotherVolumeAddress{context,i})}));
        auto id=ImplicitTopologyAccess::id<ImplicitFragmentTag>(c.identity,i);mother_string(b.work,source.material.value);
        std::vector<RegionTag> regions;for(const auto& piece:source.pieces)for(const auto& tag:b.source.source().fragments()[piece.source.ordinal()].region_tags){bool exists=false;for(const auto& old:regions){charge_node();exists|=old==tag;}if(!exists){mother_string(b.work,tag.value);regions.push_back(tag);}}
        relation();mother_record(b.work,2);out.fragments.push_back({id,raw.key,cell,source.material,std::move(regions),std::move(volume),std::nullopt,{}});out.cells[0].fragments.push_back(id);
    }
    mother_record(b.work,c.features.size());std::vector<std::optional<std::size_t>> features(c.features.size());
    std::size_t vertices=0,curves=0,charts=0;
    for(std::size_t i=0;i<c.features.size();++i)if(c.features[i].published){
        if(entry){
            const auto& boundary=entry->policy.boundary;
            b.limit(mother_sum(out.features.size(),1),entry->policy.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
            if(c.features[i].finite.dimension==0)b.limit(++vertices,boundary.maximum_vertices,"COMPLEX_VERTEX_BUDGET");
            else {
                b.limit(++curves,boundary.maximum_curves,"COMPLEX_CURVE_BUDGET");
                for(const auto& span:c.features[i].spans){
                    charge_node();charts=mother_sum(charts,c.source->curves().at(span.source_curve).charts().size());
                    b.limit(charts,boundary.maximum_charts,"COMPLEX_CHART_BUDGET");
                }
            }
        }
        b.limit(mother_sum(out.features.size(),1),b.request.limits.features,"MOTHER_FEATURE_BUDGET");const auto& f=c.features[i].finite;mother_record(b.work,6);mother_string(b.work,f.key);
        auto geometry=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{f.key,OrderedFeatureRef(MotherFeatureAddress{context,i})}));
        auto id=ImplicitTopologyAccess::id<ImplicitFeatureTag>(c.identity,out.features.size());features[i]=out.features.size();out.features.push_back({id,f.key,f.dimension,std::move(geometry),{},{},{},{},{},{}});
    }
    std::size_t physical_patches=0,restrictions=0,walks=0,walk_uses=0;
    for(std::size_t i=0;i<c.faces.size();++i){
        const auto& face=c.faces[i];const auto& annotation=b.annotations[i];mother_record(b.work,12);mother_string(b.work,face.finite.key);
        if(entry){
            const auto& preparation=entry->policy.boundary.preparation;
            walks=mother_sum(walks,face.finite.cycles.size());
            b.limit(walks,preparation.maximum_walks,"BOUNDARY_WALK_BUDGET");
            for(const auto& cycle:face.finite.cycles){
                charge_node();walk_uses=mother_sum(walk_uses,cycle.size());
                b.limit(walk_uses,preparation.maximum_walk_uses,"BOUNDARY_WALK_USE_BUDGET");
            }
        }
        std::optional<GridFaceKey> wall;
        if(entry&&face.root_plane){
            const auto plane=*face.root_plane;const auto axis=static_cast<int>(plane/2);
            std::array<std::int64_t,2> tangent;std::size_t t=0;
            for(int a=0;a<3;++a)if(a!=axis)tangent[t++]=c.root.cell.index[a];
            mother_string(b.work,c.root.cell.grid);mother_string(b.work,c.root.cell.version);
            wall=GridFaceKey{c.root.cell.grid,c.root.cell.version,c.root.cell.layer,axis,
                c.root.cell.index[axis]+static_cast<std::int64_t>(plane%2),tangent};
            b.limit(++physical_patches,entry->policy.boundary.preparation.faces.maximum_patches,"FACE_PATCH_BUDGET");
        }
        auto geometry=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{nullptr,{i},face.finite.key,OrderedFaceRef(MotherFaceAddress{context,i}),std::move(wall),c.root.cell,std::nullopt,c.definition_identity}));
        auto id=ImplicitTopologyAccess::id<ImplicitFaceTag>(c.identity,i);if(annotation.direction.source)mother_string(b.work,annotation.direction.source->value);mother_record(b.work,annotation.tags.size());for(const auto& t:annotation.tags)mother_string(b.work,t.value);
        ImplicitFaceRecord record{id,face.finite.key,geometry,annotation.role,annotation.direction,{},annotation.tags,{},{},{}};
        for(int side=0;side<2;++side){record.sides[side].sigma=annotation.sigma[side];if(!annotation.volumes[side])continue;const auto volume=*annotation.volumes[side];mother_require(volume<out.fragments.size(),"MOTHER_FORMAL_SIDE","actual parent body required");auto fragment=out.fragments[volume].id;record.sides[side].kind=ImplicitSideKind::Fragment;record.sides[side].fragment=fragment;
            b.limit(mother_sum(out.incidences.size(),1),b.request.limits.incidences,"MOTHER_INCIDENCE_BUDGET");relation(2);mother_record(b.work,2);auto incidence=ImplicitTopologyAccess::id<ImplicitIncidenceTag>(c.identity,out.incidences.size());out.incidences.push_back({incidence,fragment,id,unsigned(side),annotation.sigma[side]});out.fragments[volume].incidences.push_back(incidence);
        }
        auto support=geometry.finite_support();std::map<std::size_t,ImplicitEdgeUseId> edge_uses;
        for(std::size_t cycle=0;cycle<face.finite.cycles.size();++cycle)for(std::size_t u=0;u<face.finite.cycles[cycle].size();++u){
            auto oi=face.finite.cycles[cycle][u];const auto& occurrence=c.occurrences[oi];mother_require(features.at(occurrence.feature).has_value(),"MOTHER_FORMAL_FEATURE","formal boundary must name an actual published physical feature");const auto feature=out.features[*features[occurrence.feature]].id;
            if(entry){
                const auto& limits=entry->policy.boundary;
                b.limit(mother_sum(out.edge_uses.size(),1),limits.maximum_uses,"COMPLEX_USE_BUDGET");
                for(auto use:occurrence.source_uses){
                    charge_node();restrictions=mother_sum(restrictions,c.source->face_uses().at(use.value).pieces.size());
                    b.limit(restrictions,limits.maximum_restrictions,"COMPLEX_RESTRICTION_BUDGET");
                }
            }
            relation(3);
            b.limit(mother_sum(out.edge_uses.size(),1),b.request.limits.occurrences,"MOTHER_OCCURRENCE_BUDGET");mother_record(b.work,4);const auto uid=ImplicitTopologyAccess::id<ImplicitEdgeUseTag>(c.identity,out.edge_uses.size());out.edge_uses.push_back({uid,id,feature,std::nullopt,std::nullopt,std::nullopt,support.cycle_use(cycle,u)});record.edge_uses.push_back(uid);out.features[feature.ordinal()].edge_uses.push_back(uid);edge_uses.emplace(oi,uid);
        }
        for(const auto& point:face.finite.point_uses){
            const auto& occurrence=c.occurrences[point.occurrence];mother_require(features.at(occurrence.feature).has_value(),"MOTHER_FORMAL_POINT","physical point occurrence requires a published actual source vertex");const auto feature=out.features[*features[occurrence.feature]].id;
            const auto& incoming=c.occurrences[point.incoming];const auto& outgoing=c.occurrences[point.outgoing];
            auto incoming_end=incoming.parameter_direction>0?1u:0u,outgoing_end=outgoing.parameter_direction>0?0u:1u;
            mother_require(c.features[incoming.feature].finite.endpoints.at(incoming_end)==occurrence.feature&&c.features[outgoing.feature].finite.endpoints.at(outgoing_end)==occurrence.feature,"MOTHER_BRANCH_ENDPOINT","both true branch end occurrences must resolve this physical point");
            if(entry)b.limit(mother_sum(out.point_uses.size(),1),entry->policy.boundary.maximum_point_uses,"COMPLEX_POINT_USE_BUDGET");
            relation(5);
            b.limit(mother_sum(out.point_uses.size(),1),b.request.limits.occurrences,"MOTHER_OCCURRENCE_BUDGET");mother_record(b.work,7);auto uid=ImplicitTopologyAccess::id<ImplicitPointUseTag>(c.identity,out.point_uses.size());
            out.point_uses.push_back({uid,id,feature,std::nullopt,false,{{edge_uses.at(point.incoming),incoming_end},{edge_uses.at(point.outgoing),outgoing_end}},std::nullopt,std::nullopt,FiniteAccess::occurrence(support,3,0,point.occurrence)});record.point_uses.push_back(uid);out.features[feature.ordinal()].point_uses.push_back(uid);
        }
        mother_record(b.work,1);out.faces.push_back(std::move(record));
    }
    for(std::size_t raw=0;raw<c.features.size();++raw)if(features[raw]){
        auto& feature=out.features[*features[raw]];const auto& geometry=c.features[raw];
        for(auto point:geometry.finite.endpoints){mother_require(features.at(point).has_value(),"MOTHER_FORMAL_ENDPOINT","all complete curve ends must be actual published vertices");relation();mother_record(b.work,1);feature.boundary_features.push_back(out.features[*features[point]].id);}
        for(auto use:feature.edge_uses)append(feature.faces,out.edge_uses[use.ordinal()].face);
        for(auto use:feature.point_uses)append(feature.faces,out.point_uses[use.ordinal()].face);
    }
    for(const auto& curve:out.features)if(curve.dimension==1)for(auto endpoint:curve.boundary_features)for(auto face:curve.faces)append(out.features[endpoint.ordinal()].faces,face);
    for(auto& feature:out.features)for(auto face:feature.faces)for(const auto& side:out.faces[face.ordinal()].sides)if(side.fragment)append(feature.fragments,*side.fragment);
    // Transport every genuine native chart and end occurrence. Native chart
    // limits stay in their exact physical parameter; only complete traversal
    // order/direction changes. An internal child end is never a formal end.
    for(std::size_t feature=0;feature<c.features.size();++feature){
        const auto& full=c.features[feature];if(!full.published||full.finite.dimension!=1)continue;
        std::size_t chart=0;
        for(std::size_t span=0;span<full.spans.size();++span){
            const auto& piece=full.spans[span];const auto& raw=c.source->curves().at(piece.source_curve);
            for(std::size_t step=0;step<raw.charts().size();++step){
                const auto native=piece.direction>0?step:raw.charts().size()-1-step;
                MotherSourceChartMapping map;map.source_curve=piece.source_curve;map.source_chart=native;map.feature=feature;map.chart=chart++;map.direction=piece.direction;
                if(!full.closed&&raw.end_occurrences())for(std::size_t end=0;end<2;++end){const auto& original=(*raw.end_occurrences())[end];if(original.chart!=native)continue;
                    std::optional<std::size_t> formal;
                    if(span==0&&end==std::size_t(piece.direction>0?0:1))formal=0;
                    if(span+1==full.spans.size()&&end==std::size_t(piece.direction>0?1:0))formal=1;
                    if(formal)map.formal_end[original.end==ChartEnd::Lower?0:1]=formal;
                }
                b.relation(1);b.mapping->charts.push_back(std::move(map));
            }
        }
    }
    auto chart_map=[&](std::size_t curve,std::size_t chart)->const MotherSourceChartMapping*{
        for(const auto& map:b.mapping->charts){charge_node();if(map.source_curve==curve&&map.source_chart==chart)return &map;}return nullptr;
    };
    auto append_target=[&](MotherSourceOccurrenceMapping& row,MotherOccurrenceTarget target){b.relation(1);row.targets.push_back(std::move(target));};
    auto edge_target=[&](MotherSourceOccurrenceMapping& row,std::size_t edge,std::optional<std::size_t> end,std::optional<BoundaryRestriction> restriction){
        const auto& original=b.source.source().edge_uses().at(edge);mother_require(original.original_use.has_value(),"MOTHER_MAPPING_SOURCE_USE","actual source formal edge must retain its geometric original use");
        const auto use=original.original_use->value;const auto& raw=c.source->face_uses().at(use);const auto curve=raw.curve.id().value;
        auto one=[&](std::size_t native,std::optional<ChartEnd> limit){
            MotherOccurrenceTarget target;target.source_edge=edge;target.face=b.mapping->face_to_parent.at(original.face.ordinal());target.occurrence=c.source_use_occurrence.at(use);target.chart_end=limit;
            if(restriction){target.restriction=restriction->id().value;target.finite_restriction=*restriction;}
            if(const auto* map=chart_map(curve,native)){
                // This factor transports the complete source traversal only.
                // The native chart and restriction retain their own orientation
                // factors for converting an actual input parameter or walk.
                target.feature=map->feature;target.chart=map->chart;target.parameter_direction=map->direction;
                if(limit){target.end=map->formal_end[*limit==ChartEnd::Lower?0:1];if(!target.end)target.kind=MotherMappingKind::CurveInterior;}
                if(!target.occurrence)target.kind=MotherMappingKind::FaceInterior;
            }else target.kind=target.face?MotherMappingKind::FaceInterior:MotherMappingKind::InternalFace;
            append_target(row,std::move(target));
        };
        if(end){mother_require(raw.curve.end_occurrences().has_value()&&*end<2,"MOTHER_MAPPING_SOURCE_END","actual Open source curve end occurrence required");const auto& endpoint=(*raw.curve.end_occurrences())[*end];one(endpoint.chart,endpoint.end);}
        else if(restriction)one(restriction->chart_index(),{});
        else for(std::size_t chart=0;chart<raw.curve.charts().size();++chart)one(chart,{});
    };
    auto point_target=[&](MotherSourceOccurrenceMapping& row,std::size_t point){
        const auto& original=b.source.source().point_uses().at(point);mother_require(original.original_use.has_value(),"MOTHER_MAPPING_SOURCE_POINT","actual source point must retain its geometric fan occurrence");
        const auto& raw=c.source->point_uses().at(original.original_use->value);MotherOccurrenceTarget target;target.source_point=point;target.face=b.mapping->face_to_parent.at(original.face.ordinal());target.feature=c.point_parent.at(raw.vertex.id().value);target.occurrence=c.source_point_occurrence.at(raw.id.value);
        if(!target.face)target.kind=MotherMappingKind::InternalFace;
        else if(!target.feature)target.kind=MotherMappingKind::FaceInterior;
        else if(c.features[*target.feature].finite.dimension==1)target.kind=MotherMappingKind::CurveInterior;
        append_target(row,std::move(target));
    };
    // The original row and all ordered target/restriction multiplicities are
    // retained, in addition to their typed geometric mother destinations.
    b.limit(b.source.occurrences().size(),b.request.limits.occurrences,"MOTHER_OCCURRENCE_BUDGET");mother_record(b.work,b.source.occurrences().size());
    for(std::size_t i=0;i<b.source.occurrences().size();++i){
        const auto& original=b.source.occurrences()[i];MotherSourceOccurrenceMapping row;row.source=i;row.face=b.mapping->face_to_parent.at(original.face);
        b.relation(mother_sum(original.edge_targets.size(),mother_sum(original.point_targets.size(),original.restrictions.size())));row.edge_targets=original.edge_targets;row.point_targets=original.point_targets;row.restrictions=original.restrictions;
        if(original.disposition==SubblockFaceDisposition::Internal)row.kind=MotherMappingKind::InternalFace;
        if(original.kind==SubblockOccurrenceKind::NativeWalkUse){
            for(auto restriction:original.restrictions){const BoundaryRestriction* matched=nullptr;for(const auto& coverage:c.source->coverage())for(const auto& candidate:coverage.open_intervals){charge_node();if(candidate.id().value==restriction)matched=&candidate;}mother_require(matched!=nullptr,"MOTHER_NATIVE_RESTRICTION_MAPPING","original restriction must belong to the actual complete source coverage");const auto& piece=*matched;bool found=false;
                for(auto edge:original.edge_targets){const auto& source=b.source.source().edge_uses()[edge];const auto& use=c.source->face_uses()[source.original_use->value];
                    for(const auto& actual:use.pieces){charge_node();if(actual.id()==piece.id()){edge_target(row,edge,{},piece);found=true;}}
                }
                mother_require(found,"MOTHER_NATIVE_RESTRICTION_MAPPING","every original native finite restriction needs all actual formal target occurrences");
            }
            if(original.restrictions.empty())for(auto edge:original.edge_targets)edge_target(row,edge,{},{});
        }else if(original.edge_use)edge_target(row,*original.edge_use,original.end,{});
        for(auto point:original.point_targets)point_target(row,point);
        if(original.point_use)point_target(row,*original.point_use);
        if(row.targets.size()==1){const auto& target=row.targets[0];row.feature=target.feature;row.occurrence=target.occurrence;row.chart=target.chart;row.end=target.end;row.parameter_direction=target.parameter_direction;row.kind=target.kind;}
        else if(row.targets.empty()&&row.face)row.kind=MotherMappingKind::FaceInterior;
        b.mapping->occurrences.push_back(std::move(row));
    }
    b.mapping->pieces_reserved=b.pieces;b.mapping->relations_reserved=b.relations;b.mapping->queue_reserved=b.queued;b.mapping->proofs_reserved=b.proof_count;
    using Request=std::variant<ImplicitTopologyRequest,MaterialTopologyRequest>;
    std::shared_ptr<const Request> request;
    if(entry&&!entry->join_context){
        const auto& policy=entry->policy;
        local_cell_internal::account_grid(policy.boundary.preparation.faces.grid);
        mother_string(b.work,policy.version);mother_string(b.work,policy.boundary.preparation.faces.geometry_version);
        mother_string(b.work,policy.boundary.preparation.faces.source.value);mother_record(b.work,64);
        request=entry->material?std::make_shared<const Request>(*entry->material):std::make_shared<const Request>(policy);
    }
    mother_record(b.work,1);b.mapping->geometry=context;mother_string(b.work,b.request.version);mother_record(b.work,4);out.input=std::make_shared<const ImplicitTopologyInput>(c.definition,MotherTopologyBackend{b.request,b.mapping,std::move(request)},c.identity);
    signature(out.signature,*c.identity,b);for(const auto& f:out.fragments){signature(out.signature,f.key,b);signature(out.signature,f.material.value,b);}for(const auto& f:out.faces){signature(out.signature,f.key,b);for(const auto& s:f.sides){signature(out.signature,s.fragment?std::to_string(s.fragment->ordinal()):"exterior",b);signature(out.signature,std::to_string(s.sigma),b);}}
    for(const auto& f:out.features){signature(out.signature,f.key,b);for(auto endpoint:f.boundary_features)signature(out.signature,std::to_string(endpoint.ordinal()),b);}for(const auto& use:out.edge_uses){signature(out.signature,std::to_string(use.face.ordinal()),b);signature(out.signature,std::to_string(use.feature.ordinal()),b);}
    if(entry&&entry->initial_execution)reserve_tensor_execution_report(*entry->initial_execution,b.work);
    mother_check(b.work);out.used=difference(b.work.used,before);b.snapshot=ImplicitTopologyAccess::snapshot(std::move(data));
}
static Result<ImplicitTopologyOutcome> build_with_work(const SubblockAggregationRef& source,const MotherTopologyRequest& request,
    AnalysisWork& work,const MotherPublicOptions* entry){
    const auto before=work.used;ImplicitTopologyOutcome out;ImplicitTopologyFailure stopped;stopped.stage="mother source admission";
    try{
        mother_check(work);AnalysisScope scope(work);MotherBuilder builder(source,request,work,entry);mother_sources(builder);stopped.stage="mother complete positive-dimensional face gluing";mother_faces(builder);stopped.stage="mother maximal physical skeleton and sectors";mother_skeleton(builder);stopped.stage="mother canonical formal publication";mother_publish(builder,entry?entry->start:before);mother_check(work);out.snapshot=std::move(builder.snapshot);
        if(entry&&entry->join_context)*entry->join_context=std::move(builder.geometry);
        if(entry&&entry->join_capacity){
            entry->join_capacity->proofs-=builder.proof_count;
            entry->join_capacity->candidates-=builder.mapping->compatible_pairs.size();
        }
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<ImplicitTopologyOutcome>(e);
        if(!work.failure&&e.diagnostic.code=="COMPLEX_PROOF_BUDGET")work.failure=e.diagnostic;
        stopped.diagnostics.push_back(e.diagnostic);
        if(work.failure&&(work.failure->code!=e.diagnostic.code||work.failure->location!=e.diagnostic.location))stopped.diagnostics.push_back(*work.failure);
        stopped.kind=mother_failure_kind(stopped.diagnostics);out.failures.push_back(std::move(stopped));
    }
    out.consumption=difference(work.used,before);return success(std::move(out));
}
Result<ImplicitTopologyOutcome> build_mother_topology_with_work(const SubblockAggregationRef& source,
    const MotherTopologyRequest& request,AnalysisWork& work){return build_with_work(source,request,work,nullptr);}
Result<ImplicitTopologyOutcome> build_public_tensor_mother_with_work(const SubblockAggregationRef& source,
    const MotherTopologyRequest& request,AnalysisWork& work,const MotherPublicOptions& entry){
    return build_with_work(source,request,work,&entry);
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
