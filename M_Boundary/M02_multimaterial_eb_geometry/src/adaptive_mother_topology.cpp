// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_mother_geometry.hpp"
#include "implicit_feature_contacts.hpp"
#include "curved_rim_signs.hpp"
#include "adaptive_curve_restrictions_detail.hpp"
#include "adaptive_shared_topology.hpp"
#include "local_cell_analysis_detail.hpp"
#include "regular_double_cap_mother.hpp"
#include "section_sweep_detail.hpp"
#include "single_source_material_quota.hpp"
#include <algorithm>
#include <limits>

namespace algoplasma::geometry::implicit::detail {
namespace {
struct PublicEntry {
    const ImplicitTopologyRequest& policy;
    const MaterialTopologyRequest* material;
    const FaceExecutionReport& initial;
    SingleSourceMaterialQuota* quota;
    std::shared_ptr<const SeparableSectionProof> section={};
};

void cap(std::size_t value,std::size_t maximum,const char* code){
    mother_require(value<=maximum,code,"actual adaptive mother capacity exhausted before allocation");
}

const AdaptiveLeafCoverRef& cover(const AdaptiveMotherGeometry& c){return c.faces.regions.cover();}

std::optional<GridFaceKey> root_wall(const CellKey& root,std::optional<std::size_t> plane){
    if(!plane)return {};
    const auto axis=static_cast<int>(*plane/2);
    std::array<std::int64_t,2> indices;int at=0;
    for(int a=0;a<3;++a)if(a!=axis)indices[at++]=root.index[a];
    return GridFaceKey{root.grid,root.version,root.layer,axis,root.index[axis]+std::int64_t(*plane%2),indices};
}

void append_key(std::string& key,const std::string& token,std::size_t maximum,const char* code,AnalysisWork& work){
    const auto prefix=std::to_string(token.size());
    auto count=mother_sum(token.size(),prefix.size()+1);
    cap(mother_sum(key.size(),count),maximum,code);
    mother_record(work,count);key+=prefix;key+=':';key+=token;
}

std::shared_ptr<const std::string> identity(const AdaptiveMotherGeometry& a,const MotherTopologyRequest& request,AnalysisWork& work,
    const PublicEntry* entry,const std::string& definition_identity){
    std::string key;
    const auto add=[&](const auto& value){append_key(key,value,request.limits.identity_bytes,"MOTHER_IDENTITY_BUDGET",work);};
    const auto& original=cover(a).request();
    if(entry&&entry->section)add("exact-strict-section");
    add(entry?(entry->material?"adaptive-material-cartesian-v1":"adaptive-implicit-cartesian-v1"):"adaptive-mother-cartesian-v1");
    add(entry?entry->policy.version:request.version);add(original.faces.geometry_version);add(cell_address(original.root));
    add(original.faces.source.value);add(definition_identity);
    for(const auto& coordinates:cover(a).physical_grid().exact_edges)for(const auto& x:coordinates)add(x);
    // Namespace also distinguishes different actual support decompositions,
    // because a local ordinal must not resolve to a different source record.
    for(const auto& leaf:cover(a).leaves()){
        charge_node();
        const auto& path=cover(a).nodes()[leaf.node].attempt.path;
        charge_record(path.size());std::string text;
        for(auto octant:path){charge_node();text.push_back(static_cast<char>('0'+octant));}
        add(text);add(std::to_string(static_cast<int>(leaf.donor.partition.route())));
        add(std::to_string(leaf.donor.partition.monotonicity()?leaf.donor.partition.monotonicity()->axis:-1));
    }
    if(entry){
        const auto number=[&](std::size_t v){add(std::to_string(v));};
        const auto optional=[&](std::optional<std::size_t> v){add(v?std::to_string(*v):"-");};
        number(a.faces.regions.components().size());
        for(const auto& volume:a.faces.regions.components()){
            charge_node();add(volume.material.value);number(volume.regions.size());
            for(auto region:volume.regions){charge_node();number(region);}
        }
        number(a.faces.patches.size());
        for(const auto& patch:a.faces.patches){
            charge_node();number(patch.leaf);number(patch.original);optional(patch.finite_face);optional(patch.physical_plane);
            for(auto volume:patch.volumes)optional(volume);
        }
        number(a.faces.faces.size());
        for(const auto& face:a.faces.faces){
            charge_node();optional(face.physical_plane);for(auto volume:face.volumes)optional(volume);
            number(face.patches.size());for(auto patch:face.patches){charge_node();number(patch);}
        }
        number(a.skeleton.points.size());
        for(const auto& point:a.skeleton.points){
            charge_node();number(point.physical);
            for(const auto& root:point.coordinates){
                add(root.lower);add(root.upper);number(root.polynomial.size());
                for(const auto& coefficient:root.polynomial){charge_node();add(coefficient);}
            }
        }
        number(a.skeleton.curves.size());
        for(const auto& curve:a.skeleton.curves){
            charge_node();number(curve.ends.size());for(auto endpoint:curve.ends)number(endpoint);
            number(curve.charts.size());
            for(const auto& chart:curve.charts){
                charge_node();number(chart.points[0]);number(chart.points[1]);add(std::to_string(chart.direction));number(chart.axis);
                const auto* original=std::get_if<std::size_t>(&chart.source);
                optional(original?std::optional<std::size_t>(*original):std::nullopt);
            }
        }
        for(const auto& cycles:a.skeleton.cycles){
            number(cycles.size());for(const auto& cycle:cycles){
                charge_node();number(cycle.inner);number(cycle.edges.size());
                for(const auto& [curve,direction]:cycle.edges){charge_node();number(curve);add(std::to_string(direction));}
            }
        }
    }
    if(!a.skeleton.isolated.empty()){
        add("adaptive-tangent-origins-v1");add(std::to_string(a.skeleton.isolated.size()));
        for(const auto& use:a.skeleton.isolated){
            charge_node();add(std::to_string(use.point));add(std::to_string(use.patch));add(std::to_string(use.boundary));
        }
    }
    mother_record(work,1);return std::make_shared<const std::string>(std::move(key));
}

FaceExecutionReport completed_execution(const PublicEntry& entry,AnalysisWork& work,const AnalysisConsumption& before,bool stopped=false){
    const auto& old=FacesAccess::get(entry.initial);
    if(!stopped){
        std::size_t count=9;
        for(const auto* stage:{&old.cells,&old.faces})
            count=mother_sum(count,mother_sum(stage->worker_tasks.size(),stage->states.size()));
        for(const auto& f:old.failures){
            count=mother_sum(count,f.stage.size()+1);
            for(const auto& e:f.diagnostics)
                count=mother_sum(count,mother_sum(e.code.size(),mother_sum(e.location.size(),e.message.size()+1)));
        }
        mother_record(work,count);
    }
    auto report=std::make_shared<FaceExecutionData>(old);
    report->total=difference(work.used,before);
    report->serial=difference(difference(report->total,report->cells.consumption),report->faces.consumption);
    return FacesAccess::report(std::move(report));
}

void index_boxes(AdaptiveMotherGeometry& a,AnalysisWork& work){
    geometry_internal::Ledger ledger(work);
    ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
    auto& w=ledger.w;
    std::map<std::string_view,geometry_internal::Q> parsed;
    auto read=[&](const std::string& s)->const geometry_internal::Q&{
        w.comparison();auto at=parsed.lower_bound(s);
        if(at!=parsed.end()&&at->first==s)return at->second;
        auto value=geometry_internal::decimal_number(s,w);
        w.record();return parsed.emplace_hint(at,s,std::move(value))->second;
    };
    const auto& nodes=cover(a).nodes();
    w.record(w.product(nodes.size(),7));a.boxes.reserve(nodes.size());
    for(const auto& n:nodes){
        AdaptiveMotherGeometry::Box box;
        for(int axis=0;axis<3;++axis){box.lower[axis]=read(n.attempt.lower[axis]);box.upper[axis]=read(n.attempt.upper[axis]);}
        a.boxes.push_back(std::move(box));
    }
}

class Publisher {
public:
    Publisher(std::shared_ptr<AdaptiveMotherGeometry> input,const MotherTopologyRequest& request,AnalysisWork& work,
        const PublicEntry* entry,SingleSourceMaterialQuota* quota,std::shared_ptr<const std::string> definition_key)
        :input_(std::move(input)),request_(request),work_(work),data_(std::make_shared<ImplicitTopologyData>()),entry_(entry),quota_(quota),
         definition_key_(std::move(definition_key)){}

