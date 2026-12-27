// SPDX-License-Identifier: GPL-3.0-only
#include "coupled_fiber_publish.hpp"
#include "coupled_fiber_geometry.hpp"
#include "convex_publish.hpp"
#include "convex_charts.hpp"
#include <type_traits>
#include "curve_view_detail.hpp"
#include "local_cell_analysis_detail.hpp"
#include "material_topology_detail.hpp"
#include "mother_geometry_detail.hpp"
#include "single_source_material_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {
namespace {

void require(bool condition,const char* message){
    if(!condition)fail("COUPLED_FIBER_PUBLICATION_UNRESOLVED",message,"coupled fiber publication");
}
void limit(std::size_t count,std::size_t cap,const char* code){
    if(count>cap)fail(code,"coupled fiber publication capacity exhausted","coupled fiber publication");
}
// The physical rows below live only for the duration of publication.
// All finite addresses in the result refer to the immutable carrier.
struct EnvelopeView {
    struct Evidence {
        const CheckedDefinition& definition;
        const SourceId& source;
        const std::vector<MaterialQuery>& materials;
    };
    struct Body {std::size_t host;unsigned phase;const MaterialId& material;};
    struct Face {
        FaceRole role;
        std::optional<SourceId> source;
        std::optional<GridFaceKey> grid_face;
        std::array<std::optional<std::size_t>,2> bodies;
    };
    struct Incidence {std::size_t face,body;unsigned side;int sigma;};
    struct Rows {
        Evidence proof;
        const ExactGridDescriptor& grid;
        std::vector<CellKey> hosts;
        std::vector<Body> bodies;
        std::vector<Face> faces;
        std::vector<Incidence> incidences;
    };
    std::shared_ptr<const convex::Atlas> atlas;
    const std::vector<std::size_t>& vertices;
    const std::vector<convex::ShellCurve>& curves;
    const std::vector<std::vector<convex::ShellCycle>>& cycles;
    Rows topology;

    explicit EnvelopeView(std::shared_ptr<const convex::Atlas> owner,AnalysisWork& work)
        :atlas(std::move(owner)),vertices(atlas->shell.vertices),curves(atlas->shell.curves),cycles(atlas->shell.cycles),
         topology{{atlas->shell.data->convex->definition,atlas->shell.data->convex->source,atlas->shell.data->labels},
                  atlas->shell.data->grid,{},{},{},{}}{
        const auto& shell=atlas->shell;
        const auto& layout=*shell.data;
        const auto& grid=layout.grid.original;
        for(std::size_t row=0;row<layout.grid.cell_count;++row){
            charge_node();mother_record(work,6);mother_string(work,grid.id);mother_string(work,grid.version);
            const auto local=layout.index(row);
            auto index=grid.first_cell;
            for(unsigned a=0;a<3;++a)index[a]+=local[a];
            topology.hosts.push_back({grid.id,grid.version,grid.layer,index});
        }
        for(const auto& body:shell.bodies){
            charge_node();mother_record(work,3);
            topology.bodies.push_back({body.cell,body.phase,*layout.labels[body.phase].material});
        }
        for(const auto& face:shell.faces){
            const auto& [index,axis]=face.key;
            charge_node();mother_record(work,7);
            auto role=FaceRole::MaterialInterface;
            std::optional<SourceId> source;
            std::optional<GridFaceKey> wall;
            if(axis==3){
                mother_string(work,topology.proof.source.value);source=topology.proof.source;
            }else{
                role=face.bodies[0]&&face.bodies[1]?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior;
                mother_record(work,7);mother_string(work,grid.id);mother_string(work,grid.version);
                std::array<std::int64_t,2> tangent{};
                for(int a=0,t=0;a<3;++a)if(a!=axis)tangent[t++]=grid.first_cell[a]+index[a];
                wall=GridFaceKey{grid.id,grid.version,grid.layer,axis,
                                 grid.first_cell[axis]+static_cast<std::int64_t>(index[axis]),tangent};
            }
            for(unsigned side=0;side<2;++side)if(face.bodies[side]){
                mother_record(work,4);
                topology.incidences.push_back({topology.faces.size(),*face.bodies[side],side,side?-1:1});
            }
            topology.faces.push_back({role,std::move(source),std::move(wall),face.bodies});
        }
    }
};

// Both carriers provide physical rows, oriented incidences and finite
// curve addresses. Formal IDs, keys, tags, use references and contacts
// are built by the same publisher, independent of chart construction.
template<class Geometry>
class Publisher {
public:
    Publisher(Geometry&& geometry,const MaterialTopologyRequest& request,AnalysisWork& work,SingleSourceMaterialQuota* quota=nullptr)
        :request_(request),work_(work),policy_(material_mother_policy(request,geometry.topology.proof.source)),quota_(quota){
        const auto& topology=geometry.topology;
        auto root=scope(topology,0);
        for(unsigned axis=0;axis<3;++axis)root.upper[axis]=topology.grid.original.edges[axis].back();
        local_cell_internal::account_grid(topology.grid.original);
        for(const auto& edges:topology.grid.exact_edges)for(const auto& x:edges)mother_string(work,x);
        relation(7);
        owner_=std::make_shared<MotherGeometryContext>(topology.proof.definition,std::move(root),topology.grid,nullptr);
        if constexpr(envelope){
            envelope_=&geometry;owner_->envelope=geometry.atlas;
        }else owner_->coupled_fiber=std::make_shared<const CoupledFiberGeometry>(std::move(geometry));
        output_=std::make_shared<ImplicitTopologyData>();
    }

