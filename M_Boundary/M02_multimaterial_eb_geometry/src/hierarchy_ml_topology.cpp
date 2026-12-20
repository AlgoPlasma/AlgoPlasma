// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_ml_regular_detail.hpp"
#include "material_topology_detail.hpp"
#include "material_topology_multicell_detail.hpp"
#include "scoped_mpfr_detail.hpp"
#include <tuple>

namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Work;
using Index=HierarchyIndex;
using SourceRow=std::pair<std::string_view,std::size_t>;
using SourceFragments=std::map<SourceRow,HierarchyFragmentId>;
using FacePair=std::array<std::optional<HierarchyFragmentId>,2>;
using Boundary=std::tuple<Index,int,int>;
constexpr const char* location="static ML topology";

template<class Tag> SourceRow source_row(const ImplicitId<Tag>& id){
    return {*id.namespace_key(),id.ordinal()};
}

void require(bool valid,const char* code,const char* message,const std::string& where=location) {
    if(!valid)fail(code,message,where);
}
template<class T>T checked(Result<T> result) {
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}

ImplicitTopologySnapshot build_block(const CheckedDefinition& definition,CartesianGrid3 grid,const MaterialTopologyOptions& options,
    AnalysisWork& work,const std::vector<MaterialCellIndex>* effective=nullptr) {
    MaterialTopologyRequest request{std::move(grid),std::nullopt,options.geometry_version,options.version,
        options.budget,options.worker_count,options.limits,options.maximum_local_depth};
    auto outcome=checked(effective?material_topology_active_cells_with_work(definition,request,*effective,work):
        material_topology_with_work(definition,request,work,MaterialGridUse::HierarchyDonor));
    if(outcome.snapshot)return std::move(*outcome.snapshot);
    if(!outcome.failures.empty()&&!outcome.failures.front().diagnostics.empty()){
        const auto& d=outcome.failures.front().diagnostics.front();
        fail(d.code,d.message,request.grid.id+"/"+d.location);
    }
    fail("ML_DIRECT_GEOMETRY","an effective block did not publish its actual material support",request.grid.id);
}

std::optional<Index> neighbor(Index index,const GridCellRange& bounds,int axis,int sigma) {
    if((sigma<0&&index[axis]==bounds.lower[axis])||(sigma>0&&index[axis]+1==bounds.upper[axis]))
        return std::nullopt;
    index[axis]+=sigma;
    return index;
}

ImplicitTopologySnapshot build_component(const CheckedDefinition& definition,const MLGrid& layout,
    std::vector<MaterialCellIndex>& component,const MaterialTopologyOptions& options,AnalysisWork& work) {
    GridCellRange bounds{component.front(),component.front()};
    for(const auto& cell:component){
        charge_node();
        for(std::size_t a=0;a<3;++a){
            bounds.lower[a]=std::min(bounds.lower[a],cell[a]);
            bounds.upper[a]=std::max(bounds.upper[a],cell[a]+1);
        }
    }
    // All distinct active cells are contained in this hull. Equal cardinality
    // certifies the full rectangle and admits the existing rectangular path.
    std::size_t count=1;
    bool rectangle=true;
    for(std::size_t a=0;a<3;++a){
        const auto extent=static_cast<std::size_t>(bounds.upper[a]-bounds.lower[a]);
        if(count>component.size()/extent){rectangle=false;break;}
        count*=extent;
    }
    auto grid=layout.native_block(bounds);
    if(rectangle&&count==component.size())return build_block(definition,std::move(grid),options,work);
    std::sort(component.begin(),component.end(),[](const auto& a,const auto& b){charge_comparison();return a<b;});
    return build_block(definition,std::move(grid),options,work,&component);
}

std::vector<ImplicitTopologySnapshot> build_components(const CheckedDefinition& definition,const MLGrid& layout,
    std::set<Index> remaining,const MaterialTopologyOptions& options,AnalysisWork& work) {
    std::vector<ImplicitTopologySnapshot> result;
    while(!remaining.empty()){
        std::vector<MaterialCellIndex> component;
        const auto take_cell=[&](auto it){
            charge_record();
            component.push_back(*it);
            remaining.erase(it);
        };
        take_cell(remaining.begin());
        for(std::size_t head=0;head<component.size();++head){
            charge_node();
            const auto cell=component[head];
            for(int a=0;a<3;++a)for(const int sigma:{-1,1}){
                charge_node();
                const auto next=neighbor(cell,layout.range,a,sigma);
                if(!next)continue;
                const auto found=remaining.find(*next);
                if(found!=remaining.end())take_cell(found);
            }
        }
        charge_record();
        result.push_back(build_component(definition,layout,component,options,work));
    }
    return result;
}
std::vector<ImplicitTopologySnapshot> build_fine(const CheckedDefinition& definition,const MLLayout& layout,
    const GridCellRange* dense_fine,const MaterialTopologyOptions& options,AnalysisWork& work) {
    if(dense_fine){
        charge_record();
        return {build_block(definition,layout.fine.native_block(*dense_fine),options,work)};
    }
    std::set<Index> active;
    charge_record(layout.fine_parent.size());
    for(const auto& [child,parent]:layout.fine_parent){(void)parent;charge_node();active.insert(child);}
    return build_components(definition,layout.fine,std::move(active),options,work);
}