    ImplicitTopologySnapshot publish(const AnalysisConsumption& before,std::optional<FaceExecutionReport>& execution){
        const auto& accepted=cover(*input_);
        const auto& physical=accepted.physical_grid();
        FragmentCellScope scope{Coordinates::XYZ,accepted.request().root,{},{}};
        for(int a=0;a<3;++a){
            scope.lower[a]=physical.original.edges[a].front();scope.upper[a]=physical.original.edges[a].back();
            mother_string(work_,scope.lower[a]);mother_string(work_,scope.upper[a]);
        }
        mother_record(work_,32);
        const auto& published_definition=entry_&&entry_->section?entry_->section->definition:accepted.definition();
        geometry_=std::make_shared<MotherGeometryContext>(published_definition,std::move(scope),physical,input_);
        if(entry_)geometry_->strict_section=entry_->section;
        geometry_->definition_identity=definition_key_?std::move(definition_key_):source_identity(published_definition,entry_?
            entry_->policy.boundary.preparation.maximum_identity_characters:request_.limits.identity_bytes);
        geometry_->identity=identity(*input_,request_,work_,entry_,*geometry_->definition_identity);
        index_boxes(*input_,work_);
        fragments();
        support_faces();
        support_features();
        support_occurrences();
        formal_faces();
        formal_features();
        signature();
        if(entry_){
            if(entry_->quota){
                const auto& q=*entry_->quota;
                const auto bindings=std::count_if(input_->faces.patches.begin(),input_->faces.patches.end(),
                    [](const auto& patch){return !patch.physical_plane;});
                mother_require(q.pieces()==input_->faces.patches.size()&&q.pieces()==q.pieces_materialized()&&q.pieces()==q.piece_factory_entries()&&
                    q.bindings()==static_cast<std::size_t>(bindings)&&q.bindings()==q.bindings_materialized()&&q.bindings()==q.binding_factory_entries(),
                    "TOPOLOGY_QUOTA_COVERAGE","actual retained original pieces and source bindings match their public reservations");
            }
            const auto& f=entry_->policy.boundary.preparation.faces;
            local_cell_internal::account_grid(f.grid);
            mother_string(work_,entry_->policy.version);mother_string(work_,f.geometry_version);
            mother_string(work_,f.source.value);mother_record(work_,64);
            if(entry_->material)input_->public_request.emplace(*entry_->material);
            else input_->public_request.emplace(entry_->policy);
        }
        mother_record(work_,4);
        data_->input=std::make_shared<ImplicitTopologyInput>(published_definition,MotherTopologyBackend{request_,nullptr},geometry_->identity);
        mother_check(work_);
        if(entry_)execution=completed_execution(*entry_,work_,before);
        data_->used=difference(work_.used,before);
        return ImplicitTopologyAccess::snapshot(std::move(data_));
    }

    const std::shared_ptr<MotherGeometryContext>& context()const noexcept{return geometry_;}

private:
    std::shared_ptr<AdaptiveMotherGeometry> input_;
    const MotherTopologyRequest& request_;
    AnalysisWork& work_;
    std::shared_ptr<ImplicitTopologyData> data_;
    std::shared_ptr<MotherGeometryContext> geometry_;
    std::vector<std::optional<ImplicitFeatureId>> feature_ids_;
    const PublicEntry* entry_;
    SingleSourceMaterialQuota* quota_;
    std::shared_ptr<const std::string> definition_key_;
    std::size_t relations_=0;
    std::size_t restrictions_=0;

