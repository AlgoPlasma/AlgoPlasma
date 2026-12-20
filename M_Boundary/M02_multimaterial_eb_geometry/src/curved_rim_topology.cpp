// SPDX-License-Identifier: GPL-3.0-only
#include "curved_rim_topology.hpp"
#include "mother_topology_detail.hpp"
#include "boundary_planned_detail.hpp"
#include "local_cell_analysis_detail.hpp"
#include "regular_double_cap_mother.hpp"
#include "section_sweep_detail.hpp"
#include "single_source_material_quota.hpp"
#include "signed_factor_plane.hpp"
#include <algorithm>
#include <numeric>

namespace algoplasma::geometry::implicit::detail {
namespace {
using Maybe=std::optional<std::size_t>;
using Pair=std::array<std::size_t,2>;
using Sides=std::array<Maybe,2>;

template<class T>T take(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){const auto& first=result.diagnostics.front();fail(first.code,first.message,first.location);}
    return std::move(*result.value);
}

void require(bool yes,const char* message){
    if(!yes)fail("CURVED_RIM_TOPOLOGY_UNRESOLVED",message,"curved rim");
}

class Components {
public:
    Components(std::size_t count,AnalysisWork& work){
        mother_record(work,count);parent_.resize(count);std::iota(parent_.begin(),parent_.end(),std::size_t{0});
    }
    std::size_t root(std::size_t at){
        while(parent_[at]!=at){charge_node();at=parent_[at];}
        return at;
    }
    void join(std::size_t a,std::size_t b){
        a=root(a);b=root(b);parent_[std::max(a,b)]=std::min(a,b);
    }
private:
    std::vector<std::size_t> parent_;
};

struct Patch {
    Maybe plane;
    Sides volumes;
    bool operator==(const Patch& other)const{return plane==other.plane&&volumes==other.volumes;}
};

class Publisher {
public:
    Publisher(const ImplicitTopologySnapshot& donor,std::shared_ptr<const RimSignProof> proof,
        const CellKey& physical,const ImplicitTopologyRequest& policy,const MaterialTopologyRequest* material,
        AnalysisWork& work,SingleSourceMaterialQuota* quota)
        :donor_(donor),policy_(policy),material_(material),work_(work),quota_(quota){
        const auto& raw=subblock_source_complex(donor);
        const auto& grid=raw.preparation().assembly().descriptor();
        local_cell_internal::account_grid(grid.original);mother_record(work,32);
        owner_=std::make_shared<MotherGeometryContext>(proof->definition,raw,
            FragmentCellScope{Coordinates::XYZ,physical,proof->lower,proof->upper},grid);
        owner_->curved_rim=std::move(proof);
        owner_->definition_identity=source_identity(owner_->definition,policy.boundary.preparation.maximum_identity_characters);
    }

    ImplicitTopologySnapshot publish(const AnalysisConsumption& before,const FaceExecutionReport& initial){
        mother_record(work_,12);out_=std::make_shared<ImplicitTopologyData>();
        identity();volumes();faces();skeleton();
        if(quota_)require(quota_->pieces()==quota_->pieces_materialized()&&quota_->pieces()==quota_->piece_factory_entries()&&
            quota_->bindings()==quota_->bindings_materialized()&&quota_->bindings()==quota_->binding_factory_entries(),
            "finite donor pieces and actual original EB bindings must agree with their reservations");
        signature();
        const auto& faces=policy_.boundary.preparation.faces;
        local_cell_internal::account_grid(faces.grid);mother_string(work_,faces.geometry_version);mother_string(work_,policy_.version);
        mother_record(work_,24);
        using Request=std::variant<ImplicitTopologyRequest,MaterialTopologyRequest>;
        auto request=material_?std::make_shared<const Request>(*material_):std::make_shared<const Request>(policy_);
        MotherTopologyRequest provenance;provenance.purpose=MotherPurpose::CompleteSourceRoot;provenance.version="curved outlet quotient";
        out_->input=std::make_shared<const ImplicitTopologyInput>(owner_->definition,
            MotherTopologyBackend{std::move(provenance),nullptr,std::move(request)},owner_->identity);
        reserve_tensor_execution_report(initial,work_);
        out_->used=difference(work_.used,before);
        return ImplicitTopologyAccess::snapshot(out_);
    }

private:
    const ImplicitTopologySnapshot& donor_;
    const ImplicitTopologyRequest& policy_;
    const MaterialTopologyRequest* material_;
    AnalysisWork& work_;
    SingleSourceMaterialQuota* quota_;
    std::shared_ptr<MotherGeometryContext> owner_;
    std::shared_ptr<ImplicitTopologyData> out_;
    std::vector<Sign> signs_;
    std::vector<std::size_t> body_;
    std::vector<std::optional<Patch>> patches_;
    std::vector<std::vector<std::size_t>> uses_,curve_faces_;
    std::vector<Maybe> sector_mate_,seam_mate_;
    std::vector<int> directions_;
    struct Continuation {Pair curve,endpoint;std::array<int,2> direction;};
    std::vector<Maybe> curve_continuation_;
    std::vector<Continuation> continuations_;
    std::size_t relations_=0,vertices_=0,curves_=0,charts_=0;