std::shared_ptr<const std::string> level_identity(const MLGrid& grid,const MLLayout& layout,const std::array<std::size_t,3>& ratio,
    const MaterialTopologyOptions& options,const std::string& source,Work& w) {
    std::string identity;
    const auto put=[&](std::string_view item){
        const auto prefix=std::to_string(item.size());
        const auto remaining=options.limits.maximum_identity_characters-identity.size();
        require(prefix.size()+1<=remaining&&item.size()<=remaining-prefix.size()-1,
            "ML_IDENTITY_BUDGET","layer identity would exceed its character quota");
        charge_record(prefix.size()+1+item.size());
        identity+=prefix;
        identity+=':';
        identity+=item;
    };
    put("static-ml-material-v2");
    put(source);
    put(options.geometry_version);
    put(options.version);
    put(grid.declaration->id);
    put(grid.declaration->version);
    put(std::to_string(grid.declaration->layer.ml));
    put(layout.coarse.declaration->id);
    put(layout.coarse.declaration->version);
    put(layout.fine.declaration->id);
    put(layout.fine.declaration->version);
    for(const auto* real:{&layout.coarse,&layout.fine})for(std::size_t a=0;a<3;++a){
        put(std::to_string(real->range.lower[a]));
        put(std::to_string(real->exact_edges[a].size()));
        for(const auto& q:real->exact_edges[a])put(w.text(q));
    }
    for(std::size_t a=0;a<3;++a){
        put(std::to_string(layout.fine_bounds.lower[a]));
        put(std::to_string(layout.fine_bounds.upper[a]));
        put(std::to_string(ratio[a]));
    }
    put(std::to_string(layout.covered.size()));
    for(const auto& [parent,first]:layout.covered){
        (void)first;
        for(const auto index:parent)put(std::to_string(index));
    }
    charge_record();
    return std::make_shared<const std::string>(std::move(identity));
}

std::shared_ptr<HierarchyLevelData> level(const MLGrid& grid,const MLLayout& layout,const std::array<std::size_t,3>& ratio,
    const MaterialTopologyOptions& options,const std::string& source,bool fine,Work& w) {
    charge_record();
    auto out=std::make_shared<HierarchyLevelData>();
    out->grid=*grid.declaration;
    out->identity=level_identity(grid,layout,ratio,options,source,w);
    const auto add_cell=[&](const auto& cell){
        charge_record(2+out->grid.id.size()+out->grid.version.size());
        out->cell_rows.emplace(cell,out->cells.size());
        out->cells.push_back({{out->grid.id,out->grid.version,out->grid.layer,cell},false,{}});
    };
    if(fine){
        for(const auto& [child,parent]:layout.fine_parent){(void)parent;charge_node();add_cell(child);}
    }else visit_ml_cells(grid.range,add_cell);
    return out;
}

class Publisher {
public:
    Publisher(const CheckedDefinition& definition,const std::array<std::size_t,3>& ratio,const MaterialTopologyOptions& options,
        const MLLayout& layout,Work& w,std::shared_ptr<HierarchyLevelData> coarse,std::shared_ptr<HierarchyLevelData> fine)
        :definition_(definition),ratio_(ratio),options_(options),layout_(layout),w_(w),
         coarse_grid_(*layout.coarse.declaration),fine_grid_(*layout.fine.declaration),
         coarse_(std::move(coarse)),fine_(std::move(fine)) {}