    void relation(std::size_t count=1){
        if(entry_){
            cap(mother_sum(relations_,count),entry_->policy.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
            relations_+=count;
        }
    }

    template<class Tag> ImplicitId<Tag> id(std::size_t n) const{
        return ImplicitTopologyAccess::id<Tag>(geometry_->identity,n);
    }
    template<class Tag> void append(std::vector<ImplicitId<Tag>>& values,ImplicitId<Tag> x){
        for(const auto& old:values){charge_node();if(old==x)return;}
        relation();
        mother_record(work_,1);values.push_back(x);
    }

    void fragments(){
        const auto cell=id<ImplicitCellTag>(0);
        mother_record(work_,4);data_->cells.push_back({cell,"adaptive-root",geometry_->root.cell,{}});
        const auto& regions=input_->faces.regions;
        cap(regions.regions().size(),request_.limits.members,"MOTHER_MEMBER_BUDGET");
        for(const auto& b:regions.components()){
            if(entry_)cap(mother_sum(data_->fragments.size(),1),entry_->policy.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
            charge_node();mother_record(work_,8+b.regions.size());
            const auto index=geometry_->volumes.size();
            MotherVolumeGeometry volume;
            volume.key="adaptive-fragment:"+std::to_string(index);
            std::optional<Sign> sign;
            for(auto region:b.regions){
                charge_node();
                const auto& support=regions.regions()[region];
                mother_require(!sign||*sign==support.support.sign(),"ADAPTIVE_MOTHER_FRAGMENT","actual joined volume preserves one strict source sign");
                sign=support.support.sign();
                volume.pieces.push_back(support.support);volume.leaves.push_back(support.leaf);
            }
            mother_require(sign.has_value(),"ADAPTIVE_MOTHER_FRAGMENT","accepted component needs one actual volume");
            auto interpreted=interpret_with_work(geometry_->definition,{{cover(*input_).request().faces.source,*sign,Domain::Valid,{}}},work_);
            if(!interpreted){
                const auto& d=interpreted.diagnostics.front();fail(d.code,d.message,d.location);
            }
            auto& material=interpreted.value->query;
            mother_require(interpreted.value->complete&&material.material&&*material.material==b.material,
                "ADAPTIVE_MOTHER_FRAGMENT","retain the original actual material and rule region tags");
            auto support=ImplicitTopologyAccess::volume(std::make_shared<const FragmentVolumeData>(FragmentVolumeData{
                volume.key,geometry_->root,OrderedVolumeRef(MotherVolumeAddress{geometry_,index})}));
            const auto fragment=id<ImplicitFragmentTag>(index);
            data_->fragments.push_back({fragment,volume.key,cell,b.material,std::move(material.confirmed_regions),std::move(support),std::nullopt,{}});
            relation();
            data_->cells.front().fragments.push_back(fragment);
            geometry_->volumes.push_back(std::move(volume));
        }
    }

    void support_faces(){
        const auto& actual=input_->faces;
        if(entry_)cap(actual.patches.size(),entry_->policy.boundary.preparation.maximum_faces,"BOUNDARY_FACE_BUDGET");
        for(std::size_t i=0;i<actual.patches.size();++i){
            charge_node();mother_record(work_,5);
            const auto& p=actual.patches[i];
            const auto& leaf=cover(*input_).leaves()[p.leaf].donor.partition;
            const auto key="original-adaptive-patch:"+std::to_string(i);
            auto create=[&]{return std::make_shared<const PreparationFaceData>(PreparationFaceData{
                nullptr,{i},key,p.support,root_wall(geometry_->root.cell,p.physical_plane),geometry_->root.cell,leaf,geometry_->definition_identity});};
            auto quota=!p.physical_plane?quota_:nullptr;
            auto geometry=quota?quota->create_binding(work_,create):create();
            geometry_->source_faces.push_back(BoundaryAccess::face(std::move(geometry)));
            if(quota)quota->materialize_binding();
            geometry_->face_parent.push_back(actual.parent.at(i));
        }
        for(const auto& f:actual.faces){
            charge_node();mother_record(work_,8+f.patches.size());
            MotherFaceGeometry face;
            face.finite.key="adaptive-mother-face:"+std::to_string(geometry_->faces.size());
            face.finite.layers=f.volumes;face.finite.lower=geometry_->root.lower;face.finite.upper=geometry_->root.upper;
            face.root_plane=f.physical_plane;face.source_zero=!f.physical_plane;
            if(face.source_zero)face.finite.source=0;
            face.children=f.patches;
            geometry_->faces.push_back(std::move(face));
        }
    }

    void support_features(){
        const auto& skeleton=input_->skeleton;
        if(entry_){
            const auto& limits=entry_->policy.boundary;
            std::size_t charts=0;
            for(const auto& curve:skeleton.curves){charge_node();charts=mother_sum(charts,curve.charts.size());}
            const auto vertices=std::count_if(skeleton.points.begin(),skeleton.points.end(),[](const auto& point){return point.physical;});
            cap(static_cast<std::size_t>(vertices),limits.maximum_vertices,"COMPLEX_VERTEX_BUDGET");
            cap(skeleton.curves.size(),limits.maximum_curves,"COMPLEX_CURVE_BUDGET");
            cap(charts,limits.maximum_charts,"COMPLEX_CHART_BUDGET");
        }
        const auto count=mother_sum(skeleton.points.size(),skeleton.curves.size());
        cap(count,request_.limits.features,"MOTHER_FEATURE_BUDGET");
        mother_record(work_,count);feature_ids_.resize(count);
        for(std::size_t i=0;i<count;++i){
            charge_node();mother_record(work_,4);
            MotherFeatureGeometry geometry;
            const bool point=i<skeleton.points.size();
            geometry.finite.key=(point?"adaptive-point:":"adaptive-curve:")+std::to_string(point?i:i-skeleton.points.size());
            geometry.finite.dimension=point?0:1;
            geometry.published=point?skeleton.points[i].physical:true;
            geometry.finite.physical=geometry.published;
            if(!point){
                const auto& curve=skeleton.curves[i-skeleton.points.size()];
                geometry.finite.endpoints=curve.ends;geometry.closed=curve.ends.empty();
            }
            geometry_->features.push_back(std::move(geometry));
            if(!geometry_->features.back().published)continue;
            if(entry_)cap(mother_sum(data_->features.size(),1),entry_->policy.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
            const auto& key=geometry_->features.back().finite.key;
            const auto feature=id<ImplicitFeatureTag>(data_->features.size());
            feature_ids_[i]=feature;
            auto support=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{
                key,OrderedFeatureRef(MotherFeatureAddress{geometry_,i})}));
            data_->features.push_back({feature,key,point?0:1,std::move(support),{},{},{},{},{},{}});
        }
    }

    std::size_t occurrence(MotherBoundaryOccurrence use){
        cap(mother_sum(geometry_->occurrences.size(),1),request_.limits.occurrences,"MOTHER_OCCURRENCE_BUDGET");
        mother_record(work_,4);const auto at=geometry_->occurrences.size();geometry_->occurrences.push_back(std::move(use));
        return at;
    }

    void original_vertex(MotherBoundaryOccurrence& use,OrderedFace& face,
                         AlgebraicJointWorkspace& kernel,JointMetrics& metrics){
        const auto& p=input_->skeleton.points[use.feature];
        for(auto index:geometry_->faces[use.face].children){
            charge_node();
            const auto& patch=input_->faces.patches[index];
            const auto& leaf=cover(*input_).leaves()[patch.leaf];
            const auto& box=input_->boxes[leaf.node];
            bool inside=true;
            for(int axis=0;axis<3&&inside;++axis){
                geometry_internal::Ledger ledger(work_);
                auto& w=ledger.w;
                const auto lo=adaptive_curve_internal::rational_root(w.text(box.lower[axis]));
                const auto hi=adaptive_curve_internal::rational_root(w.text(box.upper[axis]));
                inside=adaptive_curve_internal::order_roots(lo,p.coordinates[axis],kernel,metrics)<=0&&
                    adaptive_curve_internal::order_roots(p.coordinates[axis],hi,kernel,metrics)<=0;
            }
            if(!inside)continue;
            const auto support=geometry_->source_faces[index].finite_support();
            const auto& area=std::holds_alternative<RootSurfaceSupport>(patch.support)?
                std::get<RootSurfaceSupport>(patch.support).projection():std::get<FacePatchSupport>(patch.support).area();
            const auto& axes=area.axes();
            for(std::size_t i=0;i<area.boundary().size();++i){
                charge_node();const auto& original=area.boundary()[i];
                if(original.dimension()!=0)continue;
                const auto q=adaptive_curve_internal::embedded_coordinates(original,original.entity(),kernel,work_,metrics);
                if(adaptive_curve_internal::order_roots(q[0],p.coordinates[axes[0]],kernel,metrics)!=0||
                   adaptive_curve_internal::order_roots(q[1],p.coordinates[axes[1]],kernel,metrics)!=0)continue;
                mother_record(work_,3);auto item=support.original_boundary(i);
                use.original.push_back(item);
                MotherBoundaryOccurrence native;
                native.face=use.face;native.feature=use.feature;native.parameter_direction=0;native.endpoints=use.endpoints;
                native.original.push_back(std::move(item));
                face.original_occurrences.push_back(occurrence(std::move(native)));
            }
        }
    }

    void support_occurrences(){
        const auto& skeleton=input_->skeleton;
        AlgebraicJointWorkspace kernel(work_,JointLimits{});JointMetrics metrics;
        for(std::size_t face=0;face<skeleton.cycles.size();++face){
            auto& formal=geometry_->faces[face].finite;
            for(const auto& loop:skeleton.cycles[face]){
                mother_record(work_,3+loop.edges.size());
                std::vector<std::size_t> cycle;
                for(const auto& [index,direction]:loop.edges){
                    charge_node();
                    const auto& curve=skeleton.curves[index];
                    MotherBoundaryOccurrence use;
                    use.face=face;use.feature=skeleton.points.size()+index;use.parameter_direction=direction;
                    if(!curve.ends.empty())use.endpoints={curve.ends[direction>0?0:1],curve.ends[direction>0?1:0]};
                    for(std::size_t j=0;j<curve.charts.size();++j){
                        const auto& chart=curve.charts[direction>0?j:curve.charts.size()-1-j];
                        for(const auto& raw:chart.original)if(raw.face==face){
                            charge_node();mother_record(work_,3);
                            if(entry_){
                                cap(mother_sum(restrictions_,1),entry_->policy.boundary.maximum_restrictions,"COMPLEX_RESTRICTION_BUDGET");
                                ++restrictions_;
                            }
                            auto original=geometry_->source_faces[raw.patch].finite_support().original_boundary(raw.boundary);
                            use.original.push_back(original);
                            MotherBoundaryOccurrence native;
                            native.face=face;native.feature=use.feature;native.endpoints=chart.points;
                            native.parameter_direction=raw.original_direction*chart.direction;
                            native.original.push_back(std::move(original));
                            formal.original_occurrences.push_back(occurrence(std::move(native)));
                        }
                    }
                    mother_require(!use.original.empty(),"ADAPTIVE_MOTHER_OCCURRENCE","published curve use requires an actual originating face");
                    cycle.push_back(occurrence(std::move(use)));
                }
                for(std::size_t i=0;i<cycle.size();++i){
                    const auto outgoing=cycle[i],incoming=cycle[(i+cycle.size()-1)%cycle.size()];
                    const auto& a=geometry_->occurrences[outgoing];
                    if(geometry_->features[a.feature].closed)continue;
                    const auto p=a.endpoints[0];
                    mother_require(p==geometry_->occurrences[incoming].endpoints[1],
                        "ADAPTIVE_MOTHER_POINT_SECTOR","point keeps its actual oriented two wall/EB branches");
                    MotherBoundaryOccurrence use;use.face=face;use.feature=p;use.parameter_direction=0;use.endpoints={p,p};
                    original_vertex(use,formal,kernel,metrics);
                    mother_record(work_,1);formal.point_uses.push_back({occurrence(std::move(use)),incoming,outgoing});
                }
                formal.cycles.push_back(std::move(cycle));formal.inner.push_back(loop.inner);
            }
        }
        for(const auto& raw:skeleton.isolated){
            charge_node();
            const auto face=geometry_->face_parent.at(raw.patch).value();
            auto& formal=geometry_->faces.at(face).finite;
            const auto original=geometry_->source_faces.at(raw.patch).finite_support().original_boundary(raw.boundary);
            mother_require(original.dimension()==0&&feature_ids_.at(raw.point).has_value(),
                "ADAPTIVE_MOTHER_ISOLATED","an isolated occurrence needs its original point and physical feature");
            mother_record(work_,3);
            MotherBoundaryOccurrence use;
            use.face=face;use.feature=raw.point;use.parameter_direction=0;use.endpoints={raw.point,raw.point};
            use.original.push_back(original);
            // Here the original use and the public use are the same zero-dimensional event.
            const auto index=occurrence(std::move(use));
            formal.original_occurrences.push_back(index);formal.isolated.push_back(index);
        }
    }

    void formal_faces(){
        if(entry_){
            const auto& faces=entry_->policy.boundary.preparation.faces;
            const auto patches=std::count_if(input_->faces.faces.begin(),input_->faces.faces.end(),[](const auto& face){return face.physical_plane.has_value();});
            cap(static_cast<std::size_t>(patches),faces.maximum_patches,"FACE_PATCH_BUDGET");
            cap(geometry_->faces.size(),entry_->policy.maximum_faces,"TOPOLOGY_FACE_BUDGET");
        }
        for(std::size_t i=0;i<geometry_->faces.size();++i){
            charge_node();mother_record(work_,8);
            const auto& g=geometry_->faces[i];const auto& original=input_->faces.faces[i];
            const auto face_id=id<ImplicitFaceTag>(i);
            auto support=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{
                nullptr,{i},g.finite.key,OrderedFaceRef(MotherFaceAddress{geometry_,i}),
                root_wall(geometry_->root.cell,g.root_plane),geometry_->root.cell,std::nullopt,geometry_->definition_identity}));
            ImplicitFaceDirection direction;
            direction.kind=g.source_zero?ImplicitDirectionKind::SourceGradient:ImplicitDirectionKind::GridAxis;
            if(g.source_zero)direction.source=cover(*input_).request().faces.source;
            else direction.axis=static_cast<int>(*g.root_plane/2);
            const auto role=g.source_zero?FaceRole::MaterialInterface:FaceRole::PhysicalExterior;
            ImplicitFaceRecord face{face_id,g.finite.key,support,role,direction,{},{},{},{},{}};
            for(std::size_t side=0;side<2;++side){
                face.sides[side].sigma=original.sigma[side];
                if(!original.volumes[side])continue;
                const auto fragment=id<ImplicitFragmentTag>(*original.volumes[side]);
                face.sides[side].kind=ImplicitSideKind::Fragment;face.sides[side].fragment=fragment;
                cap(mother_sum(data_->incidences.size(),1),request_.limits.incidences,"MOTHER_INCIDENCE_BUDGET");
                if(entry_)cap(mother_sum(data_->incidences.size(),1),entry_->policy.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");
                const auto incidence=id<ImplicitIncidenceTag>(data_->incidences.size());
                mother_record(work_,2);
                data_->incidences.push_back({incidence,fragment,face_id,static_cast<unsigned>(side),original.sigma[side]});
                relation();
                data_->fragments[fragment.ordinal()].incidences.push_back(incidence);
            }
            if(entry_&&face.direction.source){
                const auto side=[&](std::size_t i){return SurfaceSideEvidence{SurfaceSideKind::KnownMaterial,
                    data_->fragments[face.sides[i].fragment->ordinal()].material};};
                auto selected=surfaces_with_work(geometry_->definition,*face.direction.source,side(0),side(1),work_);
                if(!selected){const auto& error=selected.diagnostics.front();fail(error.code,error.message,error.location);}
                mother_require(selected.value->complete,"TOPOLOGY_MATERIAL_SURFACE","actual source surface selectors remain undecided");
                face.surface_tags=std::move(selected.value->tags);
            }
            formal_uses(face,g,support.finite_support());
            data_->faces.push_back(std::move(face));
        }
    }

