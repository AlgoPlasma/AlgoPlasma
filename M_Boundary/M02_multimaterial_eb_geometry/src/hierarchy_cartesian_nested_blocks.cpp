// SPDX-License-Identifier: GPL-3.0-only
#include "hierarchy_cartesian_stack_detail.hpp"
#include "hierarchy_ml_regular_detail.hpp"
#include <algorithm>
#include <tuple>

namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Work;
using Index=HierarchyIndex;
using Face=::algoplasma::geometry::implicit::HierarchyFaceRecord;
using Address=HierarchyFragmentAddress;

void require(bool condition,const char* code,const char* message,const std::string& where){
    if(!condition)fail(code,message,where);
}
template<class T>T checked(Result<T> result){
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}

struct BlockSite {
    Index cell;
    int axis,sigma;
    bool operator<(const BlockSite& other)const{
        charge_comparison();
        return std::tie(cell,axis,sigma)<std::tie(other.cell,other.axis,other.sigma);
    }
};

template<class T> struct BlockLess {
    bool operator()(const T& a,const T& b)const {
        charge_comparison();
        return a<b;
    }
};

struct BlockWindow {
    ImplicitTopologySnapshot snapshot;
    std::map<BlockSite,WindowEnd> ends;
};

BlockWindow block_window(const CheckedDefinition& definition,CartesianGrid3 host,const MaterialTopologyOptions& options,
    Work& w,const std::vector<Index>* effective=nullptr){
    const auto layer=host.layer;
    host.layer={};
    BlockWindow result{build_cartesian_ml_block(definition,std::move(host),options,w.work,effective),{}};
    for(const auto& use:result.snapshot.incidences()){
        w.node();
        const auto* face=checked(result.snapshot.face(use.face));
        if(face->role!=FaceRole::PhysicalExterior)continue;
        const auto* key=face->geometry.grid_face();
        const auto* body=checked(result.snapshot.fragment(use.fragment));
        const auto& cell=body->volume.scope().cell;
        require(key&&key->axis>=0&&key->axis<3&&use.side<2&&face->sides[use.side].fragment==use.fragment&&
            !face->sides[1-use.side].fragment&&(use.sigma==1||use.sigma==-1)&&
            use.sigma==face->sides[use.side].sigma&&key->fixed_index==cell.index[key->axis]+(use.sigma>0),
            "ML_INTERFACE_DIRECTION","block donor must retain its actual one-sided grid occurrence",face->geometry.key());
        auto site=result.ends.find({cell.index,key->axis,use.sigma});
        if(site==result.ends.end()){
            w.record();
            site=result.ends.try_emplace({cell.index,key->axis,use.sigma}).first;
        }
        w.record(1+cell.grid.size()+cell.version.size());
        require(site->second.emplace(face->id.ordinal(),WindowFace{face,&use,body,
            {cell.grid,cell.version,layer,cell.index}}).second,"ML_INTERFACE_DIRECTION",
            "block donor has more than one native occurrence",face->geometry.key());
    }
    return result;
}

struct BlockDonor {
    const BlockWindow* window;
    const WindowFace* original;
};
using BlockDonorKey=std::pair<std::string_view,std::size_t>;

BlockDonorKey block_donor_key(const ImplicitFaceId& id){return {*id.namespace_key(),id.ordinal()};}

CartesianMLOriginalFaceUse block_use(const BlockDonor& donor,const MLInterfaceSide& side,Work& w){
    const auto& original=*donor.original;
    require(original.face->id==side.original_face&&original.use->sigma==side.donor_grid_sigma&&
        side.donor.face().same_owner(original.face->geometry.finite_support()),"ML_STACK_OWNER",
        "block contact must retain the actual original finite occurrence",original.face->geometry.key());
    w.record(1+original.physical.grid.size()+original.physical.version.size());
    return {donor.window->snapshot,original.use->id,side.donor,original.physical,side.sigma};
}

struct BlockProof {
    MLInterfaceJoin join;
    std::vector<MLInterfacePiece> pieces;
    std::map<Index,std::vector<std::size_t>,BlockLess<Index>> tiles;
    std::map<BlockDonorKey,BlockDonor,BlockLess<BlockDonorKey>> donors;
    bool regular=false;