    const RimSignProof& proof()const{return *owner_->curved_rim;}
    const BoundaryComplex& raw()const{return *owner_->source;}
    template<class Tag>ImplicitId<Tag> id(std::size_t index)const{return ImplicitTopologyAccess::id<Tag>(owner_->identity,index);}
    void cap(std::size_t n,std::size_t maximum,const char* code){
        if(n>maximum)fail(code,"explicit curved rim capacity exhausted before allocation","curved rim");
    }
    void relation(std::size_t n=1){relations_=mother_sum(relations_,n);cap(relations_,policy_.maximum_relations,"TOPOLOGY_RELATION_BUDGET");mother_record(work_,n);}
    template<class T>void unique(std::vector<T>& values,const T& value){
        for(const auto& other:values){charge_comparison();if(value==other)return;}
        relation();values.push_back(value);
    }
    void token(std::string& into,const std::string& value,std::size_t maximum,const char* code){
        const auto prefix=std::to_string(value.size());const auto size=mother_sum(prefix.size()+1,value.size());
        cap(mother_sum(into.size(),size),maximum,code);mother_record(work_,size);into+=prefix;into+=':';into+=value;
    }
    void identity(){
        std::string name;
        const auto add=[&](const auto& value){token(name,value,policy_.maximum_identity_characters,"TOPOLOGY_IDENTITY_BUDGET");};
        add(material_?"curved-rim-material-v1":"curved-rim-implicit-v1");add(*owner_->definition_identity);
        add(policy_.version);add(cell_address(owner_->root.cell));add(policy_.boundary.preparation.faces.geometry_version);
        add(proof().source.value);
        // This namespace depends on the original one-cell scope and source.
        // Exact coordinate tokens are canonical, with no hash collisions.
        for(int axis=0;axis<3;++axis){add(owner_->grid.exact_edges[axis].front());add(owner_->grid.exact_edges[axis].back());}
        mother_record(work_,1);owner_->identity=std::make_shared<const std::string>(std::move(name));
    }
    void signature(){
        const auto add=[&](const auto& value){token(out_->signature,value,policy_.maximum_signature_characters,"TOPOLOGY_SIGNATURE_BUDGET");};
        add(*owner_->identity);
        for(const auto& fragment:out_->fragments){charge_node();add(fragment.key);add(fragment.material.value);}
        for(const auto& face:out_->faces){
            charge_node();add(face.key);for(const auto& side:face.sides)if(side.fragment)add(std::to_string(side.fragment->ordinal()));
            for(const auto& feature:face.internal_features)add(std::to_string(feature.ordinal()));
        }
        for(const auto& feature:out_->features){
            charge_node();add(feature.key);for(const auto& end:feature.boundary_features)add(std::to_string(end.ordinal()));
        }
        for(const auto& use:out_->edge_uses){
            charge_node();add(std::to_string(use.face.ordinal()));add(std::to_string(use.feature.ordinal()));
            add(std::to_string(*use.finite_occurrence->parameter_direction()));
        }
        for(const auto& point:out_->point_uses){
            charge_node();add(std::to_string(point.face.ordinal()));add(std::to_string(point.feature.ordinal()));
            for(const auto& branch:point.branches){add(std::to_string(branch.use.ordinal()));add(std::to_string(branch.end_occurrence));}
        }
    }

