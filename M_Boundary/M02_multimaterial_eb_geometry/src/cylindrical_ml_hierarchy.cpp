// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_preparation_detail.hpp"
#include "cylindrical_grid_detail.hpp"
#include "cylindrical_ml_detail.hpp"
#include "cylindrical_public_detail.hpp"
#include "cylindrical_skeleton_detail.hpp"
#include "finite_direction_query_detail.hpp"
#include "hierarchy_ml_detail.hpp"
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <algorithm>
#include <map>
#include <type_traits>

namespace algoplasma::geometry::implicit::detail {
namespace {
using Face=::algoplasma::geometry::implicit::HierarchyFaceRecord;
using Address=HierarchyFragmentAddress;
using FaceKey=std::pair<std::string_view,std::size_t>;
using WitnessRow=std::pair<std::size_t,std::size_t>; // Connection namespace and native witness row.
using PublishedWitnessRows=std::map<WitnessRow,std::size_t>;
constexpr const char* place="cylindrical ML hierarchy";

template<class T>T checked(Result<T> result){
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}
void require(bool valid,const char* code,const char* message,const std::string& where=place){
    if(!valid)fail(code,message,where);
}
bool same_layer(LayerKey a,LayerKey b){return a.ml==b.ml&&a.mg==b.mg;}
FaceKey key(const ImplicitFaceId& id){return {*id.namespace_key(),id.ordinal()};}
Address address(const HierarchyLevelData& layer,HierarchyFragmentId id){return {layer.physical_layer(),std::move(id)};}

struct ReplacedFaceRows {
    std::vector<std::optional<std::size_t>> retained;
    PublishedWitnessRows patches;
};
void publish_witness_row(PublishedWitnessRows& rows,WitnessRow key,std::size_t row){
    charge_record();
    rows.emplace(key,row);
}

class OuterFaces {
public:
    void add(const ImplicitFaceRecord& witness,const ImplicitFaceId& donor,std::size_t slot,
        const Address& local,const Address& opposite,std::size_t scope=0){
        require(slot<2&&witness.sides[slot].fragment&&witness.sides[1-slot].fragment,
            "CYLINDRICAL_ML_SIDE","the published face needs both actual certified sides",witness.geometry.key());
        insert({scope,witness.id.ordinal()},witness,donor,witness.role,slot,local,opposite,
            witness.sides[slot].sigma,witness.sides[1-slot].sigma);
    }
    void add_grid(const ImplicitFaceRecord& raw,std::size_t slot,const Address& local,const Address& opposite,std::size_t scope,
        bool ml_interface=true){
        require(slot<2&&raw.role==FaceRole::PhysicalExterior&&raw.sides[slot].fragment&&!raw.sides[1-slot].fragment&&
            raw.direction.kind==ImplicitDirectionKind::GridAxis,"CYLINDRICAL_ML_SIDE",
            "a one-sided pure donor must carry its actual grid direction",raw.geometry.key());
        insert({scope,raw.id.ordinal()},raw,raw.id,FaceRole::OrdinaryChannel,slot,local,opposite,
            raw.sides[slot].sigma,-raw.sides[slot].sigma,ml_interface);
    }
    template<class Append>
    bool append_replacements(const ImplicitFaceRecord& raw,Append append){
        const auto it=by_donor.find(key(raw.id));
        if(it==by_donor.end())return false;
        require(raw.role==FaceRole::PhysicalExterior,"CYLINDRICAL_ML_SIDE",
            "the certified outer face does not replace a one-sided local window end",raw.geometry.key());
        for(const auto& row:it->second){
            charge_node();
            append(row,std::move(faces.at(row)));
            faces.erase(row);
        }
        by_donor.erase(it);
        return true;
    }
    void require_consumed()const{
        require(faces.empty(),"CYLINDRICAL_ML_NEED_SOURCE_DATA","a certified outer face has no original local window end");
    }
    void suppress(const ImplicitFaceId& original){
        const auto id=key(original);
        if(by_donor.find(id)==by_donor.end()){charge_record();by_donor.try_emplace(id);}
    }
    bool remove(const ImplicitFaceId& original)const{return by_donor.count(key(original))!=0;}
    void bind_source_rows(const PublishedWitnessRows& child,bool all=true){
        std::size_t bound=0;
        for(auto& [key,face]:faces){
            charge_node();
            const auto row=child.find(key);
            if(row==child.end()){
                require(!all,"HIERARCHY_FACE_SOURCE","outer fine patch has no final immediately finer row",face.geometry.key());
                continue;
            }
            face.source_face=row->second;
            ++bound;
        }
        require(bound==child.size(),"HIERARCHY_FACE_SOURCE","a finest patch lacks its immediately coarser formal row");
    }
    std::vector<bool> replace(HierarchyLevelData& level,ReplacedFaceRows* published=nullptr){
        if(published){
            charge_record(level.faces.size());
            published->retained.resize(level.faces.size());
        }
        if(faces.empty()){
            charge_record(level.faces.size());
            if(published)for(std::size_t i=0;i<level.faces.size();++i){charge_node();published->retained[i]=i;}
            return std::vector<bool>(level.faces.size(),false);
        }
        auto original=std::move(level.faces);
        level.faces.clear();
        charge_record(original.size()+faces.size());
        std::vector<bool> patched;
        patched.reserve(original.size()+faces.size());
        for(std::size_t i=0;i<original.size();++i){
            charge_node();
            auto& face=original[i];
            const auto it=by_donor.find(key(face.original_face));
            if(it==by_donor.end()){
                if(published)published->retained[i]=level.faces.size();
                level.faces.push_back(std::move(face));patched.push_back(false);
                continue;
            }
            require(face.role==FaceRole::PhysicalExterior,"CYLINDRICAL_ML_SIDE",
                "the certified outer face does not replace a one-sided local window end",face.geometry.key());
            for(const auto& row:it->second){
                charge_node();
                if(published)publish_witness_row(published->patches,row,level.faces.size());
                level.faces.push_back(std::move(faces.at(row)));patched.push_back(true);
                faces.erase(row);
            }
            by_donor.erase(it);
        }
        require_consumed();
        return patched;
    }
    void append_coarse(HierarchyLevelData& level,PublishedWitnessRows& published){
        for(auto& [row,face]:faces){
            charge_node();charge_record();
            publish_witness_row(published,row,level.faces.size());
            level.faces.push_back(std::move(face));
        }
    }
private:
    std::map<WitnessRow,Face> faces;
    std::map<FaceKey,std::vector<WitnessRow>> by_donor;

