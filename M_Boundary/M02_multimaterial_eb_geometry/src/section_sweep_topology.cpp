// SPDX-License-Identifier: GPL-3.0-only
#include "section_sweep_detail.hpp"
#include "material_connectivity_detail.hpp"
#include "coupled_fiber_publish.hpp"
#include "coupled_section_transport.hpp"
#include "implicit_feature_contacts.hpp"
#include "local_cell_analysis_detail.hpp"
#include "material_shared_face_detail.hpp"
#include "regular_double_cap_mother.hpp"
#include "single_source_material_detail.hpp"
#include <algorithm>
#include <bitset>
#include <map>
#include <numeric>

namespace algoplasma::geometry::implicit::detail {
const SourceId& sweep_patch_source(const SectionSweepGeometry& sweep,const SweepPatch& patch) noexcept{
    return patch.independent_axis?sweep.independent->source:sweep.proof->source;
}
namespace {
using Maybe=std::optional<std::size_t>;
using Sides=std::array<Maybe,2>;

template<class T>T take(Result<T> r){
    rethrow_numeric_environment_failure(r.diagnostics);
    if(!r){const auto& e=r.diagnostics.front();fail(e.code,e.message,e.location);}
    return std::move(*r.value);
}
void require(bool ok,const char* message){mother_require(ok,"SECTION_SWEEP_UNRESOLVED",message);}
void limit(std::size_t n,std::size_t maximum,const char* code){
    mother_require(n<=maximum,code,"actual section sweep capacity exhausted before allocation");
}
struct Slab {std::size_t cell;bool mixed;std::vector<std::size_t> bodies;};
// A piece is already connected. An optional passage identifies a certified
// open connection inside its host cell, never just an equal material label.
struct VolumePiece {
    SweepVolumeAtom atom;
    std::size_t footprint;
    const MaterialQuery& label;
    Maybe passage;
};

// One table per axial cell. A passage denotes a connected pure footprint
// or a component of the certified two-source piece graph.
class VolumeComponents {
public:
    explicit VolumeComponents(std::size_t count):representatives_(count){}
    template<class Create>
    std::size_t assign(Maybe passage,Create create){
        if(!passage)return create();
        auto& representative=representatives_[*passage];
        if(!representative)representative=create();
        return *representative;
    }
private:
    std::vector<Maybe> representatives_;
};

struct PatchRole {
    FaceRole role;
    std::optional<GridFaceKey> wall;
    Maybe cell;
    Sides bodies;
    bool independent_axis=false;
    bool operator==(const PatchRole& x)const{
        return role==x.role&&wall==x.wall&&cell==x.cell&&bodies==x.bodies&&independent_axis==x.independent_axis;
    }
};
struct PatchWalk {PatchRole role;std::vector<SweepAngle> edges;};
struct FaceWalk {
    PatchRole role;
    std::vector<SweepAngle> edges;
    std::vector<SweepEdge> creases;
    bool has_banks=false;
};
struct CurveUse {std::size_t patch;int direction;};
using CurveInventory=std::map<SweepEdge,std::vector<CurveUse>>;

// Connectivity of finite pieces. The caller proves an open passage of
// the appropriate dimension. Retain the first index as the stable owner.
class SectionComponents {
public:
    explicit SectionComponents(std::size_t size):parents_(size){
        std::iota(parents_.begin(),parents_.end(),0);
    }
    std::size_t size()const noexcept{return parents_.size();}
    void join(std::size_t a,std::size_t b){
        const auto x=owner(a),y=owner(b);
        parents_[std::max(x,y)]=std::min(x,y);
    }
    std::size_t owner(std::size_t patch)const{
        while(parents_[patch]!=patch){charge_node();patch=parents_[patch];}
        return patch;
    }
    template<class Accept>
    void for_each_patch(Accept accept)const{
        for(std::size_t i=0;i<parents_.size();++i){charge_node();accept(i,owner(i));}
    }
private:
    std::vector<std::size_t> parents_;
};

class SweepBuilder {
public:
    SweepBuilder(std::shared_ptr<const SeparableSectionProof> proof,SectionGrid atlas,ExactGridDescriptor grid,
        const ImplicitTopologyRequest& policy,const MaterialTopologyRequest* material,SingleSourceMaterialQuota* quota,AnalysisWork& work,
        std::optional<IndependentSectionAxis> independent={},std::optional<SectionMaterials> labels={},
        std::shared_ptr<const CoupledSectionProof> coupled={},ConnectivityAssembly* compact=nullptr)
        :compact_(compact),policy_(policy),material_(material),quota_(quota),work_(work),independent_labels_(std::move(labels)){
        mother_record(work_,30);
        sweep_=std::make_shared<SectionSweepGeometry>(SectionSweepGeometry{std::move(proof),std::move(atlas),{},{},{},{},{},{},{},
            std::move(independent),std::move(coupled)});
        if(compact_){
            mother_string(work_,grid.original.id);mother_string(work_,grid.original.version);
            for(const auto& v:fit().lower)mother_string(work_,v);
            for(const auto& v:fit().upper)mother_string(work_,v);
        }
        FragmentCellScope scope{Coordinates::XYZ,{grid.original.id,grid.original.version,grid.original.layer,grid.original.first_cell},fit().lower,fit().upper};
        owner_=std::make_shared<MotherGeometryContext>(fit().definition,std::move(scope),std::move(grid),nullptr);
        owner_->section_sweep=sweep_;
        if(compact_)return;
        owner_->definition_identity=source_identity(fit().definition,policy.boundary.preparation.maximum_identity_characters);
        output_=std::make_shared<ImplicitTopologyData>();
    }

    void connect(){
        assemble_sections();
        compact_->finish(std::move(sweep_));
    }
    ImplicitTopologySnapshot publish(const AnalysisConsumption& before,const FaceExecutionReport& initial){
        {
            // Provisional IDs share this private namespace by reference.
            // Seal it after all incidences are known, before any handle escapes.
            auto name=identity();
            assemble_sections();
            if(!contact_edges_.empty())
                token(*name,"contact-banks-v1",policy_.maximum_identity_characters,"TOPOLOGY_IDENTITY_BUDGET");
            if(continuation_inventory()||has_new_crease_)
                token(*name,"regular-section-curves-v1",policy_.maximum_identity_characters,"TOPOLOGY_IDENTITY_BUDGET");
            skeleton();formal_faces();
            for(const auto& edge:contact_edges_)contact_pairs(edge);
            // Only four distinct sectors have two guaranteed diagonal
            // contacts. Otherwise use the actual face/fragment closures.
            if(sweep_->independent&&!independent_labels_->repeated)independent_contacts();
            if(complete_contacts())
                token(*name,"section-contact-closure-v1",policy_.maximum_identity_characters,"TOPOLOGY_IDENTITY_BUDGET");
        }
        signature();
        if(quota_)require(quota_->pieces()==quota_->pieces_materialized()&&quota_->pieces()==quota_->piece_factory_entries()&&
            quota_->bindings()==quota_->bindings_materialized()&&quota_->bindings()==quota_->binding_factory_entries(),
            "actual axis sweep owning pieces and original bindings have matching reservations");
        mother_record(work_,8);local_cell_internal::account_grid(policy_.boundary.preparation.faces.grid);
        mother_string(work_,policy_.version);mother_string(work_,policy_.boundary.preparation.faces.geometry_version);
        using Request=std::variant<ImplicitTopologyRequest,MaterialTopologyRequest>;
        auto request=material_?std::make_shared<const Request>(*material_):std::make_shared<const Request>(policy_);
        MotherTopologyRequest provenance;provenance.purpose=MotherPurpose::CompleteSourceRoot;
        provenance.version=sweep_->coupled?"coupled original sections":sweep_->independent?"independent original sections":"exact algebraic section sweep";
        output_->input=std::make_shared<const ImplicitTopologyInput>(fit().definition,
            MotherTopologyBackend{std::move(provenance),nullptr,std::move(request)},owner_->identity);
        reserve_tensor_execution_report(initial,work_);mother_check(work_);
        output_->used=difference(work_.used,before);return ImplicitTopologyAccess::snapshot(output_);
    }
private:
    ConnectivityAssembly* compact_=nullptr;
    const ImplicitTopologyRequest& policy_;
    const MaterialTopologyRequest* material_;
    SingleSourceMaterialQuota* quota_;
    AnalysisWork& work_;
    std::optional<SectionMaterials> independent_labels_;
    std::array<bool,2> transparent_contact_{}; // One-sided trace, never a volume connection.
    std::shared_ptr<SectionSweepGeometry> sweep_;
    std::shared_ptr<MotherGeometryContext> owner_;
    std::shared_ptr<ImplicitTopologyData> output_;
    std::vector<Slab> slabs_;
    std::vector<std::size_t> cell_levels_;
    std::vector<Maybe> physical_planes_;
    std::vector<PatchWalk> patch_walks_;
    std::vector<FaceWalk> face_walks_;
    CurveInventory edge_uses_;
    std::vector<SweepEdge> contact_edges_;
    bool has_new_crease_=false;
    std::map<std::array<std::size_t,3>,bool> joint_proofs_;
    std::map<SweepPoint,std::size_t> points_;
    std::map<SweepEdge,std::size_t> curves_;
    std::map<SweepPoint,std::array<SweepEdge,2>> continuations_;
    Maybe cut_;
    bool independent_increasing_=false;
    std::size_t relations_=0,vertices_=0,curves_count_=0,charts_=0,walks_=0,walk_uses_=0,restrictions_=0;