    void formal_uses(ImplicitFaceRecord& face,const MotherFaceGeometry& g,const FiniteFaceSupportRef& support){
        std::map<std::size_t,ImplicitEdgeUseId> edges;
        for(std::size_t c=0;c<g.finite.cycles.size();++c)for(std::size_t u=0;u<g.finite.cycles[c].size();++u){
            charge_node();const auto index=g.finite.cycles[c][u];const auto& original=geometry_->occurrences[index];
            const auto feature=*feature_ids_[original.feature];
            if(entry_)cap(mother_sum(data_->edge_uses.size(),1),entry_->policy.boundary.maximum_uses,"COMPLEX_USE_BUDGET");
            const auto use=id<ImplicitEdgeUseTag>(data_->edge_uses.size());
            relation(3);
            mother_record(work_,4);edges.emplace(index,use);
            data_->edge_uses.push_back({use,face.id,feature,std::nullopt,std::nullopt,std::nullopt,support.cycle_use(c,u)});
            face.edge_uses.push_back(use);data_->features[feature.ordinal()].edge_uses.push_back(use);
        }
        for(const auto& raw:g.finite.point_uses){
            charge_node();const auto& occurrence=geometry_->occurrences[raw.occurrence];
            const auto point=*feature_ids_[occurrence.feature];
            const auto& incoming=geometry_->occurrences[raw.incoming];
            const auto& outgoing=geometry_->occurrences[raw.outgoing];
            const auto in_end=incoming.parameter_direction>0?1u:0u,out_end=outgoing.parameter_direction>0?0u:1u;
            if(entry_)cap(mother_sum(data_->point_uses.size(),1),entry_->policy.boundary.maximum_point_uses,"COMPLEX_POINT_USE_BUDGET");
            const auto use=id<ImplicitPointUseTag>(data_->point_uses.size());
            relation(5);
            mother_record(work_,5);
            data_->point_uses.push_back({use,face.id,point,std::nullopt,false,{{edges.at(raw.incoming),in_end},{edges.at(raw.outgoing),out_end}},
                std::nullopt,std::nullopt,FiniteAccess::occurrence(support,3,0,raw.occurrence)});
            face.point_uses.push_back(use);data_->features[point.ordinal()].point_uses.push_back(use);
        }
        for(std::size_t i=0;i<g.finite.isolated.size();++i){
            charge_node();
            const auto& raw=geometry_->occurrences.at(g.finite.isolated[i]);
            const auto point=*feature_ids_.at(raw.feature);
            if(entry_)cap(mother_sum(data_->point_uses.size(),1),entry_->policy.boundary.maximum_point_uses,"COMPLEX_POINT_USE_BUDGET");
            const auto use=id<ImplicitPointUseTag>(data_->point_uses.size());
            relation(3);mother_record(work_,3);
            data_->point_uses.push_back({use,face.id,point,std::nullopt,true,{},
                std::nullopt,std::nullopt,support.isolated(i)});
            face.point_uses.push_back(use);data_->features[point.ordinal()].point_uses.push_back(use);
        }
    }