    MLMaterialTopologyData run(const std::vector<ImplicitTopologySnapshot>& fine,const std::vector<ImplicitTopologySnapshot>& direct) {
        for(const auto& entry:layout_.covered)for(int axis=0;axis<3;++axis)for(const int sigma:{-1,1}){
            charge_node();
            const auto adjacent=neighbor(entry.first,layout_.coarse.range,axis,sigma);
            if(adjacent&&layout_.direct.count(*adjacent))joint(entry.first,axis,sigma);
        }
        std::map<Index,FineCell> valid;
        for(const auto& block:fine){
            for(const auto& cell:block.cells()){
                charge_node();charge_record();
                const auto where=hierarchy_cell_location(fine_grid_,cell.cell.index);
                require(layout_.fine_parent.count(cell.cell.index),"ML_CHILD_GEOMETRY",
                    "fine publication includes a non-effective cell",where);
                require(valid.emplace(cell.cell.index,FineCell{&block,cell.id}).second,"ML_CHILD_GEOMETRY",
                    "fine publication includes a repeated physical cell",where);
            }
            original_bodies(*fine_,block,fine_fragments_);
            add_consumption(fine_->used,block.consumption());
        }
        adopt_parents(valid);
        for(const auto& block:fine)publish_fine_faces(block);
        for(const auto& block:direct){
            SourceFragments bodies;
            original_bodies(*coarse_,block,bodies);
            publish_direct_faces(block,bodies);
        }
        publish_parent_faces();
        auto interfaces=publish_interfaces();
        std::array<std::vector<std::vector<std::size_t>>,2> incidence;
        charge_record(coarse_->fragments.size()+fine_->fragments.size());
        incidence[0].resize(coarse_->fragments.size());
        incidence[1].resize(fine_->fragments.size());
        for(std::size_t i=0;i<interfaces.size();++i)for(std::size_t side=0;side<2;++side){
            charge_node();relation();
            incidence[side].at(interfaces[i].sides[side].active.fragment.ordinal()).push_back(i);
        }
        const auto real_fine=HierarchyTopologyAccess::level(fine_);
        coarse_->source=real_fine;
        coarse_->used=w_.work.used;
        charge_record();
        return {HierarchyTopologyAccess::level(coarse_),real_fine,std::move(interfaces),std::move(incidence),w_.work.used};
    }

private:
    struct FineCell {
        const ImplicitTopologySnapshot* source;
        ImplicitCellId id;
    };
    const CheckedDefinition& definition_;
    const std::array<std::size_t,3>& ratio_;
    const MaterialTopologyOptions& options_;
    const MLLayout& layout_;
    Work& w_;
    const CartesianGrid3& coarse_grid_;
    const CartesianGrid3& fine_grid_;
    std::shared_ptr<HierarchyLevelData> coarse_,fine_;
    std::size_t relations_=0,source_bindings_=0;
    SourceFragments fine_fragments_,fine_to_parent_;
    std::vector<std::shared_ptr<const HierarchyAggregation>> parents_;
    std::map<Boundary,MLInterfaceJoin> joints_;
    std::map<SourceRow,std::size_t> fine_faces_,direct_faces_;
    std::map<std::string_view,std::size_t> fine_block_start_;

    void relation() {
        require(relations_<options_.limits.maximum_relations,"ML_RELATION_BUDGET","layer relation quota exhausted");
        ++relations_;
        charge_record();
    }
    HierarchyFragmentRecord& body(HierarchyLevelData& output,const Index& cell,const MaterialId& material) {
        const auto c=output.cell_rows.at(cell);
        require(output.fragments.size()<options_.limits.maximum_fragments,"ML_FRAGMENT_BUDGET","layer fragment quota exhausted");
        const auto id=ImplicitTopologyAccess::id<HierarchyFragmentTag>(output.identity,output.fragments.size());
        relation();
        output.cells[c].fragments.push_back(id);
        charge_record(2+material.value.size());
        output.fragments.push_back({id,c,material,{},{},{}});
        return output.fragments.back();
    }
    void original_bodies(HierarchyLevelData& output,const ImplicitTopologySnapshot& source,SourceFragments& bind) {
        for(const auto& original:source.fragments()){
            charge_node();
            const auto& cell=checked(source.cell(original.cell))->cell;
            auto& published=body(output,cell.index,original.material);
            relation();
            published.roots.push_back({original.id,original.volume});
            relation();
            require(bind.emplace(source_row(original.id),published.id).second,"ML_FRAGMENT_DUPLICATE",
                "original source fragment is registered twice",original.volume.key());
        }
    }
    std::size_t face(HierarchyLevelData& output,const ImplicitFaceRecord& source,const FacePair& fragments,bool interface) {
        require(output.faces.size()<options_.limits.maximum_faces,"ML_FACE_BUDGET","layer face quota exhausted");
        std::array<HierarchyFaceSideRecord,2> sides;
        for(std::size_t i=0;i<2;++i){
            sides[i]={fragments[i],source.sides[i].sigma,fragments[i]?std::optional<LayerKey>(output.grid.layer):std::nullopt};
            if(!fragments[i])continue;
            relation();
            output.fragments[fragments[i]->ordinal()].faces.push_back(output.faces.size());
        }
        const auto index=output.faces.size();
        charge_record(3);
        output.faces.push_back({source.id,source.geometry,interface?FaceRole::OrdinaryChannel:source.role,
            source.direction,std::move(sides),interface,std::nullopt});
        return index;
    }
    FacePair face_fragments(const ImplicitFaceRecord& face,const SourceFragments& bind) {
        FacePair result;
        for(std::size_t i=0;i<2;++i)if(face.sides[i].fragment)result[i]=bind.at(source_row(*face.sides[i].fragment));
        return result;
    }
    const FineCell& fine_cell(const std::map<Index,FineCell>& valid,const Index& index)const {
        const auto found=valid.find(index);
        require(found!=valid.end(),"ML_CHILD_GEOMETRY","effective fine publication misses a physical cell",
            hierarchy_cell_location(fine_grid_,index));
        return found->second;
    }
    void adopt_parents(const std::map<Index,FineCell>& valid) {
        for(const auto& [parent,first]:layout_.covered){
            charge_node();
            auto& cell=coarse_->cells[coarse_->cell_rows.at(parent)];
            cell.covered=true;
            const auto& source=*fine_cell(valid,first).source;
            GridCellRange range{first,{}};
            for(std::size_t a=0;a<3;++a)range.upper[a]=first[a]+static_cast<std::int64_t>(ratio_[a]);
            HierarchyAggregationRequest request{HierarchyPurpose::MLInheritance,source.identity_key(),source.signature(),
                options_.geometry_version,fine_grid_.layer,true,coarse_grid_,parent,first,ratio_,{},{}};
            request.limits={options_.limits.maximum_cells,options_.limits.maximum_fragments,options_.limits.maximum_faces,
                options_.limits.maximum_relations,options_.limits.maximum_signature_characters};
            visit_ml_cells(range,[&](const auto& child){
                relation();
                const auto& declared=fine_cell(valid,child);
                require(declared.source==&source,"ML_CHILD_GEOMETRY","one covered parent requires a single connected fine component",
                    hierarchy_cell_location(fine_grid_,child));
                request.effective_cells.push_back(declared.id);
            });
            const auto inherited=checked(aggregate_hierarchy_parent_with_work(source,request,w_.work));
            charge_record();
            parents_.push_back(inherited);
            for(std::size_t i=0;i<inherited->fragments.size();++i){
                const auto& fragment=inherited->fragments[i];
                auto& published=body(*coarse_,parent,fragment.material);
                relation();
                coarse_->inherited.emplace(published.id.ordinal(),HierarchyInheritedBody{inherited,i});
                for(const auto& piece:fragment.pieces){
                    relation();
                    const auto row=source_row(piece.source);
                    require(fine_to_parent_.emplace(row,published.id).second,"ML_FRAGMENT_COVERAGE",
                        "actual fine fragment is claimed by two inherited bodies",piece.volume.key());
                    relation();
                    published.children.push_back({fine_->grid.layer,fine_fragments_.at(row)});
                    relation();
                    published.roots.push_back({piece.source,piece.volume});
                }
            }
        }
        require(fine_to_parent_.size()==fine_fragments_.size(),"ML_FRAGMENT_COVERAGE",
            "each actual fine fragment must inherit to exactly one parent fragment");
    }