    Sign sign(const ImplicitFragmentRecord& fragment){
        const auto& cell=donor_.cells().at(fragment.cell.ordinal()).cell;
        const auto offset=cell.index[proof().axis]-owner_->grid.original.first_cell[proof().axis];
        require(offset==0||offset==1,"donor layer must be one of the two exact closed slabs");
        if((offset==0)!=proof().mixed_low)return proof().pure_sign;
        const auto* volume=fragment.volume.single_cell_support();
        require(volume&&(volume->sign()==Sign::Positive||volume->sign()==Sign::Negative),"actual transverse donor needs a strict original polynomial region");
        return (volume->sign()==Sign::Positive)==(proof().radial_sign>0)?Sign::Positive:Sign::Negative;
    }
    MaterialQuery material(Sign value){
        auto out=take(interpret_with_work(owner_->definition,{{proof().source,value,Domain::Valid,{}}},work_));
        require(out.complete&&out.query.state==MaterialState::Interior&&out.query.material,
            "each actual strict original sign needs its unique original material");
        return std::move(out.query);
    }
    void volumes(){
        const auto negative=material(Sign::Negative),positive=material(Sign::Positive);
        require(negative.material!=positive.material,"one true interface needs two distinct original materials");
        const auto count=donor_.fragments().size();mother_record(work_,2*count);body_.resize(count);
        Components joins(count,work_);
        for(const auto& fragment:donor_.fragments()){charge_node();signs_.push_back(sign(fragment));}
        // Every two-sided donor face has actual positive area. This includes
        // the transverse face in the pure slab and the two axial openings.
        for(const auto& face:donor_.faces()){
            charge_node();if(!face.sides[0].fragment||!face.sides[1].fragment)continue;
            const auto a=face.sides[0].fragment->ordinal(),b=face.sides[1].fragment->ordinal();
            if(signs_[a]==signs_[b])joins.join(a,b);
        }
        const auto cell=id<ImplicitCellTag>(0);
        mother_record(work_,12);out_->cells.push_back({cell,"curved-rim-cell",owner_->root.cell,{}});
        mother_record(work_,count);std::vector<Maybe> map(count);
        for(const auto& fragment:donor_.fragments()){
            charge_node();const auto ordinal=fragment.id.ordinal();auto& index=map[joins.root(ordinal)];
            const auto& exact=signs_[ordinal]==Sign::Negative?negative:positive;
            if(!index){
                index=owner_->volumes.size();cap(*index+1,policy_.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
                auto key="rim-fragment:"+std::to_string(*index);
                mother_string(work_,key);mother_record(work_,14+exact.confirmed_regions.size());
                owner_->volumes.push_back({key,{},{}});
                auto geometry=ImplicitTopologyAccess::volume(std::make_shared<const FragmentVolumeData>(FragmentVolumeData{
                    key,owner_->root,OrderedVolumeRef(MotherVolumeAddress{owner_,*index})}));
                const auto fragment_id=id<ImplicitFragmentTag>(*index);
                out_->cells.front().fragments.push_back(fragment_id);
                out_->fragments.push_back({fragment_id,std::move(key),cell,*exact.material,exact.confirmed_regions,std::move(geometry),{}, {}});
            }
            body_[ordinal]=*index;auto& body=owner_->volumes[*index];
            relation(2);body.pieces.push_back(*fragment.volume.single_cell_support());body.leaves.push_back(fragment.cell.ordinal());
        }
    }

    std::optional<Patch> patch(const ImplicitFaceRecord& source){
        Sides raw_volumes;
        for(std::size_t s=0;s<2;++s)if(auto f=source.sides[s].fragment)raw_volumes[s]=f->ordinal();
        if(raw_volumes[0]&&raw_volumes[1]){
            const auto a=*raw_volumes[0],b=*raw_volumes[1];
            if(body_[a]==body_[b])return {};
            require(signs_[a]!=signs_[b],"unequal adjacent physical sides need opposite certified source signs");
            return Patch{{},signs_[a]==Sign::Negative?Sides{body_[a],body_[b]}:Sides{body_[b],body_[a]}};
        }
        const auto* wall=source.geometry.grid_face();
        require(wall&&(raw_volumes[0]||raw_volumes[1]),"actual exterior donor needs one physical side and its real wall");
        const auto lo=owner_->grid.original.first_cell[wall->axis];
        const auto hi=lo+static_cast<std::int64_t>(owner_->grid.cell_shape[wall->axis]);
        require(wall->fixed_index==lo||wall->fixed_index==hi,"only a true physical wall may be exterior");
        Sides volumes;
        for(std::size_t s=0;s<2;++s)if(raw_volumes[s])volumes[s]=body_[*raw_volumes[s]];
        return Patch{std::size_t(2*wall->axis+(wall->fixed_index==hi)),volumes};
    }

    void faces(){
        const auto count=donor_.faces().size();mother_record(work_,4*count);
        // Each axial donor face is the exact cross-section of its adjacent
        // extruded region. Keep one section per raw three-dimensional atom.
        mother_record(work_,body_.size());std::vector<bool> sampled(body_.size(),false);
        owner_->source_faces.reserve(count);owner_->face_parent.resize(count);patches_.resize(count);uses_.resize(count);
        mother_record(work_,raw().curves().size());curve_faces_.resize(raw().curves().size());
        Components joins(count,work_);
        for(const auto& old:donor_.faces()){
            charge_node();const auto at=old.id.ordinal();patches_[at]=patch(old);
            const auto retain=[&]{owner_->source_faces.push_back(old.geometry);};
            if(patches_[at]&&!patches_[at]->plane&&quota_){quota_->create_binding(work_,retain);quota_->materialize_binding();}
            else retain();
            if(const auto* grid=old.geometry.grid_face();grid&&grid->axis==proof().axis){
                for(const auto& side:old.sides)if(side.fragment){
                    const auto atom=side.fragment->ordinal();
                    if(sampled[atom])continue;
                    const auto& cell=donor_.cells()[donor_.fragments()[atom].cell.ordinal()].cell;
                    relation(3);sampled[atom]=true;
                    owner_->rim_volume_sections.push_back({body_[atom],at,cell.index[proof().axis]==0});
                }
            }
            if(!patches_[at])continue;
            for(const auto& id:old.edge_uses){
                charge_node();const auto& use=donor_.edge_uses().at(id.ordinal());
                require(use.original_use.has_value(),"actual donor edge must keep its native occurrence");
                const auto ci=raw().face_uses().at(use.original_use->value).curve.id().value;
                for(auto previous:curve_faces_[ci])if(*patches_[previous]==*patches_[at])joins.join(previous,at);
                relation(2);curve_faces_[ci].push_back(at);uses_[at].push_back(use.original_use->value);
            }
        }
        require(owner_->rim_volume_sections.size()==body_.size(),"each actual extruded region needs an exact connected axial section");
        mother_record(work_,count);std::vector<Maybe> groups(count);
        for(std::size_t at=0;at<count;++at){
            charge_node();if(!patches_[at])continue;
            auto& group=groups[joins.root(at)];
            if(!group){
                group=owner_->faces.size();cap(*group+1,policy_.maximum_faces,"TOPOLOGY_FACE_BUDGET");
                cap(*group+1,policy_.boundary.preparation.maximum_faces,"BOUNDARY_FACE_BUDGET");
                auto key="rim-face:"+std::to_string(*group);mother_string(work_,key);mother_record(work_,14);
                MotherFaceGeometry face;face.finite.key=std::move(key);face.root_plane=patches_[at]->plane;
                face.source_zero=!face.root_plane;face.finite.layers=patches_[at]->volumes;
                owner_->faces.push_back(std::move(face));
            }
            owner_->face_parent[at]=*group;relation();owner_->faces[*group].children.push_back(at);
        }
    }

    std::size_t point(std::size_t raw_point){
        auto& mapped=owner_->point_parent.at(raw_point);
        if(mapped)return *mapped;
        cap(++vertices_,policy_.boundary.maximum_vertices,"COMPLEX_VERTEX_BUDGET");
        mapped=feature(0);auto& actual=owner_->features[*mapped];
        actual.point=raw().vertices().at(raw_point);return *mapped;
    }
    std::size_t feature(int dimension){
        const auto ordinal=owner_->features.size();cap(ordinal+1,policy_.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
        mother_record(work_,14);
        MotherFeatureGeometry geometry;geometry.finite.key="rim-feature:"+std::to_string(ordinal);geometry.finite.dimension=dimension;geometry.published=true;
        owner_->features.push_back(std::move(geometry));return ordinal;
    }
    std::size_t curve(std::size_t raw_curve){
        auto& mapped=owner_->curve_parent.at(raw_curve);
        if(mapped)return *mapped;
        cap(++curves_,policy_.boundary.maximum_curves,"COMPLEX_CURVE_BUDGET");
        const auto ordinal=feature(1);
        const auto add_span=[&](std::size_t id,int direction){
            const auto& actual=raw().curves()[id];
            charts_=mother_sum(charts_,actual.charts().size());cap(charts_,policy_.boundary.maximum_charts,"COMPLEX_CHART_BUDGET");
            relation();owner_->features[ordinal].spans.push_back({id,direction});owner_->curve_parent[id]=ordinal;
        };
        const auto add_point=[&](std::size_t raw_point){
            const auto endpoint=point(raw_point);relation(2);
            owner_->features[ordinal].source_ends.push_back(raw_point);
            owner_->features[ordinal].finite.endpoints.push_back(endpoint);
        };
        if(const auto joined=curve_continuation_[raw_curve]){
            const auto& continuation=continuations_[*joined];
            for(std::size_t end=0;end<2;++end){
                add_span(continuation.curve[end],continuation.direction[end]);
                add_point(continuation.endpoint[end]);
            }
        }else{
            const auto& actual=raw().curves()[raw_curve];add_span(raw_curve,1);
            if(actual.end_occurrences()){
                for(const auto& end:*actual.end_occurrences())add_point(end.vertex.id().value);
            }else owner_->features[ordinal].closed=true;
        }
        return ordinal;
    }

    int orientation_on_feature(std::size_t face,std::size_t native,std::size_t feature)const{
        const auto source=raw().face_uses()[native].curve.id().value;
        for(const auto& span:owner_->features[feature].spans){
            charge_node();if(span.source_curve==source)return span.direction*walk(native,face);
        }
        fail("CURVED_RIM_TOPOLOGY_UNRESOLVED","retained finite use must have its actual canonical curve span","curved rim");
    }

    std::size_t occurrence(std::size_t face,const std::vector<std::size_t>& cycle,std::size_t begin,std::size_t end){
        const auto id=curve(raw().face_uses()[cycle[begin]].curve.id().value);
        const int direction=orientation_on_feature(face,cycle[begin],id);
        const auto& geometry=owner_->features[id];const auto& ends=geometry.finite.endpoints;
        require(geometry.spans.size()==end-begin,"the complete physical use needs every joined original span");
        MotherBoundaryOccurrence use;use.face=face;use.feature=id;use.parameter_direction=direction;
        if(!ends.empty())use.endpoints=direction>0?Pair{ends[0],ends[1]}:Pair{ends[1],ends[0]};
        relation(3);
        for(auto i=begin;i<end;++i){
            charge_node();const auto native=cycle[i];const auto& wire=raw().face_uses().at(native);
            require(orientation_on_feature(face,native,id)==direction,
                "adjacent true native sectors must travel in the same complete curve direction");
            relation(mother_sum(1,wire.pieces.size()));use.source_uses.push_back({native});
            use.restrictions.insert(use.restrictions.end(),wire.pieces.begin(),wire.pieces.end());
        }
        owner_->occurrences.push_back(std::move(use));return owner_->occurrences.size()-1;
    }

    int face_orientation(const GeometricFaceRef& geometry,const MotherFaceGeometry& parent)const{
        int axis,normal=1;std::array<int,2> axes;
        if(const auto* grid=geometry.grid_patch()){
            axis=grid->chart().normal_axis;axes=grid->chart().axes;
            if(parent.source_zero)normal=((proof().pure_sign==Sign::Positive)==proof().mixed_low)?1:-1;
        }else{
            const auto* cell=geometry.owning_cell();
            require(geometry.cell_root()&&cell&&cell->monotonicity(),"actual polynomial side needs its strict transverse cell certificate");
            axis=cell->monotonicity()->axis;axes=cell->projection_axes();
            normal=(cell->monotonicity()->increasing?1:-1)*proof().radial_sign;
        }
        // A native planar walk is oriented by the two projection coordinates.
        // Transport to the +Cartesian normal or original negative-to-positive
        // source normal before connecting sectors across the axial cut.
        const auto projection=(axis==1?-1:1)*(axes[0]<axes[1]?1:-1);
        return normal*projection;
    }

    void native_sectors(){
        const auto n=raw().face_uses().size(),ports=mother_sum(n,n);
        mother_record(work_,mother_sum(n,mother_sum(ports,ports)));
        sector_mate_.resize(ports);seam_mate_.resize(ports);directions_.resize(n);
        const auto& data=ComplexAccess::get(raw());
        if(data.planned_relations)for(const auto& use:data.planned_relations->uses){
            charge_node();directions_.at(use.public_use)=use.walk_direction;
        }
        for(const auto& use:raw().point_uses()){
            charge_node();if(use.isolated)continue;
            require(use.branches.size()==2,"nonisolated original rim sector must have two actual incident uses");
            const auto a=use.branches[0].use.value*2+use.branches[0].end_occurrence;
            const auto b=use.branches[1].use.value*2+use.branches[1].end_occurrence;
            require(a!=b&&!sector_mate_[a]&&!sector_mate_[b],"an original oriented sector cannot be duplicated");
            sector_mate_[a]=b;sector_mate_[b]=a;
        }

        // Legacy B1/Product faces need an orientation anchor from a genuine
        // boundary of their rectangular area. The selected interior lies on
        // the same side as the rectangle interior. The exact occurrence
        // transport assigns the remaining germs of each directed cycle.
        std::vector<std::size_t> queue;
        const auto orient=[&](std::size_t i,int direction){
            if(directions_[i])require(directions_[i]==direction,"actual original UV walk directions disagree");
            else{directions_[i]=direction;relation();queue.push_back(i);}
        };
        for(const auto& per_face:uses_)for(auto i:per_face){
            charge_node();const auto& use=raw().face_uses()[i];
            if(directions_[i]){relation();queue.push_back(i);continue;}
            for(const auto& piece:use.pieces){
                charge_node();const auto* original=piece.atom().area_boundary();
                if(!original||original->request_edges().size()!=1)continue;
                const auto edge=original->request_edges().front();
                const auto axis=*piece.atom().parameter_axis();
                const auto& area=use.face.grid_patch()?use.face.grid_patch()->area():use.face.cell_root()->projection();
                const bool fixed_first=edge==RectangleEdge::FirstLower||edge==RectangleEdge::FirstUpper;
                if(axis!=area.axes()[fixed_first?1:0])continue;
                const int uv=edge==RectangleEdge::FirstLower||edge==RectangleEdge::SecondUpper?-1:1;
                orient(i,uv*piece.parameter_direction()*piece.chart().direction());
            }
        }
        for(std::size_t i=0;i<queue.size();++i){
            charge_node();const auto raw=queue[i];
            for(std::size_t end=0;end<2;++end){
                const auto other=sector_mate_[raw*2+end];if(!other)continue;
                const bool entry=end==(directions_[raw]>0?0u:1u);
                orient(*other/2,((*other%2==0)!=entry)?1:-1);
            }
        }
    }

    int walk(std::size_t native,std::size_t face)const{
        const auto sign=directions_[native];
        require(sign==1||sign==-1,"visible finite patch use needs a native directed walk");
        return sign*face_orientation(raw().face_uses()[native].face,owner_->faces[face]);
    }

    std::size_t successor(std::size_t used,std::size_t face){
        auto port=used*2+(walk(used,face)>0?1:0);
        for(std::size_t i=0;i<sector_mate_.size();++i){
            charge_node();require(sector_mate_[port].has_value(),"retained boundary has an actual native point sector");
            const auto next=*sector_mate_[port];
            require(next%2==(walk(next/2,face)>0?0u:1u),"oriented native sector must enter the next actual boundary germ");
            if(!seam_mate_[next])return next/2;
            port=*seam_mate_[next];
            require(port%2==(walk(port/2,face)>0?1u:0u),"glued seam must preserve the complementary oriented sectors");
        }
        fail("CURVED_RIM_TOPOLOGY_UNRESOLVED","retained original boundary sector must leave the eliminated seam","curved rim");
    }

    void cycles(std::size_t face,std::vector<std::size_t> pending){
        auto& target=owner_->faces[face].finite;
        while(!pending.empty()){
            std::vector<std::size_t> native_cycle;const auto start=pending.front();
            const auto feature=[&](std::size_t native){return curve(raw().face_uses()[native].curve.id().value);};
            auto next=start;
            do{
                charge_node();const auto found=std::find_if(pending.begin(),pending.end(),[&](auto use){charge_node();return use==next;});
                require(found!=pending.end(),"every directed native boundary occurrence belongs to just one finite cycle");
                const auto current=feature(next);
                pending.erase(found);relation();native_cycle.push_back(next);
                if(owner_->features[current].closed)break;
                next=successor(next,face);
            }while(next!=start);
            if(native_cycle.size()>1&&feature(native_cycle.front())==feature(native_cycle.back()))
                std::rotate(native_cycle.begin(),native_cycle.end()-1,native_cycle.end());
            std::vector<std::size_t> cycle;
            for(std::size_t begin=0;begin<native_cycle.size();){
                charge_node();const auto current=feature(native_cycle[begin]);auto end=begin+1;
                while(end<native_cycle.size()&&feature(native_cycle[end])==current){charge_node();++end;}
                const auto used=occurrence(face,native_cycle,begin,end);relation();cycle.push_back(used);begin=end;
            }
            // Multiple cycles require a separate original hole relationship.
            require(target.cycles.empty(),"multiple complete rim cycles need an original hole-orientation proof");
            for(std::size_t i=0;i<cycle.size();++i){
                charge_node();const auto outgoing=cycle[i],incoming=cycle[(i+cycle.size()-1)%cycle.size()];
                const auto& edge=owner_->occurrences[outgoing];
                if(owner_->features[edge.feature].closed)continue;
                const auto point=edge.endpoints[0];
                require(owner_->occurrences[incoming].endpoints[1]==point,"actual native sector must preserve both formal endpoint occurrences");
                MotherBoundaryOccurrence use;use.face=face;use.feature=point;use.parameter_direction=0;use.endpoints={point,point};
                relation(3);target.point_uses.push_back({owner_->occurrences.size(),incoming,outgoing});
                owner_->occurrences.push_back(std::move(use));
            }
            relation(2);target.cycles.push_back(std::move(cycle));target.inner.push_back(false);
        }
    }

    void grid_continuations(const std::vector<std::vector<std::size_t>>& stars){
        const auto& curves=raw().curves();
        mother_record(work_,mother_sum(curves.size(),raw().vertices().size()));
        curve_continuation_.resize(curves.size());
        std::vector<std::vector<Pair>> endpoints(raw().vertices().size());
        for(std::size_t i=0;i<curves.size();++i){
            charge_node();
            if(stars[i].empty()||!curves[i].end_occurrences())continue;
            for(std::size_t end=0;end<2;++end){
                const auto p=(*curves[i].end_occurrences())[end].vertex.id().value;
                relation();endpoints[p].push_back({i,end});
            }
        }
        geometry_internal::Ledger ledger(work_);auto& w=ledger.w;
        const auto axial=proof().axis;
        const auto cut=BoundaryAccess::rational(w.text(geometry_internal::decimal_number(proof().cut,w)));
        RootEquivalence roots(ComplexAccess::get(raw()).input->comparisons,work_,policy_.boundary.maximum_proofs);
        for(std::size_t p=0;p<endpoints.size();++p){
            charge_node();const auto& branches=endpoints[p];
            if(branches.size()!=2||branches[0][0]==branches[1][0])continue;
            const auto& star=stars[branches[0][0]];
            if(star.size()!=2||star!=stars[branches[1][0]])continue;
            const auto a=owner_->faces[star[0]].root_plane,b=owner_->faces[star[1]].root_plane;
            if(!a||!b||*a/2==*b/2||*a/2==std::size_t(axial)||*b/2==std::size_t(axial))continue;
            // Equal retained incidence on both physical planes proves that
            // these spans lie on the same grid line. The actual two opposite
            // axial halves at the auxiliary height prove finite continuation.
            if(roots.compare(raw().vertices()[p].coordinates()[axial],cut)!=RootOrder::Equal)continue;
            Pair native{},outer{};std::array<int,2> directions{};
            for(const auto& branch:branches){
                const auto i=branch[0],end=branch[1];const auto& raw=curves[i];
                const bool axial_charts=std::all_of(raw.charts().begin(),raw.charts().end(),[&](const auto& chart){
                    charge_node();return chart.parameter_axis()==axial;
                });
                if(!axial_charts||curve_continuation_[i])break;
                const auto& outside=(*raw.end_occurrences())[1-end].vertex;
                const auto order=roots.compare(outside.coordinates()[axial],cut);
                if(order!=RootOrder::Less&&order!=RootOrder::Greater)break;
                const std::size_t side=order==RootOrder::Less?0:1;
                native[side]=i;outer[side]=outside.id().value;directions[side]=end==side? -1:1;
            }
            if(directions[0]&&directions[1]){
                relation(3);const auto index=continuations_.size();continuations_.push_back({native,outer,directions});
                for(auto i:native)curve_continuation_[i]=index;
            }
        }
    }

    void skeleton(){
        const auto points=raw().vertices().size(),curves=raw().curves().size(),faces=owner_->faces.size();
        mother_record(work_,mother_sum(points,mother_sum(curves,curves+2*faces)));
        owner_->point_parent.resize(points);owner_->curve_parent.resize(curves);
        native_sectors();
        std::vector<std::vector<std::size_t>> boundary(faces),internal(faces),stars(curves);
        for(std::size_t fi=0;fi<faces;++fi){
            auto& face=owner_->faces[fi];std::map<std::size_t,std::vector<std::size_t>> by_curve;
            for(auto patch:face.children)for(auto use:uses_[patch]){
                charge_node();relation();by_curve[raw().face_uses()[use].curve.id().value].push_back(use);
            }
            for(const auto& [id,rows]:by_curve){
                charge_node();require(rows.size()<=2,"a simple face curve has at most two distinct face-patch occurrences");
                if(rows.size()==1){relation(2);boundary[fi].push_back(rows[0]);stars[id].push_back(fi);continue;}
                const auto& a=raw().face_uses()[rows[0]].face;
                const auto& b=raw().face_uses()[rows[1]].face;
                require(a.id()!=b.id()&&walk(rows[0],fi)==-walk(rows[1],fi),
                    "seam cancellation requires complementary directed uses of different certified patches");
                // An inner cap/side seam keeps its true native arc.
                if(raw().face_uses()[rows[0]].curve.end_occurrences())for(std::size_t end=0;end<2;++end){
                    const auto p=rows[0]*2+end,q=rows[1]*2+end;
                    require(!seam_mate_[p]&&!seam_mate_[q],"a cancelled seam has two unique native sectors");
                    seam_mate_[p]=q;seam_mate_[q]=p;
                }
                if(face.source_zero&&bool(a.grid_patch())!=bool(b.grid_patch())){
                    relation(2);internal[fi].push_back(id);stars[id].push_back(fi);
                }
            }
        }
        grid_continuations(stars);
        for(std::size_t fi=0;fi<faces;++fi){
            for(auto id:internal[fi]){relation();owner_->faces[fi].internal.push_back(curve(id));}
            cycles(fi,std::move(boundary[fi]));
        }
        publish_features();publish_faces();
    }

    void publish_features(){
        for(std::size_t i=0;i<owner_->features.size();++i){
            charge_node();const auto& native=owner_->features[i].finite;
            auto geometry=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{
                native.key,OrderedFeatureRef(MotherFeatureAddress{owner_,i})}));
            mother_record(work_,10);ImplicitFeatureRecord out{id<ImplicitFeatureTag>(i),native.key,native.dimension,std::move(geometry),{},{},{},{},{}};
            for(auto end:native.endpoints){relation();out.boundary_features.push_back(id<ImplicitFeatureTag>(end));}
            out_->features.push_back(std::move(out));
        }
    }

