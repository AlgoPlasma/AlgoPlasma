// SPDX-License-Identifier: GPL-3.0-only
#include "material_topology_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Work;
std::string component_key(const PiecewiseComponentsRef& owner,std::size_t i,Work& w){
    const auto& native=owner.structure();const auto& c=owner.components().at(i);std::vector<std::string> parts;w.record(c.boundary_patches.size());
    for(auto pi:c.boundary_patches){w.node();const auto& p=native.patches().at(pi);std::string key;for(const auto& q:p.plane){w.record(q.size()+24);key+=std::to_string(q.size())+":"+q;}for(const auto& cy:p.cycles){w.node();if(cy.isolated_vertex){for(const auto& q:native.vertices().at(*cy.isolated_vertex).point){w.record(q.size()+24);key+=std::to_string(q.size())+":"+q;}}for(auto ei:cy.edges){w.node();const auto& e=native.edges().at(ei);for(const auto& q:native.vertices().at(e.source).point){w.record(q.size()+24);key+=std::to_string(q.size())+":"+q;}}}parts.push_back(std::move(key));}
    std::sort(parts.begin(),parts.end(),[&](const auto& a,const auto& b){w.comparison();return a<b;});std::string key=owner.material_owner().material(owner.material_index()).id().value;for(const auto& p:parts){w.record(p.size()+24);key+=std::to_string(p.size())+":"+p;}return key;
}
std::map<std::pair<std::size_t,std::size_t>,std::vector<RegionTag>> component_regions(MaterialGraphBuilder& b){
    auto& w=b.w();const auto& s=b.geometry->support;std::map<std::pair<std::size_t,std::size_t>,std::vector<RegionTag>> result;
    // Complete C4 breakset faces separate every full-dimensional sign chamber.
    // Each nonempty bounded chamber has a facet. Its certified two-sided germ
    // therefore supplies an actual original C1 interpretation in that chamber.
    // This keeps restored same-material Regions local to their real component.
    // Uniform material labelling needs no additional point locations. Each
    // full-dimensional sign chamber already owns a unique original region.
    // Keep germ queries for materials whose region varies among chambers.
    std::map<std::string,std::optional<RegionTag>> single;
    for(const auto& chamber:s.material_owner().sign_cells()){
        w.node();
        if(!chamber.has_three_dimensional_interior)continue;
        const auto& query=chamber.original_interpretation.query;
        support_internal::require(query.material&&query.confirmed_regions.size()==1,
            "TOPOLOGY_REGION_GERM","an interior sign chamber needs one original region");
        const auto& tag=query.confirmed_regions.front();
        w.record(2+query.material->value.size()+tag.value.size());
        auto [i,inserted]=single.emplace(query.material->value,tag);
        if(!inserted&&i->second&&i->second->value!=tag.value)i->second.reset();
    }
    for(const auto& cell:s.cells()){
        w.node();
        if(!cell.two_sided)continue;
        for(const auto& side:cell.two_sided->sides){
            w.node();
            if(!side.component)continue;
            const auto& component=*side.component;
            const auto& owner=s.component_owners().at(component.owner_slot);
            const auto support=owner.material_owner().material(owner.material_index());
            const auto& material=support.id();
            auto key=std::make_pair(component.owner_slot,component.component);
            w.comparison();
            const auto found=single.find(material.value);
            if(found!=single.end()&&found->second){
                if(!result.count(key)){
                    w.record(1+found->second->value.size());
                    result[key].push_back(*found->second);
                }
                continue;
            }
            auto q=piecewise_material_query_with_work(s.material_owner(),w.codec(side.germ),b.work);
            support_internal::require(q.state==PiecewiseMaterialPointState::Interior&&q.original_interpretation.has_value(),
                "TOPOLOGY_REGION_GERM","certified body germ must retain its actual original interpretation");
            support_internal::require(q.material==material,"TOPOLOGY_REGION_OWNER",
                "original Region germ belongs to a different material component");
            for(const auto& tag:q.original_interpretation->query.confirmed_regions){
                w.record();result[key].push_back(tag);
            }
        }
    }
    for(auto& row:result){auto& a=row.second;std::sort(a.begin(),a.end(),[&](const auto& x,const auto& y){w.comparison();return x.value<y.value;});a.erase(std::unique(a.begin(),a.end()),a.end());}return result;
}
}
std::string material_component_key(const PiecewiseComponentsRef& o,std::size_t i,geometry_internal::Work& w){return component_key(o,i,w);}
std::map<std::pair<std::size_t,std::size_t>,std::vector<RegionTag>> material_component_regions(MaterialGraphBuilder& b){return component_regions(b);}
void material_publish(MaterialGraphBuilder& b,ImplicitTopologyData& out){
    auto& w=b.w();const auto& s=b.geometry->support;const auto& limits=b.request.limits;
    auto append_relation=[&](auto& table,const auto& value){for(const auto& old:table){w.comparison();if(old==value)return;}b.relation();table.push_back(value);};
    std::map<std::size_t,ImplicitFaceId> published_cells;
    auto cell_id=ImplicitTopologyAccess::id<ImplicitCellTag>(b.identity,0);w.record();out.cells.push_back({cell_id,cell_address(b.cell),b.cell,{}});
    struct FragmentSeed {std::size_t owner=0,component=0;std::string key;};std::vector<FragmentSeed> seeds;
    for(std::size_t oi=0;oi<s.component_owners().size();++oi){const auto& owner=s.component_owners()[oi];for(std::size_t ci=0;ci<owner.components().size();++ci){w.node();b.limit(seeds.size(),limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");w.record();seeds.push_back({oi,ci,component_key(owner,ci,w)});}}
    std::sort(seeds.begin(),seeds.end(),[&](const auto& a,const auto& c){w.comparison();return a.key<c.key;});auto regions=component_regions(b);
    for(const auto& seed:seeds){w.node();const auto& owner=s.component_owners()[seed.owner];const auto material=owner.material_owner().material(owner.material_index()).id();auto key=material_entity_key(b,checked_key({"fragment",seed.key},limits.maximum_identity_characters),w);w.record(3);auto vd=std::make_shared<const PiecewiseVolumeData>(PiecewiseVolumeData{owner.component(seed.component),key,b.cell,{seed.owner,seed.component},material});auto volume=PiecewiseGeometryAccess::volume(vd);FragmentCellScope scope;scope.cell=b.cell;for(unsigned a=0;a<3;++a){scope.lower[a]=b.request.grid.edges[a][0];scope.upper[a]=b.request.grid.edges[a][1];}auto formal_volume=ImplicitTopologyAccess::volume(std::make_shared<const FragmentVolumeData>(FragmentVolumeData{key,scope,volume}));auto fid=ImplicitTopologyAccess::id<ImplicitFragmentTag>(b.identity,out.fragments.size());w.record(3);b.fragments.emplace(std::make_pair(seed.owner,seed.component),out.fragments.size());out.fragments.push_back({fid,key,cell_id,material,regions[{seed.owner,seed.component}],std::move(formal_volume),std::nullopt,{}});b.relation();out.cells[0].fragments.push_back(fid);}
    std::set<std::size_t> selected_features;
    for(const auto& g:b.groups){const auto& raw=b.geometry->faces[g.geometry_face];for(const auto& cy:raw.cycles)for(auto oi:cy.uses){w.node();const auto& o=b.geometry->occurrences[oi];w.record(3);selected_features.insert(o.feature);for(auto pi:o.endpoint_occurrences)selected_features.insert(b.geometry->occurrences[pi].feature);}for(auto pi:raw.isolated){w.record();selected_features.insert(b.geometry->occurrences[pi].feature);}for(auto fi:raw.internal_features){w.record();selected_features.insert(fi);}}
    for(std::size_t fi=0;fi<b.geometry->features.size();++fi){w.node();if(!b.geometry->features[fi].independent_contact_pairs.empty()){w.record();selected_features.insert(fi);}}
    // Endpoint ownership follows actual C4 vertex/edge incidence, not a search
    // for equal coordinates or an invented two-endpoint curve contract.
    for(std::size_t vi=0;vi<s.vertices().size();++vi){w.node();if(b.geometry->suppressed_vertices[vi])continue;for(auto ei:s.vertices()[vi].incident_edges){w.node();auto ef=b.geometry->edge_features[ei];if(ef&&selected_features.count(*ef)){w.record();selected_features.insert(*b.geometry->vertex_features[vi]);break;}}}
    std::vector<std::size_t> feature_order;w.record(selected_features.size());for(auto fi:selected_features)feature_order.push_back(fi);std::sort(feature_order.begin(),feature_order.end(),[&](auto a,auto c){w.comparison();return b.geometry->features[a].key<b.geometry->features[c].key;});std::map<std::size_t,std::size_t> feature_map;
    for(auto fi:feature_order){w.node();b.limit(out.features.size(),limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");const auto& record=b.geometry->features[fi];auto geometry=PiecewiseGeometryAccess::feature(b.geometry,fi);w.record(3);auto formal=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{record.key,geometry}));auto fid=ImplicitTopologyAccess::id<ImplicitFeatureTag>(b.identity,out.features.size());feature_map.emplace(fi,out.features.size());out.features.push_back({fid,record.key,record.dimension,std::move(formal),{},{},{},{},{},{}});}
    auto fragment=[&](const ComponentAddress& a){auto p=b.fragments.find({a.owner_slot,a.component});support_internal::require(p!=b.fragments.end(),"TOPOLOGY_COMPONENT_OWNER","actual C4 component is absent from fragment table");return out.fragments[p->second].id;};
    for(const auto& g:b.groups){w.node();auto geometry=geometry_internal::freeze_face(b.geometry,g.geometry_face,w);auto direction=material_direction(b,g,geometry);w.record();auto data=std::make_shared<const PreparationFaceData>(PreparationFaceData{nullptr,{g.geometry_face},geometry.key(),geometry,g.grid_face,b.cell,std::nullopt,b.definition_identity});auto face_geometry=BoundaryAccess::face(data);auto faceid=ImplicitTopologyAccess::id<ImplicitFaceTag>(b.identity,out.faces.size());for(auto ci:g.cells){w.record();published_cells.emplace(ci,faceid);}ImplicitFaceRecord f{faceid,geometry.key(),std::move(face_geometry),g.role,std::move(direction),{},g.tags,{},{},{}};
        for(unsigned side=0;side<2;++side){w.node();f.sides[side].sigma=side==0?1:-1;if(g.sides[side]){f.sides[side].kind=ImplicitSideKind::Fragment;f.sides[side].fragment=fragment(*g.sides[side]);b.limit(out.incidences.size(),limits.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");auto iid=ImplicitTopologyAccess::id<ImplicitIncidenceTag>(b.identity,out.incidences.size());w.record(2);out.incidences.push_back({iid,*f.sides[side].fragment,faceid,side,f.sides[side].sigma});b.relation();out.fragments[f.sides[side].fragment->ordinal()].incidences.push_back(iid);}}
        auto feature=[&](std::size_t fi)->ImplicitFeatureRecord&{return out.features.at(feature_map.at(fi));};
        for(const auto& cy:geometry.boundary_cycles()){std::vector<ImplicitEdgeUseId> uses;w.record(cy.uses.size());for(const auto& o:cy.uses){w.node();auto& ft=feature(o.record().feature);auto uid=ImplicitTopologyAccess::id<ImplicitEdgeUseTag>(b.identity,out.edge_uses.size());b.relation(3);out.edge_uses.push_back({uid,faceid,ft.id,std::nullopt,o});ft.edge_uses.push_back(uid);f.edge_uses.push_back(uid);uses.push_back(uid);}
            for(std::size_t i=0;i<cy.uses.size();++i){w.node();const auto& o=cy.uses[i];auto pi=o.record().endpoint_occurrences[0];auto occurrence=PiecewiseGeometryAccess::occurrence(b.geometry,pi);auto& ft=feature(occurrence.record().feature);const auto& previous=cy.uses[(i+cy.uses.size()-1)%cy.uses.size()];const auto& previous_end=b.geometry->occurrences[previous.record().endpoint_occurrences[1]];support_internal::require(previous_end.feature==occurrence.record().feature,"TOPOLOGY_POINT_SECTOR","joined boundary sector endpoints must retain the same actual C4 vertex");auto uid=ImplicitTopologyAccess::id<ImplicitPointUseTag>(b.identity,out.point_uses.size());b.relation(5);out.point_uses.push_back({uid,faceid,ft.id,std::nullopt,false,{{uses[(i+uses.size()-1)%uses.size()],1},{uses[i],0}},occurrence});ft.point_uses.push_back(uid);f.point_uses.push_back(uid);}
        }
        for(const auto& p:geometry.isolated_boundary_points()){w.node();auto& ft=feature(p.occurrence.record().feature);auto uid=ImplicitTopologyAccess::id<ImplicitPointUseTag>(b.identity,out.point_uses.size());b.relation(3);out.point_uses.push_back({uid,faceid,ft.id,std::nullopt,true,{},p.occurrence});ft.point_uses.push_back(uid);f.point_uses.push_back(uid);}
        for(const auto& ref:geometry.internal_features()){w.record(2);auto& ft=feature(ref.ordinal());b.relation();f.internal_features.push_back(ft.id);append_relation(ft.faces,faceid);}w.record();out.faces.push_back(std::move(f));
    }
    auto unique=[&](auto& values){std::sort(values.begin(),values.end(),[&](auto a,auto c){w.comparison();return a.ordinal()<c.ordinal();});values.erase(std::unique(values.begin(),values.end()),values.end());};
    for(auto& ft:out.features){w.node();
        const auto* actual=ft.geometry.piecewise_support();support_internal::require(actual,"TOPOLOGY_FEATURE_BACKEND","published feature requires its actual complete geometry");
        auto attach=[&](const std::vector<std::size_t>& cells){for(auto ci:cells){w.node();auto found=published_cells.find(ci);if(found!=published_cells.end())append_relation(ft.faces,found->second);}};
        // Edges use ONLY their own finite fan. Endpoint-only face incidence
        // belongs to the point feature and must not leak along an entire curve.
        if(ft.dimension==1){for(const auto& segment:actual->record().segments)for(auto ei:segment.backing_edges){w.node();attach(s.edges().at(ei).incident_surface_cells);}}
        else for(auto vi:actual->record().backing_vertices){w.node();attach(s.vertices().at(vi).incident_surface_cells);}
        for(auto uid:ft.edge_uses){append_relation(ft.faces,out.edge_uses[uid.ordinal()].face);}for(auto uid:ft.point_uses){append_relation(ft.faces,out.point_uses[uid.ordinal()].face);}unique(ft.faces);for(auto faceid:ft.faces)for(const auto& side:out.faces[faceid.ordinal()].sides)if(side.fragment){append_relation(ft.fragments,*side.fragment);}const auto* pw=ft.geometry.piecewise_support();support_internal::require(pw,"TOPOLOGY_FEATURE_BACKEND","new feature must retain its actual complete piecewise support");for(auto pair:pw->record().independent_contact_pairs){w.record(3);auto a=fragment({pair.first.owner_slot,pair.first.component}),c=fragment({pair.second.owner_slot,pair.second.component});if(c.ordinal()<a.ordinal())std::swap(a,c);b.relation();ft.contact_pairs.emplace_back(a,c);append_relation(ft.fragments,a);append_relation(ft.fragments,c);}unique(ft.fragments);}
    for(std::size_t vi=0;vi<s.vertices().size();++vi){if(b.geometry->suppressed_vertices[vi])continue;auto pf=b.geometry->vertex_features[vi];if(!pf||!feature_map.count(*pf))continue;auto vid=out.features[feature_map.at(*pf)].id;for(auto ei:s.vertices()[vi].incident_edges){auto ef=b.geometry->edge_features[ei];if(ef&&feature_map.count(*ef)){auto& e=out.features[feature_map.at(*ef)];append_relation(e.boundary_features,vid);}}}for(auto& f:out.features)unique(f.boundary_features);
    // New backend validation is intentionally independent of the legacy
    // BoundaryComplex invariants, especially contact-only feature fragments.
    for(const auto& f:out.faces){w.node();unsigned body=0;for(const auto& side:f.sides){if(side.fragment){++body;support_internal::require(side.fragment->ordinal()<out.fragments.size(),"TOPOLOGY_SIDE_OWNER","fragment side out of range");}}support_internal::require(body==(f.role==FaceRole::PhysicalExterior?1u:2u),"TOPOLOGY_SIDE_COUNT","physical face has incomplete actual side identities");}
    auto add=[&](const std::string& x){auto n=w.sum(x.size(),w.sum(std::to_string(x.size()).size(),1));support_internal::require(n<=limits.maximum_signature_characters-out.signature.size(),"TOPOLOGY_SIGNATURE_BUDGET","signature character limit before append");w.record(n);out.signature+=std::to_string(x.size())+":"+x;};
    add(*b.identity);for(const auto& f:out.fragments){add(f.key);for(const auto& r:f.region_tags)add(r.value);}for(const auto& f:out.faces){add(f.key);for(const auto& side:f.sides){add(side.fragment?std::to_string(side.fragment->ordinal()):"exterior");add(std::to_string(side.sigma));}for(const auto& a:f.direction.piecewise->bindings()){add(std::to_string(a.piece));add(std::to_string(a.source));add(a.original_source.value);add(std::to_string(a.source_to_face_sign));}}for(const auto& u:out.edge_uses){add(std::to_string(u.face.ordinal()));add(std::to_string(u.feature.ordinal()));const auto& p=u.piecewise_occurrence->record();add(std::to_string(p.surface_cell));add(std::to_string(p.chart));add(std::to_string(p.cycle));add(std::to_string(p.cycle_occurrence));add(std::to_string(p.halfedge));add(std::to_string(p.sector));add(std::to_string(p.direction));add(std::to_string(u.piecewise_occurrence->atomic_occurrence_count()));for(std::size_t i=0;i<u.piecewise_occurrence->atomic_occurrence_count();++i){auto atom=u.piecewise_occurrence->atomic_occurrence(i);const auto& r=atom.record();add(std::to_string(r.surface_cell));add(std::to_string(r.chart));add(std::to_string(r.cycle));add(std::to_string(r.cycle_occurrence));add(std::to_string(r.halfedge));add(std::to_string(r.sector));add(std::to_string(r.direction));}}for(const auto& u:out.point_uses){add(std::to_string(u.face.ordinal()));add(std::to_string(u.feature.ordinal()));add(std::to_string(u.piecewise_occurrence->ordinal()));const auto& occurrence=u.piecewise_occurrence->record();add(occurrence.junction_vertex?std::to_string(*occurrence.junction_vertex):"original-point");for(auto ci:occurrence.incident_surface_cells)add(std::to_string(ci));for(const auto& p:u.branches){add(std::to_string(p.use.ordinal()));add(std::to_string(p.end_occurrence));}}for(const auto& f:out.features){add(f.key);for(auto p:f.contact_pairs){add(std::to_string(p.first.ordinal()));add(std::to_string(p.second.ordinal()));}}
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 19:28 +0800 | Kunpeng Zhong | edit (Codex-assisted)
