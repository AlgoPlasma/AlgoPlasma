// SPDX-License-Identifier: GPL-3.0-only
#include "mother_topology_detail.hpp"
#include "oblique_affine_support.hpp"
#include "cartesian_cell_detail.hpp"
#include "single_source_material_quota.hpp"
#include "signed_factor_plane.hpp"
#include <limits>
namespace algoplasma::geometry::implicit::detail {
void mother_check(AnalysisWork& work){
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);
}
void mother_require(bool condition,const char* code,const char* message){
    if(!condition)fail(code,message,"mother topology");
}
std::size_t mother_sum(std::size_t a,std::size_t b){
    if(b>std::numeric_limits<std::size_t>::max()-a)fail("MOTHER_RECORD_OVERFLOW","size sum overflow before allocation","mother capacity");
    return a+b;
}
void mother_record(AnalysisWork& work,std::size_t count){mother_check(work);charge_record(count);}
void mother_string(AnalysisWork& work,const std::string& value){mother_record(work,mother_sum(1,value.size()));}
void MotherBuilder::limit(std::size_t count,std::size_t maximum,const char* code){mother_check(work);if(count>maximum){if(!work.failure)work.failure=Diagnostic{code,"explicit mother capacity exhausted before allocation","mother capacity"};fail(work.failure->code,work.failure->message,work.failure->location);}}
void MotherBuilder::proof(){limit(mother_sum(proof_count,1),request.limits.proofs,public_options?"COMPLEX_PROOF_BUDGET":"MOTHER_PROOF_BUDGET");++proof_count;}
// Pieces count newly retained immutable support handles: all actual body
// VolumeSupport members and the complete original finite-face inventory.
// Relations count new persistent address links. Queue counts cumulative
// reservations of transient traversal/index entries (no refunded allowance).
void MotherBuilder::reserve_pieces(std::size_t n){auto next=mother_sum(pieces,n);limit(next,request.limits.pieces,"MOTHER_PIECE_BUDGET");mother_record(work,n);pieces=next;}
void MotherBuilder::relation(std::size_t n){auto next=mother_sum(relations,n);limit(next,request.limits.relations,"MOTHER_RELATION_BUDGET");mother_record(work,n);relations=next;}
void MotherBuilder::queue(std::size_t n){auto next=mother_sum(queued,n);limit(next,request.limits.queue,"MOTHER_QUEUE_BUDGET");mother_record(work,n);queued=next;}