    void publish_faces(){
        std::size_t walls=0,walks=0,walk_uses=0,restrictions=0;
        for(std::size_t at=0;at<owner_->faces.size();++at){
            charge_node();auto& native=owner_->faces[at];const auto face_id=id<ImplicitFaceTag>(at);
            Maybe plane=native.root_plane;std::optional<GridFaceKey> wall;
            ImplicitFaceDirection direction{ImplicitDirectionKind::SourceGradient,{},proof().source};
            if(plane){
                cap(++walls,policy_.boundary.preparation.faces.maximum_patches,"FACE_PATCH_BUDGET");
                const auto axis=static_cast<int>(*plane/2);const auto& cell=owner_->root.cell;
                std::array<std::int64_t,2> tangent;for(int a=0,t=0;a<3;++a)if(a!=axis)tangent[t++]=cell.index[a];
                wall=GridFaceKey{cell.grid,cell.version,cell.layer,axis,cell.index[axis]+static_cast<std::int64_t>(*plane%2),tangent};
                direction={ImplicitDirectionKind::GridAxis,axis,{}};
            }
            mother_record(work_,18);auto geometry=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{
                nullptr,{at},native.finite.key,OrderedFaceRef(MotherFaceAddress{owner_,at}),wall,owner_->root.cell,{},owner_->definition_identity}));
            ImplicitFaceRecord face{face_id,native.finite.key,geometry,plane?FaceRole::PhysicalExterior:FaceRole::MaterialInterface,
                direction,{}, {},{},{},{}};
            for(std::size_t s=0;s<2;++s){
                const auto sigma=s?-1:1;face.sides[s].sigma=sigma;
                if(!native.finite.layers[s])continue;
                const auto body=*native.finite.layers[s];const auto fragment=id<ImplicitFragmentTag>(body);
                face.sides[s]={ImplicitSideKind::Fragment,fragment,sigma};
                cap(out_->incidences.size()+1,policy_.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");
                const auto use=id<ImplicitIncidenceTag>(out_->incidences.size());relation(3);
                out_->incidences.push_back({use,fragment,face_id,s,sigma});out_->fragments[body].incidences.push_back(use);
            }
            if(!plane){
                const auto material=[&](std::size_t s){return SurfaceSideEvidence{SurfaceSideKind::KnownMaterial,out_->fragments[*native.finite.layers[s]].material};};
                auto tags=take(surfaces_with_work(owner_->definition,proof().source,material(0),material(1),work_));
                require(tags.complete,"both original interface materials must resolve surface tags");face.surface_tags=std::move(tags.tags);
            }
            const auto use_feature=[&](std::size_t index){
                auto& feature=out_->features[index];unique(feature.faces,face_id);
                for(const auto& side:face.sides)if(side.fragment)unique(feature.fragments,*side.fragment);
                for(const auto& end:feature.boundary_features){
                    auto& endpoint=out_->features[end.ordinal()];unique(endpoint.faces,face_id);
                    for(const auto& side:face.sides)if(side.fragment)unique(endpoint.fragments,*side.fragment);
                }
                return id<ImplicitFeatureTag>(index);
            };
            const auto support=geometry.finite_support();
            for(auto internal:native.internal){relation();face.internal_features.push_back(use_feature(internal));}
            std::map<std::size_t,ImplicitEdgeUseId> graph_uses;
            for(std::size_t i=0;i<native.finite.cycles.size();++i){
                cap(++walks,policy_.boundary.preparation.maximum_walks,"BOUNDARY_WALK_BUDGET");
                const auto& cycle=native.finite.cycles[i];
                for(std::size_t j=0;j<cycle.size();++j){
                    charge_node();cap(++walk_uses,policy_.boundary.preparation.maximum_walk_uses,"BOUNDARY_WALK_USE_BUDGET");
                    cap(out_->edge_uses.size()+1,policy_.boundary.maximum_uses,"COMPLEX_USE_BUDGET");
                    const auto& occurrence=owner_->occurrences[cycle[j]];
                    restrictions=mother_sum(restrictions,occurrence.restrictions.size());
                    cap(restrictions,policy_.boundary.maximum_restrictions,"COMPLEX_RESTRICTION_BUDGET");
                    const auto feature=use_feature(occurrence.feature);
                    auto edge=id<ImplicitEdgeUseTag>(out_->edge_uses.size());relation(4);
                    out_->edge_uses.push_back({edge,face_id,feature,{},{},{},support.cycle_use(i,j)});
                    face.edge_uses.push_back(edge);out_->features[feature.ordinal()].edge_uses.push_back(edge);graph_uses.emplace(cycle[j],edge);
                }
            }
            for(const auto& sector:native.finite.point_uses){
                charge_node();cap(out_->point_uses.size()+1,policy_.boundary.maximum_point_uses,"COMPLEX_POINT_USE_BUDGET");
                const auto feature=use_feature(owner_->occurrences[sector.occurrence].feature);
                const auto incoming=owner_->occurrences[sector.incoming].parameter_direction>0?1u:0u;
                const auto outgoing=owner_->occurrences[sector.outgoing].parameter_direction>0?0u:1u;
                const auto use=id<ImplicitPointUseTag>(out_->point_uses.size());relation(7);
                out_->point_uses.push_back({use,face_id,feature,{},false,
                    {{graph_uses.at(sector.incoming),incoming},{graph_uses.at(sector.outgoing),outgoing}},{},{},
                    FiniteAccess::occurrence(support,3,0,sector.occurrence)});
                face.point_uses.push_back(use);out_->features[feature.ordinal()].point_uses.push_back(use);
            }
            out_->faces.push_back(std::move(face));
        }
    }
};