    const BlockDonor& original(const MLInterfaceSide& side)const {
        const auto it=donors.find(block_donor_key(side.original_face));
        require(it!=donors.end(),"ML_INTERFACE_MISSING","block proof lacks the actual original face occurrence",join.location);
        return it->second;
    }
};

class NestedBlockPublisher {
public:
    NestedBlockPublisher(const CheckedDefinition& definition,const CartesianMLStackPlan& plan,
        const std::vector<CartesianMLCoverageView>& inventory,const MaterialTopologyOptions& options,Work& w)
        :definition_(definition),plan_(plan),inventory_(inventory),options_(options),w_(w){
        w_.record(w_.product(2,plan.effective.size()));
        drafts_.resize(plan.effective.size());
        ranks_.resize(plan.effective.size());
    }

    CartesianMLHierarchy run(const AnalysisConsumption& before){
        w_.record(1+drafts_.size());
        result_=std::make_shared<CartesianMLHierarchyData>();
        result_->original.resize(drafts_.size());
        for(std::size_t rank=0;rank<drafts_.size();++rank)build_active(rank);
        for(std::size_t rank=drafts_.size()-1;rank>0;--rank){
            aggregate(rank-1);
            stitch(rank-1);
        }
        compact_faces();
        return publish_cartesian_ml_levels(std::move(result_),drafts_,options_.limits,before,w_);
    }

private:
    struct Rank {
        std::optional<BlockWindow> active;
        std::map<Index,BlockWindow,BlockLess<Index>> proofs;
        std::vector<HierarchyFragmentId> active_bodies;
        std::size_t active_face_start=0;
        std::map<std::size_t,std::size_t> inherited_ends;
        std::set<std::size_t> retired;
        std::set<std::size_t> sealed;
    };
    const CheckedDefinition& definition_;
    const CartesianMLStackPlan& plan_;
    const std::vector<CartesianMLCoverageView>& inventory_;
    const MaterialTopologyOptions& options_;
    Work& w_;
    std::vector<CartesianMLParentDraft> drafts_;
    std::vector<Rank> ranks_;
    std::shared_ptr<CartesianMLHierarchyData> result_;
    std::size_t bindings_=0;