    ImplicitTopologySnapshot build(const AnalysisConsumption& before){
        geometry_internal::Ledger ledger(work_);
        auto base=material_identity(owner_->definition,request_,owner_->grid,ledger.w,owner_->definition_identity);
        relation();
        // Joining local strips changes the enumeration of a multi-strip
        // atlas. An earlier ordinal must never identify a different entity.
        const char* version="quadratic-envelope-material-v1";
        if constexpr(!envelope)version=topology().mosaic.strips.size()==1?"coupled-fiber-material-v1":"coupled-fiber-material-v2";
        owner_->identity=std::make_shared<const std::string>(geometry_internal::owned_key(
            {version,*base},request_.limits.maximum_identity_characters,ledger.w));
        volumes();features();faces();incidences();contacts();signature();
        local_cell_internal::account_grid(request_.grid);
        mother_string(work_,request_.version);mother_string(work_,request_.geometry_version);
        relation(8);
        using OriginalRequest=std::variant<ImplicitTopologyRequest,MaterialTopologyRequest>;
        MotherTopologyRequest provenance;
        provenance.purpose=MotherPurpose::CompleteSourceRoot;provenance.version=envelope?"quadratic envelope material":"coupled fiber material";
        output_->input=std::make_shared<const ImplicitTopologyInput>(owner_->definition,
            MotherTopologyBackend{std::move(provenance),nullptr,std::make_shared<const OriginalRequest>(request_)},owner_->identity);
        mother_check(work_);
        output_->used=difference(work_.used,before);
        return ImplicitTopologyAccess::snapshot(std::move(output_));
    }

private:
    const MaterialTopologyRequest& request_;
    AnalysisWork& work_;
    const ImplicitTopologyRequest policy_;
    std::shared_ptr<MotherGeometryContext> owner_;
    std::shared_ptr<ImplicitTopologyData> output_;
    SingleSourceMaterialQuota* quota_;
    std::size_t relations_=0,uses_=0;