CheckedDefinition donor_definition(const RimSignProof& proof,AnalysisWork& work){
    // These labels are used only to resolve the complete polynomial donor.
    // Physical publication reinterprets the actual original definition.
    Input input;input.functions={{{"rim_section"},curved_rim_section_expression(proof,work)}};
    input.materials={{"section_negative"},{"section_positive"}};
    input.rules={{{"section_negative"},{"section_negative"},"rim_section<0"},
                 {{"section_positive"},{"section_positive"},"rim_section>0"}};
    return take(check(std::move(input)));
}

ImplicitTopologyRequest donor_policy(const RimSignProof& proof,const ImplicitTopologyRequest& policy,AnalysisWork& work){
    local_cell_internal::account_grid(policy.boundary.preparation.faces.grid);mother_record(work,48);
    auto donor=policy;donor.version="private curved-rim section";
    auto& limits=donor.boundary;auto& prep=limits.preparation;auto& faces=prep.faces;
    faces.source={"rim_section"};faces.grid.first_cell={};faces.roi.reset();faces.worker_count=1;
    faces.preferred_cell_axis.reset();faces.grid.edges[proof.axis].insert(faces.grid.edges[proof.axis].begin()+1,proof.cut);
    auto records=work.budget.maximum_records;
    faces.maximum_cells=2;faces.maximum_faces=faces.maximum_patches=records;
    prep.maximum_edges=prep.maximum_faces=prep.maximum_analyses=records;
    prep.maximum_walks=prep.maximum_walk_uses=records;
    limits.maximum_vertices=limits.maximum_curves=limits.maximum_charts=limits.maximum_restrictions=limits.maximum_uses=
        limits.maximum_point_uses=records;
    limits.maximum_signature_characters=records;
    donor.maximum_fragments=donor.maximum_faces=donor.maximum_features=donor.maximum_incidences=donor.maximum_relations=
        donor.maximum_identity_characters=donor.maximum_signature_characters=records;
    return donor;
}