    const MLGrid& grid(std::size_t rank)const {
        return rank==0?plan_.adjacent[0].coarse:plan_.adjacent[rank-1].fine;
    }
    bool covered(std::size_t rank,const Index& cell)const {
        return rank<plan_.adjacent.size()&&plan_.adjacent[rank].covered.count(cell);
    }
    GridCellRange one_cell(const Index& index)const {
        GridCellRange tile{index,index};
        for(auto& end:tile.upper)++end;
        return tile;
    }
    MLInterfaceRectangle rectangle(std::size_t rank,const BlockSite& site)const {
        MLInterfaceRectangle result;
        for(int a=0,t=0;a<3;++a)if(a!=site.axis){
            w_.node();
            result[0][t]=grid(rank).edge(a,site.cell[a]);
            result[1][t++]=grid(rank).edge(a,site.cell[a]+1);
        }
        return result;
    }
    std::string location(std::size_t rank,const BlockSite& site)const {
        return hierarchy_cell_location(plan_.effective[rank],site.cell)+"/face/"+
            std::to_string(site.axis)+"/"+std::to_string(site.sigma);
    }
    void build_active(std::size_t rank){
        const auto& host=plan_.effective[rank];
        auto& active=ranks_[rank].active;
        if(rank==plan_.adjacent.size()){
            active=block_window(definition_,host,options_,w_);
            drafts_[rank].level=register_cartesian_ml_window_with_work(active->snapshot,host,options_.limits,w_);
        }else{
            const auto& cells=plan_.adjacent[rank].direct;
            if(cells.empty())return;
            w_.record(cells.size());
            std::vector<Index> effective(cells.begin(),cells.end());
            active=block_window(definition_,host,options_,w_,&effective);
        }
        result_->original[rank]=active->snapshot;
    }
    void aggregate(std::size_t rank){
        auto& here=ranks_[rank];
        const auto& host=plan_.effective[rank];
        const auto target=cartesian_ml_crop(host,plan_.bands[rank].covered,w_);
        const auto child=HierarchyTopologyAccess::level(drafts_[rank+1].level);
        const MGCoarseningOptions step{inventory_[rank].refinement_ratio,options_.version,options_.budget,options_.limits};
        drafts_[rank]=aggregate_cartesian_ml_window_with_work(child,target,step,w_,
            here.active?here.active->snapshot.identity_key():std::string_view{},&ranks_[rank+1].retired);
        auto& level=*drafts_[rank].level;
        for(std::size_t row=0;row<level.faces.size();++row){
            w_.node();
            const auto& face=level.faces[row];
            if(face.role!=FaceRole::PhysicalExterior)continue;
            w_.record();
            require(face.source_face&&here.inherited_ends.emplace(*face.source_face,row).second,"ML_INTERFACE_MISSING",
                "an inherited exterior must retain one actual child face",face.geometry.key());
        }
        if(!here.active)return;
        const auto& active=here.active->snapshot;
        here.active_face_start=level.faces.size();
        const auto direct=register_cartesian_ml_window_with_work(active,host,options_.limits,w_,true);
        here.active_bodies=append_cartesian_ml_direct(level,*direct,host,w_);
    }
    const BlockWindow& window_for(std::size_t rank,const BlockSite& site){
        auto& state=ranks_[rank];
        if(!covered(rank,site.cell)){
            require(state.active.has_value(),"ML_INTERFACE_MISSING","actual active tile has no original window",location(rank,site));
            return *state.active;
        }
        auto found=state.proofs.find(site.cell);
        if(found==state.proofs.end()){
            w_.record();
            auto host=cartesian_ml_crop(plan_.effective[rank],one_cell(site.cell),w_);
            found=state.proofs.emplace(site.cell,block_window(definition_,std::move(host),options_,w_)).first;
        }
        return found->second;
    }
    void prove_tile(BlockProof& proof,std::size_t rank,const Index& cell,const std::vector<std::size_t>& rows){
        std::vector<MLTileInput> tiles;
        w_.record(rows.size());
        tiles.reserve(rows.size());
        for(const auto row:rows){
            w_.node();
            auto& piece=proof.pieces[row];
            const auto& left=proof.original(piece.sides[0]);
            const auto& right=proof.original(piece.sides[1]);
            tiles.push_back({&piece,{left.original->body->volume,right.original->body->volume}});
        }
        const auto native=grid(rank).native_block(one_cell(cell));
        prove_ml_tile(definition_,proof.join,tiles,native,options_,bindings_,w_);
    }
    void collect(BlockProof& proof,std::size_t rank,const BlockSite& site,bool coarse){
        const auto& window=window_for(rank,site);
        const auto found=window.ends.find(site);
        require(found!=window.ends.end(),"ML_INTERFACE_MISSING","contact has no actual native donor on this tile",location(rank,site));
        for(const auto& [row,original]:found->second){
            (void)row;
            w_.node();w_.record();
            collect_cartesian_ml_donors(original,coarse?proof.join.coarse:proof.join.fine,w_);
            require(proof.donors.emplace(block_donor_key(original.face->id),BlockDonor{&window,&original}).second,
                "ML_INTERFACE_OVERLAP","block proof repeats the same physical face donor",proof.join.location);
        }
    }
    BlockProof prove(std::size_t root,const BlockSite& direct,std::size_t parent,const BlockSite& refined){
        const auto& layout=plan_.adjacent[parent];
        const auto found=layout.covered.find(refined.cell);
        auto where=location(parent,refined);
        require(found!=layout.covered.end(),"ML_PARENT_SCOPE","contact needs a fully covered actual parent cell",where);
        w_.record(3+where.size());
        BlockProof proof{{direct.axis,grid(root).edge(direct.axis,direct.cell[direct.axis]+(direct.sigma>0)),
            rectangle(root,direct),std::move(where),{},{}},{},{},{}};
        collect(proof,root,direct,true);
        GridCellRange tile{found->second,found->second};
        for(int a=0;a<3;++a)tile.upper[a]+=static_cast<std::int64_t>(inventory_[parent].refinement_ratio[a]);
        if(refined.sigma<0)tile.upper[refined.axis]=tile.lower[refined.axis]+1;
        else tile.lower[refined.axis]=tile.upper[refined.axis]-1;
        visit_ml_cells(tile,[&](const Index& child){
            const auto owner=layout.fine_parent.find(child);
            require(owner!=layout.fine_parent.end()&&owner->second==refined.cell,"ML_CHILD_MISSING",
                "only a true effective child may tile this parent contact",hierarchy_cell_location(plan_.effective[parent+1],child));
            collect(proof,parent+1,{child,refined.axis,refined.sigma},false);
        });
        const auto patch=rectangle(parent,refined);
        const auto* restriction=root==parent?nullptr:&patch;
        proof.regular=has_regular_ml_donors(proof.join);
        const auto remaining=options_.limits.maximum_pieces-result_->pieces.size();
        if(proof.regular)proof.pieces=join_regular_ml_interface(definition_,proof.join,layout.fine,remaining,w_,restriction);
        else proof.pieces=join_ml_interface(proof.join,w_,true,restriction);
        require(proof.pieces.size()<=remaining,"ML_INTERFACE_BUDGET","block contact exceeds its common piece quota",proof.join.location);
        for(std::size_t row=0;row<proof.pieces.size();++row){
            w_.node();w_.record(2);
            const auto& donor=proof.original(proof.pieces[row].sides[1]);
            proof.tiles[donor.original->physical.index].push_back(row);
        }
        if(!proof.regular)for(const auto& [cell,rows]:proof.tiles)prove_tile(proof,parent+1,cell,rows);
        return proof;
    }