namespace {
void descriptor_cost(const ExactGridDescriptor& grid,AnalysisWork& work){
    mother_record(work,32);mother_string(work,grid.original.id);mother_string(work,grid.original.version);
    for(int a=0;a<3;++a){
        mother_record(work,mother_sum(grid.original.edges[a].size(),grid.exact_edges[a].size()));
        for(const auto& s:grid.original.edges[a])mother_string(work,s);
        for(const auto& s:grid.exact_edges[a])mother_string(work,s);
    }
}
void append_identity(std::string& key,const std::string& token,MotherBuilder& b){
    const auto size=mother_sum(mother_sum(key.size(),token.size()),24);
    const auto prefix=std::to_string(token.size());
    if(b.public_options&&!b.public_options->join_context)b.limit(mother_sum(mother_sum(key.size(),token.size()),prefix.size()+1),
        b.public_options->policy.maximum_identity_characters,"TOPOLOGY_IDENTITY_BUDGET");
    else b.limit(size,b.request.limits.identity_bytes,"MOTHER_IDENTITY_BUDGET");
    mother_string(b.work,token);mother_record(b.work,24);key+=prefix;key+=':';key+=token;
}
}
void mother_sources(MotherBuilder& b){
    mother_check(b.work);
    mother_require(b.request.purpose==MotherPurpose::CompleteSourceRoot,"MOTHER_PURPOSE","explicit complete-source-root purpose required");
    mother_require(!b.request.version.empty()&&b.request.version.size()<=256,"MOTHER_VERSION","bounded nonempty actual mother version required");
    const auto& sub=b.source.input();const auto& source=b.source.source();
    mother_require(sub.analysis_path.empty(),"MOTHER_ROOT_SCOPE","a proper analysis subblock is not a complete source root");
    const auto& complex=subblock_source_complex(source);const auto& assembly=complex.preparation().assembly();const auto& grid=assembly.descriptor();
    mother_require(sub.root.coordinates==Coordinates::XYZ&&!grid.original.periodic&&!grid.original.halo,"MOTHER_ROOT_SCOPE","complete nonperiodic XYZ source root required");
    for(int a=0;a<3;++a){
        charge_node();mother_require(sub.mother.lower[a]==grid.original.first_cell[a]&&sub.mother.upper[a]-sub.mother.lower[a]==std::int64_t(grid.cell_shape[a]),"MOTHER_ROOT_SCOPE","all exact source intervals must be selected");
        mother_require(compare_parameters(sub.root.lower[a],grid.original.edges[a].front())==0&&compare_parameters(sub.root.upper[a],grid.original.edges[a].back())==0,"MOTHER_ROOT_SCOPE","declared root and complete source physical box differ");
    }
    mother_require(sub.cells.size()==grid.cell_count&&sub.selected_cells.size()==grid.cell_count&&source.cells().size()==grid.cell_count,"MOTHER_COVERAGE","complete accepted tensor source cover required");
    for(const auto& face:b.source.faces())for(const auto& side:face.sides)mother_require(side.kind!=SubblockSideKind::ScopeOutside,"MOTHER_SCOPE_OUTSIDE","unknown outside-scope neighbors cannot become physical exterior");
    b.limit(b.source.bodies().size(),b.request.limits.fragments,"MOTHER_FRAGMENT_BUDGET");
    b.limit(source.fragments().size(),b.request.limits.members,"MOTHER_MEMBER_BUDGET");
    descriptor_cost(grid,b.work);mother_record(b.work,16);
    for(const auto& s:sub.root.lower)mother_string(b.work,s);
    for(const auto& s:sub.root.upper)mother_string(b.work,s);
    mother_string(b.work,sub.root.cell.grid);mother_string(b.work,sub.root.cell.version);
    const auto* entry=b.public_options;
    const auto factor=entry?entry->signed_factor:nullptr;
    const auto& definition=factor?factor->definition:ImplicitTopologyAccess::get(source).input->definition;
    b.geometry=std::make_shared<MotherGeometryContext>(definition,complex,sub.root,grid);
    mother_record(b.work,8);b.mapping=std::make_shared<MotherTopologyMapping>(b.source);
    auto& c=*b.geometry;std::string identity;
    c.signed_factor=factor;
    if(factor)append_identity(identity,entry->material?"signed-factor-material-v1":"signed-factor-implicit-v1",b);
    else if(entry)append_identity(identity,entry->material?"tensor-mother-material-v1":"tensor-mother-implicit-v1",b);
    else append_identity(identity,"mother-topology-v1",b);
    append_identity(identity,entry?entry->policy.version:b.request.version,b);
    if(factor){
        c.definition_identity=source_identity(definition,entry->policy.boundary.preparation.maximum_identity_characters);
        append_identity(identity,*c.definition_identity,b);
    }
    append_identity(identity,b.source.identity_key(),b);
    mother_record(b.work,1);b.identity=std::make_shared<const std::string>(std::move(identity));c.identity=b.identity;
    if(!factor)c.definition_identity=BoundaryAccess::input(complex.preparation())->identity;
    mother_record(b.work,mother_sum(grid.cell_count,b.source.bodies().size()));c.leaves.reserve(grid.cell_count);c.volumes.reserve(b.source.bodies().size());
    for(const auto& leaf:sub.cells){
        charge_node();mother_require(leaf.selected&&leaf.partition.completeness()==LineCompleteness::Complete,"MOTHER_COVERAGE","every closed leaf must be complete and selected");
        const auto& key=source.cells().at(leaf.source.ordinal()).cell;
        mother_string(b.work,key.grid);mother_string(b.work,key.version);mother_record(b.work,leaf.regions.size());
        std::vector<std::size_t> parents;parents.reserve(leaf.regions.size());
        for(auto original:leaf.regions){
            charge_node();mother_require(original<source.fragments().size()&&sub.source_to_body.at(original).has_value(),"MOTHER_VOLUME_COVERAGE","every original region needs its actual parent");
            parents.push_back(*sub.source_to_body[original]);
        }
        if(!leaf.partition.root_surfaces().empty()){
            const auto& range=leaf.partition.source_range();const auto& mono=leaf.partition.monotonicity();
            mother_require(range&&range->domain==Domain::Valid&&range->smoothness==Smoothness::Smooth&&range->derivative&&mono&&(mono->derivative.lower>0||mono->derivative.upper<0),"MOTHER_REGULARITY_UNRESOLVED","source zero patches require full closed-domain C1 and strict original derivative evidence");
        }
        c.leaves.push_back({key,leaf.partition,std::move(parents)});
    }
    b.relation(source.fragments().size());b.mapping->fragment_to_volume.resize(source.fragments().size());
    for(const auto& body:b.source.bodies()){
        charge_node();mother_require(body.id==c.volumes.size()&&!body.pieces.empty(),"MOTHER_VOLUME_COVERAGE","actual connected bodies must keep their canonical complete member list");
        MotherVolumeGeometry volume;mother_record(b.work,32);volume.key="mother-volume:"+std::to_string(body.id);
        b.reserve_pieces(body.pieces.size());b.relation(body.pieces.size());volume.pieces.reserve(body.pieces.size());volume.leaves.reserve(body.pieces.size());
        for(const auto& piece:body.pieces){
            charge_node();const auto* support=piece.support.single_cell_support();mother_require(support&&piece.source.ordinal()<source.fragments().size(),"MOTHER_VOLUME_OWNER","actual source volume support required");
            std::optional<std::size_t> leaf;
            for(std::size_t i=0;i<c.leaves.size();++i){charge_node();if(CellAccess::owned(*support)==CellAccess::get(c.leaves[i].partition).context){mother_require(!leaf,"MOTHER_VOLUME_OWNER","one support context cannot belong to two physical leaves");leaf=i;}}
            mother_require(leaf.has_value()&&support->id()<c.leaves[*leaf].region_volume.size()&&c.leaves[*leaf].region_volume[support->id()]==body.id,"MOTHER_VOLUME_OWNER","source region and immutable geometric parent disagree");
            volume.pieces.push_back(*support);volume.leaves.push_back(*leaf);b.mapping->fragment_to_volume[piece.source.ordinal()]=body.id;
        }
        c.volumes.push_back(std::move(volume));
    }
    const auto count=source.faces().size();b.reserve_pieces(count);b.relation(count);mother_record(b.work,mother_sum(mother_sum(count,count),mother_sum(count,count)));
    c.source_faces.reserve(count);c.face_parent.resize(count);b.source_face_geometry.resize(count);
    b.mapping->face_to_parent.resize(count);
    for(const auto& face:source.faces()){
        charge_node();mother_require(face.id.ordinal()==c.source_faces.size(),"MOTHER_FACE_OWNER","all actual source faces must be imported exactly once");
        b.source_face_geometry[face.id.ordinal()]=c.source_faces.size();
        const auto bind=[&]{c.source_faces.push_back(oblique_internal::original(face.geometry));};
        auto* quota=entry&&(face.geometry.cell_root()||face.geometry.whole_zero())?entry->quota:nullptr;
        if(quota){quota->create_binding(b.work,bind);quota->materialize_binding();}
        else bind();
    }
    // A complete local zero set can contribute no positive-width patch in a
    // neighbouring leaf. Every actual patch that does exist must nevertheless
    // be in the retained source inventory, with its original context and ID.
    for(const auto& leaf:c.leaves)for(const auto& surface:leaf.partition.root_surfaces()){
        std::size_t owners=0;
        for(std::size_t i=0;i<c.source_faces.size();++i){
            charge_node();
            const auto* root=c.source_faces[i].cell_root();
            if(!root||root->id()!=surface.id||CellAccess::owned(*root)!=CellAccess::owned(surface.support))continue;
            mother_require(b.source.faces()[i].disposition==SubblockFaceDisposition::Retained,
                "MOTHER_SOURCE_ROOT_COVERAGE","a genuine zero patch cannot disappear from the complete root inventory");
            ++owners;
        }
        mother_require(owners==1,"MOTHER_SOURCE_ROOT_COVERAGE","each accepted local zero patch needs one actual source geometry owner");
    }
    const auto& curves=complex.curves();const auto& points=complex.vertices();
    const auto features=mother_sum(curves.size(),points.size());b.limit(features,b.request.limits.features,"MOTHER_FEATURE_BUDGET");mother_record(b.work,mother_sum(features,features));c.features.reserve(features);
    c.source_curve_feature.reserve(curves.size());c.source_point_feature.reserve(points.size());
    mother_record(b.work,mother_sum(curves.size(),points.size()));c.curve_parent.resize(curves.size());c.point_parent.resize(points.size());
    mother_record(b.work,curves.size());c.curve_faces.resize(curves.size());
    for(const auto& curve:curves){
        charge_node();MotherFeatureGeometry feature;feature.finite.dimension=1;mother_record(b.work,40);feature.finite.key="source-curve:"+std::to_string(curve.id().value);feature.closed=curve.topology()==CurveTopology::Closed;
        mother_record(b.work,1);feature.spans.push_back({curve.id().value,1});
        if(curve.end_occurrences())for(const auto& e:*curve.end_occurrences()){mother_record(b.work,1);feature.source_ends.push_back(e.vertex.id().value);}
        c.source_curve_feature.push_back(c.features.size());c.features.push_back(std::move(feature));
    }
    for(const auto& point:points){
        charge_node();MotherFeatureGeometry feature;feature.finite.dimension=0;mother_record(b.work,40);feature.finite.key="source-point:"+std::to_string(point.id().value);feature.point=point;
        c.source_point_feature.push_back(c.features.size());c.features.push_back(std::move(feature));
    }
    b.relation(source.features().size());mother_record(b.work,source.features().size());b.source_feature_geometry.resize(source.features().size());b.mapping->feature_to_parent.resize(source.features().size());
    for(const auto& feature:source.features()){
        charge_node();if(auto curve=feature.geometry.boundary_curve())b.source_feature_geometry[feature.id.ordinal()]=c.source_curve_feature.at(curve->id().value);
        else{auto point=feature.geometry.boundary_vertex();mother_require(point!=nullptr,"MOTHER_FEATURE_OWNER","actual source point or complete curve required");b.source_feature_geometry[feature.id.ordinal()]=c.source_point_feature.at(point->id().value);}
    }
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:39 +0800 | Kunpeng Zhong | edit (Codex-assisted)