    static constexpr bool envelope=std::is_same_v<Geometry,EnvelopeView>;
    const Geometry* envelope_=nullptr;
    const Geometry& geometry()const{
        if constexpr(envelope)return *envelope_;
        else return *owner_->coupled_fiber;
    }
    const auto& topology()const{return geometry().topology;}
    template<class Tag>auto id(std::size_t index)const{return ImplicitTopologyAccess::id<Tag>(owner_->identity,index);}
    void relation(std::size_t count=1){
        relations_=mother_sum(relations_,count);
        limit(relations_,request_.limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
        mother_record(work_,count);
    }
    template<class T>void append(std::vector<T>& values,const T& value){
        for(const auto& old:values){charge_node();if(old==value)return;}
        relation();values.push_back(value);
    }
    static FragmentCellScope scope(const decltype(Geometry::topology)& topology,std::size_t host){
        FragmentCellScope result{Coordinates::XYZ,topology.hosts[host],{},{}};
        for(int axis=0;axis<3;++axis){
            const auto offset=result.cell.index[axis]-topology.grid.original.first_cell[axis];
            result.lower[axis]=topology.grid.original.edges[axis][offset];
            result.upper[axis]=topology.grid.original.edges[axis][offset+1];
        }
        return result;
    }
    std::string key(const char* kind,std::size_t row){
        geometry_internal::Ledger ledger(work_);const auto index=std::to_string(row);
        return geometry_internal::owned_key({*owner_->identity,kind,index},request_.limits.maximum_identity_characters,ledger.w);
    }
    void volumes(){
        auto& out=*output_;
        for(std::size_t host=0;host<topology().hosts.size();++host){
            relation(7);
            const auto& cell=topology().hosts[host];
            mother_string(work_,cell.grid);mother_string(work_,cell.version);
            out.cells.push_back({id<ImplicitCellTag>(host),key("cell",host),cell,{}});
        }
        for(std::size_t i=0;i<topology().bodies.size();++i){
            charge_node();
            const auto& body=topology().bodies[i];
            const auto name=key("fragment",i);
            const auto source=scope(topology(),body.host);
            for(int a=0;a<3;++a){mother_string(work_,source.lower[a]);mother_string(work_,source.upper[a]);}
            mother_string(work_,source.cell.grid);mother_string(work_,source.cell.version);
            mother_string(work_,body.material.value);mother_string(work_,name);
            const auto& tags=topology().proof.materials[body.phase].confirmed_regions;
            for(const auto& tag:tags)mother_string(work_,tag.value);
            relation(13+tags.size());
            auto volume=ImplicitTopologyAccess::volume(std::make_shared<const FragmentVolumeData>(FragmentVolumeData{
                name,source,OrderedVolumeRef(MotherVolumeAddress{owner_,i})}));
            const auto fragment=id<ImplicitFragmentTag>(i);
            out.fragments.push_back({fragment,name,id<ImplicitCellTag>(body.host),body.material,tags,std::move(volume),{},{}});
            out.cells[body.host].fragments.push_back(fragment);
        }
    }
    void features(){
        const auto& raw=geometry();
        const auto total=mother_sum(raw.vertices.size(),raw.curves.size());
        limit(raw.vertices.size(),policy_.boundary.maximum_vertices,"COMPLEX_VERTEX_BUDGET");
        limit(raw.curves.size(),policy_.boundary.maximum_curves,"COMPLEX_CURVE_BUDGET");
        std::size_t charts=0;
        for(std::size_t i=0;i<total;++i){
            charge_node();
            const bool curve=i>=raw.vertices.size();
            const auto name=key(curve?"curve":"vertex",i);
            mother_string(work_,name);mother_string(work_,name);relation(10);
            MotherFeatureGeometry native;
            native.finite.key=name;native.finite.dimension=curve?1:0;native.published=true;
            std::vector<ImplicitFeatureId> bounds;
            if(curve){
                const auto& geometry_curve=raw.curves[i-raw.vertices.size()];
                if constexpr(envelope){
                    charts=mother_sum(charts,raw.atlas->charts[i-raw.vertices.size()].size());
                    native.closed=geometry_curve.vertices.empty();
                }else charts=mother_sum(charts,geometry_curve.spans.size());
                limit(charts,policy_.boundary.maximum_charts,"COMPLEX_CHART_BUDGET");
                for(auto end:geometry_curve.vertices){relation(2);native.finite.endpoints.push_back(end);bounds.push_back(id<ImplicitFeatureTag>(end));}
            }
            owner_->features.push_back(std::move(native));
            auto geometry=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{
                name,OrderedFeatureRef(MotherFeatureAddress{owner_,i})}));
            output_->features.push_back({id<ImplicitFeatureTag>(i),name,curve?1:0,std::move(geometry),std::move(bounds),{},{},{},{}});
        }
    }
    std::size_t occurrence(std::size_t face,std::size_t feature,int direction,std::array<std::size_t,2> ends){
        relation(6);
        const auto id=owner_->occurrences.size();
        owner_->occurrences.push_back({face,feature,direction,ends,{},{},{}});
        return id;
    }
    void boundary(std::size_t row,ImplicitFaceRecord& face,MotherFaceGeometry& native){
        const auto& raw=geometry();
        if constexpr(envelope){
            for(const auto& path:raw.cycles[row])walk(row,face,native,path.uses,path.inner);
        }else walk(row,face,native,raw.cycles[row],false);
    }
    template<class Uses>
    void walk(std::size_t row,ImplicitFaceRecord& face,MotherFaceGeometry& native,const Uses& walk,bool inner){
        auto& out=*output_;
        const auto& raw=geometry();
        const auto walk_index=native.finite.cycles.size(),first_edge=face.edge_uses.size();
        uses_=mother_sum(uses_,walk.size());
        limit(uses_,policy_.boundary.preparation.maximum_walk_uses,"BOUNDARY_WALK_USE_BUDGET");
        relation();auto& cycle=native.finite.cycles.emplace_back();
        relation();native.finite.inner.push_back(inner);
        const auto support=face.geometry.finite_support();
        for(const auto& use:walk){
            charge_node();
            limit(out.edge_uses.size()+1,policy_.boundary.maximum_uses,"COMPLEX_USE_BUDGET");
            const auto feature=raw.vertices.size()+use.curve;
            const auto& vertices=raw.curves[use.curve].vertices;
            std::array<std::size_t,2> ends{};
            if(!vertices.empty()){
                ends={vertices[0],vertices[1]};
                if(use.direction<0)std::swap(ends[0],ends[1]);
            }
            const auto edge=id<ImplicitEdgeUseTag>(out.edge_uses.size());relation(8);
            cycle.push_back(occurrence(row,feature,use.direction,ends));
            out.edge_uses.push_back({edge,face.id,id<ImplicitFeatureTag>(feature),{},{},{},support.cycle_use(walk_index,cycle.size()-1)});
            face.edge_uses.push_back(edge);out.features[feature].edge_uses.push_back(edge);
            append(out.features[feature].faces,face.id);
        }
        if(cycle.size()==1&&owner_->features[owner_->occurrences[cycle[0]].feature].closed)return;
        for(std::size_t i=0;i<cycle.size();++i){
            charge_node();
            limit(out.point_uses.size()+1,policy_.boundary.maximum_point_uses,"COMPLEX_POINT_USE_BUDGET");
            const auto previous=(i+cycle.size()-1)%cycle.size();
            const auto& incoming=owner_->occurrences[cycle[previous]];
            const auto& outgoing=owner_->occurrences[cycle[i]];
            const auto vertex=outgoing.endpoints[0];
            require(incoming.endpoints[1]==vertex,"both directed finite curve ends must use the same physical vertex");
            const auto in_end=incoming.parameter_direction>0?1u:0u;
            const auto out_end=outgoing.parameter_direction>0?0u:1u;
            const auto point=occurrence(row,vertex,0,{vertex,vertex});
            const auto use=id<ImplicitPointUseTag>(out.point_uses.size());relation(10);
            native.finite.point_uses.push_back({point,cycle[previous],cycle[i]});
            out.point_uses.push_back({use,face.id,id<ImplicitFeatureTag>(vertex),{},false,
                {{face.edge_uses[first_edge+previous],in_end},{face.edge_uses[first_edge+i],out_end}},{},{},FiniteAccess::occurrence(support,3,0,point)});
            face.point_uses.push_back(use);out.features[vertex].point_uses.push_back(use);
            append(out.features[vertex].faces,face.id);
        }
    }
    void faces(){
        auto& out=*output_;
        std::size_t grid_faces=0,bindings=0;
        const auto count=topology().faces.size();
        limit(count,request_.limits.maximum_pieces,"TOPOLOGY_PIECE_BUDGET");
        limit(count,policy_.boundary.preparation.maximum_walks,"BOUNDARY_WALK_BUDGET");
        for(std::size_t i=0;i<count;++i){
            charge_node();
            const auto& actual=topology().faces[i];
            const auto name=key("face",i);
            mother_string(work_,name);mother_string(work_,name);relation(16);
            auto& native=owner_->faces.emplace_back();
            const auto make_piece=[&]{
                native.finite.key=name;native.children={i};
                return actual.source.has_value();
            };
            native.source_zero=quota_?quota_->create_piece(work_,make_piece):make_piece();
            if(quota_)quota_->materialize_piece();
            ImplicitFaceDirection direction;
            std::optional<CellKey> cell;
            if(actual.role==FaceRole::PhysicalExterior||!actual.grid_face){
                const auto body=actual.bodies[0]?*actual.bodies[0]:*actual.bodies[1];
                cell=topology().hosts[topology().bodies[body].host];
                mother_string(work_,cell->grid);mother_string(work_,cell->version);
            }
            if(actual.grid_face){
                limit(++grid_faces,policy_.boundary.preparation.faces.maximum_patches,"FACE_PATCH_BUDGET");
                mother_string(work_,actual.grid_face->grid);mother_string(work_,actual.grid_face->version);
            }
            if(actual.source){
                limit(++bindings,request_.limits.maximum_source_bindings,"TOPOLOGY_SOURCE_BINDING_BUDGET");
                const auto bind=[&]{
                    mother_string(work_,actual.source->value);
                    return actual.source;
                };
                direction.kind=ImplicitDirectionKind::SourceGradient;
                direction.source=quota_?quota_->create_binding(work_,bind):bind();
                if(quota_)quota_->materialize_binding();
            }else if(actual.grid_face)direction.axis=actual.grid_face->axis;
            auto geometry=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{
                nullptr,{i},name,OrderedFaceRef(MotherFaceAddress{owner_,i}),actual.grid_face,std::move(cell),{},owner_->definition_identity}));
            ImplicitFaceRecord face{id<ImplicitFaceTag>(i),name,geometry,actual.role,std::move(direction),{},{},{},{},{}};
            for(unsigned side=0;side<2;++side){
                const auto sigma=side==0?1:-1;face.sides[side].sigma=sigma;
                if(actual.bodies[side])face.sides[side]={ImplicitSideKind::Fragment,id<ImplicitFragmentTag>(*actual.bodies[side]),sigma};
            }
            if(actual.source){
                const auto evidence=[&](unsigned side){
                    return SurfaceSideEvidence{SurfaceSideKind::KnownMaterial,topology().bodies[*actual.bodies[side]].material};
                };
                auto tags=curve_view_internal::accept(surfaces_with_work(owner_->definition,*actual.source,evidence(0),evidence(1),work_));
                require(tags.complete,"the original source and its actual material neighbors must resolve surface tags");
                face.surface_tags=std::move(tags.tags);
            }
            boundary(i,face,native);
            out.faces.push_back(std::move(face));
        }
    }
    void incidences(){
        for(const auto& use:topology().incidences){
            charge_node();relation(6);
            const auto next=id<ImplicitIncidenceTag>(output_->incidences.size());
            output_->incidences.push_back({next,id<ImplicitFragmentTag>(use.body),id<ImplicitFaceTag>(use.face),use.side,use.sigma});
            output_->fragments[use.body].incidences.push_back(next);
        }
    }
    void contacts(){
        auto& out=*output_;
        for(auto& feature:out.features){
            for(const auto& face:feature.faces)for(const auto& side:out.faces[face.ordinal()].sides)
                if(side.fragment)append(feature.fragments,*side.fragment);
            std::sort(feature.fragments.begin(),feature.fragments.end(),[](const auto& a,const auto& b){
                charge_comparison();return a.ordinal()<b.ordinal();
            });
            for(std::size_t a=0;a<feature.fragments.size();++a)for(std::size_t b=a+1;b<feature.fragments.size();++b){
                charge_node();
                const auto first=feature.fragments[a],last=feature.fragments[b];
                const bool adjacent=std::any_of(feature.faces.begin(),feature.faces.end(),[&](auto id){
                    charge_node();
                    const auto& sides=out.faces[id.ordinal()].sides;
                    return (sides[0].fragment==first&&sides[1].fragment==last)||(sides[0].fragment==last&&sides[1].fragment==first);
                });
                if(!adjacent){relation(2);feature.contact_pairs.emplace_back(first,last);}
            }
        }
    }
    void signature(){
        auto& text=output_->signature;
        const auto add=[&](const std::string& value){
            const auto length=std::to_string(value.size());
            const auto characters=mother_sum(mother_sum(length.size(),value.size()),1);
            limit(mother_sum(text.size(),characters),request_.limits.maximum_signature_characters,"TOPOLOGY_SIGNATURE_BUDGET");
            mother_record(work_,characters);text+=length;text+=':';text+=value;
        };
        const auto number=[&](auto n){charge_node();add(std::to_string(n));};
        add(*owner_->identity);
        for(const auto& fragment:output_->fragments){add(fragment.key);add(fragment.material.value);}
        for(const auto& face:output_->faces){
            add(face.key);
            for(const auto& side:face.sides){add(side.fragment?std::to_string(side.fragment->ordinal()):"exterior");number(side.sigma);}
        }
        for(const auto& feature:output_->features){
            add(feature.key);
            for(auto point:feature.boundary_features)number(point.ordinal());
            for(const auto& pair:feature.contact_pairs){number(pair.first.ordinal());number(pair.second.ordinal());}
        }
        for(const auto& use:output_->edge_uses){
            number(use.face.ordinal());number(use.feature.ordinal());number(*use.finite_occurrence->parameter_direction());
        }
    }
};

} // namespace

ImplicitTopologySnapshot convex::publish(Atlas atlas,const MaterialTopologyRequest& request,
    SingleSourceMaterialQuota& quota,AnalysisWork& work,const AnalysisConsumption& before){
    mother_record(work,2);
    EnvelopeView rows{std::make_shared<const Atlas>(std::move(atlas)),work};
    return Publisher(std::move(rows),request,work,&quota).build(before);
}

Result<ImplicitTopologySnapshot> publish_coupled_fiber_with_work(CoupledSectionProof proof,ExactGridDescriptor grid,
    const MaterialTopologyRequest& request,AnalysisWork& work,const AnalysisConsumption& before){
    try{
        AnalysisScope scope(work);
        auto topology=curve_view_internal::accept(build_coupled_fiber_topology_with_work(std::move(proof),std::move(grid),request.limits,work));
        auto geometry=curve_view_internal::accept(build_coupled_fiber_geometry_with_work(std::move(topology),request.limits,work));
        return success(Publisher(std::move(geometry),request,work).build(before));
    }catch(const Failure& e){return failure<ImplicitTopologySnapshot>(e);}
}

} // namespace algoplasma::geometry::implicit::detail


// 2026-12-26 18:09 +0800 | Kunpeng Zhong | edit (Codex-assisted)