    MLInterfaceJoin& joint(const Index& covered,int axis,int orientation) {
        const auto key=Boundary{covered,axis,orientation};
        const auto found=joints_.find(key);
        if(found!=joints_.end())return found->second;
        relation();
        const auto location=hierarchy_cell_location(coarse_grid_,covered)+"/face/"+std::to_string(axis)+"/"+std::to_string(orientation);
        auto plane=layout_.coarse.edge(axis,covered[axis]+(orientation>0));
        std::array<std::array<geometry_internal::Q,2>,2> rectangle;
        for(int a=0,t=0;a<3;++a)if(a!=axis){
            rectangle[0][t]=layout_.coarse.edge(a,covered[a]);
            rectangle[1][t++]=layout_.coarse.edge(a,covered[a]+1);
        }
        return joints_.emplace(key,MLInterfaceJoin{axis,std::move(plane),std::move(rectangle),location,{},{}}).first->second;
    }
    void donor(MLInterfaceJoin& join,bool coarse,const ImplicitTopologySnapshot& snapshot,const ImplicitFaceRecord& face,
        const HierarchyFragmentRecord& owner,int sigma) {
        const auto& source=face.geometry.finite_support();
        auto& table=coarse?join.coarse:join.fine;
        require(source.piece_count()>0,"ML_INTERFACE_SUPPORT","physical donor needs finite pieces",join.location);
        const FragmentVolumeRef* native=nullptr;
        if(face.geometry.grid_patch()||ordered_ml_face(face.geometry)){
            charge_node();
            native=&checked(snapshot.fragment(owner.roots.front().fragment))->volume;
        }
        for(std::size_t p=0;p<source.piece_count();++p){
            relation();
            table.push_back({{{coarse?coarse_grid_.layer:fine_grid_.layer,owner.id},face.id,source.piece(p),sigma},owner.material,native});
        }
    }