    struct CoarseContribution {
        std::size_t piece;
        HierarchyFragmentId opposite;
        std::size_t next_row;
        GeometricFaceRef next_geometry;
    };
    using CoarseGroups=std::map<std::size_t,std::vector<CoarseContribution>,BlockLess<std::size_t>>;
    struct Intermediate {
        std::size_t rank;
        const MLInterfacePiece* piece;
        const BlockProof* proof;
        Intermediate* coarser;
        std::optional<std::size_t> formal;
        geometry_internal::Q supplied{0};
    };

    std::size_t replace_finest(MLInterfacePiece& piece,const Address& left,const Address& right,
        std::size_t root,std::size_t leaf,std::size_t original_row,const BlockProof& proof){
        auto& rank=ranks_[leaf];
        auto& faces=drafts_[leaf].level->faces;
        const auto first=rank.sealed.insert(original_row).second;
        const auto& original=faces.at(original_row);
        require(original.original_face==piece.sides[1].original_face&&
            (first?original.role==FaceRole::PhysicalExterior:!proof.regular),"ML_INTERFACE_FINE_SUPPORT",
            "a certified opening must start with its actual finest donor",proof.join.location);
        w_.record(2);
        Face face{original.original_face,*piece.geometry.native_support(),piece.role,cartesian_ml_direction(piece,proof.join.axis),
            cartesian_ml_sides(piece,left,right),true,std::nullopt};
        if(piece.paired){
            w_.record(2);
            face.paired=std::make_shared<const std::vector<HierarchyPairedFaceEvidence>>(1,*piece.paired);
        }
        if(!first){
            const auto row=faces.size();
            faces.push_back(std::move(face));
            return row;
        }
        faces[original_row]=std::move(face);
        auto row=original_row;
        for(auto here=leaf;here>root;--here){
            w_.node();w_.record();
            auto& parent=ranks_[here-1];
            const auto inherited=parent.inherited_ends.find(row);
            require(inherited!=parent.inherited_ends.end()&&parent.retired.insert(inherited->second).second,
                "ML_INTERFACE_MISSING","certified active opening lacks its provisional ancestor row",proof.join.location);
            row=inherited->second;
        }
        return original_row;
    }