    void formal_features(){
        for(std::size_t i=0;i<geometry_->features.size();++i)if(feature_ids_[i]){
            charge_node();auto& f=data_->features[feature_ids_[i]->ordinal()];
            for(auto point:geometry_->features[i].finite.endpoints){
                relation();
                mother_record(work_,1);f.boundary_features.push_back(*feature_ids_[point]);
            }
            for(auto use:f.edge_uses)append(f.faces,data_->edge_uses[use.ordinal()].face);
            for(auto use:f.point_uses)append(f.faces,data_->point_uses[use.ordinal()].face);
        }
        for(const auto& edge:data_->features)if(edge.dimension==1)for(auto point:edge.boundary_features)for(auto face:edge.faces)
            append(data_->features[point.ordinal()].faces,face);
        for(auto& f:data_->features)for(auto face:f.faces)for(const auto& side:data_->faces[face.ordinal()].sides)if(side.fragment)
            append(f.fragments,*side.fragment);
    }

    void signature(){
        const auto add=[&](const std::string& token){append_key(data_->signature,token,request_.limits.signature_bytes,"MOTHER_SIGNATURE_BUDGET",work_);};
        add(*geometry_->identity);
        for(const auto& f:data_->fragments){add(f.key);add(f.material.value);}
        for(const auto& f:data_->faces){
            add(f.key);
            for(const auto& side:f.sides){add(side.fragment?std::to_string(side.fragment->ordinal()):"exterior");add(std::to_string(side.sigma));}
        }
        for(const auto& f:data_->features){
            add(f.key);
            for(auto x:f.boundary_features)add(std::to_string(x.ordinal()));
        }
        for(const auto& use:data_->edge_uses){add(std::to_string(use.face.ordinal()));add(std::to_string(use.feature.ordinal()));}
        if(!input_->skeleton.isolated.empty())append_isolated_contacts(*data_,add);
    }
};

struct Build {
    AdaptiveMotherOutcome outcome;
    AnalysisWork& work;
    const AnalysisConsumption start;
    const CellKey& physical;
    const PublicEntry* entry;
    std::string stage="adaptive mother input";
    SingleSourceMaterialQuota* raw_quota=nullptr;
    AdaptiveMotherEdgeInventory* shared_edges=nullptr;
    std::shared_ptr<const std::string> definition_key;
    explicit Build(AnalysisWork& caller,const CellKey& root,const PublicEntry* original=nullptr,const AnalysisConsumption* before=nullptr)
        :work(caller),start(before?*before:caller.used),physical(root),entry(original),raw_quota(original?original->quota:nullptr){}