    void publish_fine_faces(const ImplicitTopologySnapshot& source) {
        charge_record();
        require(fine_block_start_.emplace(source.identity_key(),fine_->faces.size()).second,
            "ML_CHILD_GEOMETRY","an original fine block is registered twice",source.identity_key());
        for(const auto& original:source.faces()){
            charge_node();
            const auto fragments=face_fragments(original,fine_fragments_);
            bool crosses=false;
            if(original.role==FaceRole::PhysicalExterior){
                const auto side=fragments[0]?0u:1u;
                const auto& own=fine_->fragments.at(fragments[side]->ordinal());
                const auto& child=fine_->cells[own.cell].key.index;
                const auto& parent=layout_.fine_parent.at(child);
                const auto* key=original.geometry.grid_face();
                const auto sigma=original.sides[side].sigma;
                require(key&&key->axis>=0&&key->axis<3&&original.direction.kind==ImplicitDirectionKind::GridAxis&&original.direction.axis==key->axis&&
                    (sigma==1||sigma==-1),"ML_INTERFACE_DIRECTION","fine block exterior has no canonical physical axis and side");
                require(key->fixed_index==child[key->axis]+(sigma>0),"ML_INTERFACE_DIRECTION","fine donor occurrence points away from the actual grid side");
                const auto other_child=neighbor(child,layout_.fine.range,key->axis,sigma);
                const auto low=layout_.covered.at(parent)[key->axis];
                const auto parent_boundary=sigma>0?low+static_cast<std::int64_t>(ratio_[key->axis]):low;
                require(key->fixed_index==parent_boundary&&(!other_child||!layout_.fine_parent.count(*other_child)),
                    "ML_FINE_GAP","fine exterior must be on the covered parent shell without a same-level neighbor",
                    hierarchy_cell_location(fine_grid_,child));
                const auto adjacent=neighbor(parent,layout_.coarse.range,key->axis,sigma);
                if(adjacent){
                    require(layout_.direct.count(*adjacent),"ML_FINE_GAP","a fine block partition opens into a covered coarse cell");
                    crosses=true;
                    donor(joint(parent,key->axis,sigma),false,source,original,own,sigma);
                }
            }
            const auto row=face(*fine_,original,fragments,crosses);
            if(crosses){
                relation();
                fine_faces_.emplace(source_row(original.id),row);
            }
        }
    }
    void publish_direct_faces(const ImplicitTopologySnapshot& source,const SourceFragments& bind) {
        for(const auto& original:source.faces()){
            charge_node();
            const auto fragments=face_fragments(original,bind);
            bool crosses=false;
            if(original.role==FaceRole::PhysicalExterior){
                const auto side=fragments[0]?0u:1u;
                const auto& owner=coarse_->fragments.at(fragments[side]->ordinal());
                const auto& parent=coarse_->cells[owner.cell].key.index;
                const auto* key=original.geometry.grid_face();
                const auto sigma=original.sides[side].sigma;
                require(key&&key->axis>=0&&key->axis<3&&original.direction.kind==ImplicitDirectionKind::GridAxis&&original.direction.axis==key->axis&&
                    (sigma==1||sigma==-1),"ML_INTERFACE_DIRECTION","direct block exterior has no canonical physical axis and side");
                require(key->fixed_index==parent[key->axis]+(sigma>0),"ML_INTERFACE_DIRECTION","coarse donor occurrence points away from the actual grid side");
                const auto adjacent=neighbor(parent,layout_.coarse.range,key->axis,sigma);
                if(adjacent){
                    require(layout_.covered.count(*adjacent),"ML_DIRECT_GAP","an interior block edge lacks an actual covered neighbor");
                    crosses=true;
                    donor(joint(*adjacent,key->axis,-sigma),true,source,original,owner,sigma);
                }
            }
            const auto row=face(*coarse_,original,fragments,crosses);
            if(crosses){
                relation();
                direct_faces_.emplace(source_row(original.id),row);
            }
        }
    }
    void publish_parent_faces() {
        std::set<SourceRow> adopted;
        for(const auto& parent:parents_)for(const auto& original:parent->faces){
            charge_node();
            const auto row=source_row(original.source);
            if(original.disposition==HierarchyFaceDisposition::Internalized||fine_faces_.count(row))continue;
            relation();
            if(!adopted.insert(row).second)continue;
            const auto& source=*checked(parent->source.face(original.source));
            const auto ordinal=face(*coarse_,source,face_fragments(source,fine_to_parent_),false);
            const auto fine_row=fine_block_start_.at(*original.source.namespace_key())+original.source.ordinal();
            require(fine_->faces.at(fine_row).original_face==original.source,"HIERARCHY_FACE_SOURCE",
                "retained original face cannot resolve to its registered formal row",source.geometry.key());
            add_immediate_face_source(*coarse_,ordinal,{fine_row,source.geometry,1});
        }
    }
    void connect(HierarchyLevelData& level,std::size_t row,HierarchyFragmentId active,HierarchyFragmentId opposite,LayerKey layer) {
        auto& f=level.faces[row];
        const auto local=f.sides[0].fragment==active?0u:1u;
        require(f.sides[local].fragment==active,"ML_INTERFACE_FRAGMENT","finite donor attachment has no actual local active side");
        // Source side slots are preserved. The other slot belongs to this
        // certified coarse/fine common support (or its inherited coarse body).
        auto& side=f.sides[1-local];
        if(side.fragment){
            require(*side.fragment==opposite,"ML_INTERFACE_FRAGMENT_UNSUPPORTED",
                "one donor face spans several opposing fragments; a grouped layer face needs finer publication");
            return;
        }
        side.fragment=opposite;
        side.layer=layer;
        side.sigma=-f.sides[local].sigma;
        if(ml_same_layer(layer,level.grid.layer)){
            relation();
            level.fragments[opposite.ordinal()].faces.push_back(row);
        }
    }
    std::size_t coarse_interface_face(const MLInterfaceSide& side) const {
        return direct_faces_.at(source_row(side.original_face));
    }
    HierarchyFragmentId inherited_parent(const MLInterfaceSide& fine) const {
        const auto original=fine_->fragments.at(fine.active.fragment.ordinal()).roots.front().fragment;
        return fine_to_parent_.at(source_row(original));
    }
    void orient_eb(HierarchyLevelData& level,std::size_t row,HierarchyFaceSideRecord local,
        HierarchyFaceSideRecord opposite,const SourceId& source,
        std::shared_ptr<const std::vector<HierarchyPairedFaceEvidence>> paired) {
        auto& face=level.faces[row];
        const auto local_slot=local.sigma>0?0u:1u;
        face.sides[local_slot]=std::move(local);
        face.sides[1-local_slot]=opposite;
        face.role=FaceRole::MaterialInterface;
        charge_record(1+source.value.size());
        face.direction={ImplicitDirectionKind::SourceGradient,std::nullopt,source};
        face.paired=std::move(paired);
        if(face.paired->size()==1)face.direction.shared=face.paired->front().direction;
        if(ml_same_layer(*opposite.layer,level.grid.layer)){
            relation();
            level.fragments.at(opposite.fragment->ordinal()).faces.push_back(row);
        }
    }
    void publish_eb(const MLInterfaceJoin& join,std::vector<MLInterfacePiece>& pieces) {
        require(join.coarse.size()==1&&join.fine.size()==pieces.size(),"ML_INTERFACE_EB_SUPPORT_UNSUPPORTED",
            "a full coincident EB requires one coarse donor face and one donor per fine tile",join.location);
        const auto coarse_slot=coarse_interface_face(pieces.front().sides[0]);
        const auto coarse_body=pieces.front().sides[0].active.fragment;
        const auto parent=inherited_parent(pieces.front().sides[1]);
        std::optional<SourceId> source;
        std::optional<int> coarse_sigma;
        std::set<Index> tiles;
        charge_record(pieces.size()+1);
        auto evidence=std::make_shared<std::vector<HierarchyPairedFaceEvidence>>();
        evidence->reserve(pieces.size());
        for(auto& piece:pieces){
            charge_node();
            const auto& coarse=piece.sides[0];
            const auto& fine=piece.sides[1];
            require(coarse_interface_face(coarse)==coarse_slot&&coarse.active.fragment==coarse_body&&inherited_parent(fine)==parent,
                "ML_INTERFACE_FRAGMENT_UNSUPPORTED","one logical EB needs the same two actual coarse fragments",join.location);
            const auto& coarse_root=coarse_->fragments.at(coarse_body.ordinal()).roots.front().volume;
            const auto& fine_body=fine_->fragments.at(fine.active.fragment.ordinal());
            const auto& fine_root=fine_body.roots.front().volume;
            const auto cell=fine_->cells[fine_body.cell].key.index;
            relation();
            require(tiles.insert(cell).second,"ML_INTERFACE_EB_SUPPORT_UNSUPPORTED",
                "an active fine tile contains several separate donors",join.location);
            GridCellRange tile{cell,cell};
            for(auto& upper:tile.upper)++upper;
            prove_ml_eb_piece(definition_,join,piece,{coarse_root,fine_root},layout_.fine.native_block(tile),options_,source_bindings_,w_);
            const auto& bindings=piece.paired->direction.bindings();
            const auto& original=bindings.front().original_source;
            require(!source||*source==original,"ML_INTERFACE_SOURCE_UNSUPPORTED",
                "the continuous coarse EB has multiple declared reference sources",join.location);
            require(!coarse_sigma||*coarse_sigma==coarse.sigma,"ML_INTERFACE_DIRECTION",
                "the original reference direction disagrees across the coarse EB",join.location);
            if(!source){charge_record(1+original.value.size());source=original;}
            coarse_sigma=coarse.sigma;
            relation();
            evidence->push_back(*piece.paired);
            const auto fine_row=fine_faces_.at(source_row(fine.original_face));
            piece.formal_faces={coarse_slot,fine_row};
            fine_->faces[fine_row].geometry=piece.paired->geometry;
            charge_record(2);
            auto fine_evidence=std::make_shared<const std::vector<HierarchyPairedFaceEvidence>>(1,*piece.paired);
            orient_eb(*fine_,fine_row,{fine.active.fragment,fine.sigma,fine_grid_.layer},
                {coarse_body,coarse.sigma,coarse_grid_.layer},*source,std::move(fine_evidence));
        }
        orient_eb(*coarse_,coarse_slot,{coarse_body,*coarse_sigma,coarse_grid_.layer},
            {parent,-*coarse_sigma,coarse_grid_.layer},*source,std::move(evidence));
    }
    std::size_t publish_mixed_row(HierarchyLevelData& level,std::size_t original_row,unsigned local_side,
        const MLInterfacePiece& piece,const GeometricFaceRef& geometry,HierarchyFragmentId opposite,
        const std::shared_ptr<const std::vector<HierarchyPairedFaceEvidence>>& paired,std::set<std::size_t>& replaced) {
        const auto& local=piece.sides[local_side];
        const auto opposite_layer=coarse_grid_.layer;
        auto row=original_row;
        relation();
        if(!replaced.insert(row).second){
            require(level.faces.size()<options_.limits.maximum_faces,"ML_FACE_BUDGET","split donor exceeds layer face quota");
            const auto raw=level.faces[original_row].original_face;
            row=level.faces.size();
            relation();
            level.fragments.at(local.active.fragment.ordinal()).faces.push_back(row);
            charge_record(3);
            level.faces.push_back({raw,geometry,piece.role,{}, {},true,std::nullopt});
        }
        level.faces[row].geometry=geometry;
        auto local_incidence=HierarchyFaceSideRecord{local.active.fragment,local.sigma,local.active.layer};
        auto other_incidence=HierarchyFaceSideRecord{opposite,-local.sigma,opposite_layer};
        if(piece.role==FaceRole::MaterialInterface){
            const auto& source=piece.paired->direction.bindings().front().original_source;
            orient_eb(level,row,std::move(local_incidence),std::move(other_incidence),source,paired);
        }else{
            auto& face=level.faces[row];
            const auto slot=local.sigma>0?0u:1u;
            face.sides[slot]=std::move(local_incidence);
            face.sides[1-slot]=std::move(other_incidence);
            face.role=FaceRole::OrdinaryChannel;
            face.direction={ImplicitDirectionKind::GridAxis,piece.geometry.native_support()->grid_face()->axis,std::nullopt};
            if(local_side==0){
                relation();
                level.fragments.at(opposite.ordinal()).faces.push_back(row);
            }
        }
        return row;
    }
    void publish_mixed(const MLInterfaceJoin& join,std::vector<MLInterfacePiece>& pieces){
        std::map<Index,std::vector<MLTileInput>> tiles;
        for(auto& piece:pieces){
            charge_node();
            const auto& direct=coarse_->fragments.at(piece.sides[0].active.fragment.ordinal());
            const auto& fine=fine_->fragments.at(piece.sides[1].active.fragment.ordinal());
            const auto& index=fine_->cells[fine.cell].key.index;
            relation();
            tiles[index].push_back({&piece,{direct.roots.front().volume,fine.roots.front().volume}});
        }
        for(const auto& [index,inputs]:tiles){
            charge_node();
            GridCellRange tile{index,index};
            for(auto& upper:tile.upper)++upper;
            prove_ml_tile(definition_,join,inputs,layout_.fine.native_block(tile),options_,source_bindings_,w_);
        }

        using GroupKey=std::tuple<std::size_t,std::size_t,FaceRole,int,std::string>;
        std::map<GroupKey,std::vector<std::size_t>> partitions;
        std::set<std::size_t> fine_replaced,coarse_replaced;
        for(std::size_t i=0;i<pieces.size();++i){
            auto& piece=pieces[i];
            const auto& direct=piece.sides[0];
            const auto& fine=piece.sides[1];
            const auto parent=inherited_parent(fine);
            const auto row=coarse_interface_face(direct);
            const auto fine_original=fine_faces_.at(source_row(fine.original_face));
            std::shared_ptr<const std::vector<HierarchyPairedFaceEvidence>> evidence;
            std::string source;
            if(piece.paired){
                charge_record(2);
                evidence=std::make_shared<const std::vector<HierarchyPairedFaceEvidence>>(1,*piece.paired);
                const auto& id=piece.paired->direction.bindings().front().original_source.value;
                charge_record(1+id.size());
                source=id;
            }
            piece.formal_faces[1]=publish_mixed_row(*fine_,fine_original,1,piece,*piece.geometry.native_support(),direct.active.fragment,evidence,fine_replaced);
            relation();
            partitions[{row,parent.ordinal(),piece.role,direct.sigma,std::move(source)}].push_back(i);
        }
        for(const auto& [key,indices]:partitions){
            const auto original=std::get<0>(key);
            charge_record(indices.size());
            std::vector<bool> visited(indices.size());
            for(std::size_t first=0;first<indices.size();++first){
                charge_node();
                if(visited[first])continue;
                charge_record();
                std::vector<std::size_t> connected{first};
                visited[first]=true;
                for(std::size_t head=0;head<connected.size();++head){
                    const auto& current=pieces[indices[connected[head]]];
                    for(std::size_t next=first+1;next<indices.size();++next){
                        charge_node();
                        if(visited[next]||!ml_shares_edge(current,pieces[indices[next]],join,w_))continue;
                        visited[next]=true;
                        relation();
                        connected.push_back(next);
                    }
                }
                std::vector<const MLInterfacePiece*> parts;
                const auto& representative=pieces[indices[first]];
                std::shared_ptr<std::vector<HierarchyPairedFaceEvidence>> evidence;
                charge_record(connected.size());
                parts.reserve(connected.size());
                if(representative.paired){
                    charge_record(connected.size()+1);
                    evidence=std::make_shared<std::vector<HierarchyPairedFaceEvidence>>();
                    evidence->reserve(connected.size());
                }
                for(const auto component:connected){
                    charge_node();
                    const auto& piece=pieces[indices[component]];
                    parts.push_back(&piece);
                    if(evidence)evidence->push_back(*piece.paired);
                }
                const auto geometry=ml_coarse_support(join,parts,options_.limits.maximum_identity_characters,w_);
                const auto opposite=inherited_parent(representative.sides[1]);
                const auto row=publish_mixed_row(*coarse_,original,0,representative,geometry,opposite,evidence,coarse_replaced);
                for(const auto component:connected){
                    charge_node();
                    pieces[indices[component]].formal_faces[0]=row;
                }
            }
        }
    }
    std::vector<MLInterfacePiece> publish_interfaces() {
        std::vector<MLInterfacePiece> result;
        for(const auto& [where,join]:joints_){
            (void)where;
            auto pieces=has_regular_ml_donors(join)?join_regular_ml_interface(definition_,join,layout_.fine,
                options_.limits.maximum_pieces-result.size(),w_):join_ml_interface(join,w_,true);
            require(pieces.size()<=options_.limits.maximum_pieces-result.size(),"ML_INTERFACE_BUDGET",
                "common interface exceeds the exact piece quota",join.location);
            std::size_t material=0;
            for(const auto& piece:pieces){charge_node();material+=piece.role==FaceRole::MaterialInterface;}
            if(material&&material==pieces.size())publish_eb(join,pieces);
            else if(material)publish_mixed(join,pieces);
            for(auto& piece:pieces){
                charge_node();
                if(!material){
                    const auto& coarse=piece.sides[0];
                    const auto& fine=piece.sides[1];
                    const auto coarse_row=coarse_interface_face(coarse);
                    const auto fine_row=fine_faces_.at(source_row(fine.original_face));
                    connect(*coarse_,coarse_row,coarse.active.fragment,inherited_parent(fine),coarse_->grid.layer);
                    connect(*fine_,fine_row,fine.active.fragment,coarse.active.fragment,coarse_->grid.layer);
                    piece.formal_faces={coarse_row,fine_row};
                }
                const auto coarse_row=*piece.formal_faces[0],fine_row=*piece.formal_faces[1];
                const auto sign=immediate_face_sign(coarse_->faces[coarse_row],fine_->faces[fine_row],piece.sides[0].active.fragment);
                if(piece.geometry.native_support())add_immediate_face_source(*coarse_,coarse_row,{fine_row,*piece.geometry.native_support(),sign});
                else{
                    charge_record(piece.geometry.exact_polygon()->size());
                    for(const auto& vertex:*piece.geometry.exact_polygon())
                        for(const auto& coordinate:vertex.values)charge_record(coordinate.size());
                    add_immediate_face_source(*coarse_,coarse_row,{fine_row,*piece.geometry.exact_polygon(),sign});
                }
                relation();
                result.push_back(std::move(piece));
            }
        }
        return result;
    }
};
}