    std::size_t intermediate_row(Intermediate& middle,const Address& left,const Address& inherited,unsigned axis,Work& w){
        auto& level=*drafts_[middle.rank].level;
        const auto& piece=*middle.piece;
        const auto needed=cartesian_ml_sides(piece,left,inherited);
        if(middle.formal){
            const auto& face=level.faces.at(*middle.formal);
            require(face.sides[0].fragment==needed[0].fragment&&face.sides[1].fragment==needed[1].fragment,
                "ML_INTERFACE_FRAGMENT_UNSUPPORTED","one intermediate opening needs the same formal bodies",middle.proof->join.location);
            return *middle.formal;
        }
        w.record();
        middle.formal=level.faces.size();
        Face face{piece.sides[1].original_face,*piece.geometry.native_support(),piece.role,cartesian_ml_direction(piece,axis),needed,true,std::nullopt};
        if(piece.paired){
            w.record(2);
            face.paired=std::make_shared<const std::vector<HierarchyPairedFaceEvidence>>(1,*piece.paired);
        }
        level.faces.push_back(std::move(face));
        return *middle.formal;
    }

    HierarchyFragmentId active_body(std::size_t rank,const WindowFace& original)const {
        const auto& level=*drafts_[rank].level;
        const auto& roots=ranks_[rank].active_bodies;
        const auto local=original.body->id.ordinal();
        const auto& body=level.fragments.at(roots.empty()?local:roots.at(local).ordinal());
        require(body.roots.size()==1&&body.roots.front().fragment==original.body->id&&
            level.cells.at(body.cell).key==original.physical,"ML_STACK_OWNER",
            "active block body must own its actual native fragment",original.face->geometry.key());
        return body.id;
    }

    void publish(std::size_t root,std::size_t leaf,const BlockProof& proof,MLInterfacePiece& piece,
        CoarseGroups& groups,Intermediate* middle=nullptr){
        const auto& where=proof.join.location;
        const auto* native=piece.geometry.native_support();
        require(native&&result_->pieces.size()<options_.limits.maximum_pieces,"ML_INTERFACE_BUDGET",
            "block common opening requires native support and an available piece quota",where);
        auto& coarse=*drafts_[root].level;
        auto& fine=*drafts_[leaf].level;
        const auto& left_donor=proof.original(piece.sides[0]);
        const auto& right_donor=proof.original(piece.sides[1]);
        const auto top_row=ranks_[root].active_face_start+left_donor.original->face->id.ordinal();
        const auto original_row=ranks_[leaf].active_face_start+right_donor.original->face->id.ordinal();
        const Address left{coarse.grid.layer,active_body(root,*left_donor.original)};
        const Address right{fine.grid.layer,active_body(leaf,*right_donor.original)};
        w_.record(leaf-root);
        std::vector<HierarchyFragmentId> inherited_bodies(leaf-root);
        auto child=right.fragment;
        for(auto rank=leaf;rank>root;--rank){
            w_.node();
            child=drafts_[rank-1].parents.at(child.ordinal());
            inherited_bodies[rank-1-root]=child;
        }
        piece.sides[0].active=left;
        piece.sides[1].active=right;
        const auto fine_row=replace_finest(piece,left,right,root,leaf,original_row,proof);
        piece.formal_faces[1]=fine_row;
        std::vector<CartesianMLIntermediateSource> trace;
        auto child_row=fine_row;
        auto child_geometry=*native;
        if(middle){
            w_.record(leaf-root);
            trace.reserve(leaf-root-1);
            auto scope=HierarchyFaceSupportAccess::share(piece.geometry);
            bool child_is_new=true;
            for(auto* step=middle;step;step=step->coarser){
                w_.node();
                auto& level=*drafts_[step->rank].level;
                const Address inherited{level.grid.layer,inherited_bodies.at(step->rank-root)};
                const auto new_row=!step->formal;
                const auto row=intermediate_row(*step,left,inherited,proof.join.axis,w_);
                if(child_is_new)add_immediate_face_source(level,row,{child_row,child_geometry,1});
                const auto& intermediate=*step->piece;
                child_row=row;
                child_geometry=*intermediate.geometry.native_support();
                child_is_new=new_row;
                trace.push_back({inherited,child_geometry,
                    {block_use(step->proof->original(intermediate.sides[0]),intermediate.sides[0],w_),
                     block_use(step->proof->original(intermediate.sides[1]),intermediate.sides[1],w_)},scope});
            }
            std::reverse(trace.begin(),trace.end());
        }
        auto group=groups.find(top_row);
        if(group==groups.end()){
            w_.record();
            group=groups.try_emplace(top_row).first;
        }
        w_.record(7);
        group->second.push_back({result_->pieces.size(),inherited_bodies.front(),child_row,std::move(child_geometry)});
        result_->endpoints.push_back({block_use(left_donor,piece.sides[0],w_),block_use(right_donor,piece.sides[1],w_)});
        result_->intermediate.push_back(std::move(trace));
        result_->pieces.push_back(std::move(piece));
    }

