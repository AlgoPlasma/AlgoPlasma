// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_ml_regular_detail.hpp"
#include "hierarchy_cartesian_stack_detail.hpp"
#include "material_topology_multicell_detail.hpp"
#include "numeric_execution.hpp"
#include "scoped_mpfr_detail.hpp"
#include <algorithm>

namespace algoplasma::geometry::implicit::detail {

struct CartesianMLHierarchyAccess {
    static CartesianMLHierarchy publish(std::shared_ptr<const CartesianMLHierarchyData> data){
        return CartesianMLHierarchy(std::move(data));
    }
};

namespace {
using geometry_internal::Work;
using Index=HierarchyIndex;
using Face=::algoplasma::geometry::implicit::HierarchyFaceRecord;
using Address=HierarchyFragmentAddress;

void require(bool condition,const char* code,const char* message,const std::string& where="Cartesian ML stack"){
    if(!condition)fail(code,message,where);
}
template<class T>T checked(Result<T> result){
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}

struct WindowBoundary {
    const CartesianGrid3& host;
    const ImplicitTopologySnapshot& snapshot;
    const WindowEnd& end;
};
struct NativeWindow {
    CartesianGrid3 host;
    ImplicitTopologySnapshot snapshot;
    WindowEnd end,opposite_end;
    WindowBoundary boundary(bool opposite=false)const{return {host,snapshot,opposite?opposite_end:end};}
};

NativeWindow window(const CheckedDefinition& definition,CartesianGrid3 host,unsigned axis,int sigma,
    const MaterialTopologyOptions& options,Work& w,bool two_ends=false){
    auto local=host;
    local.layer={0,0};
    const MaterialTopologyRequest request{std::move(local),std::nullopt,options.geometry_version,options.version,
        options.budget,options.worker_count,options.limits,options.maximum_local_depth};
    auto outcome=checked(material_topology_with_work(definition,request,w.work,MaterialGridUse::HierarchyDonor));
    if(!outcome.snapshot){
        const auto& d=outcome.failures.front().diagnostics.front();
        fail(d.code,d.message,host.id+"/"+d.location);
    }
    NativeWindow output{std::move(host),std::move(*outcome.snapshot),{}, {}};
    const auto& physical=output.host;
    const auto extent=static_cast<std::int64_t>(physical.edges[axis].size()-1);
    const auto end=physical.first_cell[axis]+(sigma>0?extent:0);
    const auto opposite_end=physical.first_cell[axis]+(sigma<0?extent:0);
    for(const auto& use:output.snapshot.incidences()){
        w.node();
        const auto* face=checked(output.snapshot.face(use.face));
        const auto* carrier=face->geometry.grid_face();
        if(!carrier||carrier->axis!=static_cast<int>(axis))continue;
        const bool primary=carrier->fixed_index==end;
        if(!primary&&(!two_ends||carrier->fixed_index!=opposite_end))continue;
        const auto outward=primary?sigma:-sigma;
        require(face->role==FaceRole::PhysicalExterior&&use.side<2&&
            face->sides[use.side].fragment==use.fragment&&!face->sides[1-use.side].fragment&&use.sigma==outward,
            "ML_INTERFACE_DIRECTION","window end must have exactly one true oriented native occurrence",face->geometry.key());
        const auto* body=checked(output.snapshot.fragment(use.fragment));
        const auto& cell=body->volume.scope().cell;
        require(cell.grid==physical.id&&cell.version==physical.version&&
            cell.index[axis]+(outward>0)==carrier->fixed_index,"ML_STACK_OWNER","native donor does not belong to its physical host window",face->geometry.key());
        w.record(1+cell.grid.size()+cell.version.size());
        auto& boundary=primary?output.end:output.opposite_end;
        const auto added=boundary.emplace(face->id.ordinal(),WindowFace{face,&use,body,
            {physical.id,physical.version,physical.layer,cell.index}});
        require(added.second,"ML_INTERFACE_DIRECTION","native window end has ambiguous oriented occurrences",face->geometry.key());
    }
    require(!output.end.empty()&&(!two_ends||!output.opposite_end.empty()),"ML_INTERFACE_MISSING",
        "physical host window has no finite end donor",physical.id);
    return output;
}

void donors(const WindowFace& original,std::vector<MLInterfaceDonor>& output,Work& w){
    const auto finite=original.face->geometry.finite_support();
    require(finite.piece_count()>0,"ML_INTERFACE_SUPPORT","physical end must have native finite pieces",original.face->geometry.key());
    for(std::size_t p=0;p<finite.piece_count();++p){
        w.node();w.record();
        // A proof-only window has no formal body here. The actual active
        // fragment addresses are assigned after the full inheritance pass.
        output.push_back({{{original.physical.layer,{}},original.face->id,finite.piece(p),original.use->sigma},
            original.body->material,&original.body->volume});
    }
}

Index parent_cell(const Index& index,std::size_t rank,const CartesianMLStackPlan& plan,Work& w){
    w.node();
    const auto& map=plan.adjacent[rank-1].fine_parent;
    const auto parent=map.find(index);
    if(parent==map.end())fail("ML_PARENT_SCOPE","only actual effective cells may supply an interface ancestor",
        hierarchy_cell_location(plan.effective[rank],index));
    return parent->second;
}
Index outer_cell(Index index,std::size_t rank,std::size_t coarse_rank,const CartesianMLStackPlan& plan,Work& w){
    for(auto i=rank;i>coarse_rank;--i)index=parent_cell(index,i,plan,w);
    return index;
}

struct Contact {
    MLInterfaceJoin join;
    std::vector<MLInterfacePiece> pieces;
    std::map<Index,std::vector<std::size_t>> by_tile;
    bool regular=false;
};
using Contacts=std::map<Index,Contact>;

void cover_regular_tiles(const Contact& parent,const Contact& child,const CartesianMLStackPlan& plan,
    std::size_t rank,const std::array<std::size_t,3>& ratio,Work& w){
    require(parent.regular,"ML_INTERFACE_COVERAGE","regular child has no certified regular parent contact",child.join.location);
    std::size_t expected=1;
    for(std::size_t axis=0;axis<3;++axis)if(axis!=plan.axis)expected=w.product(expected,ratio[axis]);
    std::map<Index,std::size_t> received;
    for(const auto& [site,rows]:child.by_tile){
        (void)rows;
        const auto parent_site=parent_cell(site,rank,plan,w);
        require(parent.by_tile.count(parent_site),"ML_INTERFACE_COVERAGE","fine regular tile has no actual adjacent parent tile",
            hierarchy_cell_location(plan.effective[rank],site));
        auto it=received.find(parent_site);
        if(it==received.end()){
            w.record();
            it=received.emplace(parent_site,0).first;
        }
        ++it->second;
    }
    for(const auto& [site,rows]:parent.by_tile){
        (void)rows;
        w.node();
        const auto it=received.find(site);
        // The validated host map supplies a one-to-one assignment of actual
        // nested Cartesian children. Each distinct site appears once here.
        require(it!=received.end()&&it->second==expected,"ML_INTERFACE_COVERAGE",
            "actual regular child rectangles do not tile this immediate parent face",
            hierarchy_cell_location(plan.effective[rank-1],site));
    }
}

Contacts prove_contact(const CheckedDefinition& definition,const CartesianMLStackPlan& plan,WindowBoundary direct,
    WindowBoundary finer,std::size_t coarse_rank,std::size_t rank,bool needs_chain,const Contacts* previous,
    const std::array<std::size_t,3>& ratio,const MaterialTopologyOptions& options,std::size_t& bindings,Work& w){
    Contacts contacts;
    const auto& layout=plan.adjacent[coarse_rank];
    const auto& coarse=layout.coarse;
    const auto axis=plan.axis;
    const auto fine_high=plan.fine_high;
    for(const auto& [row,original]:direct.end){
        (void)row;
        w.node();
        const auto& cell=original.physical.index;
        auto parent=cell;
        parent[axis]+=original.use->sigma;
        require(layout.covered.count(parent),"ML_INTERFACE_MISSING",
            "direct donor is missing its actual covered parent",original.face->geometry.key());
        auto found=contacts.find(parent);
        if(found==contacts.end()){
            std::array<std::array<geometry_internal::Q,2>,2> rectangle;
            for(unsigned a=0,t=0;a<3;++a)if(a!=axis){
                rectangle[0][t]=coarse.edge(a,cell[a]);
                rectangle[1][t++]=coarse.edge(a,cell[a]+1);
            }
            const auto location=hierarchy_cell_location(*coarse.declaration,cell)+"/end";
            w.record(5+location.size());
            found=contacts.emplace(parent,Contact{{static_cast<int>(axis),coarse.edge(axis,cell[axis]+fine_high),
                std::move(rectangle),location,{},{}},{},{}}).first;
        }
        donors(original,found->second.join.coarse,w);
    }
    for(const auto& [row,original]:finer.end){
        (void)row;
        w.node();
        const auto root=outer_cell(original.physical.index,rank,coarse_rank,plan,w);
        const auto joint=contacts.find(root);
        require(joint!=contacts.end(),"ML_INTERFACE_MISSING","fine donor has no actual outer contact",
            original.face->geometry.key());
        donors(original,joint->second.join.fine,w);
    }
    std::size_t pieces=0;
    for(auto& [root,contact]:contacts){
        w.node();
        contact.regular=has_regular_ml_donors(contact.join);
        if(contact.regular)contact.pieces=join_regular_ml_interface(definition,contact.join,plan.adjacent[rank-1].fine,
            options.limits.maximum_pieces-pieces,w);
        else contact.pieces=join_ml_interface(contact.join,w,true);
        require(contact.pieces.size()<=options.limits.maximum_pieces-pieces,
            "ML_INTERFACE_BUDGET","all window contacts exceed the finite piece budget",contact.join.location);
        pieces+=contact.pieces.size();
        if(contact.regular&&!needs_chain)continue;
        for(std::size_t i=0;i<contact.pieces.size();++i){
            w.node();w.record();
            const auto row=contact.pieces[i].sides[1].original_face.ordinal();
            contact.by_tile[finer.end.at(row).physical.index].push_back(i);
        }
        if(contact.regular){
            if(previous){
                const auto parent=previous->find(root);
                require(parent!=previous->end(),"ML_INTERFACE_COVERAGE","regular contact lacks its adjacent parent contact",contact.join.location);
                cover_regular_tiles(parent->second,contact,plan,rank,ratio,w);
            }
            continue; // The full signed fine face already is the certified common face.
        }
        for(const auto& [index,rows]:contact.by_tile){
            w.node();w.record(rows.size());
            std::vector<MLTileInput> tiles;
            tiles.reserve(rows.size());
            for(const auto row:rows){
                w.node();
                auto& piece=contact.pieces[row];
                const auto& left=direct.end.at(piece.sides[0].original_face.ordinal());
                const auto& right=finer.end.at(piece.sides[1].original_face.ordinal());
                tiles.push_back({&piece,{left.body->volume,right.body->volume}});
            }
            GridCellRange bounds{index,index};
            for(auto& u:bounds.upper)++u;
            auto window=cartesian_ml_crop(finer.host,bounds,w);
            window.layer={0,0};
            prove_ml_tile(definition,contact.join,tiles,window,options,bindings,w);
        }
    }
    return contacts;
}

std::array<CartesianMLOriginalFaceUse,2> source_uses(const MLInterfacePiece& piece,WindowBoundary direct,
    WindowBoundary finer,Work& w){
    const auto source=[&](std::size_t side,const WindowBoundary& window){
        const auto& donor=piece.sides[side];
        const auto& row=window.end.at(donor.original_face.ordinal());
        require(row.face->id==donor.original_face&&row.use->sigma==donor.donor_grid_sigma,
            "ML_STACK_OWNER","common evidence does not preserve its actual original occurrence",row.face->geometry.key());
        w.record(1+row.physical.grid.size()+row.physical.version.size());
        return CartesianMLOriginalFaceUse{window.snapshot,row.use->id,donor.donor,row.physical,donor.sigma};
    };
    return {source(0,direct),source(1,finer)};
}

const MLInterfacePiece& larger_patch(const Contact& parent,const MLInterfacePiece& child,const Index& site,
    RegularMLLocations& locations,Work& w){
    const auto tile=parent.by_tile.find(site);
    require(tile!=parent.by_tile.end(),"ML_INTERFACE_COVERAGE","intermediate support lacks an actual ancestor tile",parent.join.location);
    const MLInterfacePiece* selected=nullptr;
    for(const auto row:tile->second){
        w.node();
        const auto& face=parent.pieces[row];
        if(face.role!=child.role||face.sides[0].original_face!=child.sides[0].original_face||
            !face.sides[0].donor.same_object(child.sides[0].donor))continue;
        if(!(parent.regular?regular_ml_contains_patch(parent.join,face,child,locations,w):ml_contains_patch(parent.join,face,child,w)))continue;
        require(!selected,"ML_INTERFACE_OVERLAP","finest patch is contained in two finite ancestor groups",parent.join.location);
        selected=&face;
    }
    require(selected&&selected->geometry.native_support()&&selected->sides[0].sigma==child.sides[0].sigma&&
        selected->sides[1].sigma==child.sides[1].sigma,"ML_INTERFACE_COVERAGE",
        "common patch needs one actual oriented intermediate proof with complete finite containment",parent.join.location);
    return *selected;
}

ImplicitFaceDirection direction(const MLInterfacePiece& piece,unsigned axis){
    if(!piece.paired)return {ImplicitDirectionKind::GridAxis,static_cast<int>(axis),std::nullopt};
    const auto& source=piece.paired->direction.bindings();
    require(!source.empty(),"ML_INTERFACE_DIRECTION","material contact lacks its original source direction");
    return {ImplicitDirectionKind::SourceGradient,std::nullopt,source.front().original_source,
        std::nullopt,piece.paired->direction};
}

std::array<HierarchyFaceSideRecord,2> sides(const MLInterfacePiece& piece,const Address& left,const Address& right){
    const auto neg=piece.sides[0].sigma==1?0u:1u;
    std::array<HierarchyFaceSideRecord,2> result;
    result[neg]={left.fragment,piece.sides[0].sigma,left.layer};
    result[1-neg]={right.fragment,piece.sides[1].sigma,right.layer};
    return result;
}

std::vector<HierarchyFragmentId> append_direct(HierarchyLevelData& top,const HierarchyLevelData& direct,
    const CartesianGrid3& whole,Work& w,const WindowEnd* end=nullptr,CartesianMLCutRows* cuts=nullptr){
    w.record(1+whole.id.size()+whole.version.size());
    for(const auto& edges:whole.edges)for(const auto& e:edges){w.node();w.record(e.size()+1);}
    top.grid=whole;
    for(const auto& input:direct.cells){
        w.node();w.record(2+input.key.grid.size()+input.key.version.size());
        require(top.cell_rows.emplace(input.key.index,top.cells.size()).second,"ML_BLOCK_OVERLAP",
            "actual direct cell overlaps the inherited window",hierarchy_cell_location(whole,input.key.index));
        top.cells.push_back({input.key,false,{}});
    }
    std::vector<HierarchyFragmentId> mapped;
    w.record(direct.fragments.size());
    mapped.reserve(direct.fragments.size());
    for(const auto& input:direct.fragments){
        w.node();w.record(4+input.material.value.size()+input.roots.size());
        const auto cell=top.cell_rows.at(direct.cells[input.cell].key.index);
        auto id=ImplicitTopologyAccess::id<HierarchyFragmentTag>(top.identity,top.fragments.size());
        top.cells[cell].fragments.push_back(id);
        mapped.push_back(id);
        top.fragments.push_back({std::move(id),cell,input.material,{},input.roots,{}});
    }
    for(const auto& input:direct.faces){
        w.node();w.record();
        auto face=input;
        for(auto& side:face.sides)if(side.fragment)side.fragment=mapped.at(side.fragment->ordinal());
        if(end&&end->count(face.original_face.ordinal())){
            w.record();
            cuts->emplace(face.original_face.ordinal(),top.faces.size());
        }
        top.faces.push_back(std::move(face));
    }
    return mapped;
}

void index_faces(HierarchyLevelData& level,const MaterialTopologyLimits& limits,Work& w){
    require(level.fragments.size()<=limits.maximum_fragments&&level.faces.size()<=limits.maximum_faces,
        "ML_STACK_BUDGET","formal layer exceeds its material or face quota",level.grid.id);
    for(auto& body:level.fragments){w.node();body.faces.clear();}
    const auto maximum=std::min(limits.maximum_incidences,limits.maximum_relations);
    std::size_t incidences=0;
    for(std::size_t row=0;row<level.faces.size();++row){
        w.node();
        const auto& face=level.faces[row];
        const auto count=face.sides[0].fragment.has_value()+face.sides[1].fragment.has_value();
        require(count==(face.role==FaceRole::PhysicalExterior?1:2)&&
            (count==1||face.sides[0].sigma==-face.sides[1].sigma),"ML_INTERFACE_DIRECTION",
            "formal face must carry the correct opposing incidences",face.geometry.key());
        for(const auto& side:face.sides)if(side.fragment){
            require(side.layer&&++incidences<=maximum,"ML_STACK_BUDGET","formal incidence is invalid or exhausts its quota",face.geometry.key());
            if(ml_same_layer(*side.layer,level.grid.layer)){
                auto& body=level.fragments.at(side.fragment->ordinal());
                require(body.id==*side.fragment,"ML_STACK_OWNER","formal occurrence is bound to the wrong level owner",face.geometry.key());
                w.record();body.faces.push_back(row);
            }
        }
    }
    for(const auto& body:level.fragments){
        w.node();
        require(!body.faces.empty(),"ML_STACK_OWNER","formal material body has no physical face",level.grid.id);
    }
}

using CutRows=std::map<std::size_t,std::size_t>;
bool original_end_face(const Face& face,const WindowEnd& end){
    const auto found=end.find(face.original_face.ordinal());
    return found!=end.end()&&face.original_face==found->second.face->id;
}
CutRows prune_provisional_cuts(std::vector<CartesianMLParentDraft>& drafts,std::size_t first,std::size_t last,
    WindowBoundary incoming,Work& w){
    CutRows fine_rows;
    const auto& fine=*drafts[last].level;
    for(std::size_t row=0;row<fine.faces.size();++row){
        w.node();
        const auto& face=fine.faces[row];
        if(!original_end_face(face,incoming.end))continue;
        w.record();
        require(face.role==FaceRole::PhysicalExterior&&fine_rows.emplace(face.original_face.ordinal(),row).second,
            "ML_INTERFACE_DIRECTION","the active end must have one original one-sided face per donor",face.geometry.key());
    }
    require(fine_rows.size()==incoming.end.size(),"ML_INTERFACE_MISSING",
        "the active fine layer has no retained row for an actual native donor",fine.grid.id);
    // The active layer may already have a separate inner cut and its own
    // immediately finer source rows. Only compact newly inherited parents.
    std::vector<std::optional<std::size_t>> child_rows;
    for(auto rank=last;rank>first;--rank){
        auto& level=*drafts[rank-1].level;
        const bool keep_mapping=rank-1>first;
        const auto remap_source=[&](std::size_t row){
            w.node();
            const auto mapped=child_rows.at(row);
            require(mapped.has_value(),"ML_INTERFACE_MISSING",
                "an ordinary retained relation points at a provisional window end",level.grid.id);
            return *mapped;
        };
        std::vector<std::optional<std::size_t>> retained;
        if(keep_mapping){w.record(level.faces.size());retained.resize(level.faces.size());}
        std::size_t here=0,cut_count=0;
        for(std::size_t row=0;row<level.faces.size();++row){
            w.node();
            auto& face=level.faces[row];
            if(original_end_face(face,incoming.end)){
                ++cut_count;
                require(face.role==FaceRole::PhysicalExterior,"ML_INTERFACE_DIRECTION",
                    "the inherited provisional end must remain one sided",face.geometry.key());
                continue;
            }
            if(rank!=last&&face.source_face)face.source_face=remap_source(*face.source_face);
            if(keep_mapping)retained[row]=here;
            if(here!=row)level.faces[here]=std::move(face);
            ++here;
        }
        require(cut_count==incoming.end.size(),"ML_INTERFACE_MISSING",
            "an inherited end has no retained row for an actual native donor",level.grid.id);
        level.faces.erase(level.faces.begin()+static_cast<std::ptrdiff_t>(here),level.faces.end());
        if(rank!=last){
            for(auto& row:level.internalized_source_faces)row=remap_source(row);
            for(auto& [fragment,rows]:level.internalized_by_fragment){
                (void)fragment;
                w.node();
                for(auto& row:rows)row=remap_source(row);
            }
        }
        child_rows=std::move(retained);
    }
    return fine_rows;
}

void finalize_coarse_faces(CartesianMLHierarchyData& result,HierarchyLevelData& coarse,
    const std::map<std::size_t,std::vector<std::size_t>>& groups,unsigned axis,Work& w){
    for(const auto& [row,pieces]:groups){
        w.node();
        auto& face=coarse.faces.at(row);
        const auto& first=result.pieces.at(pieces.front());
        face.role=first.role;
        face.direction=direction(first,axis);
        face.ml_interface=true;
        if(!first.paired)continue;
        w.record(1+pieces.size());
        auto evidence=std::make_shared<std::vector<HierarchyPairedFaceEvidence>>();
        evidence->reserve(pieces.size());
        for(const auto p:pieces){
            w.node();
            const auto& tile=result.pieces[p];
            require(tile.paired&&direction(tile,axis).source==face.direction.source,
                "ML_INTERFACE_SOURCE_UNSUPPORTED","one coarse EB needs the same effective original reference",face.geometry.key());
            evidence->push_back(*tile.paired);
        }
        face.paired=std::move(evidence);
        if(face.paired->size()!=1)face.direction.shared.reset();
    }
}

void publish_contacts(CartesianMLHierarchyData& result,const CartesianMLStackPlan& plan,const std::vector<NativeWindow>& raw,
    std::size_t first,std::size_t last,WindowBoundary incoming,std::vector<CartesianMLParentDraft>& drafts,
    std::vector<Contacts>& contacts,const CutRows& top_cut,const CutRows& fine_rows,const std::vector<HierarchyFragmentId>& direct_bodies,
    const MaterialTopologyOptions& options,Work& w){
    const auto span=last-first;
    const auto intermediate_size=span>1?span:0;
    w.record(w.product(2,span+1));
    w.record(w.product(4,intermediate_size));
    std::vector<HierarchyFragmentId> bodies(span+1);
    std::vector<std::size_t> formal_rows(span+1);
    std::vector<Index> sites(intermediate_size);
    std::vector<const MLInterfacePiece*> supports(intermediate_size);
    struct LogicalContact {std::size_t row;geometry_internal::Q area{0};};
    std::vector<std::map<const MLInterfacePiece*,LogicalContact>> logical(intermediate_size);
    std::vector<std::map<std::size_t,std::size_t>> parent_by_face(intermediate_size);
    std::map<std::size_t,std::vector<std::size_t>> groups;
    std::set<std::size_t> replaced;
    RegularMLLocations locations;
    const auto direct=raw[first].boundary();
    auto& coarse=*drafts[first].level;
    auto& fine=*drafts[last].level;
    for(auto& [root,contact]:contacts.back())for(auto& piece:contact.pieces){
        w.node();
        const auto left_i=piece.sides[0].original_face.ordinal();
        const auto right_i=piece.sides[1].original_face.ordinal();
        const auto& original=incoming.end.at(right_i);
        const auto& where=contact.join.location;
        require(result.pieces.size()<options.limits.maximum_pieces,"ML_INTERFACE_BUDGET","actual common piece quota exhausted",where);
        require(piece.geometry.native_support()&&replaced.insert(right_i).second,
            "ML_INTERFACE_FINE_SUPPORT","an active fine donor must own one complete actual common face in this stack",where);
        w.record();
        const auto top_row=top_cut.at(left_i);
        formal_rows.front()=top_row;
        formal_rows.back()=fine_rows.at(right_i);
        const auto left=Address{coarse.grid.layer,direct_bodies.at(direct.end.at(left_i).body->id.ordinal())};
        auto& fine_face=fine.faces.at(formal_rows.back());
        const auto& fine_side=fine_face.sides[original.use->side];
        require(fine_side.fragment&&fine_side.layer&&ml_same_layer(*fine_side.layer,fine.grid.layer)&&
            fine_side.sigma==original.use->sigma&&!fine_face.sides[1-original.use->side].fragment,
            "ML_INTERFACE_DIRECTION","the active fine row must retain its original one-sided occurrence",where);
        const auto& body=fine.fragments.at(fine_side.fragment->ordinal());
        const auto& cell=fine.cells.at(body.cell).key;
        require(body.id==*fine_side.fragment&&body.roots.size()==1&&body.roots.front().fragment==original.body->id&&
            cell.grid==original.physical.grid&&cell.version==original.physical.version&&
            ml_same_layer(cell.layer,original.physical.layer)&&cell.index==original.physical.index,
            "ML_STACK_OWNER","the formal fine side must belong to the actual directly resolved native fragment",where);
        bodies[span]=body.id;
        if(span>1){sites.back()=cell.index;supports.back()=&piece;}
        for(auto rank=span;rank>0;--rank){
            w.node();
            bodies[rank-1]=drafts[first+rank-1].parents.at(bodies[rank].ordinal());
            if(rank>1)sites[rank-2]=parent_cell(sites[rank-1],first+rank,plan,w);
        }
        const auto right=Address{fine.grid.layer,bodies[span]};
        piece.sides[0].active=left;
        piece.sides[1].active=right;
        piece.formal_faces={formal_rows.front(),formal_rows.back()};
        auto sources=source_uses(piece,direct,incoming,w);
        std::vector<CartesianMLIntermediateSource> trace;
        std::shared_ptr<const HierarchyFaceSupport> scope;
        if(span>1){
            w.record(span+1);
            trace.reserve(span-1);
            scope=HierarchyFaceSupportAccess::share(piece.geometry);
        }
        auto direct_sides=sides(piece,left,{coarse.grid.layer,bodies.front()});
        auto& coarse_face=coarse.faces.at(top_row);
        const auto found=groups.find(top_row);
        if(found==groups.end())coarse_face.sides=direct_sides;
        else{
            const auto& first=result.pieces[found->second.front()];
            require(coarse_face.sides[0].fragment==direct_sides[0].fragment&&coarse_face.sides[1].fragment==direct_sides[1].fragment&&
                first.role==piece.role&&first.sides[0].sigma==piece.sides[0].sigma,
                "ML_INTERFACE_FRAGMENT_UNSUPPORTED","one direct opening needs a single role and actual inherited opposite",where);
        }
        if(contact.regular){
            for(auto rank=span-1;rank>0;--rank)
                supports[rank-1]=&larger_patch(contacts[rank-1].at(root),*supports[rank],sites[rank-1],locations,w);
        }
        const auto* polygon_area=piece.geometry.exact_polygon_area();
        const bool compare_area=span>1&&!contact.regular;
        require(!compare_area||polygon_area,"ML_INTERFACE_SUPPORT_UNSUPPORTED",
            "a polygonal containment chain needs an exact polygon coverage certificate",where);
        const auto area=compare_area?w.derived(*polygon_area):geometry_internal::Q(0);
        for(std::size_t rank=1;rank<span;++rank){
            w.node();
            auto& level=*drafts[first+rank].level;
            const auto here=Address{level.grid.layer,bodies[rank]};
            if(!contact.regular)supports[rank-1]=&larger_patch(contacts[rank-1].at(root),piece,sites[rank-1],locations,w);
            const auto& parent=*supports[rank-1];
            const auto needed=sides(parent,left,here);
            auto& grouped=logical[rank];
            auto existing=grouped.find(&parent);
            if(existing==grouped.end()){
                w.record(2);
                existing=grouped.emplace(&parent,LogicalContact{level.faces.size()}).first;
                Face row{parent.sides[1].original_face,*parent.geometry.native_support(),parent.role,
                    direction(parent,plan.axis),needed,true,std::nullopt};
                if(parent.paired){
                    w.record(2);
                    row.paired=std::make_shared<const std::vector<HierarchyPairedFaceEvidence>>(1,*parent.paired);
                }
                level.faces.push_back(std::move(row));
            }else{
                const auto& face=level.faces.at(existing->second.row);
                require(face.sides[0].fragment==needed[0].fragment&&face.sides[1].fragment==needed[1].fragment,
                    "ML_INTERFACE_FRAGMENT_UNSUPPORTED","one intermediate logical opening needs the same actual opposite bodies",where);
            }
            formal_rows[rank]=existing->second.row;
            if(compare_area)existing->second.area=w.add(existing->second.area,area);
            trace.push_back({here,*parent.geometry.native_support(),source_uses(parent,direct,raw[first+rank].boundary(),w),scope});
        }
        fine_face.geometry=*piece.geometry.native_support();
        fine_face.direction=direction(piece,plan.axis);
        fine_face.role=piece.role;
        fine_face.sides=sides(piece,left,right);
        fine_face.ml_interface=true;
        if(piece.paired){w.record(2);fine_face.paired=std::make_shared<const std::vector<HierarchyPairedFaceEvidence>>(1,*piece.paired);}
        if(span==1){
            add_immediate_face_source(coarse,top_row,{formal_rows.back(),*piece.geometry.native_support(),1});
        }else for(std::size_t rank=0;rank<span;++rank){
            w.node();
            const auto next=formal_rows[rank+1];
            auto& parents=parent_by_face[rank];
            const auto previous=parents.find(next);
            if(previous!=parents.end()){
                require(previous->second==formal_rows[rank],"ML_INTERFACE_COVERAGE",
                    "one immediately finer logical opening must have one containing parent opening in this stack",where);
                continue;
            }
            const auto& child=*supports[rank];
            if(rank!=0&&!contact.regular)require(ml_contains_patch(contacts[rank-1].at(root).join,*supports[rank-1],child,w),
                "ML_INTERFACE_COVERAGE","the complete immediately finer opening must lie in the corresponding parent opening",where);
            w.record();
            parents.emplace(next,formal_rows[rank]);
            // Each fine logical aperture is its own full adjacent contribution.
            // A later refinement of that aperture does not subdivide this link.
            add_immediate_face_source(*drafts[first+rank].level,formal_rows[rank],{next,*child.geometry.native_support(),1});
        }
        if(found==groups.end())w.record();
        w.record(4);
        groups[top_row].push_back(result.pieces.size());
        result.pieces.push_back(std::move(piece));
        result.endpoints.push_back(std::move(sources));
        result.intermediate.push_back(std::move(trace));
    }
    require(groups.size()==top_cut.size()&&replaced.size()==incoming.end.size(),
        "ML_INTERFACE_COVERAGE","the complete set of actual end donors must be replaced once");
    for(std::size_t rank=1;rank<span;++rank)for(const auto& [root,contact]:contacts[rank-1]){
        (void)root;
        for(const auto& parent:contact.pieces){
            w.node();
            const auto group=logical[rank].find(&parent);
            const auto* polygon_area=parent.geometry.exact_polygon_area();
            require(contact.regular||polygon_area,"ML_INTERFACE_SUPPORT_UNSUPPORTED",
                "an intermediate polygonal opening requires an exact polygon coverage certificate",contact.join.location);
            require(group!=logical[rank].end()&&(contact.regular||group->second.area==w.derived(*polygon_area)),
                "ML_INTERFACE_COVERAGE","finer contributions must exactly cover the complete intermediate logical opening",contact.join.location);
            auto& level=*drafts[first+rank].level;
            auto& face=level.faces[group->second.row];
            const auto& immediate=level.immediate_face_sources.at(group->second.row);
            if(immediate.size()==1)face.source_face=immediate.front().face_row;
        }
    }
    finalize_coarse_faces(result,coarse,groups,plan.axis,w);
}

CartesianMLHierarchy publish_levels(std::shared_ptr<CartesianMLHierarchyData> result,std::vector<CartesianMLParentDraft>& drafts,
    const MaterialTopologyLimits& limits,const AnalysisConsumption& before,Work& w){
    result->levels.reserve(drafts.size());
    for(auto& draft:drafts){
        w.node();
        index_faces(*draft.level,limits,w);
        result->levels.push_back(HierarchyTopologyAccess::level(draft.level));
    }
    result->used=difference(w.work.used,before);
    for(auto& draft:drafts)draft.level->used=result->used;
    return CartesianMLHierarchyAccess::publish(std::move(result));
}

void reverse_contacts(CartesianMLHierarchyData& data,std::size_t first,std::size_t last,Work& w){
    for(auto i=first;i<last;++i)w.node();
    std::reverse(data.pieces.begin()+first,data.pieces.begin()+last);
    std::reverse(data.endpoints.begin()+first,data.endpoints.begin()+last);
    std::reverse(data.intermediate.begin()+first,data.intermediate.begin()+last);
}

using WindowsByIdentity=std::map<std::string_view,const ImplicitTopologySnapshot*>;

CartesianMLOriginalFaceUse block_source(const MLInterfaceSide& side,const HierarchyLevel& level,
    const WindowsByIdentity& windows,Work& w){
    w.node();
    const auto source=windows.find(*side.original_face.namespace_key());
    require(source!=windows.end(),"ML_STACK_OWNER","the interface donor must belong to an active native window");
    const auto& snapshot=*source->second;
    const auto& face=*checked(snapshot.face(side.original_face));
    const auto& body=*checked(level.fragment(side.active.fragment));
    const auto& physical=level.cells().at(body.cell).key;
    require(body.roots.size()==1&&ml_same_layer(physical.layer,side.active.layer)&&
        side.donor.face().same_owner(face.geometry.finite_support()),"ML_STACK_OWNER",
        "the active body and finite donor must resolve in their original window",face.geometry.key());
    const auto& original=*checked(snapshot.fragment(body.roots.front().fragment));
    const auto& cell=checked(snapshot.cell(original.cell))->cell;
    require(cell.grid==physical.grid&&cell.version==physical.version&&cell.index==physical.index,
        "ML_STACK_OWNER","native occurrence must belong to the actual physical host cell",face.geometry.key());
    const ImplicitIncidenceRecord* occurrence=nullptr;
    for(const auto& use_id:original.incidences){
        w.node();
        const auto* use=checked(snapshot.incidence(use_id));
        if(use->face!=face.id)continue;
        require(!occurrence&&use->fragment==original.id&&use->side<2&&
            face.sides[use->side].fragment==original.id&&!face.sides[1-use->side].fragment&&
            use->sigma==side.donor_grid_sigma&&use->sigma==face.sides[use->side].sigma,
            "ML_INTERFACE_DIRECTION","the donor must have one actual oriented native occurrence",face.geometry.key());
        occurrence=use;
    }
    require(occurrence,"ML_INTERFACE_DIRECTION","the actual native occurrence is missing",face.geometry.key());
    w.record(1+physical.grid.size()+physical.version.size());
    return {snapshot,occurrence->id,side.donor,physical,side.sigma};
}

CartesianMLHierarchy publish_blocks(const CheckedDefinition& definition,const MLLayout& layout,
    const CartesianMLCoverageView& coverage,const MaterialTopologyOptions& options,const AnalysisConsumption& before,Work& w){
    MLPairSources windows;
    auto paired=publish_cartesian_ml_pair(definition,layout,coverage.refinement_ratio,options,w,nullptr,&windows);
    std::array<WindowsByIdentity,2> by_identity;
    for(std::size_t side=0;side<windows.size();++side)for(const auto& snapshot:windows[side]){
        w.node();w.record();
        require(by_identity[side].emplace(snapshot.identity_key(),&snapshot).second,
            "ML_STACK_OWNER","each active native window must keep a distinct identity");
    }
    w.record(1+2+2);
    auto result=std::make_shared<CartesianMLHierarchyData>();
    result->pieces=std::move(paired.interfaces);
    w.record(w.product(2,result->pieces.size()));
    result->endpoints.reserve(result->pieces.size());
    result->intermediate.resize(result->pieces.size());
    for(const auto& piece:result->pieces){
        w.node();
        result->endpoints.push_back({block_source(piece.sides[0],paired.coarse,by_identity[0],w),
            block_source(piece.sides[1],paired.fine,by_identity[1],w)});
    }
    result->levels={std::move(paired.coarse),std::move(paired.fine)};
    result->original.reserve(windows.size());
    for(auto& window:windows)result->original.emplace_back(std::move(window));
    result->used=difference(w.work.used,before);
    return CartesianMLHierarchyAccess::publish(std::move(result));
}

CartesianMLHierarchy build(const CheckedDefinition& definition,const std::vector<CartesianGrid3>& grids,
    const std::vector<CartesianMLCoverageView>& inventories,const MaterialTopologyOptions& options,Work& w){
    const auto before=w.work.used;
    require(!options.roi&&options.worker_count>0&&!options.version.empty()&&!options.geometry_version.empty(),
        "ML_OPTIONS","the host stack uses explicit effective inventories and named geometry and topology versions");
    require(definition.input().coordinates==Coordinates::XYZ,"ML_COORDINATES_UNSUPPORTED","the Cartesian host stack requires XYZ");
    const auto plan=validate_cartesian_ml_stack(grids,inventories,options.limits,w);
    if(plan.blocks)return publish_blocks(definition,*plan.blocks,inventories.front(),options,before,w);
    if(plan.nested_blocks)return publish_cartesian_ml_nested_blocks(definition,plan,inventories,options,before,w);
    const auto n=plan.effective.size();
    const auto leaf=n-1;
    const auto sigma=plan.fine_high?1:-1;
    const auto axis=plan.axis;
    w.record(n);w.record(n);
    std::vector<NativeWindow> native;
    native.reserve(n);
    auto result=std::make_shared<CartesianMLHierarchyData>();
    w.record(1+n+n);
    result->original.resize(n);
    for(std::size_t rank=0;rank<n;++rank){
        const auto& host=plan.effective[rank];
        if(rank==leaf){
            native.push_back(window(definition,host,axis,-sigma,options,w));
        }else if(const auto& direct=plan.bands[rank].direct){
            native.push_back(window(definition,cartesian_ml_crop(host,*direct,w),axis,sigma,options,w,rank!=0));
        }else{
            GridCellRange strip{host.first_cell,{}};
            for(unsigned a=0;a<3;++a)strip.upper[a]=strip.lower[a]+static_cast<std::int64_t>(host.edges[a].size()-1);
            if(plan.fine_high)strip.upper[axis]=strip.lower[axis]+1;
            else strip.lower[axis]=strip.upper[axis]-1;
            // A fully covered rank supplies only the short proof window.
            native.push_back(window(definition,cartesian_ml_crop(host,strip,w),axis,-sigma,options,w));
            continue;
        }
        result->original[rank]=native.back().snapshot;
    }
    std::vector<CartesianMLParentDraft> drafts(n);
    std::size_t last=leaf,bindings=0;
    bool multiple_groups=false;
    for(auto first=leaf;first>0;){
        --first;
        const auto& band=plan.bands[first];
        if(!band.direct)continue;
        // Consecutive full-cover transitions share the same outer physical
        // face. The next host with a directly resolved window is the endpoint.
        const auto& direct=native[first];
        const auto incoming=native[last].boundary(last!=leaf);
        w.record(last-first);
        std::vector<Contacts> proof;
        proof.reserve(last-first);
        for(auto rank=first+1;rank<=last;++rank){
            const auto boundary=rank==last?incoming:native[rank].boundary();
            proof.push_back(prove_contact(definition,plan,direct.boundary(),boundary,first,rank,last-first>1,
                proof.empty()?nullptr:&proof.back(),inventories[rank-1].refinement_ratio,options,bindings,w));
        }
        if(last==leaf)drafts[last].level=register_cartesian_ml_window_with_work(
            native[last].snapshot,plan.effective[last],options.limits,w);
        for(auto rank=last;rank>first;--rank){
            w.node();
            const auto child=HierarchyTopologyAccess::level(drafts[rank].level);
            const auto target=rank-1==first?cartesian_ml_crop(plan.effective[first],band.covered,w):plan.effective[rank-1];
            const MGCoarseningOptions step{inventories[rank-1].refinement_ratio,options.version,options.budget,options.limits};
            drafts[rank-1]=aggregate_cartesian_ml_window_with_work(child,target,step,w,
                rank-1==first?direct.snapshot.identity_key():std::string_view{});
        }
        const auto fine_rows=prune_provisional_cuts(drafts,first,last,incoming,w);
        const auto original=register_cartesian_ml_window_with_work(direct.snapshot,direct.host,options.limits,w);
        CutRows coarse_rows;
        const auto bodies=append_direct(*drafts[first].level,*original,plan.effective[first],w,&direct.end,&coarse_rows);
        const auto offset=result->pieces.size();
        publish_contacts(*result,plan,native,first,last,incoming,drafts,proof,coarse_rows,fine_rows,bodies,options,w);
        multiple_groups=multiple_groups||first!=0;
        if(multiple_groups)reverse_contacts(*result,offset,result->pieces.size(),w);
        last=first;
    }
    // Publication follows layer order while processing preserves the sealed
    // two-sided internal contacts needed for upper-level aggregation.
    if(multiple_groups)reverse_contacts(*result,0,result->pieces.size(),w);
    return publish_levels(std::move(result),drafts,options.limits,before,w);
}

template<class T>Result<T> bad_piece(std::size_t row){
    return {std::nullopt,{{"HIERARCHY_INTERFACE_ADDRESS","piece row is outside the active Cartesian interface","piece/"+std::to_string(row)}}};
}
} // namespace

void collect_cartesian_ml_donors(const WindowFace& original,std::vector<MLInterfaceDonor>& output,Work& w){
    donors(original,output,w);
}
ImplicitFaceDirection cartesian_ml_direction(const MLInterfacePiece& piece,unsigned axis){return direction(piece,axis);}
std::array<HierarchyFaceSideRecord,2> cartesian_ml_sides(const MLInterfacePiece& piece,const Address& left,const Address& right){
    return sides(piece,left,right);
}
std::vector<HierarchyFragmentId> append_cartesian_ml_direct(HierarchyLevelData& level,const HierarchyLevelData& direct,
    const CartesianGrid3& host,Work& w){
    return append_direct(level,direct,host,w);
}
void finalize_cartesian_ml_coarse_faces(CartesianMLHierarchyData& result,HierarchyLevelData& level,
    const CartesianMLCoarseFaceGroups& groups,unsigned axis,Work& w){
    finalize_coarse_faces(result,level,groups,axis,w);
}
CartesianMLHierarchy publish_cartesian_ml_levels(std::shared_ptr<CartesianMLHierarchyData> result,
    std::vector<CartesianMLParentDraft>& drafts,const MaterialTopologyLimits& limits,const AnalysisConsumption& before,Work& w){
    return publish_levels(std::move(result),drafts,limits,before,w);
}
} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
Result<CartesianMLHierarchy> build_ml_material_topology(const CheckedDefinition& definition,
    const std::vector<CartesianGrid3>& grids,const std::vector<CartesianMLCoverageView>& coverage,
    const MaterialTopologyOptions& options){
    detail::AnalysisWork work{options.budget,{}};
    try{
        detail::NumericExecutionScope execution;
        detail::ScopedMpfrEnvironment numeric("Cartesian ML stack","hierarchy geometry requires verifiable thread-local MPFR state");
        detail::AnalysisScope scope(work);
        detail::geometry_internal::Ledger ledger(work);
        return detail::success(detail::build(definition,grids,coverage,options,ledger.w));
    }catch(const detail::support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const detail::Failure& e){return detail::failure<CartesianMLHierarchy>(e);}
}