    // Restrict the sign table to the actual atlas before asking for
    // passage proofs. A missing half-sheet cannot obstruct the other one.
    void certify_passages(){
        auto& table=*independent_labels_;
        const auto& out=table.strict;
        const auto& definition=fit().definition;
        const auto& axial=sweep_->independent->source;
        const auto& transverse=fit().source;
        std::array<bool,2> present{};
        for(const auto& area:atlas().areas){
            charge_node();
            present[area.sign==Sign::Positive]=true;
        }
        // Keep the same original region and material through the seam. Even if
        // there is a route around it, an undecided sheet is not an open channel.
        const auto agrees=[&](const MaterialQuery& a,const MaterialQuery& b){
            charge_comparison();
            return b.state==MaterialState::Interior&&a.material==b.material&&a.confirmed_regions==b.confirmed_regions;
        };
        const auto passage=[&](unsigned low,unsigned high,SectionSigns seam){
            charge_comparison();
            if(out[low].material!=out[high].material)return false;
            if(!agrees(out[low],out[high])||
               !agrees(out[low],interpret_section_signs(definition,axial,transverse,seam,work_)))
                fail("INDEPENDENT_SECTION_SEAM","equal labels do not prove an open original region through the zero sheet",
                    seam.axial==Sign::Zero?axial.value:transverse.value);
            return true;
        };
        for(unsigned i=0;i<2;++i){
            const auto sign=i?Sign::Positive:Sign::Negative;
            if(present[i])table.across_axial[i]=passage(i,i+2,{Sign::Zero,sign});
            if(present[0]&&present[1])table.across_transverse[i]=passage(2*i,2*i+1,{sign,Sign::Zero});
        }
        // A trace may touch a wall without entering the open box. Its
        // only adjacent sign determines whether the wall can continue.
        const unsigned side=present[0]?0:1;
        bool erase_joint=table.across_axial[0]&&table.across_axial[1]&&
                         table.across_transverse[0]&&table.across_transverse[1];
        if(present[0]!=present[1]){
            const auto zero=std::any_of(atlas().points.begin(),atlas().points.end(),[](const auto& point){
                charge_node();return point.sign==Sign::Zero;
            })||std::any_of(atlas().arcs.begin(),atlas().arcs.end(),[](const auto& arc){
                charge_node();return arc.branch.has_value();
            });
            if(!zero)return;
            for(unsigned i=0;i<2;++i){
                const auto sign=i?Sign::Positive:Sign::Negative;
                if(!agrees(out[2*i+side],interpret_section_signs(definition,axial,transverse,{sign,Sign::Zero},work_)))
                    fail("INDEPENDENT_SECTION_SEAM","the one-sided zero trace is not proved interior to its region",
                        transverse.value);
                transparent_contact_[i]=true;
            }
            erase_joint=table.across_axial[side];
        }
        // All incident sheets can be transparent while the common zero
        // is still unresolved, even if it projects to just one wall point.
        if(erase_joint&&
           !agrees(out[side],interpret_section_signs(definition,axial,transverse,{Sign::Zero,Sign::Zero},work_)))
            fail("INDEPENDENT_SECTION_SEAM","the original rules do not resolve the common zero curve",axial.value);
    }
    void assemble_sections(){
        if(independent_labels_&&independent_labels_->repeated)certify_passages();
        levels();
        bodies();
        if(compact_)compact_->classify(*sweep_);
        axial_patches();
        side_patches();
        const auto components=face_components();
        if(compact_)collect_connectivity(components);
        else collect_geometry(components);
    }