ImplicitTopologySnapshot build_cartesian_ml_block(const CheckedDefinition& definition,CartesianGrid3 grid,
    const MaterialTopologyOptions& options,AnalysisWork& work,const std::vector<HierarchyIndex>* effective){
    return build_block(definition,std::move(grid),options,work,effective);
}

MLMaterialTopologyData publish_cartesian_ml_pair(const CheckedDefinition& definition,const MLLayout& geometry,
    const std::array<std::size_t,3>& ratio,const MaterialTopologyOptions& options,Work& w,
    const GridCellRange* dense_fine,MLPairSources* sources){
    const auto key=source_identity(definition,options.limits.maximum_identity_characters);
    auto coarse=level(geometry.coarse,geometry,ratio,options,*key,false,w);
    auto fine=level(geometry.fine,geometry,ratio,options,*key,true,w);
    auto fine_source=build_fine(definition,geometry,dense_fine,options,w.work);
    charge_record(geometry.direct.size());
    auto direct=build_components(definition,geometry.coarse,geometry.direct,options,w.work);
    auto data=Publisher(definition,ratio,options,geometry,w,std::move(coarse),std::move(fine)).run(fine_source,direct);
    if(sources)*sources={std::move(direct),std::move(fine_source)};
    return data;
}

Result<MLMaterialTopology> build_ml(const CheckedDefinition& definition,const StaticMLLayoutView& layout,const MaterialTopologyOptions& options) {
    AnalysisWork work{options.budget,{}};
    try{
        NumericExecutionScope execution;
        ScopedMpfrEnvironment numeric(location,"hierarchy geometry requires verifiable thread-local MPFR state");
        AnalysisScope scope(work);
        require(!options.roi&&options.worker_count>0&&!options.version.empty()&&!options.geometry_version.empty(),
            "ML_OPTIONS","static ML uses its explicit valid blocks and requires named geometry and topology versions");
        require(definition.input().coordinates==Coordinates::XYZ,"ML_COORDINATES_UNSUPPORTED","this admission requires Cartesian XYZ");
        geometry_internal::Ledger ledger(work);
        const auto geometry=validate_ml_layout(layout,options.limits,ledger.w);
        auto data=publish_cartesian_ml_pair(definition,geometry,layout.refinement_ratio,options,ledger.w,
            layout.fine_inventory?nullptr:&layout.fine_valid);
        return success(HierarchyTopologyAccess::ml(std::make_shared<const MLMaterialTopologyData>(std::move(data))));
    }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){return failure<MLMaterialTopology>(e);}
}
}

namespace algoplasma::geometry::implicit {
Result<MLMaterialTopology> build_ml_material_topology(const CheckedDefinition& definition,const StaticMLLayoutView& grid,
    const MaterialTopologyOptions& options) {
    return detail::build_ml(definition,grid,options);
}
}

// 2026-12-02 21:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:16 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 21:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 22:43 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-03 00:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:57 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:11 +0800 | Kunpeng Zhong | edit (Codex-assisted)