    void finite_location(const AdaptiveLeafFacesOutcome& faces,std::optional<std::size_t> index){
        if(!index||*index>=faces.faces.size())return;
        const auto& source=faces.faces[*index];
        outcome.finite_face=source.id;outcome.finite_chart=source.chart;outcome.leaf_paths=source.paths;
    }

    void curve_location(const AdaptiveLeafFacesOutcome& faces,const AdaptiveCurveOutcome& curves){
        finite_location(faces,curves.failed_face);
        outcome.curve_root=curves.failed_root;
        if(curves.failed_root){
            const auto leaf=curves.failed_root->leaf;
            const auto& cover=curves.cover;
            if(leaf<cover.leaves().size())outcome.curve_path=cover.nodes()[cover.leaves()[leaf].node].attempt.path;
        }
    }

    void stop(std::vector<Diagnostic> diagnostics){
        if(diagnostics.empty())diagnostics.push_back({"ADAPTIVE_MOTHER_UNRESOLVED","actual adaptive result retained without required proof",stage});
        const auto first=subblock_diagnostic(work,diagnostics.front());
        if(first.code!=diagnostics.front().code||first.location!=diagnostics.front().location)diagnostics.insert(diagnostics.begin(),first);
        rethrow_numeric_environment_failure(diagnostics);
        auto kind=topology_failure_kind(diagnostics);
        if(first.code=="MOTHER_PURPOSE"||first.code=="MOTHER_VERSION")kind=ImplicitTopologyFailureKind::Input;
        if(first.code=="ADAPTIVE_MOTHER_WHOLE_ZERO"||first.code=="ADAPTIVE_MOTHER_CONTACT"||
           first.code=="ADAPTIVE_MOTHER_EB_SEAM"||first.code=="ADAPTIVE_MOTHER_LINE_ZERO"||
           first.code.rfind("ADAPTIVE_MOTHER_EDGE_STAR",0)==0)kind=ImplicitTopologyFailureKind::Unsupported;
        if(entry&&first.code=="CELL_MONOTONICITY")kind=ImplicitTopologyFailureKind::Unsupported;
        if(entry&&(outcome.leaf_failure||outcome.finite_chart||outcome.curve_path||outcome.edge||outcome.edge_star)){
            std::string address;
            const auto add_path=[&](const std::vector<std::size_t>& path){
                address+=" [";
                for(std::size_t i=0;i<path.size();++i){if(i)address+=',';address+=std::to_string(path[i]);}
                address+=']';
            };
            if(outcome.leaf_failure){
                address="original leaf";add_path(outcome.leaf_failure->path);
                for(int a=0;a<3;++a)address+=" "+outcome.leaf_failure->lower[a]+".."+outcome.leaf_failure->upper[a];
            }
            if(outcome.finite_chart){
                const auto& c=*outcome.finite_chart;
                address+=" finite subface "+std::to_string(*outcome.finite_face)+
                    " axis "+std::to_string(c.normal_axis)+"="+c.fixed+" ["+c.lower[0]+","+c.upper[0]+"] x ["+c.lower[1]+","+c.upper[1]+"]";
                for(const auto& path:outcome.leaf_paths)if(path)add_path(*path);
            }
            if(outcome.curve_path){address+=" original curve leaf";add_path(*outcome.curve_path);}
            const auto add_edge=[&](int axis,const std::array<std::string,3>& fixed,const std::string& lower,const std::string& upper){
                address+=" axis "+std::to_string(axis)+" ["+lower+","+upper+"]";
                for(int a=0;a<3;++a)if(a!=axis)address+=" "+std::to_string(a)+"="+fixed[a];
            };
            if(outcome.edge){const auto& e=*outcome.edge;address+=" original box edge";add_edge(e.axis,e.fixed,e.lower,e.upper);}
            if(outcome.edge_star){
                const auto& e=*outcome.edge_star;
                address+=" finite edge occurrence";
                add_edge(e.axis,e.fixed,e.limits[0].lower,e.limits[1].upper);
            }
            diagnostics.push_back({"ADAPTIVE_LOCAL_ADDRESS",std::move(address),stage});
        }
        std::optional<PreparationFaceId> face;
        if(!entry){
            if(outcome.finite_face)face=PreparationFaceId{*outcome.finite_face};
            else if(outcome.mother_face)face=PreparationFaceId{*outcome.mother_face};
        }
        outcome.topology.failures.push_back({kind,stage,physical,{},face,
            entry?std::optional<SourceId>(entry->policy.boundary.preparation.faces.source):std::nullopt,std::move(diagnostics)});
    }

    void publish(const AdaptiveLeafFacesOutcome& faces,const AdaptiveRegionPartitionRef& regions,AdaptiveCurveOutcome&& curves,
                 const MotherTopologyRequest& request){
        outcome.cover=faces.cover;
        if(!curves.complete){
            stage="adaptive mother original finite curve restrictions";curve_location(faces,curves);
            stop(std::move(curves.diagnostics));return;
        }
        stage="adaptive mother body and face components";
        auto combined=build_adaptive_mother_faces_with_work(faces,regions,curves,request,work);
        if(!combined){stop(std::move(combined.diagnostics));return;}
        if(!combined.value->complete){
            outcome.edge_star=std::move(combined.value->failed_edge_star);
            finite_location(faces,combined.value->failed_face);stop(std::move(combined.value->diagnostics));return;
        }
        stage="adaptive mother physical edges and sectors";
        auto shell=build_adaptive_mother_skeleton_with_work(*combined.value,curves,request,work,
            entry?&entry->policy.boundary.preparation:nullptr,shared_edges);
        if(!shell){stop(std::move(shell.diagnostics));return;}
        if(!shell.value->skeleton){
            outcome.mother_face=shell.value->failed_face;outcome.curve=shell.value->failed_curve;
            finite_location(faces,shell.value->failed_finite_face);
            if(outcome.curve&&*outcome.curve<curves.pieces.size())finite_location(faces,curves.pieces[*outcome.curve].face);
            outcome.edge=std::move(shell.value->failed_edge);stop(std::move(shell.value->diagnostics));return;
        }
        stage="adaptive mother snapshot";
        mother_record(work,2);
        auto input=std::make_shared<AdaptiveMotherGeometry>(AdaptiveMotherGeometry{
            std::move(*combined.value),std::move(curves),std::move(*shell.value->skeleton),{},{}});
        Publisher publisher(std::move(input),request,work,entry,raw_quota,definition_key);
        outcome.topology.snapshot=publisher.publish(start,outcome.topology.execution_report);
        if(shared_edges)outcome.join_context=publisher.context();
    }