    void descend(std::size_t root,const BlockSite& direct,std::size_t rank,const BlockSite& parent_site,
        BlockProof& parent,const std::vector<std::size_t>& rows,CoarseGroups& groups,
        const std::vector<Intermediate*>* ancestors=nullptr){
        auto child=prove(root,direct,rank,parent_site);
        w_.record(rows.size()+child.pieces.size());
        std::vector<Intermediate> connections;
        connections.reserve(rows.size());
        for(const auto row:rows){
            w_.node();
            connections.push_back({rank,&parent.pieces[row],&parent,ancestors?ancestors->at(row):nullptr,std::nullopt});
        }
        std::vector<Intermediate*> fine_to_parent(child.pieces.size());
        RegularMLLocations locations;
        for(std::size_t row=0;row<child.pieces.size();++row){
            auto& piece=child.pieces[row];
            Intermediate* selected=nullptr;
            for(auto& connection:connections){
                w_.node();
                const auto& face=*connection.piece;
                if(face.role!=piece.role||face.sides[0].original_face!=piece.sides[0].original_face||
                    !face.sides[0].donor.same_object(piece.sides[0].donor))continue;
                const auto contains=parent.regular?regular_ml_contains_patch(parent.join,face,piece,locations,w_):
                    ml_contains_patch(parent.join,face,piece,w_);
                if(!contains)continue;
                require(!selected,"ML_INTERFACE_OVERLAP","active opening lies in several intermediate donor faces",child.join.location);
                selected=&connection;
            }
            require(selected&&selected->piece->sides[0].sigma==piece.sides[0].sigma&&
                selected->piece->sides[1].sigma==piece.sides[1].sigma,"ML_INTERFACE_COVERAGE",
                "active opening requires a certified oriented intermediate donor",child.join.location);
            if(!parent.regular){
                const auto* area=piece.geometry.exact_polygon_area();
                require(area,"ML_INTERFACE_COVERAGE","a polygonal descendant needs its exact finite area",child.join.location);
                selected->supplied=w_.add(selected->supplied,w_.derived(*area));
            }
            fine_to_parent[row]=selected;
        }
        for(const auto& [cell,child_rows]:child.tiles){
            w_.node();
            if(covered(rank+1,cell))descend(root,direct,rank+1,{cell,parent_site.axis,parent_site.sigma},
                child,child_rows,groups,&fine_to_parent);
            else for(const auto row:child_rows)publish(root,rank+1,child,child.pieces[row],groups,fine_to_parent[row]);
        }
        for(const auto& connection:connections){
            w_.node();
            const auto* area=connection.piece->geometry.exact_polygon_area();
            require(connection.formal&&(parent.regular||(area&&connection.supplied==w_.derived(*area))),"ML_INTERFACE_COVERAGE",
                "active openings must cover the complete intermediate donor",parent.join.location);
            auto& level=*drafts_[rank].level;
            const auto& immediate=level.immediate_face_sources.at(*connection.formal);
            if(immediate.size()==1)level.faces[*connection.formal].source_face=immediate.front().face_row;
        }
    }

