// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_grid_detail.hpp"
#include <algorithm>
#include <map>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
namespace {
std::optional<std::pair<SourceId,GridFaceKey>> carrier(const OrderedRootContext& c,const OrderedFeature& feature){
    if(feature.arcs.empty())return {};
    const auto& arc=feature.arcs[0];const auto& plane=c.planes[arc.plane];
    for(const auto& fact:plane.partition.strata()[arc.stratum].signs)if(fact.sign==Sign::Zero)for(const auto& original:plane.partition.planes())if(original.spec.key==fact.trace)return std::make_pair(original.spec.source,plane.grid_face);
    return {};
}
void copy_cost(const OrderedFace& face,geometry_internal::Work& w){
    auto n=w.sum(face.key.size(),64+face.tags.size()+face.isolated.size()+face.point_uses.size()*3);
    for(const auto& tag:face.tags)n=w.sum(n,tag.value.size());
    for(const auto& cycle:face.cycles)n=w.sum(n,cycle.size()+1);
    w.record(n);
}
}
void ordered_grid_features(OrderedGridBuilder& b){
    auto& c=*b.context;auto& data=*b.data;auto& w=b.w();w.record(data.cells.size()*4);b.features.resize(data.cells.size());b.faces.resize(data.cells.size());b.occurrences.resize(data.cells.size());b.plane_offsets.resize(data.cells.size());
    for(std::size_t ci=0;ci<data.cells.size();++ci){const auto& local=*data.cells[ci].geometry;b.plane_offsets[ci]=c.planes.size();w.record(local.planes.size()*1024+local.sources.size()*1024);for(const auto& plane:local.planes)c.planes.push_back(plane);for(const auto& source:local.sources){w.record(source.id.value.size()+source.closed_range.branches.size()*16);c.sources.push_back(source);}w.record(local.features.size());b.features[ci].resize(local.features.size());}
    // Every 0D identity is certified coordinate-by-coordinate by the existing
    // exact joint kernel. Native IDs and isolating bounds are not keys.
    for(std::size_t ci=0;ci<data.cells.size();++ci){const auto& local=*data.cells[ci].geometry;
        for(std::size_t fi=0;fi<local.features.size();++fi){const auto& f=local.features[fi];if(f.dimension!=0)continue;auto point=f.points.at(0);point.plane+=b.plane_offsets[ci];std::optional<std::size_t> found;
            for(std::size_t i=0;i<c.features.size();++i)if(c.features[i].dimension==0&&ordered_points_equal(c,point,c.features[i].points.at(0),b.work,w)){found=i;break;}
            if(!found){b.limit(c.features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");OrderedFeature feature;feature.dimension=0;feature.physical=f.physical;feature.key=b.key("point/donor/"+std::to_string(ci)+"/"+std::to_string(fi));w.record(2);found=c.features.size();c.features.push_back(std::move(feature));data.feature_donors.emplace_back();}
            auto& target=c.features[*found];target.physical|=f.physical;for(auto origin:f.points){w.record();origin.plane+=b.plane_offsets[ci];target.points.push_back(origin);}w.record();data.feature_donors[*found].emplace_back(ci,fi);b.features[ci][fi]=*found;
        }
    }
    w.record(c.features.size());
    std::vector<std::optional<std::pair<SourceId,GridFaceKey>>> carriers(c.features.size());
    for(std::size_t ci=0;ci<data.cells.size();++ci){const auto& local=*data.cells[ci].geometry;
        for(std::size_t fi=0;fi<local.features.size();++fi){const auto& f=local.features[fi];if(f.dimension!=1)continue;w.record(1024);auto original=carrier(local,f);std::array<std::size_t,2> ends{b.features[ci].at(f.endpoints.at(0)),b.features[ci].at(f.endpoints.at(1))};std::optional<std::size_t> found;
            for(std::size_t i=0;i<c.features.size();++i){w.comparison();const auto& g=c.features[i];if(g.dimension!=1||g.parameter_axis!=f.parameter_axis||g.endpoints.size()!=2||g.endpoints[0]!=ends[0]||g.endpoints[1]!=ends[1])continue;if(bool(original)!=bool(carriers[i]))continue;if(original&&!(original->first==carriers[i]->first&&original->second==carriers[i]->second))continue;found=i;break;}
            // Equal endpoints alone do not identify a curved support. A root
            // curve additionally has the same original source and physical
            // plane, hence the unique full graph over this parameter interval.
            if(!found){b.limit(c.features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");OrderedFeature feature;feature.dimension=1;feature.physical=f.physical;feature.parameter_axis=f.parameter_axis;feature.key=b.key("curve/donor/"+std::to_string(ci)+"/"+std::to_string(fi));w.record(4);feature.endpoints={ends[0],ends[1]};found=c.features.size();c.features.push_back(std::move(feature));data.feature_donors.emplace_back();w.record(1024);carriers.push_back(original);}
            auto& target=c.features[*found];for(auto arc:f.arcs){w.record();arc.plane+=b.plane_offsets[ci];for(auto& endpoint:arc.endpoints)endpoint=b.features[ci].at(endpoint);target.arcs.push_back(arc);}w.record();data.feature_donors[*found].emplace_back(ci,fi);b.features[ci][fi]=*found;
        }
    }
    // Import actual faces and occurrences, remapping only their proven common
    // identities. All original native charts and owning raw area uses survive.
    for(std::size_t ci=0;ci<data.cells.size();++ci){const auto& local=*data.cells[ci].geometry;auto face_offset=c.faces.size(),occurrence_offset=c.occurrences.size();w.record(local.faces.size()+local.occurrences.size());b.faces[ci].resize(local.faces.size());b.occurrences[ci].resize(local.occurrences.size());
        for(std::size_t fi=0;fi<local.faces.size();++fi){copy_cost(local.faces[fi],w);auto face=local.faces[fi];face.key=b.key("face/cell/"+std::to_string(ci)+"/"+std::to_string(fi));if(face.plane)*face.plane+=b.plane_offsets[ci];if(face.source)*face.source+=2*ci;w.record(1024);face.lower=local.lower;face.upper=local.upper;
            if(face.source)face.source_indices={*face.source,2*ci+1-(*face.source%2)};else face.source_indices={2*ci,2*ci+1};
            for(auto& layer:face.layers)if(layer)*layer+=3*ci;
            for(auto& cycle:face.cycles)for(auto& occurrence:cycle)occurrence+=occurrence_offset;
            for(auto& point:face.point_uses){point.occurrence+=occurrence_offset;point.incoming+=occurrence_offset;point.outgoing+=occurrence_offset;}
            for(auto& isolated:face.isolated)isolated+=occurrence_offset;
            b.faces[ci][fi]=c.faces.size();c.faces.push_back(std::move(face));
        }
        for(std::size_t oi=0;oi<local.occurrences.size();++oi){const auto& old=local.occurrences[oi];w.record(16+old.original.size()+old.strata.size());auto occurrence=old;occurrence.face+=face_offset;occurrence.donor_face+=face_offset;occurrence.plane+=b.plane_offsets[ci];occurrence.feature=b.features[ci].at(occurrence.feature);for(auto& endpoint:occurrence.endpoint_features)endpoint=b.features[ci].at(endpoint);b.occurrences[ci][oi]=c.occurrences.size();c.occurrences.push_back(std::move(occurrence));}
    }
}
void ordered_grid_faces(OrderedGridBuilder& b){
    auto& c=*b.context;auto& data=*b.data;auto& w=b.w();
    for(std::size_t ci=0;ci<data.cells.size();++ci)for(auto index:b.faces[ci]){const auto& face=c.faces[index];if(face.plane){const auto& key=c.planes[*face.plane].grid_face;auto low=b.grid.original.first_cell[key.axis],high=low+static_cast<std::int64_t>(b.grid.cell_shape[key.axis]);if(key.fixed_index!=low&&key.fixed_index!=high)continue;}b.limit(data.published.size(),b.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");w.record();data.published.push_back({index,ci,{},face.source?FaceRole::MaterialInterface:FaceRole::PhysicalExterior});}
    for(std::size_t si=0;si<data.shared.size();++si){auto& shared=data.shared[si];support_internal::require(shared.equal_complete_domain,"ORDERED_SHARED_CERTIFICATE","both entire donor domains must be proved equal before selection");
        for(std::size_t layer=0;layer<3;++layer){auto negative=b.faces[shared.cells[0]].at(shared.donor_faces[0][layer]),positive=b.faces[shared.cells[1]].at(shared.donor_faces[1][layer]);copy_cost(c.faces[negative],w);auto face=c.faces[negative];w.record(1024);face.key=b.key("shared/"+face_address(shared.face)+"/layer/"+std::to_string(layer));face.layers={3*shared.cells[0]+layer,3*shared.cells[1]+layer};face.source_indices={2*shared.cells[0],2*shared.cells[0]+1,2*shared.cells[1],2*shared.cells[1]+1};
            for(auto donor:{negative,positive}){const auto& original=c.faces[donor];for(const auto& cycle:original.cycles)for(auto occurrence:cycle){w.record();face.original_occurrences.push_back(occurrence);}for(auto point:original.point_uses){w.record();face.original_occurrences.push_back(point.occurrence);}}
            // Pair actual directed atomic domains, never local stratum IDs.
            for(const auto& cycle:c.faces[negative].cycles)for(auto a:cycle){const auto& first=c.occurrences[a];std::optional<std::size_t> match;for(const auto& other:c.faces[positive].cycles)for(auto z:other){w.comparison();const auto& second=c.occurrences[z];bool endpoints=first.endpoint_features==second.endpoint_features||(first.endpoint_features[0]==second.endpoint_features[1]&&first.endpoint_features[1]==second.endpoint_features[0]);if(first.feature==second.feature&&endpoints){support_internal::require(!match,"ORDERED_SHARED_ATOMIC_COVERAGE","unique actual opposite donor atomic domain required");match=z;}}support_internal::require(match.has_value(),"ORDERED_SHARED_ATOMIC_COVERAGE","every original donor arc must map over its whole exact parameter interval");w.record(2);shared.occurrence_pairs.push_back({a,*match});shared.outward_directions.push_back({first.parameter_direction,-c.occurrences[*match].parameter_direction});support_internal::require(shared.outward_directions.back()[0]==-shared.outward_directions.back()[1],"ORDERED_SHARED_ORIENTATION","two outward donor boundary traversals must be opposite");}
            for(const auto& cycle:c.faces[positive].cycles)for(auto occurrence:cycle){bool matched=false;for(auto pair:shared.occurrence_pairs){w.comparison();matched|=pair[1]==occurrence;}support_internal::require(matched,"ORDERED_SHARED_ATOMIC_COVERAGE","the second donor may not lose any original arc");}
            b.limit(data.published.size(),b.request.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET");w.record(2);auto index=c.faces.size();c.faces.push_back(std::move(face));data.published.push_back({index,{},si,FaceRole::OrdinaryChannel});
        }
    }
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
