// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_topology_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
template<class Id> bool contains_id(const std::vector<Id>& entries,Id id) {
    for(const auto& entry:entries) {charge_node();if(entry==id)return true;}
    return false;
}
template<class Id> void unique_relation(TopologyBuilder& b,std::vector<Id>& target,Id id) {
    if(!contains_id(target,id)) {
        b.relation();target.push_back(std::move(id));
    }
}
template<class Id> void sort_ids(std::vector<Id>& ids) {
    std::sort(ids.begin(),ids.end(),[](auto a,auto c){return a.ordinal()<c.ordinal();});
}
void features(TopologyBuilder& b) {
    const auto& vertices=b.complex().vertices();
    const auto& curves=b.complex().curves();
    charge_record(vertices.size());b.vertex_map.resize(vertices.size());
    charge_record(curves.size());b.curve_map.resize(curves.size());
    struct Seed {bool curve;std::size_t index;std::string key;};
    std::vector<Seed> seeds;
    for(std::size_t i=0;i<vertices.size();++i) {
        b.limit(seeds.size(),b.request().maximum_features,"TOPOLOGY_FEATURE_BUDGET");
        charge_record();seeds.push_back({false,i,b.key({"feature","point",vertices[i].key()})});
    }
    for(std::size_t i=0;i<curves.size();++i) {
        b.limit(seeds.size(),b.request().maximum_features,"TOPOLOGY_FEATURE_BUDGET");
        charge_record();seeds.push_back({true,i,b.key({"feature","curve",curves[i].key()})});
    }
    std::sort(seeds.begin(),seeds.end(),[](const auto& a,const auto& c){return a.key<c.key;});
    for(const auto& seed:seeds) {
        charge_node();
        auto index=b.out.features.size();
        auto support=seed.curve?feature_geometry(b.out.input->identity,curves[seed.index],b.request().maximum_identity_characters,b.single_source()!=nullptr):feature_geometry(b.out.input->identity,vertices[seed.index],b.request().maximum_identity_characters,b.single_source()!=nullptr);
        charge_record();
        b.out.features.push_back({b.id<ImplicitFeatureTag>(index),seed.key,seed.curve?1:0,std::move(support),{},{},{},{},{}});
        (seed.curve?b.curve_map:b.vertex_map).at(seed.index)=index;
    }
    for(std::size_t i=0;i<curves.size();++i) {
        auto& feature=b.out.features.at(b.curve_map[i]);
        if(auto ends=curves[i].end_occurrences())for(const auto& endpoint:*ends) {
            b.relation();feature.boundary_features.push_back(b.id<ImplicitFeatureTag>(b.vertex_map.at(endpoint.vertex.id().value)));
        }
    }
}
void incidences(TopologyBuilder& b) {
    for(const auto& face:b.out.faces) for(std::size_t slot=0;slot<2;++slot) {
        charge_node();
        const auto& side=face.sides[slot];
        if(side.kind==ImplicitSideKind::Exterior) continue;
        b.limit(b.out.incidences.size(),b.request().maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");
        auto id=b.id<ImplicitIncidenceTag>(b.out.incidences.size());
        charge_record();b.out.incidences.push_back({id,*side.fragment,face.id,slot,side.sigma});
        b.relation();b.out.fragments.at(side.fragment->ordinal()).incidences.push_back(id);
    }
}
void uses(TopologyBuilder& b) {
    const auto& source=b.complex().face_uses();
    charge_record(source.size());
    std::vector<const FaceBoundaryUse*> sorted;
    sorted.reserve(source.size());
    for(const auto& use:source) sorted.push_back(&use);
    std::sort(sorted.begin(),sorted.end(),[](auto a,auto c){return a->occurrence<c->occurrence;});
    charge_record(source.size());
    std::vector<std::size_t> edge_map(source.size());
    for(const auto* use:sorted) {
        charge_node();
        auto face=b.id<ImplicitFaceTag>(b.face_map.at(use->face.id().value));
        auto feature=b.id<ImplicitFeatureTag>(b.curve_map.at(use->curve.id().value));
        auto id=b.id<ImplicitEdgeUseTag>(b.out.edge_uses.size());
        b.relation();b.out.edge_uses.push_back({id,face,feature,use->id});
        edge_map.at(use->id.value)=id.ordinal();
        b.relation();b.out.faces[face.ordinal()].edge_uses.push_back(id);
        b.relation();b.out.features[feature.ordinal()].edge_uses.push_back(id);
    }
    const auto& points=b.complex().point_uses();
    charge_record(points.size());
    std::vector<const FacePointUse*> point_order;
    point_order.reserve(points.size());
    for(const auto& use:points) point_order.push_back(&use);
    std::sort(point_order.begin(),point_order.end(),[](auto a,auto c){return a->occurrence<c->occurrence;});
    for(const auto* use:point_order) {
        charge_node();
        auto face=b.id<ImplicitFaceTag>(b.face_map.at(use->face.id().value));
        auto feature=b.id<ImplicitFeatureTag>(b.vertex_map.at(use->vertex.id().value));
        auto id=b.id<ImplicitPointUseTag>(b.out.point_uses.size());
        std::vector<ImplicitPointBranch> branches;
        for(auto original:use->branches) {
            auto branch=b.id<ImplicitEdgeUseTag>(edge_map.at(original.use.value));
            const auto& actual=b.out.edge_uses.at(branch.ordinal());
            b.require(actual.face==face,"TOPOLOGY_BRANCH_FACE","a point sector branch must belong to its actual original face occurrence");
            const auto& boundary=b.out.features[actual.feature.ordinal()].boundary_features;
            b.require(original.end_occurrence<boundary.size()&&boundary[original.end_occurrence]==feature,"TOPOLOGY_BRANCH_VERTEX","a point sector branch must name its actual endpoint occurrence");
            b.relation();branches.push_back({branch,original.end_occurrence});
        }
        b.relation();b.out.point_uses.push_back({id,face,feature,use->id,use->isolated,std::move(branches)});
        b.relation();b.out.faces[face.ordinal()].point_uses.push_back(id);
        b.relation();b.out.features[feature.ordinal()].point_uses.push_back(id);
    }
}
}
void topology_publish(TopologyBuilder& b) {
    features(b);incidences(b);uses(b);
    for(auto& feature:b.out.features) {
        charge_node();
        for(auto id:feature.edge_uses) {charge_node();unique_relation(b,feature.faces,b.out.edge_uses[id.ordinal()].face);}
        for(auto id:feature.point_uses) {charge_node();unique_relation(b,feature.faces,b.out.point_uses[id.ordinal()].face);}
        sort_ids(feature.faces);
        for(auto id:feature.faces) for(const auto& side:b.out.faces[id.ordinal()].sides) {
            charge_node();
            if(side.fragment) unique_relation(b,feature.fragments,*side.fragment);
        }
        sort_ids(feature.fragments);
    }
}
void topology_validate(TopologyBuilder& b) {
    const auto& assembly=b.complex().preparation().assembly();
    b.require(b.out.cells.size()==assembly.cells().size(),"TOPOLOGY_CELL_COVERAGE","all original cells must be present exactly once");
    b.require(b.out.fragments.size()==b.regions.size(),"TOPOLOGY_VOLUME_COVERAGE","all original cell regions must map to one formal fragment");
    b.require(b.out.faces.size()==b.complex().preparation().faces().size(),"TOPOLOGY_FACE_COVERAGE","all original geometric faces must be present exactly once");
    b.require(b.out.edge_uses.size()==b.complex().face_uses().size() && b.out.point_uses.size()==b.complex().point_uses().size(),
        "TOPOLOGY_USE_COVERAGE","every original boundary occurrence requires one actual formal use");
    for(const auto& cell:b.out.cells) {
        charge_node();b.require(!cell.fragments.empty(),"TOPOLOGY_CELL_EMPTY","accepted physical cell has no actual volume");
        for(auto id:cell.fragments) {charge_node();b.require(b.out.fragments.at(id.ordinal()).cell==cell.id,"TOPOLOGY_CELL_MEMBER","cell membership and fragment ownership disagree");}
    }
    std::size_t incidence=0;
    for(const auto& face:b.out.faces) {
        charge_node();
        b.require(face.sides[0].sigma==1 && face.sides[1].sigma==-1,"TOPOLOGY_SIDE_ORIENTATION","every face must expose both explicit opposite incidence directions");
        std::size_t actual=0;
        for(std::size_t i=0;i<2;++i) {
            charge_node();
            const auto& side=face.sides[i];
            b.require((side.kind==ImplicitSideKind::Fragment)==side.fragment.has_value(),"TOPOLOGY_EXTERIOR_REFERENCE","only an actual fragment side can hold a formal volume reference");
            if(side.fragment) {
                b.require(side.fragment->ordinal()<b.out.fragments.size(),"TOPOLOGY_SIDE_REFERENCE","actual side points outside the current graph");
                const auto& record=b.out.incidences.at(incidence++);
                b.require(record.face==face.id && record.fragment==*side.fragment && record.side==i && record.sigma==side.sigma,
                    "TOPOLOGY_INCIDENCE_SOURCE","every real side must have exactly its derived incidence");
                ++actual;
            }
        }
        b.require(actual>0 && (actual==1)==(face.role==FaceRole::PhysicalExterior),"TOPOLOGY_FACE_ROLE","physical exterior role must agree with the unique actual side table");
        if(face.role==FaceRole::OrdinaryChannel) {
            b.require(face.direction.kind==ImplicitDirectionKind::GridAxis && actual==2,"TOPOLOGY_CHANNEL_DIRECTION","ordinary channel requires two real positive-axis sides");
            b.require(b.out.fragments[face.sides[0].fragment->ordinal()].material==b.out.fragments[face.sides[1].fragment->ordinal()].material,
                "TOPOLOGY_CHANNEL_MATERIAL","ordinary channel can join only the same actual material");
        }
        if(face.direction.kind==ImplicitDirectionKind::SourceGradient)
            b.require(face.direction.source && *face.direction.source==b.request().boundary.preparation.faces.source && !face.direction.axis,
                "TOPOLOGY_GRADIENT_SOURCE","source normal must retain the actual original three-dimensional source");
        else b.require(face.direction.axis && !face.direction.source && face.surface_tags.empty(),"TOPOLOGY_GRID_DIRECTION","nonzero grid patches have grid direction and no zero-surface tags");
        b.require(!face.edge_uses.empty() || !face.point_uses.empty(),"TOPOLOGY_FACE_BOUNDARY","formal face must retain its complete actual original boundary");
    }
    b.require(incidence==b.out.incidences.size(),"TOPOLOGY_INCIDENCE_COUNT","no fictitious exterior incidence may be published");
    charge_record(b.complex().face_uses().size());std::vector<bool> seen_edges(b.complex().face_uses().size(),false);
    charge_record(b.complex().point_uses().size());std::vector<bool> seen_points(b.complex().point_uses().size(),false);
    for(const auto& use:b.out.edge_uses) {
        charge_node();
        b.require(use.original_use && use.original_use->value<seen_edges.size(),"TOPOLOGY_ORIGINAL_EDGE_USE","formal edge use lacks its actual original occurrence");
        auto original=use.original_use->value;
        b.require(!seen_edges[original],"TOPOLOGY_DUPLICATE_EDGE_USE","one original occurrence cannot map to two formal uses");
        seen_edges[original]=true;
        const auto& source=b.complex().face_uses()[original];
        const auto& face=b.out.faces.at(use.face.ordinal());
        const auto& feature=b.out.features.at(use.feature.ordinal());
        b.require(source.face.id()==face.geometry.id() && feature.geometry.boundary_curve() &&
            feature.geometry.boundary_curve()->key()==source.curve.key(),"TOPOLOGY_EDGE_USE_SOURCE","formal use must retain the original face and complete canonical curve");
        b.require(contains_id(face.edge_uses,use.id) && contains_id(feature.edge_uses,use.id),"TOPOLOGY_EDGE_USE_INDEX","derived edge-use indexes disagree with the actual occurrence");
    }
    for(const auto& use:b.out.point_uses) {
        charge_node();
        b.require(use.original_use && use.original_use->value<seen_points.size(),"TOPOLOGY_ORIGINAL_POINT_USE","formal point use lacks its actual original occurrence");
        auto original=use.original_use->value;
        b.require(!seen_points[original],"TOPOLOGY_DUPLICATE_POINT_USE","one original point occurrence cannot map to two formal uses");
        seen_points[original]=true;
        const auto& source=b.complex().point_uses()[original];
        const auto& face=b.out.faces.at(use.face.ordinal());
        const auto& feature=b.out.features.at(use.feature.ordinal());
        b.require(source.face.id()==face.geometry.id() && feature.geometry.boundary_vertex() &&
            feature.geometry.boundary_vertex()->key()==source.vertex.key(),"TOPOLOGY_POINT_USE_SOURCE","point sector must retain its original face and canonical point");
        b.require(use.isolated==source.isolated && use.branches.size()==source.branches.size(),"TOPOLOGY_POINT_SECTOR_SOURCE","isolated status and every original local branch must be preserved");
        b.require(contains_id(face.point_uses,use.id) && contains_id(feature.point_uses,use.id),"TOPOLOGY_POINT_USE_INDEX","derived point-use indexes disagree with the actual occurrence");
        for(std::size_t i=0;i<use.branches.size();++i) {
            charge_node();const auto& branch=b.out.edge_uses.at(use.branches[i].use.ordinal());
            b.require(branch.face==use.face && branch.original_use && *branch.original_use==source.branches[i].use&&use.branches[i].end_occurrence==source.branches[i].end_occurrence,"TOPOLOGY_POINT_BRANCH_SOURCE","formal branch must be the exact original sector occurrence on the same face");
            const auto& ends=b.out.features.at(branch.feature.ordinal()).boundary_features;auto endpoint=use.branches[i].end_occurrence;
            b.require(endpoint<ends.size()&&ends[endpoint]==use.feature,"TOPOLOGY_POINT_BRANCH_ENDPOINT","formal branch must name the correct actual endpoint occurrence");
        }
    }
    for(const auto& feature:b.out.features) {
        charge_node();
        b.require(feature.dimension==feature.geometry.dimension() && !feature.faces.empty(),"TOPOLOGY_FEATURE_SOURCE","feature dimension and complete actual use closure must agree");
        for(auto face:feature.faces) for(const auto& side:b.out.faces[face.ordinal()].sides) {
            charge_node();
            if(side.fragment) b.require(contains_id(feature.fragments,*side.fragment),
                "TOPOLOGY_FRAGMENT_CLOSURE","feature fragment closure must contain every actual side of every face use");
        }
        for(auto fragment:feature.fragments) {
            bool present=false;
            for(auto face:feature.faces) for(const auto& side:b.out.faces[face.ordinal()].sides) {charge_node();present|=side.fragment==fragment;}
            b.require(present,"TOPOLOGY_FALSE_CLOSURE","low-dimensional closure must not invent a fragment");
        }
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