    void analyze(const CheckedDefinition& definition,const AdaptiveMotherRequest& request,const FaceAssemblyCell* paid_root=nullptr){
        mother_require(request.topology.purpose==MotherPurpose::CompleteSourceRoot,"MOTHER_PURPOSE","explicit complete-source-root purpose required");
        mother_require(!request.topology.version.empty()&&request.topology.version.size()<=256,"MOTHER_VERSION","bounded nonempty adaptive mother version required");
        stage="adaptive mother actual leaf analysis";
        auto original=build_adaptive_leaf_cover_with_work(definition,request.cover,work,paid_root,raw_quota);
        if(!original){stop(std::move(original.diagnostics));return;}
        if(!original.value->cover){
            outcome.cover=std::move(original.value->partial);outcome.leaf_failure=std::move(original.value->failure);
            stop(outcome.leaf_failure?outcome.leaf_failure->diagnostics:std::vector<Diagnostic>{});return;
        }
        outcome.cover=std::move(original.value->cover);
        stage="adaptive mother finite neighbor areas";
        auto faces=build_adaptive_leaf_faces_with_work(*outcome.cover,request.faces,work,raw_quota,entry!=nullptr||shared_edges!=nullptr);
        if(!faces){stop(std::move(faces.diagnostics));return;}
        if(!faces.value->complete){
            auto failed=std::find_if(faces.value->faces.begin(),faces.value->faces.end(),[&](const auto& f){
                return !f.diagnostics.empty()&&(faces.value->diagnostics.empty()||
                    f.diagnostics.front().code==faces.value->diagnostics.front().code);
            });
            if(failed!=faces.value->faces.end())finite_location(*faces.value,failed->id);
            stop(std::move(faces.value->diagnostics));return;
        }
        stage="adaptive mother actual volume components";
        auto regions=build_adaptive_region_components_with_work(*faces.value,request.regions,work);
        if(!regions){stop(std::move(regions.diagnostics));return;}
        if(!regions.value->partition){finite_location(*faces.value,regions.value->face);stop(std::move(regions.value->diagnostics));return;}
        stage="adaptive mother original finite curve restrictions";
        auto curves=build_adaptive_curve_restrictions_with_work(*faces.value,request.curves,work,
            shared_edges?&shared_edges->request.faces.grid:nullptr);
        if(!curves){stop(std::move(curves.diagnostics));return;}
        if(!curves.value->complete){curve_location(*faces.value,*curves.value);stop(std::move(curves.value->diagnostics));return;}
        publish(*faces.value,*regions.value->partition,std::move(*curves.value),request.topology);
    }