    void insert(WitnessRow row,const ImplicitFaceRecord& witness,const ImplicitFaceId& donor,FaceRole role,std::size_t slot,
        const Address& local,const Address& opposite,int sigma,int opposite_sigma,bool ml_interface=true){
        const auto existing=faces.find(row);
        if(existing!=faces.end()){
            const auto& prior=existing->second;
            require(prior.original_face==donor&&prior.sides[slot].fragment==local.fragment&&
                prior.sides[1-slot].fragment==opposite.fragment,"CYLINDRICAL_ML_FINE_CLIP_REQUIRED",
                "the certified opening changes actual owner within one formal face",witness.geometry.key());
            return;
        }
        charge_record(3);
        Face face{donor,witness.geometry,role,witness.direction,{},ml_interface,std::nullopt};
        face.sides[slot]={local.fragment,sigma,local.layer};
        face.sides[1-slot]={opposite.fragment,opposite_sigma,opposite.layer};
        faces.emplace(row,std::move(face));
        by_donor[key(donor)].push_back(row);
    }
};

void index_faces(HierarchyLevelData& level,const MaterialTopologyLimits& limits){
    require(level.faces.size()<=limits.maximum_faces,"CYLINDRICAL_ML_BUDGET","formal level face quota exhausted");
    for(auto& fragment:level.fragments){charge_node();fragment.faces.clear();}
    std::size_t incidences=0;
    const auto layer=level.physical_layer();
    for(std::size_t i=0;i<level.faces.size();++i){
        charge_node();
        const auto& face=level.faces[i];
        const auto count=face.sides[0].fragment.has_value()+face.sides[1].fragment.has_value();
        require(count==(face.role==FaceRole::PhysicalExterior?1:2)&&
            (count==1||face.sides[0].sigma==-face.sides[1].sigma),"CYLINDRICAL_ML_SIDE",
            "formal face role lacks its physical oriented occurrences",face.geometry.key());
        for(std::size_t s=0;s<face.sides.size();++s){
            const auto& side=face.sides[s];
            if(!side.fragment)continue;
            require(incidences<limits.maximum_incidences&&incidences<limits.maximum_relations,"CYLINDRICAL_ML_BUDGET",
                "formal face incidence quota exhausted",face.geometry.key());
            ++incidences;
            require(side.layer&&(side.sigma==1||side.sigma==-1),"CYLINDRICAL_ML_SIDE",
                "formal face occurrence lacks an actual layer or direction",face.geometry.key());
            if(!same_layer(*side.layer,layer))continue;
            const auto row=side.fragment->ordinal();
            require(row<level.fragments.size()&&level.fragments[row].id==*side.fragment,"CYLINDRICAL_ML_SIDE",
                "formal face has a different fragment owner",face.geometry.key());
            if(s==0||face.sides[0].fragment!=side.fragment){charge_record();level.fragments[row].faces.push_back(i);}
        }
    }
}

std::size_t retained_row(const ReplacedFaceRows& rows,std::size_t ordinal){
    const auto& actual=rows.retained.at(ordinal);
    require(actual.has_value(),"HIERARCHY_FACE_SOURCE","an inherited face referenced an outer patch that was replaced");
    return *actual;
}
void rebase_face_sources(HierarchyLevelData& middle,const ReplacedFaceRows& current,const ReplacedFaceRows* finer,
    const std::vector<bool>& replaced){
    decltype(middle.immediate_face_sources) old;
    old.swap(middle.immediate_face_sources);
    while(!old.empty()){
        charge_node();
        auto entry=old.extract(old.begin());
        entry.key()=retained_row(current,entry.key());
        if(finer)for(auto& contribution:entry.mapped()){
            charge_node();
            contribution.face_row=retained_row(*finer,contribution.face_row);
        }
        middle.immediate_face_sources.insert(std::move(entry));
    }
    if(!finer)return;
    for(std::size_t i=0;i<middle.faces.size();++i){
        charge_node();
        auto& face=middle.faces[i];
        if(!replaced[i]&&face.source_face)face.source_face=retained_row(*finer,*face.source_face);
    }
    for(auto& row:middle.internalized_source_faces){charge_node();row=retained_row(*finer,row);}
    for(auto& [fragment,faces]:middle.internalized_by_fragment){
        (void)fragment;
        for(auto& row:faces){charge_node();row=retained_row(*finer,row);}
    }
}

void append_interface(CylindricalMLHierarchyData& data,const CylindricalMLInterfacePiece& piece,
    const Address& first,const Address& last,const MaterialTopologyLimits& limits,
    std::optional<CylindricalMLIntermediateSource> middle={}){
    require(data.pieces.size()<limits.maximum_pieces&&data.pieces.size()<limits.maximum_incidences/2&&
        data.pieces.size()<limits.maximum_relations/2,"CYLINDRICAL_ML_BUDGET","composite interface quota exhausted",piece.geometry.key());
    charge_record(4);
    const std::array<CylindricalMLHierarchySide,2> sides{{{first,piece.sides[0]},{last,piece.sides[1]}}};
    data.pieces.push_back({sides,piece.role,piece.geometry,piece.direction,std::move(middle)});
}
struct FormalOccurrence {const ImplicitFaceRecord* face;std::size_t slot;};
FormalOccurrence formal(const ImplicitTopologySnapshot& proof,const CylindricalMLInterfaceSide& side){
    const auto* occurrence=checked(proof.incidence(side.occurrence));
    require(occurrence->face==side.original_face&&occurrence->fragment==side.fragment,"CYLINDRICAL_ML_PROOF_CHAIN",
        "formal proof does not preserve its original physical occurrence");
    return {checked(proof.face(side.original_face)),occurrence->side};
}
using JoinWitnessRows=std::array<WitnessRow,2>;
struct PendingFaceSource {
    JoinWitnessRows rows;
    const GeometricFaceRef* geometry;
    HierarchyFragmentId same_side;
};
JoinWitnessRows add_pure_join_faces(const CylindricalMLConnection& connection,const CylindricalMLInterfacePiece& piece,
    std::size_t scope,const Address& left,const Address& right,const Address& parent,OuterFaces& coarse,OuterFaces& fine){
    const auto c=formal(connection.coarse(),piece.sides[0]);
    const auto f=formal(connection.fine(),piece.sides[1]);
    coarse.add_grid(*c.face,c.slot,left,parent,scope);
    fine.add_grid(*f.face,f.slot,right,left,scope);
    return {{{scope,c.face->id.ordinal()},{scope,f.face->id.ordinal()}}};
}
JoinWitnessRows add_witness_join_faces(const CylindricalMLConnection& witness,const CylindricalMLInterfacePiece& piece,
    std::size_t row,std::size_t scope,const Address& left,const Address& right,const Address& parent,OuterFaces& coarse,OuterFaces& fine){
    const auto& finite=witness.interface_pieces().at(row);
    const auto c=formal(witness.coarse(),finite.sides[0]);
    const auto f=formal(witness.fine(),finite.sides[1]);
    coarse.add(*c.face,piece.sides[0].original_face,c.slot,left,parent,scope);
    fine.add(*f.face,piece.sides[1].original_face,f.slot,right,left,scope);
    return {{{scope,c.face->id.ordinal()},{scope,f.face->id.ordinal()}}};
}
void publish_face_sources(HierarchyLevelData& coarse,const HierarchyLevelData& fine,
    const std::vector<PendingFaceSource>& pending,const PublishedWitnessRows& coarse_rows,const PublishedWitnessRows& fine_rows){
    for(const auto& source:pending){
        charge_node();
        const auto a=coarse_rows.at(source.rows[0]),b=fine_rows.at(source.rows[1]);
        const auto sign=immediate_face_sign(coarse.faces.at(a),fine.faces.at(b),source.same_side);
        add_immediate_face_source(coarse,a,{b,*source.geometry,sign});
    }
}
JoinWitnessRows add_band_join_faces(const CylindricalMLBandJoin& join,std::size_t row,std::size_t scope,
    const Address& left,const Address& right,const Address& parent,OuterFaces& coarse,OuterFaces& fine){
    const auto& connection=join.connection;
    const auto& piece=connection.interface_pieces().at(row);
    if(join.witness)return add_witness_join_faces(*join.witness,piece,row,scope,left,right,parent,coarse,fine);
    return add_pure_join_faces(connection,piece,scope,left,right,parent,coarse,fine);
}
void require_physical_end(const GeometricFaceRef& geometry,const CylindricalGrid& host);
void direct_top_faces(const ImplicitTopologySnapshot& original,const std::vector<HierarchyFragmentId>& bodies,
    const OuterFaces& outer,HierarchyLevelData& coarse,bool verify_exteriors=false){
    for(const auto& face:original.faces()){
        charge_node();
        if(outer.remove(face.id))continue;
        if(verify_exteriors&&face.role==FaceRole::PhysicalExterior)require_physical_end(face.geometry,*coarse.cylindrical_root);
        Face published{face.id,face.geometry,face.role,face.direction,{},false,std::nullopt};
        for(std::size_t i=0;i<face.sides.size();++i){
            published.sides[i].sigma=face.sides[i].sigma;
            if(const auto& fragment=face.sides[i].fragment){
                published.sides[i].fragment=bodies.at(fragment->ordinal());
                published.sides[i].layer=coarse.physical_layer();
            }
        }
        charge_record();coarse.faces.push_back(std::move(published));
    }
}
void require_physical_end(const GeometricFaceRef& geometry,const CylindricalGrid& host){
    const auto* key=geometry.grid_face();
    require(key&&(key->axis==0||key->axis==2)&&key->grid==host.request.id&&key->version==host.request.version&&
        same_layer(key->layer,host.request.layer),"CYLINDRICAL_ML_SIDE",
        "an unpaired exterior must lie on the true cylindrical host boundary",geometry.key());
    const auto first=host.request.first_cell[key->axis];
    const auto end=first+static_cast<std::int64_t>(host.shape[key->axis]);
    require(key->fixed_index==first||key->fixed_index==end,"CYLINDRICAL_ML_NEED_SOURCE_DATA",
        "an artificial window end is missing its active connection",geometry.key());
}
void index_band_faces(HierarchyLevelData& level,const MaterialTopologyLimits& limits){
    index_faces(level,limits);
    for(const auto& body:level.fragments){
        charge_node();
        if(body.faces.empty())fail("CYLINDRICAL_ML_NEED_SOURCE_DATA",
            "a formal material body has no physical face occurrences",cell_address(level.cells[body.cell].key));
    }
}
bool periodic_self(const HierarchyLevelData& coarse,const Face& face){
    if(coarse.cylindrical->shape[1]!=1)return false;
    const auto* carrier=face.geometry.grid_face();
    const auto* finite=cylindrical_face(face.geometry);
    if(!carrier||carrier->axis!=1||!finite)return false;
    const auto& original=cylindrical_host_grid(*finite->owner).request;
    return carrier->grid==original.id&&carrier->version==original.version&&same_layer(carrier->layer,original.layer)&&
        carrier->fixed_index==original.first_cell[1];
}

void inherit_face(HierarchyLevelData& coarse,const HierarchyLevelData& fine,std::size_t row,
    const std::vector<HierarchyFragmentId>& parents){
    auto face=fine.faces[row];
    for(auto& side:face.sides)if(side.fragment){
        const auto child=side.fragment->ordinal();
        require(side.layer&&same_layer(*side.layer,fine.physical_layer())&&
            child<fine.fragments.size()&&fine.fragments[child].id==*side.fragment,"CYLINDRICAL_ML_SIDE",
            "retained child face does not connect actual immediate layer owners",face.geometry.key());
        side.fragment=parents[child];side.layer=coarse.physical_layer();
    }
    if(face.role==FaceRole::OrdinaryChannel&&face.sides[0].fragment==face.sides[1].fragment&&!periodic_self(coarse,face)){
        require(face.sides[0].fragment.has_value(),"CYLINDRICAL_ML_SIDE","ordinary face has no physical incidence",face.geometry.key());
        charge_record(2);
        coarse.internalized_source_faces.push_back(row);
        coarse.internalized_by_fragment[face.sides[0].fragment->ordinal()].push_back(row);
        return;
    }
    face.source_face=row;
    charge_record();coarse.faces.push_back(std::move(face));
}

class OuterLayerFaces {
public:
    OuterFaces coarse,middle;