Result<const HierarchyLevel*> CartesianMLHierarchy::level(unsigned ml)const{
    const auto base=data_->levels.front().layer().ml;
    if(ml>=base&&ml-base<data_->levels.size())return detail::success(&data_->levels[ml-base]);
    return {std::nullopt,{{"ML_ACTIVE_LAYER","requested physical host is outside this Cartesian hierarchy",std::to_string(ml)}}};
}
Result<std::vector<ImplicitTopologySnapshot>> CartesianMLHierarchy::active_sources(unsigned ml)const{
    const auto position=level(ml);
    if(!position)return {std::nullopt,position.diagnostics};
    const auto& source=data_->original[ml-data_->levels.front().layer().ml];
    std::vector<ImplicitTopologySnapshot> result;
    if(const auto* window=std::get_if<ImplicitTopologySnapshot>(&source))result.push_back(*window);
    if(const auto* windows=std::get_if<std::vector<ImplicitTopologySnapshot>>(&source))result=*windows;
    return detail::success(std::move(result));
}
const std::vector<MLInterfacePiece>& CartesianMLHierarchy::interface_pieces()const noexcept{return data_->pieces;}
const AnalysisConsumption& CartesianMLHierarchy::consumption()const noexcept{return data_->used;}
Result<std::array<CartesianMLOriginalFaceUse,2>> CartesianMLHierarchy::interface_sources(std::size_t row)const{
    if(row>=data_->pieces.size())return detail::bad_piece<std::array<CartesianMLOriginalFaceUse,2>>(row);
    return detail::success(data_->endpoints[row]);
}
Result<std::vector<CartesianMLIntermediateSource>> CartesianMLHierarchy::intermediate_sources(std::size_t row)const{
    if(row>=data_->pieces.size())return detail::bad_piece<std::vector<CartesianMLIntermediateSource>>(row);
    return detail::success(data_->intermediate[row]);
}
Result<HierarchyFragmentAddress> CartesianMLHierarchy::opposite(std::size_t row,const HierarchyFragmentAddress& from)const{
    if(row>=data_->pieces.size())return detail::bad_piece<HierarchyFragmentAddress>(row);
    const auto& sides=data_->pieces[row].sides;
    for(std::size_t s=0;s<sides.size();++s)if(detail::ml_same_layer(from.layer,sides[s].active.layer)&&
        from.fragment==sides[s].active.fragment)return detail::success(sides[1-s].active);
    return {std::nullopt,{{"ML_INTERFACE_SIDE","fragment is not an actual side of this Cartesian interface","piece/"+std::to_string(row)}}};
}
} // namespace algoplasma::geometry::implicit

// 2026-12-05 19:10 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-05 19:13 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 19:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 20:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 15:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:04 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:32 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 17:17 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 17:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-11 17:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:21 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 12:57 +0800 | Kunpeng Zhong | edit (Codex-assisted)