// A transverse polynomial need not have a strictly signed partial over
// the whole footprint. Only this early cell stop permits another proof.
bool needs_section_sweep(const ImplicitTopologyOutcome& carrier,AnalysisWork& work,SingleSourceMaterialQuota* quota){
    if(geometry_internal::stopped(work)||(quota&&(quota->failure()||quota->pieces()||quota->bindings()))||
        !carrier.boundary_failure||!carrier.execution_report||carrier.failures.size()!=1||
        carrier.failures.front().kind==ImplicitTopologyFailureKind::BudgetExhausted)return false;
    const auto& execution=*carrier.execution_report;
    const auto& issues=carrier.boundary_failure->face_failures;
    if(execution.face_stage().started_tasks||execution.cell_stage().succeeded_tasks||
        issues.empty()||issues.size()!=execution.cell_stage().failed_tasks)return false;
    return std::all_of(issues.begin(),issues.end(),[](const FaceAssemblyFailure& issue){
        return issue.stage=="cell"&&issue.cell&&issue.cell_attempts.empty()&&issue.diagnostics.size()==2&&
            issue.diagnostics[0].code=="CELL_MONOTONICITY"&&issue.diagnostics[1].code=="FACE_CELL_PARTIAL";
    });
}

std::shared_ptr<FaceExecutionData> physical_report(const FaceExecutionReport& old){
    auto data=std::make_shared<FaceExecutionData>();
    data->cells=old.cell_stage();data->faces=old.face_stage();data->failures=old.failures();
    return data;
}