    void add(const CylindricalMLOuterJoin& join,std::size_t row,const Address& left,const Address& right,
        const Address& intermediate,const Address& parent,CylindricalMLHierarchyData& result,const MaterialTopologyLimits& limits,
        std::size_t scope=0,std::optional<std::size_t> coarse_scope={}){
        const auto& first=join.first_proof;
        const auto& last=join.second_proof?*join.second_proof:first;
        const auto& piece=join.active.interface_pieces().at(row);
        const auto& initial=first.interface_pieces().at(join.second_proof?join.middle_pieces.at(row):row);
        const auto& terminal=last.interface_pieces().at(row);
        const auto a=formal(first.coarse(),initial.sides[0]);
        const auto coarse_key=coarse_scope.value_or(scope);
        const auto native=a.face->id==piece.sides[0].original_face&&a.face->role==FaceRole::PhysicalExterior;
        const auto b=native?formal(join.active.fine(),piece.sides[1]):formal(last.fine(),terminal.sides[1]);
        if(native){
            require(piece.role==FaceRole::OrdinaryChannel&&
                piece.geometry.finite_support().same_owner(b.face->geometry.finite_support()),
                "CYLINDRICAL_ML_SIDE","a native outer opening needs the complete actual fine grid face",piece.geometry.key());
            coarse.add_grid(*a.face,a.slot,left,parent,coarse_key);
            middle.add_grid(*b.face,b.slot,intermediate,left,scope);
        }else{
            coarse.add(*a.face,piece.sides[0].original_face,a.slot,left,parent,coarse_key);
            middle.add(*b.face,piece.sides[1].original_face,b.slot,intermediate,left,scope);
        }
        std::optional<CylindricalMLIntermediateSource> proof;
        if(join.second_proof){
            if(native)fine_.add_grid(*b.face,b.slot,right,left,scope);
            else fine_.add(*b.face,piece.sides[1].original_face,b.slot,right,left,scope);
            proof=CylindricalMLIntermediateSource{intermediate,first.fine(),initial.sides[1].donor,
                {initial.sides[1].occurrence,terminal.sides[0].occurrence}};
        }
        record({{{coarse_key,a.face->id.ordinal()},{scope,b.face->id.ordinal()}}},piece,left,right,result,limits,std::move(proof));
    }
    void add(const CylindricalMLBandJoin& join,std::size_t row,const Address& left,const Address& right,
        const Address& parent,CylindricalMLHierarchyData& result,const MaterialTopologyLimits& limits,std::size_t scope=0){
        const auto keys=add_band_join_faces(join,row,scope,left,right,parent,coarse,middle);
        record(keys,join.connection.interface_pieces().at(row),left,right,result,limits);
    }
    std::vector<bool> publish(HierarchyLevelData& top,HierarchyLevelData& mid,HierarchyLevelData& fine,bool coincident,
        bool all_coincident=true){
        PublishedWitnessRows top_rows;
        ReplacedFaceRows middle_rows,fine_rows;
        coarse.append_coarse(top,top_rows);
        if(coincident){
            fine_.replace(fine,&fine_rows);
            middle.bind_source_rows(fine_rows.patches,all_coincident);
        }
        auto replaced=middle.replace(mid,&middle_rows);
        rebase_face_sources(mid,middle_rows,coincident?&fine_rows:nullptr,replaced);
        publish_face_sources(top,mid,sources_,top_rows,middle_rows.patches);
        return replaced;
    }
private:
    OuterFaces fine_;
    std::vector<PendingFaceSource> sources_;

    void record(JoinWitnessRows rows,const CylindricalMLInterfacePiece& piece,const Address& left,const Address& right,
        CylindricalMLHierarchyData& result,const MaterialTopologyLimits& limits,std::optional<CylindricalMLIntermediateSource> proof={}){
        charge_record();
        sources_.push_back({rows,&piece.geometry,left.fragment});
        append_interface(result,piece,left,right,limits,std::move(proof));
    }
};

class FormalLayers {
public:
    FormalLayers(CylindricalMLParentChain& chain,CylindricalMLHierarchyData& result,const MaterialTopologyLimits& limits):
        chain(chain),result(result),limits(limits){}
    void run(const std::optional<CylindricalMLOuterJoin>& outer){
        if(outer)prepare(*outer);
        direct_faces();
        if(chain.middle){
            auto& middle=*chain.finer_drafts[0];
            auto& fine=*chain.finer_drafts[1];
            const bool coincident=outer&&outer->second_proof;
            const auto replaced=outer?outer_faces.publish(*chain.coarse,middle,fine,coincident):outer_faces.middle.replace(middle);
            if(coincident)index_faces(fine,limits);
            index_faces(middle,limits);
            inherit_faces(middle,replaced);
            if(const auto* inner=chain.middle->connection())for(const auto& piece:inner->interface_pieces()){
                charge_node();
                append_interface(result,piece,checked(chain.middle->active_fragment(piece.sides[0].fragment)),
                    checked(chain.middle->active_fragment(piece.sides[1].fragment)),limits);
            }
        }
        index_faces(*chain.coarse,limits);
    }
private:
    CylindricalMLParentChain& chain;
    CylindricalMLHierarchyData& result;
    const MaterialTopologyLimits& limits;
    OuterLayerFaces outer_faces;