    const SeparableSectionProof& fit()const{return *sweep_->proof;}
    const SectionGrid& atlas()const{return sweep_->atlas;}
    Sign pure_sign()const{return fit().cut?fit().cut->pure_sign:Sign::Unresolved;}
    bool strict_plane(std::size_t level)const{return fit().cut&&level!=*cut_&&(level<*cut_)!=fit().cut->mixed_low;}
    std::size_t physical_cell(std::size_t footprint,std::size_t axial)const{
        const auto& n=owner_->grid.cell_shape;
        std::array<std::size_t,3> local;
        local[fit().axis]=axial;
        local[atlas().axes[0]]=footprint/atlas().shape[1];
        local[atlas().axes[1]]=footprint%atlas().shape[1];
        return (local[0]*n[1]+local[1])*n[2]+local[2];
    }
    int normal_flip()const{return fit().axis==1?-1:1;}
    template<class Tag>ImplicitId<Tag> id(std::size_t n)const{return ImplicitTopologyAccess::id<Tag>(owner_->identity,n);}
    void relation(std::size_t n=1){
        relations_=mother_sum(relations_,n);limit(relations_,policy_.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
        mother_record(work_,n);
    }
    template<class T>void add(std::vector<T>& list,const T& value){
        for(const auto& old:list){charge_comparison();if(old==value)return;}
        relation();list.push_back(value);
    }
    void token(std::string& text,const std::string& value,std::size_t maximum,const char* code){
        const auto prefix=std::to_string(value.size());const auto count=mother_sum(prefix.size()+1,value.size());
        limit(mother_sum(text.size(),count),maximum,code);
        mother_record(work_,count);text+=prefix;text+=':';text+=value;
    }
    std::shared_ptr<std::string> identity(){
        std::string name;
        const auto out=[&](const auto& value){token(name,value,policy_.maximum_identity_characters,"TOPOLOGY_IDENTITY_BUDGET");};
        out(independent_labels_&&independent_labels_->repeated?"section-region-passages-v1":
            sweep_->coupled?"coupled-section-grid-material-v1":sweep_->independent?"independent-section-grid-material-v1":
            material_?"section-grid-material-v2":"section-grid-implicit-v2");
        out(*owner_->definition_identity);out(policy_.version);
        out(policy_.boundary.preparation.faces.geometry_version);out(cell_address(owner_->root.cell));
        out(fit().source.value);out(std::to_string(fit().axis));out(fit().cut?fit().cut->coordinate:"strict");
        if(sweep_->independent){out(sweep_->independent->source.value);out(sweep_->independent->cut);out(sweep_->independent->slope);}
        for(const auto& edges:owner_->grid.exact_edges){
            out(std::to_string(edges.size()));for(const auto& knot:edges)out(knot);
        }
        mother_record(work_,1);
        auto key=std::make_shared<std::string>(std::move(name));
        owner_->identity=key;
        return key;
    }
    void signature(){
        auto& name=output_->signature;const auto out=[&](const auto& value){
            token(name,value,policy_.maximum_signature_characters,"TOPOLOGY_SIGNATURE_BUDGET");
        };
        out(*owner_->identity);
        for(const auto& f:output_->fragments){charge_node();out(f.key);out(f.material.value);}
        for(const auto& f:output_->faces){
            charge_node();out(f.key);for(const auto& side:f.sides)out(side.fragment?std::to_string(side.fragment->ordinal()):"-");
            for(const auto& crease:f.internal_features){charge_node();out(std::to_string(crease.ordinal()));}
        }
        for(const auto& f:output_->features){
            charge_node();out(f.key);for(const auto& p:f.boundary_features)out(std::to_string(p.ordinal()));
            for(const auto& [a,b]:f.contact_pairs){charge_node();out(std::to_string(a.ordinal()));out(std::to_string(b.ordinal()));}
        }
        for(const auto& e:output_->edge_uses){
            charge_node();out(std::to_string(e.face.ordinal()));out(std::to_string(e.feature.ordinal()));
            out(std::to_string(*e.finite_occurrence->parameter_direction()));
        }
    }

    MaterialQuery material(Sign sign){
        auto out=take(interpret_with_work(fit().definition,{{fit().source,sign,Domain::Valid,{}}},work_));
        require(out.complete&&out.query.state==MaterialState::Interior&&out.query.material.has_value(),
            "each strict original source sign must interpret the original rules");
        return std::move(out.query);
    }
    void levels(){
        geometry_internal::Ledger ledger(work_);auto& w=ledger.w;
        const auto& z=owner_->grid.exact_edges[fit().axis];
        const auto* independent=sweep_->independent?&*sweep_->independent:nullptr;
        const std::string* exact_cut=independent?&independent->cut:fit().cut?&fit().cut->coordinate:nullptr;
        const auto k=exact_cut?std::optional(independent?w.derived(*exact_cut):geometry_internal::decimal_number(*exact_cut,w)):std::nullopt;
        const auto cut_text=k?w.text(*k):std::string{};
        if(independent)independent_increasing_=w.derived(independent->slope)>0;
        auto append=[&](const std::string& value,Maybe at){
            mother_string(work_,value);relation(2);sweep_->levels.push_back(value);physical_planes_.push_back(at);
        };
        for(std::size_t i=0;i<z.size();++i){
            charge_node();const auto coordinate=w.derived(z[i]);
            if(k&&i&&w.derived(z[i-1])<*k&&coordinate>*k){
                cut_=sweep_->levels.size();append(cut_text,{});
            }
            if(k&&coordinate==*k)cut_=sweep_->levels.size();
            relation();cell_levels_.push_back(sweep_->levels.size());append(z[i],i);
        }
        require(!k||(cut_&&*cut_>0&&*cut_+1<sweep_->levels.size()),"the exact active axial cut must lie inside the physical grid");
        for(std::size_t c=0;c+1<cell_levels_.size();++c){
            charge_node();
            for(auto slab=cell_levels_[c];slab<cell_levels_[c+1];++slab){
                relation(3);slabs_.push_back({c,!fit().cut||(slab<*cut_)==fit().cut->mixed_low,{}});
            }
        }
    }
    std::size_t fragment(std::size_t cell,const MaterialQuery& actual){
        const auto at=sweep_->bodies.size();limit(at+1,policy_.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
        if(compact_){
            relation(5);
            compact_->fragment(actual,sweep_->cell_bodies[cell].size());
            sweep_->bodies.emplace_back();sweep_->body_cells.push_back(cell);
            sweep_->cell_bodies[cell].push_back(at);
            return at;
        }
        const auto name="section-fragment:"+std::to_string(at);
        mother_string(work_,name);relation(actual.confirmed_regions.size()+8);
        auto scope=sweep_->scopes[cell];
        const auto id_fragment=id<ImplicitFragmentTag>(at);
        auto geometry=ImplicitTopologyAccess::volume(std::make_shared<const FragmentVolumeData>(FragmentVolumeData{
            name,std::move(scope),OrderedVolumeRef(MotherVolumeAddress{owner_,at})}));
        relation();sweep_->bodies.emplace_back();sweep_->body_cells.push_back(cell);sweep_->cell_bodies[cell].push_back(at);
        output_->fragments.push_back({id_fragment,name,id<ImplicitCellTag>(cell),*actual.material,actual.confirmed_regions,std::move(geometry),{}, {}});
        output_->cells[cell].fragments.push_back(id_fragment);
        return at;
    }
    void prepare_cells(){
        const auto& grid=owner_->grid;
        const auto& shape=grid.cell_shape;
        mother_record(work_,grid.cell_count);sweep_->cell_bodies.resize(grid.cell_count);
        if(!compact_)for(std::size_t i=0;i<shape[0];++i)for(std::size_t j=0;j<shape[1];++j)for(std::size_t k=0;k<shape[2];++k){
            charge_node();const auto cell=output_->cells.size();const std::array pos{i,j,k};
            auto physical=owner_->root.cell;auto bounds=owner_->root;
            for(int a=0;a<3;++a){
                physical.index[a]+=static_cast<std::int64_t>(pos[a]);
                bounds.lower[a]=grid.original.edges[a][pos[a]];bounds.upper[a]=grid.original.edges[a][pos[a]+1];
                mother_string(work_,bounds.lower[a]);mother_string(work_,bounds.upper[a]);
            }
            bounds.cell=physical;relation(14);sweep_->scopes.push_back(std::move(bounds));
            auto key=cell_address(physical);mother_string(work_,key);output_->cells.push_back({id<ImplicitCellTag>(cell),key,physical,{}});
        }
    }
    Sign axial_sign(std::size_t slab)const{
        return (slab>=*cut_)==independent_increasing_?Sign::Positive:Sign::Negative;
    }
    const MaterialQuery& strict_label(std::size_t slab,Sign transverse,
        const std::array<MaterialQuery,2>& single)const{
        if(!independent_labels_)return single[transverse==Sign::Positive];
        const auto phase=SectionSigns{axial_sign(slab),transverse}.quadrant();
        require(phase.has_value(),"an open section piece needs two strict original signs");
        return independent_labels_->strict[*phase];
    }
    bool transverse_passage(std::size_t slab)const{
        return independent_labels_&&independent_labels_->across_transverse[axial_sign(slab)==Sign::Positive];
    }
    bool axial_passage(Sign transverse)const{
        return independent_labels_&&independent_labels_->across_axial[transverse==Sign::Positive];
    }
    bool trace_is_interior(std::size_t slab)const{
        return independent_labels_&&(transverse_passage(slab)||transparent_contact_[axial_sign(slab)==Sign::Positive]);
    }
    bool transverse_hidden(std::size_t level)const{
        return (level==0||trace_is_interior(level-1))&&
               (level==slabs_.size()||trace_is_interior(level));
    }
    // Vertices here are connected open (slab, area) products, not sign
    // pairs. A host wall is never a connection inside one cell.
    std::optional<SectionComponents> volume_connections(std::size_t cell){
        if(!independent_labels_||!independent_labels_->repeated)return {};
        const auto first=cell_levels_[cell],end=cell_levels_[cell+1],width=atlas().areas.size();
        geometry_internal::Ledger ledger(work_);
        const auto count=ledger.w.product(end-first,width);
        mother_record(work_,count);
        SectionComponents components(count);
        for(auto i=first;i<end;++i){
            const auto base=(i-first)*width;
            if(i!=first){
                require(i==*cut_&&!physical_planes_[i],"an interior connection needs the axial source inside one cell");
                for(std::size_t a=0;a<width;++a){
                    charge_node();
                    if(axial_passage(atlas().areas[a].sign))components.join(base-width+a,base+a);
                }
            }
            if(!transverse_passage(i))continue;
            for(const auto& arc:atlas().arcs){
                charge_node();
                if(arc.wall)continue;
                require(arc.branch&&arc.area[0]&&arc.area[1],"a transverse passage requires two actual open sides");
                const auto a=*arc.area[0],b=*arc.area[1];
                require(atlas().areas[a].footprint==atlas().areas[b].footprint&&atlas().areas[a].sign!=atlas().areas[b].sign,
                    "an open transverse passage must stay inside one footprint across the original zero");
                components.join(base+a,base+b);
            }
        }
        return components;
    }
    // The pure slab fills the open footprint. Each mixed area of its
    // strict sign reaches it through the whole open area. A coincident
    // host plane cannot provide this passage in the adjacent cell.
    template<class Accept>
    void volume_pieces(std::size_t cell,const std::array<MaterialQuery,2>& signs,Accept accept)const{
        const auto first=cell_levels_[cell],end=cell_levels_[cell+1];
        const auto has_pure=std::any_of(slabs_.begin()+first,slabs_.begin()+end,
            [](const auto& slab){charge_node();return !slab.mixed;});
        for(auto i=first;i<end;++i){
            for(std::size_t a=0;a<atlas().areas.size();++a){
                charge_node();const auto& area=atlas().areas[a];
                const auto sign=slabs_[i].mixed?area.sign:pure_sign();
                const auto& label=strict_label(i,sign,signs);
                const auto passage=has_pure&&sign==pure_sign()?Maybe{area.footprint}:Maybe{};
                accept(VolumePiece{{a,i},area.footprint,label,passage});
            }
        }
    }
    void bodies(){
        std::array<MaterialQuery,2> signs;
        if(!independent_labels_){
            signs={material(Sign::Negative),material(Sign::Positive)};
            require(signs[0].material!=signs[1].material,"an actual signed section interface requires distinct original materials");
        }
        prepare_cells();
        for(std::size_t cell=0;cell+1<cell_levels_.size();++cell){
            charge_node();
            const auto connected=volume_connections(cell);
            const auto slots=connected?connected->size():atlas().atlases.size();
            mother_record(work_,slots);
            VolumeComponents components(slots);
            std::size_t row=0;
            volume_pieces(cell,signs,[&](const VolumePiece& piece){
                const auto passage=connected?Maybe{connected->owner(row++)}:piece.passage;
                const auto body=components.assign(passage,[&]{
                    return fragment(physical_cell(piece.footprint,cell),piece.label);
                });
                relation(2);
                require(slabs_[piece.atom.slab].bodies.size()==piece.atom.area,
                    "native section ownership must be installed exactly once in projected order");
                slabs_[piece.atom.slab].bodies.push_back(body);
                sweep_->bodies[body].push_back(piece.atom);
            });
            require(!connected||row==slots,"every connected section piece needs a body");
        }
    }

    GridFaceKey wall(std::size_t cell,int axis,std::int64_t fixed){
        const auto& root=compact_?owner_->root.cell:output_->cells[cell].cell;
        const auto pos=compact_?compact_->data.index(cell):LocalIndex{};
        std::array<std::int64_t,2> tangents;
        for(int a=0,t=0;a<3;++a)if(a!=axis)tangents[t++]=root.index[a]+static_cast<std::int64_t>(pos[a]);
        // A representative key never leaves this builder. All records
        // share the same host grid, so avoid copying its strings per wall.
        if(compact_)return {{},{},root.layer,axis,fixed,tangents};
        return {root.grid,root.version,root.layer,axis,fixed,tangents};
    }
    template<class Boundary>
    void patch(SweepPatch native,const PatchRole& role,Boundary boundary){
        // Omit only a certified whole wall. Both axial and lateral patches
        // make this choice before allocating any boundary uses.
        if(compact_&&compact_->derive(*sweep_,role.role,role.wall,role.bodies))return;
        auto edges=boundary();
        const auto at=sweep_->patches.size();
        limit(at+1,policy_.boundary.preparation.maximum_faces,"BOUNDARY_FACE_BUDGET");
        if(quota_){
            quota_->create_piece(work_,[&]{sweep_->patches.push_back(std::move(native));});quota_->materialize_piece();
            if(role.role==FaceRole::MaterialInterface){
                quota_->create_binding(work_,[&]{relation();patch_walks_.push_back({role,std::move(edges)});});
                quota_->materialize_binding();
            }else{relation();patch_walks_.push_back({role,std::move(edges)});}
        }else{relation(2);sweep_->patches.push_back(std::move(native));patch_walks_.push_back({role,std::move(edges)});}
        for(const auto& edge:patch_walks_.back().edges){
            charge_node();relation(2);edge_uses_[edge.edge].push_back({at,edge.direction});
        }
    }
    std::vector<SweepAngle> area_edges(const SectionArea& a,std::size_t level,int orientation){
        std::vector<SweepAngle> edges;
        for(const auto& row:a.boundary){charge_node();relation(2);edges.push_back({{SweepEdgeKind::Horizontal,row.stratum,level},row.direction*orientation});}
        require(!edges.empty(),"positive-area actual section needs its oriented boundary");
        return edges;
    }
    // Both sides of a cap restrict the very same finite projected area.
    // Keep that address even when several pieces share a body. Comparing
    // material names, endpoints or bounding boxes would lose this proof.
    std::size_t area_owner(const Slab& slab,std::size_t area)const{
        require(area<slab.bodies.size()&&area<atlas().areas.size(),
            "a finite section patch needs a projected owner address");
        const auto body=slab.bodies[area];
        require(body<sweep_->body_cells.size()&&
            sweep_->body_cells[body]==physical_cell(atlas().areas[area].footprint,slab.cell),
            "a finite section piece must have its owner in the original host cell");
        return body;
    }
    void axial_patches(){
        const auto axis=fit().axis;
        for(std::size_t level=0;level<sweep_->levels.size();++level){
            const auto* lower=level?&slabs_[level-1]:nullptr;
            const auto* upper=level<slabs_.size()?&slabs_[level]:nullptr;
            const auto layer=(lower?lower:upper)->cell;
            const auto physical=physical_planes_[level];
            for(std::size_t a=0;a<atlas().areas.size();++a){
                charge_node();const auto& area=atlas().areas[a];
                const auto cell=physical_cell(area.footprint,layer);
                Sides volumes{lower?Maybe(area_owner(*lower,a)):Maybe{},upper?Maybe(area_owner(*upper,a)):Maybe{}};
                if(volumes[0]==volumes[1])continue;
                auto normal=normal_flip();
                Maybe cap;
                PatchRole role{FaceRole::MaterialInterface,{},cell,volumes};
                if(!lower||!upper){require(physical.has_value(),"an exterior cap needs a true physical grid plane");role.role=FaceRole::PhysicalExterior;}
                else if(sweep_->independent&&level==*cut_){
                    if(axial_passage(area.sign)){
                        require(physical.has_value(),"an internal axial passage must already have one volume owner");
                        role.role=FaceRole::OrdinaryChannel;
                    }else{
                        role.independent_axis=true;
                        if(!independent_increasing_){std::swap(role.bodies[0],role.bodies[1]);normal=-normal;}
                    }
                    if(physical)role.cell.reset();
                }
                else if(lower->mixed==upper->mixed||area.sign==pure_sign()){
                    require(physical.has_value(),"an ordinary opening needs two different actual physical cells");
                    role.role=FaceRole::OrdinaryChannel;role.cell.reset();
                }else{
                    require(cut_&&level==*cut_&&area.cap,"an actual mixed-to-pure material interface needs its original active cap factor");
                    cap=area.cap;const auto lower_sign=lower->mixed?area.sign:pure_sign();
                    if(lower_sign==Sign::Positive){std::swap(role.bodies[0],role.bodies[1]);normal=-normal;}
                    if(physical)role.cell.reset();
                }
                if(physical){
                    const auto fixed=owner_->grid.original.first_cell[axis]+static_cast<std::int64_t>(*physical);
                    role.wall=wall(cell,axis,fixed);
                }
                patch({SweepPatchKind::Area,a,level,cap,role.independent_axis},role,
                    [&]{return area_edges(area,level,normal);});
            }
        }
    }
    void side_patches(){
        const auto axes=atlas().axes;
        for(std::size_t slab=0;slab<slabs_.size();++slab){
            const auto& physical=slabs_[slab];
            for(std::size_t a=0;a<atlas().arcs.size();++a){
                charge_node();const auto& arc=atlas().arcs[a];
                if(!arc.area[0]&&!arc.area[1])continue;
                const auto real_cell=[&](std::size_t side){return physical_cell(atlas().areas[*arc.area[side]].footprint,physical.cell);};
                PatchRole role{FaceRole::MaterialInterface,{},{},{}};
                auto side=normal_flip();Maybe branch;
                if(arc.wall){
                    const auto normal=arc.wall->normal;
                    const auto axis=axes[normal];
                    const auto lower=normal==0?0u:1u;
                    const auto upper=1-lower;
                    const bool shared=arc.wall->knot>0&&arc.wall->knot<atlas().shape[normal];
                    const auto cell=real_cell(arc.area[lower]?lower:upper);
                    role.wall=wall(cell,axis,owner_->root.cell.index[axis]+static_cast<std::int64_t>(arc.wall->knot));
                    for(auto slot:{0u,1u}){
                        const auto local=slot==0?lower:upper;
                        if(arc.area[local])role.bodies[slot]=area_owner(physical,*arc.area[local]);
                    }
                    if(shared){
                        require(arc.other&&arc.area[lower]&&arc.area[upper],
                            "a shared physical wall needs two matched finite sides");
                        const auto low=atlas().areas[*arc.area[lower]].sign;
                        const auto high=atlas().areas[*arc.area[upper]].sign;
                        if(physical.mixed&&arc.branch&&!transverse_passage(slab)){
                            // The wall is itself a piece of the transverse
                            // zero set. Use the original negative side first.
                            require(independent_labels_&&independent_labels_->repeated&&low!=high,
                                "a transverse boundary on a grid wall needs opposite certified sides");
                            branch=arc.branch;
                            if(low==Sign::Positive){std::swap(role.bodies[0],role.bodies[1]);side=-side;}
                        }else{
                            require(!physical.mixed||transverse_passage(slab)||low==high,
                                "an ordinary opening needs compatible projected regions");
                            role.role=FaceRole::OrdinaryChannel;
                        }
                    }else{
                        require(bool(arc.area[lower])!=bool(arc.area[upper]),"outer physical wall needs one true adjacent volume");
                        role.role=FaceRole::PhysicalExterior;role.cell=cell;
                    }
                    side*=normal==0?1:-1;
                }else{
                    if(!physical.mixed)continue;
                    require(arc.area[0]&&arc.area[1]&&arc.branch&&real_cell(0)==real_cell(1),
                        "an actual side interface needs both original regions and the branch in its physical cell");
                    if(transverse_passage(slab)){
                        require(area_owner(physical,*arc.area[0])==area_owner(physical,*arc.area[1]),
                            "a certified transverse passage must have one local owner");
                        continue;
                    }
                    role.cell=real_cell(0);
                    const bool left_negative=atlas().areas[*arc.area[0]].sign==Sign::Negative;
                    role.bodies={area_owner(physical,*arc.area[left_negative?0:1]),area_owner(physical,*arc.area[left_negative?1:0])};
                    if(!left_negative)side=-side;
                    branch=arc.branch;
                }
                patch({SweepPatchKind::Side,a,slab,branch},role,[&]{
                    relation(8);
                    return std::vector<SweepAngle>{
                        {{SweepEdgeKind::Horizontal,a,slab},side},
                        {{SweepEdgeKind::Vertical,arc.ends[1],slab},side},
                        {{SweepEdgeKind::Horizontal,a,slab+1},-side},
                        {{SweepEdgeKind::Vertical,arc.ends[0],slab},-side}};
                });
            }
        }
    }
    bool strict_join(const SweepEdge& edge,FaceRole role)const{
        if(role==FaceRole::MaterialInterface)return true;
        if(edge.kind==SweepEdgeKind::Vertical)
            return !slabs_[edge.level].mixed||atlas().points[edge.stratum].sign!=Sign::Zero||trace_is_interior(edge.level);
        return strict_plane(edge.level)||!atlas().arcs[edge.stratum].branch||transverse_hidden(edge.level);
    }

    SectionComponents face_components(){
        const auto size=patch_walks_.size();relation(mother_sum(mother_sum(size,size),size));
        SectionComponents components(size);
        for(const auto& [edge,uses]:edge_uses_){
            charge_node();
            for(std::size_t i=0;i<uses.size();++i)for(std::size_t j=0;j<i;++j){
                charge_node();
                const auto& role=patch_walks_[uses[i].patch].role;
                if(role==patch_walks_[uses[j].patch].role&&strict_join(edge,role.role)){
                    require(uses[i].direction!=uses[j].direction,
                        "positive-length compatible original patch seams need opposite directed uses");
                    components.join(uses[i].patch,uses[j].patch);
                }
            }
        }
        return components;
    }
    void collect_connectivity(const SectionComponents& components){
        // The three prepaid tables are parent, group and child row.
        std::vector<std::vector<std::size_t>> groups(patch_walks_.size());
        components.for_each_patch([&](auto patch,auto owner){groups[owner].push_back(patch);});
        for(const auto& group:groups)if(!group.empty()){
            const auto& role=patch_walks_[group.front()].role;
            compact_->collect(*sweep_,role.role,role.wall,role.bodies,group);
        }
    }
    // Incidence is level-specific. Only a transverse regularity proof is
    // reusable across heights, both for a side seam and for a curve turn.
    bool smooth_joint(std::size_t point,std::size_t a,std::size_t b){
        const auto& first=atlas().arcs[a];
        const auto& second=atlas().arcs[b];
        if(!first.branch||first.branch!=second.branch||first.wall||second.wall||
           first.native.footprint!=second.native.footprint)return false;
        const auto& p=atlas().points[point].native;
        const auto& plane=atlas().atlases[first.native.footprint].partition;
        if(p.footprint!=first.native.footprint||!plane.supports()[p.stratum].request_edges.empty())return false;
        // The independent section already proved a nonzero constant
        // partial on the whole footprint, including projection turns.
        if(sweep_->independent)return true;
        const std::array key{point,std::min(a,b),std::max(a,b)};
        const auto known=joint_proofs_.find(key);
        if(known!=joint_proofs_.end())return known->second;
        const auto original=mother_sum(fit().zero_branches.size(),fit().cut?fit().cut->caps.size():0);
        limit(mother_sum(mother_sum(original,atlas().matched_endpoints),joint_proofs_.size()+1),
              policy_.boundary.maximum_proofs,"COMPLEX_PROOF_BUDGET");
        const bool regular=regular_section_joint(plane,p.stratum,first.native.stratum,second.native.stratum,work_);
        mother_record(work_,4);joint_proofs_.emplace(key,regular);
        return regular;
    }

    void collect_geometry(const SectionComponents& components){
        if(atlas().has_isolated_points)for(const auto& tile:atlas().atlases){
            for(const auto& row:tile.partition.supports()){
                charge_node();if(!row.face)continue;
                for(auto vertex:row.face->isolated_points){
                    charge_node();require(tile.partition.strata()[vertex].signs.front().sign!=Sign::Zero,
                        "an isolated transverse zero needs an explicit line and wall-point support");
                }
            }
        }
        std::vector<Maybe> id_of(patch_walks_.size());
        components.for_each_patch([&](auto at,auto owner){
            auto& face=id_of[owner];
            if(!face){
                face=owner_->faces.size();limit(*face+1,policy_.maximum_faces,"TOPOLOGY_FACE_BUDGET");relation(8);
                MotherFaceGeometry native;native.finite.key="section-face:"+std::to_string(*face);
                native.finite.layers=patch_walks_[at].role.bodies;
                native.source_zero=patch_walks_[at].role.role==FaceRole::MaterialInterface;
                owner_->faces.push_back(std::move(native));face_walks_.push_back({patch_walks_[at].role,{},{}});
            }
            relation();owner_->faces[*face].children.push_back(at);
        });
        for(const auto& [edge,uses]:edge_uses_){
            charge_node();std::map<std::size_t,std::vector<CurveUse>> related;
            bool contact=false;
            for(const auto& use:uses){
                charge_node();relation();
                const auto face=*id_of[components.owner(use.patch)];
                auto& incident=related[face];
                incident.push_back(use);
                // Two patches may belong to the same open component via
                // another path. That does not make this seam traversable.
                if(incident.size()==2&&!strict_join(edge,face_walks_[face].role.role))contact=true;
            }
            // A true zero trace may terminate on a wall without any EB
            // surface inside the domain. Retain only its actual incidences.
            if(contact){relation();contact_edges_.push_back(edge);}
            for(const auto& [face,incident]:related){
                charge_node();require(incident.size()<=2,"each logical surface needs a two-dimensional oriented boundary sector");
                auto& destination=face_walks_[face];
                if(incident.size()==1){relation();destination.edges.push_back({edge,incident[0].direction});continue;}
                if(contact){
                    // Both banks of each incident face have their own use.
                    require(incident[0].direction==-incident[1].direction,"contact banks need opposite directed uses");
                    destination.has_banks=true;
                    for(const auto& use:incident){relation();destination.edges.push_back({edge,use.direction});}
                    continue;
                }
                if(!owner_->faces[face].source_zero)continue;
                const auto& a=sweep_->patches[incident[0].patch];
                const auto& b=sweep_->patches[incident[1].patch];
                // A reconnected outer material can hide a genuine junction
                // within a face. Only two regular germs give a smooth seam.
                const bool sharp=edge.kind==SweepEdgeKind::Vertical&&!sweep_->independent&&
                    (uses.size()!=2||!smooth_joint(edge.stratum,a.stratum,b.stratum));
                if(sharp)has_new_crease_=true;
                if(a.kind!=b.kind||sharp){relation();destination.creases.push_back(edge);}
            }
        }
    }

    std::size_t feature(int dim){
        auto index=owner_->features.size();limit(index+1,policy_.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
        relation(8);MotherFeatureGeometry geometry;geometry.finite.key="section-feature:"+std::to_string(index);
        geometry.finite.dimension=dim;geometry.published=true;
        owner_->features.push_back(std::move(geometry));sweep_->features.push_back({{},{}});
        return index;
    }
    std::size_t point(const SweepPoint& actual){
        const auto found=points_.find(actual);if(found!=points_.end())return found->second;
        limit(++vertices_,policy_.boundary.maximum_vertices,"COMPLEX_VERTEX_BUDGET");
        const auto index=feature(0);sweep_->features[index].point=actual;relation(2);points_.emplace(actual,index);return index;
    }
    // At a box corner the transverse zero may have only one incident
    // sign, even if both occur elsewhere. Inspect all local wall uses.
    bool axial_hidden(const SweepEdge& span)const{
        if(!independent_labels_||!independent_labels_->repeated)return false;
        const auto found=edge_uses_.find(span);
        if(found==edge_uses_.end())return false;
        bool incident=false;
        for(const auto& use:found->second){
            charge_node();
            const auto& patch=sweep_->patches[use.patch];
            require(patch.kind==SweepPatchKind::Side,"an axial edge needs lateral patches");
            for(const auto& area:atlas().arcs[patch.stratum].area)if(area){
                if(!axial_passage(atlas().areas[*area].sign))return false;
                incident=true;
            }
        }
        return incident;
    }
    bool continues_curve(const SweepPoint& at,const SweepEdge& a,const SweepEdge& b,bool& changed){
        if(a.kind!=b.kind)return false;
        const auto sign=atlas().points[at.stratum].sign;
        if(a.kind==SweepEdgeKind::Vertical){
            // Keep physical grid planes and genuine junctions. A transverse
            // rim can cross an auxiliary axial level smoothly when the axial
            // source is inactive in every adjacent open sector. Its two
            // spans must already have the same formal face star.
            return a.stratum==b.stratum&&!physical_planes_[at.level]&&
                (sign!=Sign::Zero||(axial_hidden(a)&&axial_hidden(b)));
        }
        if(a.level!=b.level)return false;
        const auto& first=atlas().arcs[a.stratum];
        const auto& second=atlas().arcs[b.stratum];
        if(first.branch&&first.branch==second.branch&&!first.wall&&!second.wall&&
           first.native.footprint==second.native.footprint){
            const bool join=smooth_joint(at.stratum,a.stratum,b.stratum);
            // Only the independent cut used to join these arcs unconditionally.
            if(join!=(sweep_->independent&&at.level==*cut_))changed=true;
            return join;
        }
        if(!first.wall||first.wall!=second.wall)return false;
        return strict_plane(at.level)||sign!=Sign::Zero||transverse_hidden(at.level);
    }

    bool continuation_inventory(){
        std::map<SweepEdge,std::vector<std::size_t>> stars;
        for(std::size_t f=0;f<face_walks_.size();++f){
            const auto& face=face_walks_[f];
            for(const auto& edge:face.edges){charge_node();relation();stars[edge.edge].push_back(f);}
            for(const auto& edge:face.creases){charge_node();relation();stars[edge].push_back(f);}
        }
        std::map<SweepPoint,std::vector<SweepEdge>> incidence;
        for(const auto& [edge,star]:stars){
            charge_node();(void)star;
            for(const auto& end:sweep_edge_endpoints(*sweep_,edge)){relation();incidence[end].push_back(edge);}
        }
        bool changed=false;
        for(const auto& [at,branches]:incidence){
            charge_node();if(branches.size()!=2)continue;
            const auto& a=branches[0];const auto& b=branches[1];
            if(stars.at(a)!=stars.at(b)||!continues_curve(at,a,b,changed))continue;
            relation(3);continuations_.emplace(at,std::array<SweepEdge,2>{a,b});
        }
        return changed;
    }

    std::optional<SweepEdge> next_span(const SweepPoint& at,const SweepEdge& previous)const{
        const auto link=continuations_.find(at);
        if(link==continuations_.end())return {};
        require(link->second[0]==previous||link->second[1]==previous,"a certified continuation needs an actual incident edge");
        return link->second[link->second[0]==previous?1:0];
    }

    std::size_t curve(const SweepEdge& actual){
        const auto found=curves_.find(actual);if(found!=curves_.end())return found->second;
        limit(++curves_count_,policy_.boundary.maximum_curves,"COMPLEX_CURVE_BUDGET");
        auto span=actual;auto entry=sweep_edge_endpoints(*sweep_,actual)[0];
        bool closed=false;
        for(std::size_t step=0;step<=edge_uses_.size();++step){
            charge_node();const auto previous=next_span(entry,span);
            if(!previous)break;
            span=*previous;
            const auto ends=sweep_edge_endpoints(*sweep_,span);entry=ends[ends[0]==entry?1:0];
            if(span==actual){closed=true;break;}
            require(step<edge_uses_.size(),"source traversal must reach an end or return to its first span");
        }
        const auto index=feature(1);
        const auto origin=entry;
        owner_->features[index].closed=closed;
        if(!closed){
            const auto first=point(entry);relation();owner_->features[index].finite.endpoints.push_back(first);
        }
        for(std::size_t step=0;step<=edge_uses_.size();++step){
            charge_node();const auto ends=sweep_edge_endpoints(*sweep_,span);
            require(ends[0]==entry||ends[1]==entry,"the next actual source span must own the same exact endpoint");
            const int direction=ends[0]==entry?1:-1;
            limit(++charts_,policy_.boundary.maximum_charts,"COMPLEX_CHART_BUDGET");
            relation(3);sweep_->features[index].spans.push_back({span,direction});
            require(curves_.emplace(span,index).second,"each actual original curve span belongs to one complete feature");
            entry=ends[direction>0?1:0];const auto next=next_span(entry,span);
            if(!next||(closed&&*next==actual))break;
            span=*next;require(step<edge_uses_.size(),"open source curve spans must have a second finite end");
        }
        if(closed)require(entry==origin,"a closed section curve must return to its initial endpoint");
        else{
            const auto last=point(entry);relation();owner_->features[index].finite.endpoints.push_back(last);
        }
        return index;
    }
    int direction_in_curve(const SweepAngle& occurrence,std::size_t feature)const{
        for(const auto& segment:sweep_->features[feature].spans){
            charge_node();if(segment.edge==occurrence.edge)return segment.direction*occurrence.direction;
        }
        fail("SECTION_SWEEP_UNRESOLVED","complete finite edge use needs its original native span","section sweep");
    }
    std::array<SweepPoint,2> ordered(const SweepAngle& use)const{
        auto bounds=sweep_edge_endpoints(*sweep_,use.edge);if(use.direction<0)std::swap(bounds[0],bounds[1]);return bounds;
    }
    std::size_t occurrence(std::size_t f,std::size_t feature,int direction,std::array<std::size_t,2> endpoints){
        relation(4);const auto at=owner_->occurrences.size();MotherBoundaryOccurrence out;
        out.face=f;out.feature=feature;out.parameter_direction=direction;out.endpoints=endpoints;
        owner_->occurrences.push_back(std::move(out));return at;
    }
    // At the mouth of a slit a point has more than one outgoing use. Stay
    // in the incoming patch's sector, crossing only canceled pairs, until
    // another exposed use is reached. A turn at the tip can return along
    // the very same curve. No angle sorting or geometric tolerance is used.
    std::vector<SweepAngle> bank_walk(std::size_t fi,const std::vector<SweepAngle>& edges){
        using Directed=std::pair<SweepEdge,int>;
        struct Use {std::size_t patch;bool exposed=false,visited=false;};
        std::map<Directed,Use> uses;
        std::map<std::pair<std::size_t,SweepPoint>,Directed> outgoing;
        for(auto patch:owner_->faces[fi].children){
            for(const auto& angle:patch_walks_[patch].edges){
                charge_node();relation(2);
                const Directed key{angle.edge,angle.direction};
                require(uses.emplace(key,Use{patch}).second,"a directed contact use must have a unique patch");
                require(outgoing.emplace(std::make_pair(patch,ordered(angle)[0]),key).second,
                    "a contact sector needs a unique successor in its patch");
            }
        }
        for(const auto& angle:edges){
            charge_node();
            const auto it=uses.find({angle.edge,angle.direction});
            require(it!=uses.end()&&!it->second.exposed,"a boundary bank needs one original directed use");
            it->second.exposed=true;
        }
        std::vector<SweepAngle> walk;
        const Directed first{edges.back().edge,edges.back().direction};
        auto current=first;
        for(std::size_t i=0;i<edges.size();++i){
            charge_node();
            auto& use=uses.at(current);
            require(use.exposed&&!use.visited,"a contact boundary must visit each exposed bank exactly once");
            use.visited=true;
            relation();walk.push_back({current.first,current.second});
            const auto at=ordered(walk.back())[1];
            auto sector=use.patch;
            for(std::size_t step=0;;++step){
                charge_node();
                const auto next=outgoing.find({sector,at});
                require(step<uses.size()&&next!=outgoing.end(),"a contact sector must reach its next boundary");
                current=next->second;
                if(uses.at(current).exposed)break;
                const auto twin=uses.find({current.first,-current.second});
                require(twin!=uses.end()&&!twin->second.exposed,"a canceled seam needs the opposite patch");
                sector=twin->second.patch;
            }
        }
        require(current==first,"contact boundary must close on its starting directed use");
        return walk;
    }

    void cycles(std::size_t fi,std::vector<SweepAngle>& edges){
        auto& face=owner_->faces[fi].finite;
        while(!edges.empty()){
            limit(++walks_,policy_.boundary.preparation.maximum_walks,"BOUNDARY_WALK_BUDGET");
            std::vector<SweepAngle> native;
            if(face_walks_[fi].has_banks){
                native=bank_walk(fi,edges);
                edges.clear();
            }else{
                SweepAngle current=edges.back();edges.pop_back();const auto first=ordered(current)[0];
                for(;;){
                    charge_node();const auto bounds=ordered(current);
                    relation();native.push_back(current);
                    if(bounds[1]==first)break;
                    auto next=edges.end();
                    for(auto at=edges.begin();at!=edges.end();++at){
                        charge_node();if(!(ordered(*at)[0]==bounds[1]))continue;
                        require(next==edges.end(),"an actual original regular sector needs a unique outgoing boundary use");
                        next=at;
                    }
                    require(next!=edges.end(),"actual oriented original sweep loop must close through its native endpoints");
                    current=*next;edges.erase(next);
                }
            }
            std::size_t start=0;
            while(start<native.size()&&curve(native[start].edge)==curve(native[(start+native.size()-1)%native.size()].edge)){
                charge_node();++start;
            }
            if(start==native.size()){
                // One full curve. A closed curve has no vertex. For a loop
                // with one genuine corner, begin at that endpoint occurrence.
                start=0;
                if(!owner_->features[curve(native.front().edge)].closed){
                    while(start<native.size()&&continuations_.count(ordered(native[start])[0])){charge_node();++start;}
                    require(start<native.size(),"an open section loop must have a real endpoint");
                }
            }
            std::rotate(native.begin(),native.begin()+start,native.end());
            std::vector<std::size_t> walk;
            for(std::size_t begin=0;begin<native.size();){
                charge_node();const auto index=curve(native[begin].edge);
                const auto direction=direction_in_curve(native[begin],index);
                auto end=begin+1;
                while(end<native.size()&&curve(native[end].edge)==index){
                    if(face_walks_[fi].has_banks&&native[end].edge==native[end-1].edge&&
                        native[end].direction==-native[end-1].direction)break;
                    charge_node();require(direction_in_curve(native[end],index)==direction,
                        "transported original sectors must agree on the complete finite curve orientation");
                    ++end;
                }
                require(end-begin==sweep_->features[index].spans.size(),"finite occurrence retains the full actual physical curve spans");
                restrictions_=mother_sum(restrictions_,end-begin);
                limit(restrictions_,policy_.boundary.maximum_restrictions,"COMPLEX_RESTRICTION_BUDGET");
                const auto& bounds=owner_->features[index].finite.endpoints;
                std::array<std::size_t,2> ends{};
                if(!owner_->features[index].closed)ends={bounds[direction>0?0:1],bounds[direction>0?1:0]};
                const auto use=occurrence(fi,index,direction,ends);
                limit(++walk_uses_,policy_.boundary.preparation.maximum_walk_uses,"BOUNDARY_WALK_USE_BUDGET");
                relation();walk.push_back(use);begin=end;
            }
            require(face.cycles.empty(),"multiple swept loops require a separate exact hole certificate");
            for(std::size_t i=0;i<walk.size();++i){
                charge_node();const auto incoming=walk[(i+walk.size()-1)%walk.size()],outgoing=walk[i];
                if(owner_->features[owner_->occurrences[outgoing].feature].closed){
                    require(walk.size()==1,"a complete closed edge is a full boundary walk");
                    continue;
                }
                const auto p=owner_->occurrences[outgoing].endpoints[0];
                require(owner_->occurrences[incoming].endpoints[1]==p,"actual swept incident edge uses must meet at the same oriented point");
                const auto at=occurrence(fi,p,0,{p,p});relation();face.point_uses.push_back({at,incoming,outgoing});
            }
            relation(2);face.cycles.push_back(std::move(walk));face.inner.push_back(false);
        }
    }
    void skeleton(){
        for(std::size_t fi=0;fi<face_walks_.size();++fi){
            auto& region=face_walks_[fi];auto& face=owner_->faces[fi];
            for(const auto& edge:region.creases){
                const auto index=curve(edge);
                // All spans have the same incident faces. Publish the
                // complete crease once, regardless of its chart count.
                if(!(sweep_->features[index].spans.front().edge==edge))continue;
                relation();face.internal.push_back(index);
            }
            cycles(fi,region.edges);
        }
        for(std::size_t i=0;i<owner_->features.size();++i){
            charge_node();const auto& native=owner_->features[i].finite;
            auto geometry=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{
                native.key,OrderedFeatureRef(MotherFeatureAddress{owner_,i})}));
            relation(8);ImplicitFeatureRecord out{id<ImplicitFeatureTag>(i),native.key,native.dimension,std::move(geometry),{},{},{},{},{}};
            for(auto endpoint:native.endpoints){relation();out.boundary_features.push_back(id<ImplicitFeatureTag>(endpoint));}
            output_->features.push_back(std::move(out));
        }
    }
    void formal_faces(){
        std::size_t walls=0;
        for(std::size_t i=0;i<owner_->faces.size();++i){
            charge_node();const auto& native=owner_->faces[i];const auto face_id=id<ImplicitFaceTag>(i);
            const auto& role=face_walks_[i].role;
            if(role.wall)limit(++walls,policy_.boundary.preparation.faces.maximum_patches,"FACE_PATCH_BUDGET");
            ImplicitFaceDirection direction;
            if(native.source_zero){
                direction.kind=ImplicitDirectionKind::SourceGradient;
                direction.source=sweep_patch_source(*sweep_,sweep_->patches[native.children.front()]);
            }
            else{direction.kind=ImplicitDirectionKind::GridAxis;direction.axis=role.wall->axis;}
            std::optional<CellKey> cell;
            if(role.cell)cell=output_->cells[*role.cell].cell;
            relation(14);auto geometry=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{
                nullptr,{i},native.finite.key,OrderedFaceRef(MotherFaceAddress{owner_,i}),role.wall,std::move(cell),{},owner_->definition_identity}));
            ImplicitFaceRecord face{face_id,native.finite.key,geometry,role.role,direction,{},{},{},{},{}};
            for(std::size_t s=0;s<2;++s){
                const auto sigma=s?-1:1;face.sides[s].sigma=sigma;
                if(!role.bodies[s])continue;
                const auto body=*role.bodies[s];const auto f=id<ImplicitFragmentTag>(body);
                face.sides[s]={ImplicitSideKind::Fragment,f,sigma};
                limit(output_->incidences.size()+1,policy_.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");
                const auto use=id<ImplicitIncidenceTag>(output_->incidences.size());relation(3);
                output_->incidences.push_back({use,f,face_id,s,sigma});output_->fragments[body].incidences.push_back(use);
            }
            if(native.source_zero){
                const auto side=[&](std::size_t i){
                    return SurfaceSideEvidence{SurfaceSideKind::KnownMaterial,output_->fragments[*role.bodies[i]].material};
                };
                auto tags=take(surfaces_with_work(fit().definition,*direction.source,side(0),side(1),work_));
                require(tags.complete,"actual original materials must resolve the original declared surface tags");
                face.surface_tags=std::move(tags.tags);
            }
            const auto feature_use=[&](std::size_t index){
                auto& result=output_->features[index];add(result.faces,face_id);
                for(const auto& side:face.sides)if(side.fragment)add(result.fragments,*side.fragment);
                for(const auto& id:result.boundary_features){
                    auto& end=output_->features[id.ordinal()];add(end.faces,face_id);
                    for(const auto& side:face.sides)if(side.fragment)add(end.fragments,*side.fragment);
                }
                return result.id;
            };
            const auto support=geometry.finite_support();
            std::map<std::size_t,ImplicitEdgeUseId> uses;
            for(auto internal:native.internal){relation();face.internal_features.push_back(feature_use(internal));}
            for(std::size_t j=0;j<native.finite.cycles.size();++j)for(std::size_t k=0;k<native.finite.cycles[j].size();++k){
                charge_node();limit(output_->edge_uses.size()+1,policy_.boundary.maximum_uses,"COMPLEX_USE_BUDGET");
                const auto row=native.finite.cycles[j][k];const auto feature=feature_use(owner_->occurrences[row].feature);
                const auto edge=id<ImplicitEdgeUseTag>(output_->edge_uses.size());relation(5);
                output_->edge_uses.push_back({edge,face_id,feature,{},{},{},support.cycle_use(j,k)});
                uses.emplace(row,edge);face.edge_uses.push_back(edge);output_->features[feature.ordinal()].edge_uses.push_back(edge);
            }
            for(const auto& row:native.finite.point_uses){
                charge_node();limit(output_->point_uses.size()+1,policy_.boundary.maximum_point_uses,"COMPLEX_POINT_USE_BUDGET");
                const auto feature=feature_use(owner_->occurrences[row.occurrence].feature);
                const auto in=owner_->occurrences[row.incoming].parameter_direction>0?1u:0u;
                const auto out=owner_->occurrences[row.outgoing].parameter_direction>0?0u:1u;
                const auto use=id<ImplicitPointUseTag>(output_->point_uses.size());relation(7);
                output_->point_uses.push_back({use,face_id,feature,{},false,{{uses.at(row.incoming),in},{uses.at(row.outgoing),out}},{},{},
                    FiniteAccess::occurrence(support,3,0,row.occurrence)});
                face.point_uses.push_back(use);output_->features[feature.ordinal()].point_uses.push_back(use);
            }
            output_->faces.push_back(std::move(face));
        }
    }
    // Each endpoint has its own incident cells. In particular, a grid
    // plane can bring in bodies that do not meet the open curve at all.
    void contact_pairs(const SweepEdge& edge){
        const auto collect=[&](ImplicitFeatureRecord& feature){
            charge_node();
            for_each_feature_contact(*output_,feature,[&](const auto& a,const auto& b){
                add(feature.contact_pairs,std::make_pair(a,b));
            });
        };
        auto& curve=output_->features[curves_.at(edge)];
        collect(curve);
        for(const auto& end:curve.boundary_features)collect(output_->features[end.ordinal()]);
    }
    // Reuse the incidences already charged by formal_faces and the previous
    // contact passes. Count each unordered pair once even on folded faces.
    // One small mask is an optional fast path, never a valence limit.
    bool pairs_covered(const ImplicitFeatureRecord& feature)const{
        constexpr std::size_t width=8;
        const auto& bodies=feature.fragments;
        const auto n=bodies.size();
        if(n<2)return true;
        if(n>width)return false;
        const auto count=n*(n-1)/2;
        if(feature.faces.size()+feature.contact_pairs.size()<count)return false;
        std::bitset<width*width> covered;
        const auto index=[&](const auto& id){
            const auto at=std::find(bodies.begin(),bodies.end(),id);
            require(at!=bodies.end(),"an incident pair needs two actual feature fragments");
            return static_cast<std::size_t>(at-bodies.begin());
        };
        const auto mark=[&](const auto& a,const auto& b){
            const auto i=index(a),j=index(b);
            if(i!=j)covered.set(std::min(i,j)*width+std::max(i,j));
        };
        for(auto id:feature.faces){
            const auto& sides=output_->faces[id.ordinal()].sides;
            if(sides[0].fragment&&sides[1].fragment)mark(*sides[0].fragment,*sides[1].fragment);
        }
        for(const auto& [a,b]:feature.contact_pairs)mark(a,b);
        return covered.count()==count;
    }
    // Keep already published bank and independent pairs in their old order.
    // A shared grid edge or endpoint may have no bank in any single cell.
    bool complete_contacts(){
        bool changed=false;
        for(auto& feature:output_->features){
            const auto prior=feature.contact_pairs.size();
            if(prior&&!sweep_->independent)continue; // Bank pass already visited this whole feature.
            if(pairs_covered(feature))continue;
            for_each_feature_contact(*output_,feature,[&](const auto& a,const auto& b){
                const auto pair=std::make_pair(a,b);
                for(std::size_t i=0;i<prior;++i){
                    charge_comparison();if(feature.contact_pairs[i]==pair)return;
                }
                relation();feature.contact_pairs.push_back(pair);
                changed=true;
            });
        }
        return changed;
    }
    void independent_contacts(){
        const auto& lower=slabs_[*cut_-1].bodies;
        const auto& upper=slabs_[*cut_].bodies;
        for(std::size_t i=0;i<sweep_->features.size();++i){
            charge_node();
            auto& feature=output_->features[i];
            for(const auto& span:sweep_->features[i].spans){
                charge_node();
                const auto& edge=span.edge;
                if(edge.kind!=SweepEdgeKind::Horizontal||edge.level!=*cut_)continue;
                const auto& arc=atlas().arcs[edge.stratum];
                if(!arc.branch||!arc.area[0]||!arc.area[1])continue;
                for(unsigned side=0;side<2;++side){
                    const auto a=lower[*arc.area[side]],b=upper[*arc.area[1-side]];
                    const auto pair=std::pair{output_->fragments[std::min(a,b)].id,output_->fragments[std::max(a,b)].id};
                    add(feature.contact_pairs,pair);
                    for(const auto& end:feature.boundary_features)add(output_->features[end.ordinal()].contact_pairs,pair);
                }
            }
        }
    }
};

void report(ImplicitTopologyOutcome& out,const FaceExecutionReport& initial,AnalysisWork& work,const AnalysisConsumption& before){
    auto data=std::make_shared<FaceExecutionData>();
    data->cells=initial.cell_stage();data->faces=initial.face_stage();data->failures=initial.failures();
    data->total=difference(work.used,before);
    data->serial=difference(difference(data->total,data->cells.consumption),data->faces.consumption);
    out.consumption=data->total;out.execution_report=FacesAccess::report(std::move(data));
}
}

void assemble_connectivity(std::shared_ptr<const SeparableSectionProof> proof,SectionGrid atlas,
    ExactGridDescriptor grid,const ImplicitTopologyRequest& policy,const MaterialTopologyRequest& request,
    AnalysisWork& work,std::optional<IndependentSectionAxis> independent,
    std::optional<SectionMaterials> labels,ConnectivityData& data){
    SingleSourceMaterialQuota quota(request.limits.maximum_pieces,request.limits.maximum_source_bindings);
    ConnectivityAssembly assembly{data,work,request.limits,{},{},{}};
    SweepBuilder(std::move(proof),std::move(atlas),std::move(grid),policy,&request,&quota,work,
                 std::move(independent),std::move(labels),{},&assembly).connect();
}

std::optional<Result<ImplicitTopologyOutcome>> try_section_sweep_with_work(const CheckedDefinition& original,
    const ImplicitTopologyRequest& policy,const MaterialTopologyRequest* material,BoundaryComplexOutcome& initial,
    AnalysisWork& work,const AnalysisConsumption& before,SingleSourceMaterialQuota* quota,
    const FaceExecutionReport* prior_execution){
    const auto& faces=policy.boundary.preparation.faces;
    if(!policy.maximum_local_depth||geometry_internal::stopped(work)||!initial.execution_report||initial.complex||
        faces.grid.layer.ml||faces.grid.layer.mg||initial.face_failures.empty()||initial.execution_report->face_stage().started_tasks)return {};
    const bool single_cell=std::all_of(faces.grid.edges.begin(),faces.grid.edges.end(),
        [](const auto& axis){return axis.size()==2;});
    const auto& failed=initial.face_failures.front();
    for(const auto& issue:initial.face_failures){
        if(issue.stage!="cell"||!issue.cell||issue.diagnostics.empty())return {};
        const auto& code=issue.diagnostics.front().code;
        if(code=="CELL_SMOOTHNESS")continue;
        if(single_cell||(code!="CELL_MONOTONICITY"&&code!="CELL_PROJECTION_UNSUPPORTED"&&
            code!="CELL_ROOT_PARTIAL"&&code!="CELL_SELECTION_PARTIAL"))return {};
    }
    const auto& execution=prior_execution?*prior_execution:*initial.execution_report;
    ImplicitTopologyOutcome out;std::string stage="original exact axial section";
    try{
        AnalysisScope scope(work);std::array<std::string,3> lower,upper;
        for(int a=0;a<3;++a){
            lower[a]=faces.grid.edges[a].front();upper[a]=faces.grid.edges[a].back();
            mother_string(work,lower[a]);mother_string(work,upper[a]);
        }
        auto fit=prove_section_axis_cut(original,faces.source,lower,upper,work);
        if(!fit&&!single_cell)fit=prove_strict_section(original,faces.source,lower,upper,work);
        if(!fit)return {};
        auto grid=validate_grid(original,faces);
        const auto& n=grid.cell_shape;
        std::size_t edges=0;
        geometry_internal::Ledger ledger(work);
        for(int axis=0;axis<3;++axis)
            edges=mother_sum(edges,ledger.w.product(n[axis],
                ledger.w.product(mother_sum(n[(axis+1)%3],1),mother_sum(n[(axis+2)%3],1))));
        limit(edges,policy.boundary.preparation.maximum_edges,"BOUNDARY_EDGE_BUDGET");
        limit(edges,policy.boundary.preparation.maximum_analyses,"BOUNDARY_ANALYSIS_BUDGET");
        stage="exact transverse section atlas";
        const auto proof_cost=mother_sum(fit->zero_branches.size(),fit->cut?fit->cut->caps.size():0);
        limit(proof_cost,policy.boundary.maximum_proofs,"COMPLEX_PROOF_BUDGET");
        auto atlas=make_section_grid(*fit,grid,policy.boundary.maximum_candidates,policy.boundary.maximum_proofs-proof_cost,work);
        stage="physical section sweep publication";
        mother_record(work,1);auto certificate=std::make_shared<const SeparableSectionProof>(std::move(*fit));
        out.snapshot.emplace(SweepBuilder(std::move(certificate),std::move(atlas),std::move(grid),policy,material,quota,work).publish(before,execution));
    }catch(const support_internal::InputError& e){return Result<ImplicitTopologyOutcome>{std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<ImplicitTopologyOutcome>(e);
        const auto first=work.failure?*work.failure:e.diagnostic;
        out.failures.push_back({topology_failure_kind({first}),stage,failed.cell,{},{},faces.source,{first}});
    }
    report(out,execution,work,before);
    if(!out.snapshot)out.boundary_failure=std::move(initial);
    return success(std::move(out));
}

std::optional<Result<ImplicitTopologyOutcome>> independent_section_try_with_work(const CheckedDefinition& definition,
    const MaterialTopologyRequest& request,AnalysisWork& work,const AnalysisConsumption& before){
    if(definition.input().coordinates!=Coordinates::XYZ||request.grid.periodic||request.grid.halo||
        request.grid.layer.ml||request.grid.layer.mg)return std::nullopt;
    ImplicitTopologyOutcome out;
    std::string stage="independent original sources";
    std::optional<SourceId> source;
    std::optional<CellKey> failure_cell;
    FaceExecutionData prior;
    prior.cells.requested_workers=prior.faces.requested_workers=request.worker_count;
    try{
        AnalysisScope scope(work);
        std::array<std::string,3> lower,upper;
        for(int a=0;a<3;++a){
            if(request.grid.edges[a].size()<2)return std::nullopt;
            mother_string(work,request.grid.edges[a].front());mother_string(work,request.grid.edges[a].back());
            lower[a]=request.grid.edges[a].front();upper[a]=request.grid.edges[a].back();
        }
        auto proof=prove_independent_section_with_work(definition,lower,upper,work);
        std::shared_ptr<CoupledSectionProof> coupled;
        if(!proof){
            rethrow_numeric_environment_failure(proof.diagnostics);
            if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
            stage="coupled original sources";
            std::optional<CoupledSectionBoundsIssue> bounds_issue;
            auto candidate=prove_coupled_section_with_work(definition,lower,upper,work,bounds_issue);
            if(!candidate){
                rethrow_numeric_environment_failure(candidate.diagnostics);
                if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
                const auto& reason=candidate.diagnostics.front();
                if(bounds_issue){
                    // The affine graph can meet exterior walls in the existing
                    // piecewise and ordered material routes.
                    if(!bounds_issue->quadratic_profile)return std::nullopt;
                    const auto root=3-bounds_issue->axial-bounds_issue->profile;
                    if(request.grid.edges[root].size()!=2)return std::nullopt;
                    auto grid=take(shared_face_grid_with_work(request.grid,work));
                    geometry_internal::Ledger ledger(work);auto& w=ledger.w;
                    // An exact shared knot belongs to the earlier closed
                    // cell, where strict separation already fails.
                    const auto offset=[&](int axis,const std::string& coordinate){
                        const auto& knots=grid.exact_edges[axis];
                        const auto at=w.derived(coordinate);
                        w.comparison();
                        require(at>=w.derived(knots.front()),"the first coupled root-bound witness lies in the physical grid");
                        const auto end=std::lower_bound(knots.begin()+1,knots.end(),at,[&](const auto& knot,const auto& witness){
                            w.comparison();
                            return w.derived(knot)<witness;
                        });
                        require(end!=knots.end(),"the first coupled root-bound witness lies in the physical grid");
                        return static_cast<std::int64_t>(end-knots.begin()-1);
                    };
                    auto cell=grid.original.first_cell;
                    cell[bounds_issue->axial]+=offset(bounds_issue->axial,bounds_issue->first_height);
                    cell[bounds_issue->profile]+=offset(bounds_issue->profile,bounds_issue->first_profile);
                    failure_cell=CellKey{grid.original.id,grid.original.version,grid.original.layer,cell};
                    source=std::move(bounds_issue->source);
                    fail(reason.code,reason.message,reason.location);
                }
                return std::nullopt;
            }
            mother_record(work,1);
            coupled=std::make_shared<CoupledSectionProof>(std::move(*candidate.value));
        }
        source=coupled?coupled->source:proof.value->transverse.source;
        auto grid=take(shared_face_grid_with_work(request.grid,work));
        limit(grid.cell_count,request.limits.maximum_cells,"TOPOLOGY_CELL_BUDGET");
        if(coupled){
            // A single fixed reference atlas can preserve the physical host
            // walls when the entire root range stays inside one host interval.
            geometry_internal::Ledger ledger(work);auto& w=ledger.w;
            const auto& knots=grid.exact_edges[coupled->axes[0]];
            const auto low=w.derived(coupled->root_bounds[0]),high=w.derived(coupled->root_bounds[1]);
            const auto upper_knot=std::upper_bound(knots.begin()+1,knots.end(),low,[&](const auto& root,const auto& knot){
                w.comparison();
                return root<w.derived(knot);
            });
            w.comparison();w.comparison();
            if(upper_knot==knots.end()||low<=w.derived(*(upper_knot-1))||high>=w.derived(*upper_knot)){
                if(knots.size()==2)return std::nullopt;
                if(knots.size()==3){
                    // Keep the existing one-wall admission and its fallback paths.
                    const auto wall=w.derived(knots[1]);
                    w.comparison();w.comparison();
                    if(low>=wall||high<=wall)return std::nullopt;
                }
                stage="coupled finite fiber topology";
                const auto initial=FacesAccess::report(std::make_shared<const FaceExecutionData>(prior));
                reserve_tensor_execution_report(initial,work);
                out.snapshot.emplace(take(publish_coupled_fiber_with_work(std::move(*coupled),std::move(grid),request,work,before)));
                report(out,initial,work,before);
                return success(std::move(out));
            }
            auto slice=take(coupled_section_slice_with_work(*coupled,coupled->plane.cut,work));
            SeparableSectionProof transverse{definition,coupled->source,lower,upper,coupled->prepared,coupled->original_root,coupled->axes[2],
                slice,1,"1",{coupled->original_root},{{std::move(slice),"1",{},0,coupled->original_root,"0"}},{},true};
            proof=success(IndependentSectionProof{std::move(transverse),coupled->plane,SectionMaterials{coupled->materials}});
        }
        auto& certified=*proof.value;
        auto policy=material_mother_policy(request,*source);
        SingleSourceMaterialQuota quota(request.limits.maximum_pieces,request.limits.maximum_source_bindings);
        stage=coupled?"coupled bounded reference atlas":"independent bounded transverse atlas";
        limit(certified.transverse.zero_branches.size(),policy.boundary.maximum_proofs,"COMPLEX_PROOF_BUDGET");
        auto atlas=make_section_grid(certified.transverse,grid,policy.boundary.maximum_candidates,
            policy.boundary.maximum_proofs-certified.transverse.zero_branches.size(),work);
        const auto crosses=std::any_of(atlas.arcs.begin(),atlas.arcs.end(),[](const auto& arc){
            charge_node();return arc.branch&&arc.area[0]&&arc.area[1]&&!arc.wall;
        });
        if(!crosses&&!certified.materials.repeated)return std::nullopt;
        stage=coupled?"coupled physical section graph":"independent physical section sweep";
        mother_record(work,1);
        auto transverse=std::make_shared<const SeparableSectionProof>(std::move(certified.transverse));
        const auto initial=FacesAccess::report(std::make_shared<const FaceExecutionData>(prior));
        out.snapshot.emplace(SweepBuilder(std::move(transverse),std::move(atlas),std::move(grid),policy,&request,&quota,work,
            std::move(certified.axial),std::move(certified.materials),std::move(coupled)).publish(before,initial));
        report(out,initial,work,before);
    }catch(const support_internal::InputError& e){return Result<ImplicitTopologyOutcome>{std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<ImplicitTopologyOutcome>(e);
        const auto cause=work.failure?*work.failure:e.diagnostic;
        const auto& grid=request.grid;
        if(!failure_cell)failure_cell=CellKey{grid.id,grid.version,grid.layer,grid.first_cell};
        out.snapshot.reset();
        const auto kind=cause.code=="COUPLED_SECTION_ROOT_BOUNDS"?ImplicitTopologyFailureKind::Unsupported:
            topology_failure_kind({cause});
        out.failures.push_back({kind,stage,std::move(failure_cell),{},{},source,{cause}});
        out.consumption=difference(work.used,before);
    }
    return success(std::move(out));
}
}

// 2026-12-01 22:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:07 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:20 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:30 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 13:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:19 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:33 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:50 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 16:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 17:06 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:37 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 20:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 21:09 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 15:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 15:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 16:12 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 17:35 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 17:46 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:30 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:39 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:48 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-18 18:53 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:12 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:15 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:22 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:25 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:36 +0800 | Kunpeng Zhong | edit (Codex-assisted)