    void finish_coarse(std::size_t rank,const BlockProof& proof,const CoarseGroups& groups){
        auto& coarse=*drafts_[rank].level;
        const auto& child=*drafts_[rank+1].level;
        CartesianMLCoarseFaceGroups logical;
        std::map<std::size_t,std::size_t,BlockLess<std::size_t>> immediate_owner;
        using GroupKey=std::tuple<std::size_t,FaceRole,int,std::string>;
        for(const auto& [original_row,contributions]:groups){
            w_.node();
            const auto original=coarse.faces.at(original_row);
            std::map<GroupKey,std::vector<std::size_t>,BlockLess<GroupKey>> partitions;
            for(std::size_t i=0;i<contributions.size();++i){
                w_.node();
                const auto& contribution=contributions[i];
                const auto& piece=result_->pieces[contribution.piece];
                auto source=piece.paired?piece.paired->direction.bindings().front().original_source.value:std::string{};
                w_.record(2+source.size());
                partitions[{contribution.opposite.ordinal(),piece.role,piece.sides[0].sigma,std::move(source)}].push_back(i);
            }
            const auto split=partitions.size()>1;
            require(!split||!proof.regular,"ML_INTERFACE_FRAGMENT_UNSUPPORTED",
                "one regular original opening needs one role and formal opposing body",proof.join.location);
            bool first_row=true;
            for(const auto& [key,indices]:partitions){
                (void)key;
                w_.record(indices.size());
                std::vector<bool> seen(indices.size());
                for(std::size_t start=0;start<indices.size();++start){
                    w_.node();
                    if(seen[start])continue;
                    w_.record();
                    std::vector<std::size_t> connected{start};
                    seen[start]=true;
                    // The certified polygon pieces can join only along a
                    // nonzero edge with the same owners, role and reference.
                    if(split)for(std::size_t head=0;head<connected.size();++head){
                        const auto& current=result_->pieces[contributions[indices[connected[head]]].piece];
                        for(std::size_t next=start+1;next<indices.size();++next){
                            w_.node();
                            const auto& candidate=result_->pieces[contributions[indices[next]].piece];
                            if(seen[next]||!ml_shares_edge(current,candidate,proof.join,w_))continue;
                            w_.record();
                            seen[next]=true;
                            connected.push_back(next);
                        }
                    }
                    std::vector<const MLInterfacePiece*> patches;
                    if(split){
                        w_.record(connected.size());
                        patches.reserve(connected.size());
                        for(const auto i:connected){
                            w_.node();
                            patches.push_back(&result_->pieces[contributions[indices[i]].piece]);
                        }
                    }
                    const auto& initial=contributions[indices[start]];
                    const auto& piece=result_->pieces[initial.piece];
                    const auto opposite=Address{coarse.grid.layer,initial.opposite};
                    auto face=original;
                    face.sides=cartesian_ml_sides(piece,piece.sides[0].active,opposite);
                    if(split)face.geometry=ml_coarse_support(proof.join,patches,options_.limits.maximum_identity_characters,w_);
                    const auto row=first_row?original_row:coarse.faces.size();
                    if(first_row)coarse.faces[row]=std::move(face);
                    else{
                        w_.record();
                        coarse.faces.push_back(std::move(face));
                    }
                    first_row=false;
                    w_.record();
                    auto& supported=logical[row];
                    const auto link=[&](const CoarseContribution& contribution){
                        w_.node();w_.record();
                        auto& active=result_->pieces[contribution.piece];
                        active.formal_faces[0]=row;
                        supported.push_back(contribution.piece);
                        const auto owner=immediate_owner.find(contribution.next_row);
                        if(owner!=immediate_owner.end()){
                            require(owner->second==row,"ML_INTERFACE_COVERAGE",
                                "an immediate opening needs one actual containing coarse face",proof.join.location);
                            return;
                        }
                        w_.record();
                        immediate_owner.emplace(contribution.next_row,row);
                        const auto sign=immediate_face_sign(coarse.faces[row],child.faces.at(contribution.next_row),
                            active.sides[0].active.fragment);
                        add_immediate_face_source(coarse,row,{contribution.next_row,contribution.next_geometry,sign});
                    };
                    if(split)for(const auto i:connected)link(contributions[indices[i]]);
                    else{
                        for(const auto i:indices)link(contributions[i]);
                        break;
                    }
                }
            }
        }
        finalize_cartesian_ml_coarse_faces(*result_,coarse,logical,proof.join.axis,w_);
    }