    void direct_faces(){
        const auto& original=chain.active.sources[0];
        if(original)direct_top_faces(*original,chain.direct_coarse,outer_faces.coarse,*chain.coarse);
    }
    void inherit_faces(const HierarchyLevelData& middle,const std::vector<bool>& replaced){
        auto& coarse=*chain.coarse;
        for(std::size_t i=0;i<middle.faces.size();++i){
            charge_node();
            if(!replaced[i])inherit_face(coarse,middle,i,chain.middle_parents);
        }
    }
    std::vector<HierarchyFragmentId> middle_parents()const{
        const auto& mid=*chain.finer_drafts[0];
        const auto& fine=*chain.finer_drafts[1];
        charge_record(fine.fragments.size());
        std::vector<HierarchyFragmentId> out(fine.fragments.size());
        for(const auto& parent:mid.fragments)for(const auto& child:parent.children){
            charge_node();
            const auto ordinal=child.fragment.ordinal();
            require(ordinal<fine.fragments.size()&&fine.fragments[ordinal].id==child.fragment&&same_layer(child.layer,fine.physical_layer())&&
                !out[ordinal].valid(),"CYLINDRICAL_ML_CHILD_SCOPE","the actual finest body needs one immediate middle parent");
            out[ordinal]=parent.id;
        }
        return out;
    }
    void prepare(const CylindricalMLOuterJoin& outer){
        auto& coarse=*chain.coarse;
        auto& middle=*chain.finer_drafts[0];
        const auto middle_by_fine=outer.second_proof?middle_parents():std::vector<HierarchyFragmentId>{};
        const auto& common=outer.active.interface_pieces();
        for(std::size_t i=0;i<common.size();++i){
            charge_node();
            const auto& piece=common[i];
            const auto left=address(coarse,chain.direct_coarse.at(piece.sides[0].fragment.ordinal()));
            const auto right=checked(chain.middle->active_fragment(piece.sides[1].fragment));
            const auto intermediate=outer.second_proof?address(middle,middle_by_fine.at(right.fragment.ordinal())):right;
            require(intermediate.fragment.valid(),"CYLINDRICAL_ML_CHILD_SCOPE","active outer donor has no actual intermediate parent",piece.geometry.key());
            const auto inherited=address(coarse,chain.middle_parents.at(intermediate.fragment.ordinal()));
            outer_faces.add(outer,i,left,right,intermediate,inherited,result,limits);
        }
    }
};

class BandFormalLayers {
public:
    BandFormalLayers(CylindricalMLBandParentDraft& draft,CylindricalMLHierarchyData& result,const MaterialTopologyLimits& limits):
        draft_(draft),result_(result),limits_(limits){}

    void publish_faces(bool defer_coarse_index=false,bool defer_fine_index=false,bool defer_exterior=false){
        auto& coarse=*draft_.levels[0];
        auto& fine=*draft_.levels[1];
        const auto& sources=draft_.sources;
        charge_record(fine.fragments.size());
        std::vector<HierarchyFragmentId> fine_parents(fine.fragments.size());
        for(const auto& parent:coarse.fragments)for(const auto& child:parent.children){
            charge_node();
            const auto row=child.fragment.ordinal();
            require(same_layer(child.layer,fine.physical_layer())&&row<fine.fragments.size()&&
                fine.fragments[row].id==child.fragment&&!fine_parents[row].valid(),
                "CYLINDRICAL_ML_CHILD_SCOPE","an immediate fine body must have one actual inherited parent");
            fine_parents[row]=parent.id;
        }
        for(const auto& parent:fine_parents){
            charge_node();
            require(parent.valid(),"CYLINDRICAL_ML_CHILD_SCOPE","an actual fine body lacks its inherited parent");
        }
        for(std::size_t i=0;i<sources.joins().size();++i)publish_join(i,sources.joins()[i]);
        const auto& rz=cylindrical_rz_joins(sources);
        for(std::size_t i=0;i<rz.size();++i)publish_rz_join(i,rz[i],cylindrical_rz_witness(sources,i));
        for(std::size_t i=0;i<sources.windows().size();++i){
            charge_node();
            const auto& window=sources.windows()[i];
            const auto level=window.scope.fine?1u:0u;
            auto& output=*draft_.levels[level];
            for(const auto& raw:window.snapshot.faces()){
                charge_node();
                if(replacements_[level].append_replacements(raw,[&](WitnessRow key,Face face){
                    publish_witness_row(published_[level],key,output.faces.size());
                    append(output,std::move(face));
                }))continue;
                if(!defer_exterior&&raw.role==FaceRole::PhysicalExterior)require_physical_end(raw.geometry,*output.cylindrical_root);
                const auto row=output.faces.size();
                append(output,native_face(i,raw));
                if(level==1)inherit_face(coarse,fine,row,fine_parents);
            }
        }
        publish_face_sources(coarse,fine,pending_,published_[0],published_[1]);
        for(std::size_t level=0;level<replacements_.size();++level){
            replacements_[level].require_consumed();
            if(!(level==0?defer_coarse_index:defer_fine_index))index_band_faces(*draft_.levels[level],limits_);
        }
    }
private:
    CylindricalMLBandParentDraft& draft_;
    CylindricalMLHierarchyData& result_;
    const MaterialTopologyLimits& limits_;
    std::array<OuterFaces,2> replacements_;
    std::array<PublishedWitnessRows,2> published_;
    std::vector<PendingFaceSource> pending_;

