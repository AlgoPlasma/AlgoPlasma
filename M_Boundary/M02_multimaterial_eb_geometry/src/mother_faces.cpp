// SPDX-License-Identifier: GPL-3.0-only
#include "mother_topology_detail.hpp"
#include "mother_height_profile.hpp"
#include "regular_double_cap_mother.hpp"
#include <algorithm>
#include <map>
namespace algoplasma::geometry::implicit::detail {
namespace {
struct KeyLess {bool operator()(const std::string& a,const std::string& b)const{charge_node();return a<b;}};
void token(std::string& key,const std::string& value,MotherBuilder& b){
    b.limit(mother_sum(mother_sum(key.size(),value.size()),24),b.request.limits.identity_bytes,"MOTHER_IDENTITY_BUDGET");
    mother_string(b.work,value);mother_record(b.work,24);key+=std::to_string(value.size());key+=':';key+=value;
}
void number(std::string& key,std::size_t value,MotherBuilder& b){mother_record(b.work,24);token(key,std::to_string(value),b);}
std::size_t root_plane(const GeometricFaceRef& face,const MotherGeometryContext& c){
    const auto* key=face.grid_face();mother_require(key!=nullptr,"MOTHER_FACE_PLANE","background face needs its real plane");
    const auto first=c.grid.original.first_cell[key->axis];
    if(key->fixed_index==first)return std::size_t(2*key->axis);
    if(key->fixed_index-first==std::int64_t(c.grid.cell_shape[key->axis]))return std::size_t(2*key->axis+1);
    fail("MOTHER_FACE_ROLE","retained background face is not on the actual complete root boundary","mother faces");
}
std::string candidate(MotherBuilder& b,std::size_t index){
    const auto& f=b.source.source().faces()[index];const auto& a=b.source.faces()[index];std::string key;
    number(key,std::size_t(f.role),b);number(key,std::size_t(f.direction.kind),b);
    if(f.direction.axis)number(key,std::size_t(*f.direction.axis),b);else token(key,"no-axis",b);
    if(f.direction.source)token(key,f.direction.source->value,b);else token(key,"no-source",b);
    for(const auto& tag:f.surface_tags)token(key,tag.value,b);
    token(key,"sides",b);
    for(const auto& side:a.sides){
        number(key,std::size_t(side.kind),b);token(key,side.body?std::to_string(*side.body):"exterior",b);token(key,std::to_string(side.original.sigma),b);
    }
    if(f.role!=FaceRole::MaterialInterface)number(key,root_plane(f.geometry,*b.geometry),b);
    return key;
}
std::vector<std::size_t> common_curves(MotherBuilder& b,std::size_t first,std::size_t second){
    std::vector<std::size_t> out;
    for(auto a:b.face_uses[first])for(auto z:b.face_uses[second]){
        charge_node();const auto& x=b.geometry->source->face_uses()[a.value];const auto& y=b.geometry->source->face_uses()[z.value];
        if(&ComplexAccess::get(x.curve)!=&ComplexAccess::get(y.curve))continue;
        if(std::find(out.begin(),out.end(),x.curve.id().value)==out.end()){b.queue(1);out.push_back(x.curve.id().value);}
    }
    return out;
}
bool common_point(MotherBuilder& b,std::size_t first,std::size_t second){
    const auto& s=b.source.source();for(auto a:s.faces()[first].point_uses)for(auto z:s.faces()[second].point_uses){charge_node();if(s.point_uses()[a.ordinal()].feature==s.point_uses()[z.ordinal()].feature)return true;}
    return false;
}
}
void mother_faces(MotherBuilder& b){
    mother_check(b.work);auto& c=*b.geometry;const auto& source=b.source.source();const auto n=source.faces().size();
    b.queue(n);b.face_uses.resize(n);
    const auto& uses=c.source->face_uses();mother_record(b.work,mother_sum(uses.size(),uses.size()));c.source_use_face.resize(uses.size());c.source_use_visible.assign(uses.size(),false);
    for(std::size_t ordinal=0;ordinal<uses.size();++ordinal){
        const auto& use=uses[ordinal];
        mother_require(use.id.value==ordinal,"MOTHER_USE_OWNER","actual source use IDs must be complete and unique");
        bool found=false;for(std::size_t face=0;face<n;++face){
            charge_node();if(&BoundaryAccess::get(use.face)!=&BoundaryAccess::get(c.source_faces[face]))continue;
            mother_require(!found,"MOTHER_USE_OWNER","one actual source use cannot belong to two geometric pieces");found=true;b.queue(1);b.face_uses[face].push_back(use.id);
        }
        mother_require(found,"MOTHER_USE_OWNER","actual complete source use lost its finite face owner");
    }
    std::map<std::string,std::vector<std::size_t>,KeyLess> groups;
    b.queue(n);std::vector<std::size_t> parent(n);for(std::size_t i=0;i<n;++i)parent[i]=i;
    auto find=[&](std::size_t i){while(parent[i]!=i){charge_node();i=parent[i];}return i;};
    for(std::size_t i=0;i<n;++i){
        charge_node();if(b.source.faces()[i].disposition!=SubblockFaceDisposition::Retained)continue;
        auto key=candidate(b,i);auto at=groups.find(key);
        if(at==groups.end()){b.queue(1);mother_string(b.work,key);at=groups.emplace(std::move(key),std::vector<std::size_t>{}).first;}
        b.queue(1);at->second.push_back(i);
    }
    for(const auto& group:groups)for(std::size_t i=0;i<group.second.size();++i)for(std::size_t j=i+1;j<group.second.size();++j){
        if(b.public_options){
            const auto* capacity=b.public_options->join_capacity;
            b.limit(mother_sum(b.mapping->compatible_pairs.size(),1),capacity?capacity->candidates:
                b.public_options->policy.boundary.maximum_candidates,"COMPLEX_CANDIDATE_BUDGET");
        }
        charge_node();const auto first=group.second[i],second=group.second[j];b.relation(1);b.mapping->compatible_pairs.push_back({first,second});
        auto common=common_curves(b,first,second);
        if(common.empty()){
            if(common_point(b,first,second)){b.relation(1);b.mapping->point_only_pairs.push_back({first,second});}
            continue;
        }
        for(auto curve:common){auto proof=mother_seam(b,first,second,curve);mother_record(b.work,1);c.seams.push_back(std::move(proof));}
        b.relation(1);b.mapping->glue_pairs.push_back({first,second});auto a=find(first),z=find(second);if(a!=z)parent[std::max(a,z)]=std::min(a,z);
    }
    std::map<std::size_t,std::size_t> components;
    for(std::size_t i=0;i<n;++i){
        if(b.source.faces()[i].disposition!=SubblockFaceDisposition::Retained)continue;
        charge_node();const auto root=find(i);auto found=components.find(root);
        if(found==components.end()){
            b.limit(mother_sum(c.faces.size(),1),b.request.limits.faces,"MOTHER_FACE_BUDGET");b.queue(1);mother_record(b.work,2);found=components.emplace(root,c.faces.size()).first;
            const auto& source_face=source.faces()[i];const auto& source_sides=b.source.faces()[i].sides;
            MotherFaceGeometry geometry;mother_record(b.work,32);geometry.finite.key="mother-face:"+std::to_string(c.faces.size());geometry.source_zero=source_face.role==FaceRole::MaterialInterface;
            if(geometry.source_zero)geometry.finite.source=0;else geometry.root_plane=root_plane(source_face.geometry,c);
            for(int a=0;a<3;++a){mother_string(b.work,c.root.lower[a]);mother_string(b.work,c.root.upper[a]);geometry.finite.lower[a]=c.root.lower[a];geometry.finite.upper[a]=c.root.upper[a];}
            MotherFaceAnnotation annotation;annotation.role=source_face.role;
            if(source_face.direction.source)mother_string(b.work,source_face.direction.source->value);
            annotation.direction=source_face.direction;
            mother_record(b.work,source_face.surface_tags.size());for(const auto& tag:source_face.surface_tags){mother_string(b.work,tag.value);annotation.tags.push_back(tag);}
            for(int side=0;side<2;++side){annotation.volumes[side]=source_sides[side].body;annotation.sigma[side]=source_sides[side].original.sigma;geometry.finite.layers[side]=source_sides[side].body;}
            c.faces.push_back(std::move(geometry));b.annotations.push_back(std::move(annotation));
        }
        const auto face=found->second;b.relation(1);c.faces[face].children.push_back(i);c.face_parent[i]=face;b.mapping->face_to_parent[i]=face;
        for(auto use:b.face_uses[i]){c.source_use_face[use.value]=face;c.source_use_visible[use.value]=true;}
    }
    // Cancel only the exact two-sided occurrences certified above. Other uses
    // of the same source feature remain, including on different parent faces.
    for(const auto& seam:c.seams){
        mother_require(c.face_parent[seam.first]==c.face_parent[seam.second],"MOTHER_SEAM_COMPONENT","certified neighbor pieces must have the same final mother face");
        for(const auto& side:seam.occurrences)for(auto use:side){charge_node();mother_require(c.source_use_visible[use.value],"MOTHER_SEAM_SECTOR_UNRESOLVED","an actual source sector cannot be consumed twice");c.source_use_visible[use.value]=false;}
    }
    mother_record(b.work,c.source->curves().size());c.curve_uses.resize(c.source->curves().size());
    for(const auto& use:uses){
        charge_node();if(!c.source_use_visible[use.id.value])continue;
        mother_require(c.source_use_face[use.id.value].has_value(),"MOTHER_USE_OWNER","retained occurrence needs its actual mother face");
        const auto curve=use.curve.id().value;mother_record(b.work,2);c.curve_faces[curve].push_back(*c.source_use_face[use.id.value]);c.curve_uses[curve].push_back(use.id);
    }
    height_profile::retain(c);
}
}

// 2026-12-25 16:35 +0800 | Kunpeng Zhong | edit (Codex-assisted)