    void stitch(std::size_t rank){
        auto& state=ranks_[rank];
        if(!state.active)return;
        const auto& layout=plan_.adjacent[rank];
        for(const auto& [site,original]:state.active->ends){
            w_.node();
            auto next=site.cell;
            if((site.sigma<0&&next[site.axis]==layout.coarse.range.lower[site.axis])||
                (site.sigma>0&&next[site.axis]+1==layout.coarse.range.upper[site.axis]))continue;
            next[site.axis]+=site.sigma;
            require(covered(rank,next),"ML_DIRECT_GAP","interior active block side lacks its actual covered neighbour",location(rank,site));
            const BlockSite refined{next,site.axis,-site.sigma};
            auto proof=prove(rank,site,rank,refined);
            CoarseGroups groups;
            for(const auto& [cell,rows]:proof.tiles){
                w_.node();
                if(covered(rank+1,cell))descend(rank,site,rank+1,{cell,site.axis,refined.sigma},proof,rows,groups);
                else for(const auto row:rows)publish(rank,rank+1,proof,proof.pieces[row],groups);
            }
            require(groups.size()==original.size(),"ML_INTERFACE_COVERAGE",
                "every actual coarse block donor needs its own finite contribution",proof.join.location);
            finish_coarse(rank,proof,groups);
        }
    }

    void compact_faces(){
        w_.record(drafts_.size());
        std::vector<std::vector<std::optional<std::size_t>>> remap(drafts_.size());
        const auto mapped=[&](std::size_t rank,std::size_t row){
            w_.node();
            require(rank<remap.size()&&row<remap[rank].size()&&remap[rank][row],"ML_INTERFACE_MISSING",
                "a formal source still points at a provisional exterior",plan_.effective[rank].id);
            return *remap[rank][row];
        };
        for(auto rank=drafts_.size();rank>0;){
            --rank;
            auto& level=*drafts_[rank].level;
            w_.record(level.faces.size());
            remap[rank].resize(level.faces.size());
            std::size_t next=0;
            for(std::size_t row=0;row<level.faces.size();++row){
                w_.node();
                if(ranks_[rank].retired.count(row))continue;
                auto& face=level.faces[row];
                if(face.source_face)face.source_face=mapped(rank+1,*face.source_face);
                remap[rank][row]=next;
                if(next!=row)level.faces[next]=std::move(face);
                ++next;
            }
            level.faces.erase(level.faces.begin()+static_cast<std::ptrdiff_t>(next),level.faces.end());
            if(rank+1==drafts_.size())continue;
            std::map<std::size_t,std::vector<HierarchyImmediateFaceSource>> sources;
            for(auto& [row,immediate]:level.immediate_face_sources){
                for(auto& entry:immediate)entry.face_row=mapped(rank+1,entry.face_row);
                w_.record();
                sources.emplace(mapped(rank,row),std::move(immediate));
            }
            level.immediate_face_sources=std::move(sources);
            for(auto& row:level.internalized_source_faces)row=mapped(rank+1,row);
            for(auto& [body,rows]:level.internalized_by_fragment){
                (void)body;
                w_.node();
                for(auto& row:rows)row=mapped(rank+1,row);
            }
        }
        const auto base=plan_.effective.front().layer.ml;
        for(auto& piece:result_->pieces)for(unsigned side=0;side<2;++side){
            const auto row=piece.formal_faces[side];
            require(row.has_value(),"ML_INTERFACE_MISSING","block opening has no formal endpoint row",plan_.effective.front().id);
            piece.formal_faces[side]=mapped(piece.sides[side].active.layer.ml-base,*row);
        }
    }
};

} // namespace

CartesianMLHierarchy publish_cartesian_ml_nested_blocks(const CheckedDefinition& definition,const CartesianMLStackPlan& plan,
    const std::vector<CartesianMLCoverageView>& inventory,const MaterialTopologyOptions& options,const AnalysisConsumption& before,Work& w){
    return NestedBlockPublisher(definition,plan,inventory,options,w).run(before);
}

} // namespace algoplasma::geometry::implicit::detail

// 2026-12-13 12:21 +08:00 | Kunpeng Zhong | create (Codex-assisted)