    void append(HierarchyLevelData& output,Face face){
        require(output.faces.size()<limits_.maximum_faces,"CYLINDRICAL_ML_BUDGET","formal level face quota exhausted",face.geometry.key());
        charge_record();
        output.faces.push_back(std::move(face));
    }
    Address active(std::size_t window,const ImplicitFragmentId& id)const{
        const auto& snapshot=draft_.sources.windows()[window].snapshot;
        const auto* original=checked(snapshot.fragment(id));
        return draft_.active[window].at(original->id.ordinal());
    }
    Face native_face(std::size_t window,const ImplicitFaceRecord& raw)const{
        Face face{raw.id,raw.geometry,raw.role,raw.direction,{},false,std::nullopt};
        for(std::size_t side=0;side<raw.sides.size();++side){
            const auto& occurrence=raw.sides[side];
            face.sides[side].sigma=occurrence.sigma;
            if(occurrence.fragment){
                const auto owner=active(window,*occurrence.fragment);
                face.sides[side].fragment=owner.fragment;
                face.sides[side].layer=owner.layer;
            }
        }
        return face;
    }
    void publish_join(std::size_t i,const CylindricalMLBandJoin& join){
        const auto coarse_window=join.transition.first_window+!join.transition.fine_high;
        const auto fine_window=join.transition.first_window+join.transition.fine_high;
        const auto& connection=join.connection;
        const auto& common=connection.interface_pieces();
        if(join.witness)require(join.witness->interface_pieces().size()==common.size(),"CYLINDRICAL_ML_COVERAGE",
            "active join lost its exact proof pieces");
        for(std::size_t row=0;row<common.size();++row){
            charge_node();
            const auto& piece=common[row];
            const auto& a=piece.sides[0];const auto& b=piece.sides[1];
            const auto left=active(coarse_window,a.fragment);
            const auto right=active(fine_window,b.fragment);
            const auto parent=address(*draft_.levels[0],draft_.parents[fine_window].at(b.fragment.ordinal()));
            const auto keys=add_band_join_faces(join,row,i,left,right,parent,replacements_[0],replacements_[1]);
            publish_common(keys,piece,left,right);
        }
    }
    void publish_common(const JoinWitnessRows& keys,const CylindricalMLInterfacePiece& piece,const Address& left,const Address& right){
        charge_record();
        pending_.push_back({keys,&piece.geometry,left.fragment});
        append_interface(result_,piece,left,right,limits_);
    }
    void publish_rz_join(std::size_t scope,const CylindricalMLRZJoin& join,const CylindricalMLConnection* witness){
        const auto first=join.windows[0],second=join.windows[1];
        const auto& pieces=join.connection.interface_pieces();
        if(witness)require(witness->interface_pieces().size()==pieces.size(),"CYLINDRICAL_ML_COVERAGE",
            "active r-z contact lost its exact proof pieces");
        for(std::size_t row=0;row<pieces.size();++row){
            charge_node();
            const auto& piece=pieces[row];
            const auto& a=piece.sides[0];const auto& b=piece.sides[1];
            const auto left=active(first,a.fragment);
            const auto right=active(second,b.fragment);
            require((witness||piece.role==FaceRole::OrdinaryChannel)&&join.same_level==same_layer(left.layer,right.layer),
                "CYLINDRICAL_ML_RZ_SUPPORT","an r-z opening requires its two certified active material bodies",piece.geometry.key());
            if(join.same_level){
                const auto c=formal(join.connection.coarse(),a);
                const auto f=formal(join.connection.fine(),b);
                require(c.face->sides[c.slot].sigma==-f.face->sides[f.slot].sigma,"CYLINDRICAL_ML_SIDE",
                    "adjacent r-z windows need opposing native incidences",piece.geometry.key());
                replacements_[0].add_grid(*c.face,c.slot,left,right,scope,false);
                replacements_[0].suppress(f.face->id);
            }else{
                const auto parent=address(*draft_.levels[0],draft_.parents[second].at(b.fragment.ordinal()));
                const auto keys=witness?add_witness_join_faces(*witness,piece,row,scope,left,right,parent,replacements_[0],replacements_[1]):
                    add_pure_join_faces(join.connection,piece,scope,left,right,parent,replacements_[0],replacements_[1]);
                publish_common(keys,piece,left,right);
            }
        }
    }
};

HierarchyLevel empty_level(const std::shared_ptr<const CylindricalGrid>& host,const MaterialTopologyLimits& limits){
    charge_record();
    auto level=std::make_shared<HierarchyLevelData>();
    level->cylindrical=level->cylindrical_root=host;
    level->identity=std::make_shared<const std::string>(checked_key({host->request.id,host->request.version,
        std::to_string(host->request.layer.ml),"empty cylindrical ML"},limits.maximum_identity_characters));
    charge_record(level->identity->size());
    return HierarchyTopologyAccess::level(std::move(level));
}

void retain_band_sources(CylindricalMLHierarchyData& result,CylindricalMLBandParentDraft& draft,std::size_t first){
    result.band_sources=draft.sources;
    result.band_active=std::move(draft.active);
    std::array<std::size_t,2> native_count{};
    for(const auto& window:draft.sources.windows()){
        charge_node();
        const auto level=window.scope.fine?1u:0u;
        if(++native_count[level]==1)result.sources[first+level]=window.snapshot;
        else result.sources[first+level].reset();
    }
}
CylindricalMLHierarchy publish_band_hierarchy(const CylindricalMLBandSources& sources,const MaterialTopologyLimits& limits,
    AnalysisWork& work,const AnalysisConsumption& before,const std::shared_ptr<const CylindricalGrid>& empty={}){
    auto fresh=checked(build_cylindrical_ml_band_parents_with_work(sources,limits,work));
    charge_record(5);
    auto result=std::make_shared<CylindricalMLHierarchyData>();
    BandFormalLayers(fresh,*result,limits).publish_faces();
    result->sources.resize(2);
    retain_band_sources(*result,fresh,0);
    const auto coarse=HierarchyTopologyAccess::level(fresh.levels[0]);
    const auto fine=HierarchyTopologyAccess::level(fresh.levels[1]);
    if(!fine.fragments().empty())fresh.levels[0]->source=fine;
    result->levels={coarse,fine};
    if(empty){
        charge_record(2);
        result->sources.emplace_back();
        result->levels.push_back(empty_level(empty,limits));
    }
    result->used=difference(work.used,before);
    for(auto& level:fresh.levels)level->used=result->used;
    return CylindricalMLAccess::hierarchy(std::move(result));
}

template<class Join>
void prepare_split_outer(const Join& join,const ImplicitTopologySnapshot& direct,const std::vector<HierarchyFragmentId>& bodies,
    std::size_t window,CylindricalMLBandParentDraft& draft,const CylindricalMLTopParentRows& top,OuterLayerFaces& outer_faces,
    CylindricalMLHierarchyData& result,const MaterialTopologyLimits& limits,std::size_t scope=0,std::optional<std::size_t> coarse_scope={}){
    constexpr bool coincident=std::is_same_v<Join,CylindricalMLOuterJoin>;
    auto& middle=*draft.levels[0];
    const auto& connection=[&]() -> const CylindricalMLConnection& {
        if constexpr(coincident)return join.active;
        else return join.connection;
    }();
    const auto& pieces=connection.interface_pieces();
    if constexpr(!coincident)
        require(!join.witness||join.witness->interface_pieces().size()==pieces.size(),
            "CYLINDRICAL_ML_COVERAGE","active outer join lost its exact proof pieces");
    const auto& neighbor=draft.sources.windows().at(window).snapshot;
    const auto& addresses=draft.active.at(window);
    for(std::size_t row=0;row<pieces.size();++row){
        charge_node();
        const auto& piece=pieces[row];
        const auto& a=piece.sides[0];const auto& b=piece.sides[1];
        const auto left=address(*top.coarse,bodies.at(checked(direct.fragment(a.fragment))->id.ordinal()));
        const auto native=checked(neighbor.fragment(b.fragment))->id.ordinal();
        const auto& right=addresses.at(native);
        if constexpr(coincident){
            const auto inherited=join.second_proof?address(middle,draft.parents.at(window).at(native)):right;
            const auto parent=address(*top.coarse,top.middle_parents.at(inherited.fragment.ordinal()));
            outer_faces.add(join,row,left,right,inherited,parent,result,limits,scope,coarse_scope);
        }else{
            const auto parent=address(*top.coarse,top.middle_parents.at(right.fragment.ordinal()));
            outer_faces.add(join,row,left,right,parent,result,limits,scope);
        }
    }
}

template<class Windows>
std::vector<bool> publish_split_outer(const Windows& windows,CylindricalMLBandParentDraft& draft,
    const CylindricalMLTopParentRows& top,CylindricalMLHierarchyData& result,const MaterialTopologyLimits& limits){
    constexpr bool coincident=std::is_same_v<Windows,CylindricalMLCoincidentBandProofs>;
    const auto window=[&]{
        if constexpr(coincident)return windows.outer_fine_window;
        else return windows.outer_middle_window;
    }();
    OuterLayerFaces outer_faces;
    const auto& direct=*windows.top.sources[0];
    prepare_split_outer(windows.outer,direct,top.direct_coarse,window,draft,top,outer_faces,result,limits);
    direct_top_faces(direct,top.direct_coarse,outer_faces.coarse,*top.coarse);
    return outer_faces.publish(*top.coarse,*draft.levels[0],*draft.levels[1],coincident);
}

std::vector<bool> publish_split_outer(const CylindricalMLMultipleMiddleWindows& windows,CylindricalMLBandParentDraft& draft,
    const CylindricalMLTopParentRows& top,CylindricalMLHierarchyData& result,const MaterialTopologyLimits& limits){
    OuterLayerFaces outer_faces;
    bool coincident=false;
    for(std::size_t i=0;i<windows.outer.size();++i){
        charge_node();
        const auto& end=windows.outer[i];
        if(const auto* join=std::get_if<CylindricalMLOuterJoin>(&end.join))
            coincident|=join->second_proof.has_value();
        std::visit([&](const auto& join){
            prepare_split_outer(join,windows.direct[end.direct],top.direct_windows[end.direct],end.neighbor,
                draft,top,outer_faces,result,limits,i,end.shared_coarse_scope);
        },end.join);
    }
    for(std::size_t row=0;row<windows.seams.size();++row){
        charge_node();
        const auto& seam=windows.seams[row];
        for(const auto& piece:seam.connection.interface_pieces()){
            charge_node();
            const auto a=formal(seam.connection.coarse(),piece.sides[0]);
            const auto b=formal(seam.connection.fine(),piece.sides[1]);
            const auto left=address(*top.coarse,top.direct_windows[seam.windows[0]].at(piece.sides[0].fragment.ordinal()));
            const auto right=address(*top.coarse,top.direct_windows[seam.windows[1]].at(piece.sides[1].fragment.ordinal()));
            require(a.face->sides[a.slot].sigma==-b.face->sides[b.slot].sigma,"CYLINDRICAL_ML_SIDE",
                "adjacent direct windows need opposing native incidences",piece.geometry.key());
            outer_faces.coarse.add_grid(*a.face,a.slot,left,right,windows.outer.size()+row,false);
            outer_faces.coarse.suppress(b.face->id);
        }
    }
    for(std::size_t i=0;i<windows.direct.size();++i){
        charge_node();
        direct_top_faces(windows.direct[i],top.direct_windows[i],outer_faces.coarse,*top.coarse,true);
    }
    auto replaced=outer_faces.publish(*top.coarse,*draft.levels[0],*draft.levels[1],coincident,false);
    const auto grouped=!windows.outer.empty()&&windows.outer.front().shared_coarse_scope.has_value();
    const auto& fine_root=grouped?windows.top.hosts[2]:draft.levels[1]->cylindrical_root;
    for(const auto& face:draft.levels[1]->faces){
        charge_node();
        if(face.role==FaceRole::PhysicalExterior)require_physical_end(face.geometry,*fine_root);
    }
    return replaced;
}

std::vector<bool> publish_split_outer(const CylindricalMLMixedAxesWindows& windows,CylindricalMLBandParentDraft& draft,
    const CylindricalMLTopParentRows& top,CylindricalMLHierarchyData& result,const MaterialTopologyLimits& limits){
    OuterLayerFaces outer_faces;
    const auto& direct=*windows.top.sources[0];
    for(std::size_t i=0;i<windows.outer.size();++i){
        charge_node();
        prepare_split_outer(windows.outer[i],direct,top.direct_coarse,i,draft,top,outer_faces,result,limits,i,0);
    }
    direct_top_faces(direct,top.direct_coarse,outer_faces.coarse,*top.coarse,true);
    auto replaced=outer_faces.publish(*top.coarse,*draft.levels[0],*draft.levels[1],true,false);
    for(const auto& face:draft.levels[1]->faces){
        charge_node();
        if(face.role==FaceRole::PhysicalExterior)require_physical_end(face.geometry,*windows.top.hosts[2]);
    }
    return replaced;
}

template<class Windows>
CylindricalMLHierarchy publish_split_leaf(const Windows& windows,const MaterialTopologyOptions& options,
    AnalysisWork& work,const AnalysisConsumption& before){
    constexpr bool coincident=std::is_same_v<Windows,CylindricalMLCoincidentBandProofs>;
    constexpr bool full_middle=std::is_same_v<Windows,CylindricalMLFullMiddleWindows>;
    constexpr bool multiple_middle=std::is_same_v<Windows,CylindricalMLMultipleMiddleWindows>;
    constexpr bool mixed_axes=std::is_same_v<Windows,CylindricalMLMixedAxesWindows>;
    const auto& limits=options.limits;
    auto draft=checked(build_cylindrical_ml_band_parents_with_work(windows.inner,limits,work));
    auto& middle=*draft.levels[0];
    auto& fine=*draft.levels[1];
    charge_record(7);
    auto result=std::make_shared<CylindricalMLHierarchyData>();
    // Only a clipped middle lattice needs the outer end replaced before indexing.
    BandFormalLayers(draft,*result,limits).publish_faces(!full_middle,coincident||multiple_middle||mixed_axes,multiple_middle||mixed_axes);
    const auto middle_level=HierarchyTopologyAccess::level(draft.levels[0]);
    auto top=[&]{
        if constexpr(multiple_middle)return build_cylindrical_ml_top_parents_with_work(windows.top,middle_level,options,work,&windows.direct);
        else return build_cylindrical_ml_top_parents_with_work(windows.top,middle_level,options,work);
    }();
    std::vector<bool> replaced;
    if constexpr(!full_middle)replaced=publish_split_outer(windows,draft,top,*result,limits);
    middle.cylindrical_root=windows.top.hosts[1];
    fine.cylindrical_root=windows.top.hosts[2];
    for(std::size_t row=0;row<middle.faces.size();++row){
        charge_node();
        if constexpr(!full_middle){if(replaced[row])continue;}
        const auto& face=middle.faces[row];
        // Any remaining true exterior is either on a physical middle host
        // edge or inherited from the finest native boundary.
        if(face.role==FaceRole::PhysicalExterior)
            require_physical_end(face.geometry,face.source_face?*fine.cylindrical_root:*middle.cylindrical_root);
        inherit_face(*top.coarse,middle,row,top.middle_parents);
    }
    if constexpr(!full_middle)index_band_faces(middle,limits);
    if constexpr(coincident||multiple_middle||mixed_axes)index_band_faces(fine,limits);
    index_band_faces(*top.coarse,limits);
    const auto fine_level=HierarchyTopologyAccess::level(draft.levels[1]);
    middle.source=fine_level;
    result->levels={HierarchyTopologyAccess::level(top.coarse),middle_level,fine_level};
    result->sources.resize(3);
    result->sources[0]=windows.top.sources[0];
    if constexpr(multiple_middle){
        charge_record(windows.direct.size());
        result->top_windows.reserve(windows.direct.size());
        for(std::size_t i=0;i<windows.direct.size();++i){
            charge_node();
            result->top_windows.push_back({windows.direct[i],std::move(top.direct_windows[i])});
        }
        if(result->top_windows.size()==1)result->sources[0]=result->top_windows.front().snapshot;
    }
    retain_band_sources(*result,draft,1);
    result->used=difference(work.used,before);
    top.coarse->used=middle.used=fine.used=result->used;
    return CylindricalMLAccess::hierarchy(std::move(result));
}

void publish_stack_contact(const CylindricalMLStackContact& contact,const std::vector<CylindricalMLTopParentRows>& drafts,
    CylindricalMLHierarchyData& result,const MaterialTopologyLimits& limits){
    const auto coarse=contact.coarse,fine=contact.fine;
    const auto& native=contact.active.interface_pieces();
    const auto* folded=std::get_if<CylindricalMLWindowProofChain>(&contact.witness);
    const auto* proof=folded?&folded->connection():std::get_if<CylindricalMLConnection>(&contact.witness);
    require(!proof||native.size()==proof->interface_pieces().size(),"CYLINDRICAL_ML_PROOF_CHAIN",
        "active support lost its composed witness rows");
    const auto count=fine-coarse+1;
    charge_record(count);charge_record(count);charge_record(native.size());
    std::vector<OuterFaces> ends(count);
    std::vector<HierarchyFragmentId> inherited(count);
    std::vector<PendingFaceSource> pending;
    pending.reserve(native.size());
    for(std::size_t row=0;row<native.size();++row){
        charge_node();
        const auto& piece=native[row];
        const auto& left_donor=piece.sides[0];
        const auto& right_donor=piece.sides[1];
        const auto left=address(*drafts[coarse].coarse,drafts[coarse].direct_coarse.at(left_donor.fragment.ordinal()));
        inherited.back()=drafts[fine].direct_coarse.at(right_donor.fragment.ordinal());
        for(auto k=fine;k>coarse;--k){
            charge_node();
            inherited[k-coarse-1]=drafts[k-1].middle_parents.at(inherited[k-coarse].ordinal());
        }
        const auto right=address(*drafts[fine].coarse,inherited.back());
        const auto parent=address(*drafts[coarse].coarse,inherited.front());
        FormalOccurrence a,b;
        if(proof){
            const auto& finite=proof->interface_pieces()[row];
            a=formal(proof->coarse(),finite.sides[0]);
            b=formal(proof->fine(),finite.sides[1]);
            ends.front().add(*a.face,left_donor.original_face,a.slot,left,parent);
            for(auto k=coarse+1;k<=fine;++k){
                charge_node();
                ends[k-coarse].add(*b.face,right_donor.original_face,b.slot,address(*drafts[k].coarse,inherited[k-coarse]),left);
            }
        }else{
            a=formal(contact.active.coarse(),left_donor);
            b=formal(contact.active.fine(),right_donor);
            ends.front().add_grid(*a.face,a.slot,left,parent,0);
            ends.back().add_grid(*b.face,b.slot,right,left,0);
        }
        pending.push_back({{{{0,a.face->id.ordinal()},{0,b.face->id.ordinal()}}},&piece.geometry,left.fragment});
        std::optional<HierarchyIntermediateSource> first;
        if(folded){
            const auto intermediates=folded->intermediate_count();
            require(intermediates==count-2&&intermediates!=0,"CYLINDRICAL_ML_PROOF_CHAIN",
                "each crossed intermediate layer needs one original witness",piece.geometry.key());
            auto predecessor=row;
            const auto source=[&](std::size_t i){
                auto step=folded->predecessor(i,predecessor);
                return HierarchyIntermediateSource{address(*drafts[coarse+i+1].coarse,inherited[i+1]),
                    std::move(step.proof),std::move(step.donor),std::move(step.occurrences)};
            };
            if(intermediates>1){
                charge_record(intermediates);
                auto& rest=result.farther_sources.try_emplace(result.pieces.size()).first->second;
                rest.reserve(intermediates-1);
                for(auto i=intermediates-1;i>0;--i)rest.push_back(source(i));
                for(std::size_t i=0;i<rest.size()/2;++i){
                    charge_node();
                    std::swap(rest[i],rest[rest.size()-1-i]);
                }
            }
            charge_record();
            first=source(0);
        }
        append_interface(result,piece,left,right,limits,std::move(first));
    }
    PublishedWitnessRows finer_rows;
    ends.back().append_coarse(*drafts[fine].coarse,finer_rows);
    for(auto rank=fine-1;rank>coarse;--rank){
        ends[rank-coarse].bind_source_rows(finer_rows);
        PublishedWitnessRows rows;
        ends[rank-coarse].append_coarse(*drafts[rank].coarse,rows);
        finer_rows=std::move(rows);
    }
    PublishedWitnessRows top_rows;
    auto& host=*drafts[coarse].coarse;
    ends.front().append_coarse(host,top_rows);
    publish_face_sources(host,*drafts[coarse+1].coarse,pending,top_rows,finer_rows);
}

CylindricalMLHierarchy publish_stack(CylindricalMLStack stack,const MaterialTopologyOptions& options,
    AnalysisWork& work,const AnalysisConsumption& before){
    const auto& limits=options.limits;
    const auto n=stack.layers.size();
    charge_record(n);charge_record(n);charge_record(n);
    std::vector<CylindricalMLTopParentRows> drafts(n);
    std::vector<OuterFaces> omit(n);
    std::vector<std::vector<const CylindricalMLStackContact*>> contacts(n);
    for(const auto& contact:stack.contacts){
        charge_node();charge_record();
        contacts[contact.coarse].push_back(&contact);
        for(const auto& piece:contact.active.interface_pieces()){
            charge_node();
            omit[contact.coarse].suppress(piece.sides[0].original_face);
            omit[contact.fine].suppress(piece.sides[1].original_face);
        }
    }
    charge_record();
    auto result=std::make_shared<CylindricalMLHierarchyData>();
    const auto leaf=n-1;
    // Close a contact when its coarse host is registered. Its two formal
    // sides are then local to that level, so the next coarser host sees the
    // real same-level opening. Any still-open contact leads outside this
    // formal level and cannot make two of its children connected.
    for(auto i=n;i>0;--i){
        const auto rank=i-1;
        auto& draft=drafts[rank];
        const auto& original=stack.layers[rank].original;
        if(rank==leaf)draft=build_cylindrical_ml_stack_native_with_work(stack.layers[rank],limits);
        else{
            const auto finer=HierarchyTopologyAccess::level(drafts[i].coarse);
            draft=build_cylindrical_ml_stack_parent_with_work(stack.definition,stack.axis,stack.layers[rank],
                stack.layers[i],finer,options,work);
        }
        auto& current=*draft.coarse;
        if(original)direct_top_faces(*original,draft.direct_coarse,omit[rank],current,true);
        if(rank<leaf){
            const auto& finer=*drafts[i].coarse;
            for(std::size_t row=0;row<finer.faces.size();++row){
                // All copied rows are final. Appending outward contacts
                // cannot rebase retained or internalized immediate rows.
                charge_node();
                inherit_face(current,finer,row,draft.middle_parents);
            }
        }
        for(const auto* contact:contacts[rank]){
            charge_node();
            publish_stack_contact(*contact,drafts,*result,limits);
        }
    }
    charge_record(n);charge_record(n);
    result->levels.reserve(n);result->sources.reserve(n);
    for(std::size_t i=0;i<n;++i){
        charge_node();
        auto& level=*drafts[i].coarse;
        index_band_faces(level,limits);
        result->levels.push_back(HierarchyTopologyAccess::level(drafts[i].coarse));
        result->sources.push_back(std::move(stack.layers[i].original));
    }
    result->used=difference(work.used,before);
    for(auto& draft:drafts)draft.coarse->used=result->used;
    return CylindricalMLAccess::hierarchy(std::move(result));
}

template<class View>
Result<CylindricalMLHierarchy> build_list(const CheckedDefinition& definition,const std::vector<View>& grids,
    const std::vector<CylindricalMLCoverageView>& coverage,const MaterialTopologyOptions& options){
    AnalysisWork work{options.budget,{}};
    try{
        NumericExecutionScope execution;
        AnalysisScope scope(work);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        require(grids.size()>=2,"CYLINDRICAL_ML_LEVEL_COUNT","the layout requires at least two actual full-turn layers");
        require(coverage.size()==grids.size()-1,"CYLINDRICAL_ML_COVERAGE_COUNT","each adjacent host pair requires an effective inventory");
        if(grids.size()==2){
            const auto before=work.used;
            auto prepared=build_cylindrical_ml_two_hosts_with_work(definition,grids[0],grids[1],coverage[0],options,work);
            if(const auto* sources=std::get_if<CylindricalMLBandSources>(&prepared))
                return success(publish_band_hierarchy(*sources,options.limits,work,before));
            const auto& pair=std::get<CylindricalMLMaterialTopology>(prepared);
            charge_record(5);
            auto result=std::make_shared<CylindricalMLHierarchyData>();
            result->levels={pair.coarse(),pair.fine()};
            for(const auto& active:CylindricalMLAccess::data(pair).active)
                result->sources.push_back(active?std::optional<ImplicitTopologySnapshot>{active->snapshot}:std::nullopt);
            if(const auto* joined=pair.connection())for(const auto& piece:joined->interface_pieces()){
                charge_node();
                append_interface(*result,piece,checked(pair.active_fragment(piece.sides[0].fragment)),
                    checked(pair.active_fragment(piece.sides[1].fragment)),options.limits);
            }
            result->used=work.used;
            return success(CylindricalMLAccess::hierarchy(std::move(result)));
        }
        const auto before=work.used;
        if(grids.size()>3){
            auto stack=build_cylindrical_ml_stack_with_work(definition,grids,coverage,options,work);
            return success(publish_stack(std::move(stack),options,work,before));
        }
        auto prepared=build_cylindrical_ml_three_hosts_with_work(definition,std::array{grids[0],grids[1],grids[2]},
            std::array{coverage[0],coverage[1]},options,work);
        if(const auto* split=std::get_if<CylindricalMLSplitLeafWindows>(&prepared))
            return success(publish_split_leaf(*split,options,work,before));
        if(const auto* coincident=std::get_if<CylindricalMLCoincidentBandProofs>(&prepared))
            return success(publish_split_leaf(*coincident,options,work,before));
        if(const auto* full=std::get_if<CylindricalMLFullMiddleWindows>(&prepared))
            return success(publish_split_leaf(*full,options,work,before));
        if(const auto* multiple=std::get_if<CylindricalMLMultipleMiddleWindows>(&prepared))
            return success(publish_split_leaf(*multiple,options,work,before));
        if(const auto* mixed=std::get_if<CylindricalMLMixedAxesWindows>(&prepared))
            return success(publish_split_leaf(*mixed,options,work,before));
        if(const auto* empty=std::get_if<CylindricalMLEmptyLeafWindows>(&prepared))
            return success(publish_band_hierarchy(empty->lower,options.limits,work,before,empty->empty));
        auto windows=std::move(std::get<CylindricalMLActiveWindows>(prepared));
        auto chain=checked(build_cylindrical_ml_parent_chain_with_work(std::move(windows),options,work));
        const auto outer=checked(build_cylindrical_ml_outer_join_with_work(chain,options,work));
        charge_record(7);
        auto result=std::make_shared<CylindricalMLHierarchyData>();
        FormalLayers(chain,*result,options.limits).run(outer);
        chain.coarse->used=work.used;
        result->levels.push_back(HierarchyTopologyAccess::level(chain.coarse));
        if(chain.middle){
            result->levels.push_back(chain.middle->coarse());result->levels.push_back(chain.middle->fine());
        }else{
            result->levels.push_back(empty_level(chain.active.hosts[1],options.limits));
            result->levels.push_back(empty_level(chain.active.hosts[2],options.limits));
        }
        for(auto& source:chain.active.sources)result->sources.push_back(std::move(source));
        result->used=work.used;
        return success(CylindricalMLAccess::hierarchy(std::move(result)));
    }catch(const Failure& e){return failure<CylindricalMLHierarchy>(e);}
}

} // namespace

Result<CylindricalMLHierarchy> build_cylindrical_ml_band_hierarchy_with_work(const CylindricalMLBandSources& sources,
    const MaterialTopologyLimits& limits,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure){const auto& d=*work.failure;fail(d.code,d.message,d.location);}
        const auto before=work.used;
        return success(publish_band_hierarchy(sources,limits,work,before));
    }catch(const Failure& e){return failure<CylindricalMLHierarchy>(e);}
}

} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
Result<const HierarchyLevel*> CylindricalMLHierarchy::level(unsigned ml)const {
    for(const auto& level:data_->levels)if(level.layer().ml==ml)return detail::success(&level);
    return {std::nullopt,{{"CYLINDRICAL_ML_LAYER","requested physical layer is outside this hierarchy",std::to_string(ml)}}};
}
Result<const ImplicitTopologySnapshot*> CylindricalMLHierarchy::active_source(unsigned ml)const {
    for(std::size_t i=0;i<data_->levels.size();++i)if(data_->levels[i].layer().ml==ml){
        if(data_->sources[i])return detail::success(&*data_->sources[i]);
        if(i==0&&data_->top_windows.size()>1)
            return {std::nullopt,{{"CYLINDRICAL_ML_MULTIPLE_ACTIVE_SOURCES","requested layer has multiple original active source windows",std::to_string(ml)}}};
        if(data_->band_sources)if(const auto side=data_->band_sources->host_side(ml)){
            const auto& windows=data_->band_sources->windows();
            if(std::any_of(windows.begin(),windows.end(),[&](const auto& window){return window.scope.fine.has_value()==(*side==1);}))
                return {std::nullopt,{{"CYLINDRICAL_ML_MULTIPLE_ACTIVE_SOURCES","requested layer has multiple original active source windows",std::to_string(ml)}}};
        }
    }
    return {std::nullopt,{{"CYLINDRICAL_ML_NEED_SOURCE_DATA","requested physical layer has no original active source window",std::to_string(ml)}}};
}
Result<std::vector<ImplicitTopologySnapshot>> CylindricalMLHierarchy::active_sources(unsigned ml)const {
    for(std::size_t i=0;i<data_->levels.size();++i)if(data_->levels[i].layer().ml==ml){
        std::vector<ImplicitTopologySnapshot> out;
        if(data_->sources[i])out.push_back(*data_->sources[i]);
        else if(i==0&&!data_->top_windows.empty()){
            out.reserve(data_->top_windows.size());
            for(const auto& window:data_->top_windows)out.push_back(window.snapshot);
        }
        else if(data_->band_sources)if(const auto side=data_->band_sources->host_side(ml))
            for(const auto& window:data_->band_sources->windows())
                if(window.scope.fine.has_value()==(*side==1))out.push_back(window.snapshot);
        return detail::success(std::move(out));
    }
    return {std::nullopt,{{"CYLINDRICAL_ML_LAYER","requested physical layer is outside this hierarchy",std::to_string(ml)}}};
}
const std::vector<CylindricalMLHierarchyPiece>& CylindricalMLHierarchy::interface_pieces()const noexcept{return data_->pieces;}
Result<std::vector<HierarchyIntermediateSource>> CylindricalMLHierarchy::intermediate_sources(std::size_t row)const{
    const auto& pieces=data_->pieces;
    const auto* source=row<pieces.size()&&pieces[row].intermediate?&*pieces[row].intermediate:nullptr;
    auto result=detail::read_intermediate_sources(row,pieces.size(),source);
    const auto more=data_->farther_sources.find(row);
    if(result&&more!=data_->farther_sources.end())result.value->insert(result.value->end(),more->second.begin(),more->second.end());
    return result;
}
Result<HierarchyFragmentAddress> CylindricalMLHierarchy::opposite(std::size_t piece,const HierarchyFragmentId& from)const {
    if(piece<data_->pieces.size()){
        const auto& sides=data_->pieces[piece].sides;
        for(std::size_t s=0;s<sides.size();++s)if(sides[s].active.fragment==from)return detail::success(sides[1-s].active);
    }
    return {std::nullopt,{{"CYLINDRICAL_ML_SIDE","fragment is not an actual occurrence of the requested common piece",std::to_string(piece)}}};
}
const AnalysisConsumption& CylindricalMLHierarchy::consumption()const noexcept{return data_->used;}
Result<OutwardNormalQuery> CylindricalMLHierarchyPiece::outward_normals(std::size_t side,const ExactPhysicalPoint& point,
    NormalQueryRequest request)const {
    if(side>=sides.size())return {std::nullopt,{{"FINITE_INCIDENCE_SIDE","common face side is outside its actual pair",geometry.key()}}};
    return detail::finite_outward_normals(direction,sides[side].original.sigma,point,std::move(request));
}
Result<CylindricalMLHierarchy> build_ml_material_topology(const CheckedDefinition& definition,
    const std::vector<CylindricalGridView>& grids,const std::vector<CylindricalMLCoverageView>& coverage,
    const MaterialTopologyOptions& options){return detail::build_list(definition,grids,coverage,options);}
Result<CylindricalMLHierarchy> build_ml_material_topology(const CheckedDefinition& definition,
    const std::vector<CylindricalBinaryGridView>& grids,const std::vector<CylindricalMLCoverageView>& coverage,
    const MaterialTopologyOptions& options){return detail::build_list(definition,grids,coverage,options);}
}

// 2026-12-03 14:50 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-05 00:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:52 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:56 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:41 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:18 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:25 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 17:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 12:51 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 13:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-13 15:23 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