void report(ImplicitTopologyOutcome& out,const FaceExecutionReport& old,AnalysisWork& work,const AnalysisConsumption& before){
    auto data=physical_report(old);
    data->total=difference(work.used,before);
    data->serial=difference(difference(data->total,data->cells.consumption),data->faces.consumption);
    out.consumption=data->total;out.execution_report=FacesAccess::report(std::move(data));
}
}

std::optional<Result<ImplicitTopologyOutcome>> try_curved_rim_with_work(const CheckedDefinition& original,
    const ImplicitTopologyRequest& policy,const MaterialTopologyRequest* material,BoundaryComplexOutcome& initial,
    AnalysisWork& work,const AnalysisConsumption& before,SingleSourceMaterialQuota* quota){
    if(policy.maximum_local_depth==0||geometry_internal::stopped(work)||!initial.execution_report||initial.complex||initial.face_failures.size()!=1)return {};
    const auto& failed=initial.face_failures.front();
    if(failed.stage!="cell"||!failed.cell||failed.diagnostics.empty()||failed.diagnostics.front().code!="CELL_SMOOTHNESS")return {};
    const auto& faces=policy.boundary.preparation.faces;
    for(const auto& coordinates:faces.grid.edges)if(coordinates.size()!=2)return {};
    auto execution=*initial.execution_report;
    if(execution.cell_stage().failed_tasks!=1||execution.face_stage().started_tasks)return {};
    ImplicitTopologyOutcome out;
    std::string stage="curved rim source evidence";
    try{
        AnalysisScope scope(work);std::array<std::string,3> lower,upper;
        for(int a=0;a<3;++a){lower[a]=faces.grid.edges[a].front();upper[a]=faces.grid.edges[a].back();}
        auto proof=prove_curved_rim(original,faces.source,lower,upper,work);
        if(!proof)return {};
        if(!policy.boundary.preparation.maximum_faces)fail("BOUNDARY_FACE_BUDGET","one actual physical rim needs published finite faces","curved rim");
        if(policy.boundary.preparation.maximum_edges<12)fail("BOUNDARY_EDGE_BUDGET","one actual physical cell has twelve edges","curved rim");
        if(policy.boundary.preparation.maximum_analyses<12)fail("BOUNDARY_ANALYSIS_BUDGET","one actual physical cell has twelve physical edge carriers","curved rim");
        stage="curved rim finite section";
        auto carrier=take(signed_factor_carrier_topology_with_work(donor_definition(*proof,work),donor_policy(*proof,policy,work),work,quota));
        if(carrier.snapshot){
            // The private native signature has a preallocation bound above.
            // Account its retained text in this same original work ledger.
            mother_string(work,subblock_source_complex(*carrier.snapshot).signature());
            mother_string(work,carrier.snapshot->signature());
            stage="curved rim material quotient";
            mother_record(work,1);
            auto owner=std::make_shared<const RimSignProof>(std::move(*proof));
            out.snapshot.emplace(Publisher(*carrier.snapshot,std::move(owner),*failed.cell,policy,material,work,quota).publish(before,execution));
        }else{
            if(!faces.grid.layer.ml&&!faces.grid.layer.mg&&needs_section_sweep(carrier,work,quota)){
                // Keep the reason on the physical cell, never publish private
                // cell indices or count the carrier as extra host-grid tasks.
                const auto& cause=carrier.boundary_failure->face_failures.front().diagnostics.front();
                reserve_tensor_execution_report(execution,work);
                mother_record(work,9);mother_string(work,stage);
                mother_string(work,failed.cell->grid);mother_string(work,failed.cell->version);
                mother_string(work,cause.code);mother_string(work,cause.message);mother_string(work,cause.location);
                auto prior=physical_report(execution);
                prior->failures.push_back({stage,failed.cell,{},{cause},{},{}});
                execution=FacesAccess::report(std::move(prior));
                if(auto sweep=try_section_sweep_with_work(original,policy,material,initial,work,before,quota,&execution))
                    return sweep;
            }
            out.failures=std::move(carrier.failures);
            // Boundary preparation may return (rather than throw) a nested
            // stop. Keep the latched resource cause ahead of its wrappers.
            if(work.failure&&!out.failures.empty()){
                auto& first=out.failures.front();
                auto& list=first.diagnostics;
                const auto& cause=*work.failure;
                list.erase(std::remove_if(list.begin(),list.end(),[&](const auto& d){
                    return d.code==cause.code&&d.location==cause.location&&d.message==cause.message;
                }),list.end());
                list.insert(list.begin(),cause);
                first.kind=topology_failure_kind(list);
            }
        }
    }catch(const support_internal::InputError& e){return Result<ImplicitTopologyOutcome>{std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<ImplicitTopologyOutcome>(e);
        const auto first=work.failure?*work.failure:e.diagnostic;
        out.failures.push_back({topology_failure_kind({first}),stage,failed.cell,{},{},faces.source,{first}});
    }
    for(auto& failure:out.failures){failure.cell=failed.cell;failure.source=faces.source;}
    report(out,execution,work,before);
    if(!out.snapshot)out.boundary_failure=std::move(initial);
    return success(std::move(out));
}
}

// 2026-12-01 21:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:23 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:38 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:48 +0800 | Kunpeng Zhong | edit (Codex-assisted)