    Result<AdaptiveMotherOutcome> result(){
        outcome.topology.consumption=difference(work.used,start);
        return success(std::move(outcome));
    }
};
}

const AdaptiveMotherGeometry* adaptive_mother_geometry(const ImplicitTopologySnapshot& snapshot) noexcept{
    if(snapshot.faces().empty())return nullptr;
    const auto* ordered=ordered_face(snapshot.faces().front().geometry);
    if(!ordered||!ordered->mother())return nullptr;
    return ordered->mother()->owner->adaptive.get();
}

const ImplicitTopologyRequest* adaptive_implicit_request(const ImplicitTopologySnapshot& snapshot) noexcept{
    if(const auto* backend=std::get_if<MotherTopologyBackend>(&ImplicitTopologyAccess::get(snapshot).input->backend))
        if(backend->two_cell_request)return std::get_if<ImplicitTopologyRequest>(backend->two_cell_request.get());
    const auto* a=adaptive_mother_geometry(snapshot);
    return a&&a->public_request?std::get_if<ImplicitTopologyRequest>(&*a->public_request):nullptr;
}
const MaterialTopologyRequest* adaptive_material_request(const ImplicitTopologySnapshot& snapshot) noexcept{
    if(const auto* backend=std::get_if<MotherTopologyBackend>(&ImplicitTopologyAccess::get(snapshot).input->backend))
        if(backend->two_cell_request)return std::get_if<MaterialTopologyRequest>(backend->two_cell_request.get());
    const auto* a=adaptive_mother_geometry(snapshot);
    return a&&a->public_request?std::get_if<MaterialTopologyRequest>(&*a->public_request):nullptr;
}

std::optional<Result<ImplicitTopologyOutcome>> try_public_adaptive_mother_with_work(
    const CheckedDefinition& definition,const ImplicitTopologyRequest& policy,const MaterialTopologyRequest* material,
    BoundaryComplexOutcome& initial,AnalysisWork& work,const AnalysisConsumption& before,SingleSourceMaterialQuota* quota){
    const auto& faces=policy.boundary.preparation.faces;
    if(!policy.maximum_local_depth||geometry_internal::stopped(work)||!initial.execution_report||initial.complex||
       faces.grid.layer.ml||faces.grid.layer.mg)return std::nullopt;
    if(initial.execution_report->cell_stage().total_tasks>1){
        // The paid original cell inventory decides whether the established
        // donor can handle this grid. It gets the first attempt and keeps
        // its real resource and domain stops.
        if(auto shared=try_adaptive_physical_grid_with_work(definition,policy,material,initial,work,before,quota))
            return shared;
        return try_section_sweep_with_work(definition,policy,material,initial,work,before,quota);
    }
    if(auto sweep=try_section_sweep_with_work(definition,policy,material,initial,work,before,quota))
        return sweep;
    if(initial.face_failures.size()!=1||initial.face_failures.front().stage!="cell")return std::nullopt;
    const auto& report=FacesAccess::get(*initial.execution_report);
    const auto& seed=report.unresolved_root;
    if(!seed||report.cells.total_tasks!=1||report.cells.started_tasks!=1||report.cells.failed_tasks!=1||
       report.faces.started_tasks!=0||!initial.face_failures.front().cell||!(*initial.face_failures.front().cell==seed->key))
        return std::nullopt;
    if(regular_double_cap_axis(seed->partition))
        return try_regular_double_cap_mother_with_work(definition,policy,material,initial,*seed,work,before,quota);
    const PublicEntry entry{policy,material,*initial.execution_report,quota};
    Build run(work,seed->key,&entry,&before);
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        AdaptiveMotherRequest request;
        local_cell_internal::account_grid(faces.grid);mother_string(work,faces.source.value);
        mother_string(work,faces.geometry_version);mother_record(work,32);
        request.cover.faces=faces;request.cover.root=seed->key;request.cover.maximum_depth=policy.maximum_local_depth;
        request.topology.purpose=MotherPurpose::CompleteSourceRoot;
        request.topology.version="public adaptive geometry"; // Owning public version is carried separately.
        request.topology.limits.identity_bytes=policy.maximum_identity_characters;
        request.topology.limits.signature_bytes=policy.maximum_signature_characters;
        run.analyze(definition,request,&*seed);
    }catch(const support_internal::InputError& e){return Result<ImplicitTopologyOutcome>{std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<ImplicitTopologyOutcome>(e);
        run.stop({e.diagnostic});
    }
    if(!run.outcome.topology.snapshot){
        run.outcome.topology.execution_report=completed_execution(entry,work,before,true);
        run.outcome.topology.boundary_failure=std::move(initial);
    }
    run.outcome.topology.consumption=difference(work.used,before);
    return success(std::move(run.outcome.topology));
}

std::optional<Result<ImplicitTopologyOutcome>> try_section_product_mother_with_work(
    const CheckedDefinition& definition,const ImplicitTopologyRequest& policy,const MaterialTopologyRequest* material,
    BoundaryComplexOutcome& initial,AnalysisWork& work,const AnalysisConsumption& before,SingleSourceMaterialQuota* quota){
    const auto& faces=policy.boundary.preparation.faces;
    if(!policy.maximum_local_depth||geometry_internal::stopped(work)||!initial.execution_report||initial.complex||
       faces.grid.layer.ml||faces.grid.layer.mg||initial.face_failures.size()!=1)return {};
    for(const auto& knots:faces.grid.edges)if(knots.size()!=2)return {};
    const auto& failed=initial.face_failures.front();
    const auto& execution=*initial.execution_report;
    if(failed.stage!="cell"||!failed.cell||failed.diagnostics.empty()||failed.diagnostics.front().code!="CELL_SMOOTHNESS"||
        execution.cell_stage().started_tasks!=1||execution.face_stage().started_tasks)return {};

    PublicEntry entry{policy,material,execution,quota};
    Build run(work,*failed.cell,&entry,&before);
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        run.stage="strict original section proof";
        std::array<std::string,3> lower,upper;
        for(std::size_t axis=0;axis<3;++axis){
            lower[axis]=faces.grid.edges[axis].front();upper[axis]=faces.grid.edges[axis].back();
            mother_string(work,lower[axis]);mother_string(work,upper[axis]);
        }
        auto proved=prove_strict_section(definition,faces.source,lower,upper,work);
        if(!proved)return {};
        mother_record(work,1);entry.section=std::make_shared<const SeparableSectionProof>(std::move(*proved));
        // Donor materials and directions use exactly the certified original
        // sign, including all disconnected components. Keep its degree-four
        // and higher comparisons factored so numeric leaf analysis sees them.
        auto expression=strict_section_carrier_expression(*entry.section,work);
        const auto& actual=definition.input();
        // Only the active function is needed for sign geometry. Original
        // user rules and labels are interpreted again on publication.
        Input input;input.coordinates=actual.coordinates;
        mother_string(work,faces.source.value);mother_record(work,1);
        input.functions.push_back({faces.source,std::move(expression)});
        for(const auto& id:actual.materials){mother_string(work,id.value);input.materials.push_back(id);}
        for(const auto& rule:actual.rules){
            mother_string(work,rule.region.value);mother_string(work,rule.material.value);mother_string(work,rule.expression);
            input.rules.push_back(rule);
        }
        auto donor=check(std::move(input));
        if(!donor){run.stop(std::move(donor.diagnostics));}
        else{
            AdaptiveMotherRequest request;
            local_cell_internal::account_grid(faces.grid);mother_record(work,32);
            request.cover.faces=faces;request.cover.root=*failed.cell;request.cover.maximum_depth=policy.maximum_local_depth;
            request.topology.purpose=MotherPurpose::CompleteSourceRoot;
            request.topology.version="public exact strict section";
            request.topology.limits.identity_bytes=policy.maximum_identity_characters;
            request.topology.limits.signature_bytes=policy.maximum_signature_characters;
            // The failed original root is evidence for routing only. A paid
            // CellPartition from another definition cannot seed the donor.
            run.analyze(*donor.value,request);
        }
    }catch(const support_internal::InputError& e){return Result<ImplicitTopologyOutcome>{std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<ImplicitTopologyOutcome>(e);
        run.stop({e.diagnostic});
    }
    if(!run.outcome.topology.snapshot){
        run.outcome.topology.execution_report=completed_execution(entry,work,before,true);
        run.outcome.topology.boundary_failure=std::move(initial);
    }
    run.outcome.topology.consumption=difference(work.used,before);
    return success(std::move(run.outcome.topology));
}

Result<AdaptiveMotherOutcome> build_adaptive_mother_with_work(
    const CheckedDefinition& definition,const AdaptiveMotherRequest& request,AnalysisWork& work){
    Build run(work,request.cover.root);
    try{check_leaf_source_work(work);AnalysisScope scope(work);run.analyze(definition,request);}
    catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<AdaptiveMotherOutcome>(e);
        run.stop({e.diagnostic});
    }
    return run.result();
}

Result<AdaptiveMotherOutcome> build_adaptive_join_donor_with_work(const CheckedDefinition& definition,
    const AdaptiveMotherRequest& request,const FaceAssemblyCell& paid,SingleSourceMaterialQuota* quota,
    const std::shared_ptr<const std::string>& definition_key,AdaptiveMotherEdgeInventory& shared_edges,AnalysisWork& work){
    Build run(work,request.cover.root);
    run.raw_quota=quota;run.shared_edges=&shared_edges;run.definition_key=definition_key;
    try{check_leaf_source_work(work);AnalysisScope scope(work);run.analyze(definition,request,&paid);}
    catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<AdaptiveMotherOutcome>(e);
        run.stop({e.diagnostic});
    }
    return run.result();
}

Result<AdaptiveMotherOutcome> build_adaptive_mother_topology_with_work(
    const AdaptiveLeafFacesOutcome& faces,const AdaptiveRegionPartitionRef& regions,AdaptiveCurveOutcome&& curves,
    const MotherTopologyRequest& request,AnalysisWork& work){
    Build run(work,faces.cover.request().root);
    try{check_leaf_source_work(work);AnalysisScope scope(work);run.publish(faces,regions,std::move(curves),request);}
    catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<AdaptiveMotherOutcome>(e);
        run.stop({e.diagnostic});
    }
    return run.result();
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 22:03 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
