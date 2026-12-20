// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_active_material_faces.hpp"
#include "cylindrical_ml_detail.hpp"
#include "finite_direction_query_detail.hpp"
#include "implicit_logic_detail.hpp"
#include <algorithm>
#include <map>
#include <type_traits>

namespace algoplasma::geometry::implicit {
namespace {
using PairKey=std::pair<std::string_view,std::string_view>;

PairKey material_key(const MaterialId& a,const MaterialId& b)noexcept{
    return a<b?PairKey{a.value,b.value}:PairKey{b.value,a.value};
}
}

namespace detail {
namespace {
using Body=HierarchyFragmentRecord;

[[noreturn]] void relay(const Diagnostic& diagnostic){
    fail(diagnostic.code,diagnostic.message,diagnostic.location);
}
template<class T>T checked(Result<T> result){
    if(!result)relay(result.diagnostics.front());
    return std::move(*result.value);
}
void require(bool valid,const char* message,const std::string& location){
    if(!valid)fail("CYLINDRICAL_ML_ACTIVE_MATERIAL_FACE",message,location);
}
bool covered(const HierarchyLevel& level,const Body& body){
    return level.cells().at(body.cell).covered;
}
const Body& active_body(const CylindricalMLHierarchy& hierarchy,const HierarchyFragmentAddress& end,const std::string& where){
    const auto* level=checked(hierarchy.level(end.layer.ml));
    const auto* body=checked(level->fragment(end.fragment));
    require(level->layer().mg==end.layer.mg&&!covered(*level,*body),
        "material interface endpoint must be an actual active body in its own layer",where);
    return *body;
}

std::vector<const Body*> index_active_roots(const HierarchyLevel& level,const ImplicitTopologySnapshot& source){
    charge_record(source.fragments().size());
    std::vector<const Body*> bodies(source.fragments().size());
    for(const auto& body:level.fragments()){
        charge_node();
        if(covered(level,body))continue;
        require(body.roots.size()==1&&body.children.empty(),
            "each direct body needs its unique native source root",source.identity_key());
        const auto& root=body.roots.front();
        const auto* fragment=checked(source.fragment(root.fragment));
        auto& owner=bodies[fragment->id.ordinal()];
        require(!owner&&fragment->material==body.material,
            "a native active root needs exactly one matching formal owner",source.identity_key());
        owner=&body;
    }
    for(const auto* body:bodies){
        charge_node();
        require(body,"a native active volume is missing its formal owner",source.identity_key());
    }
    return bodies;
}

template<class Address>
std::vector<const Body*> index_window_roots(const HierarchyLevel& level,const ImplicitTopologySnapshot& source,
    const std::vector<Address>& addresses){
    const auto layer=level.layer();
    const auto& fragments=level.fragments();
    require(addresses.size()==source.fragments().size(),"active window needs one formal address for each original body",source.identity_key());
    charge_record(addresses.size());
    std::vector<const Body*> owners;
    owners.reserve(addresses.size());
    for(std::size_t i=0;i<addresses.size();++i){
        charge_node();
        const auto& id=[&]() -> const HierarchyFragmentId& {
            if constexpr(std::is_same_v<Address,HierarchyFragmentId>)return addresses[i];
            else {
                const auto& end=addresses[i];
                require(end.layer.ml==layer.ml&&end.layer.mg==layer.mg,
                    "an original window address must refer to its actual physical layer",source.identity_key());
                return end.fragment;
            }
        }();
        const auto& native=source.fragments()[i];
        const auto row=id.ordinal();
        require(row<fragments.size(),
            "an original window address must refer to its actual physical layer",source.identity_key());
        const auto& body=fragments[row];
        const auto& cell=level.cells().at(body.cell);
        require(body.id==id&&!cell.covered&&cell.key==native.volume.scope().cell&&body.children.empty()&&
            body.roots.size()==1&&body.roots.front().fragment==native.id&&body.material==native.material,
            "an original window body must map to its matching direct active fragment",source.identity_key());
        owners.push_back(&body);
    }
    return owners;
}

std::vector<SurfaceTag> cross_layer_tags(const CylindricalMLHierarchyPiece& piece,
    const std::array<const Body*,2>& bodies,AnalysisWork& work){
    auto bindings=checked(finite_direction_bindings_with_work(piece.direction,work));
    if(bindings.state!=GeometryQueryState::Complete&&!bindings.diagnostics.empty())relay(bindings.diagnostics.front());
    require(bindings.state==GeometryQueryState::Complete&&!bindings.sources.empty(),
        "a common material face needs its effective finite source directions",piece.geometry.key());
    std::vector<SurfaceTag> tags;
    for(const auto& binding:bindings.sources){
        charge_node();
        require(binding.source.effective()&&(binding.source_to_face_sign==1||binding.source_to_face_sign==-1),
            "a material tag needs an effective source with an oriented physical reference",piece.geometry.key());
        const auto minus=piece.sides[0].original.sigma==binding.source_to_face_sign?0u:1u;
        auto matches=checked(surfaces_with_work(binding.source.definition(),binding.source.source(),
            bodies[minus]->material,bodies[1-minus]->material,work));
        if(!matches.complete)relay(matches.diagnostics.front());
        for(auto& tag:matches.tags){
            const auto present=std::any_of(tags.begin(),tags.end(),[&](const auto& prior){
                charge_comparison();return prior==tag;
            });
            if(!present){
                charge_record(1+tag.value.size());
                tags.push_back(std::move(tag));
            }
        }
    }
    return tags;
}
}
} // namespace detail

struct CylindricalActiveMaterialInterfaceIndex::Data {
    explicit Data(const CylindricalMLHierarchy& source):hierarchy(source){}

    struct Selection {
        std::vector<std::size_t> rows;
        std::map<std::string,std::vector<std::size_t>,std::less<>> by_tag;
    };
    CylindricalMLHierarchy hierarchy;
    std::vector<CylindricalActiveMaterialFace> faces;
    // Pair keys borrow strings from the immutable hierarchy owned by this data.
    std::map<PairKey,Selection> by_material;
    AnalysisConsumption used;
};

namespace detail {
struct CylindricalActiveMaterialInterfaceIndexAccess {
    using Data=CylindricalActiveMaterialInterfaceIndex::Data;
    static CylindricalActiveMaterialInterfaceIndex publish(Data&& data){
        return CylindricalActiveMaterialInterfaceIndex(std::make_shared<const Data>(std::move(data)));
    }
};

Result<CylindricalActiveMaterialFaces> index_cylindrical_active_material_faces_with_work(
    const CylindricalMLHierarchy& hierarchy,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)relay(*work.failure);
        const auto before=work.used;
        const auto& data=CylindricalMLAccess::data(hierarchy);
        CylindricalActiveMaterialInterfaceIndexAccess::Data result(hierarchy);
        const auto append=[&](const std::array<const Body*,2>& bodies,const std::array<LayerKey,2>& layers,
            const std::array<int,2>& sigmas,const GeometricFaceRef& geometry,const FiniteFaceDirectionRef& direction,
            std::vector<SurfaceTag> tags,std::variant<ImplicitFaceId,std::size_t> origin){
            require(bodies[0]->material!=bodies[1]->material&&(sigmas[0]==1||sigmas[0]==-1)&&sigmas[0]==-sigmas[1],
                "an active EB needs two different materials and opposite physical incidences",geometry.key());
            const auto key=material_key(bodies[0]->material,bodies[1]->material);
            auto selection=result.by_material.find(key);
            if(selection==result.by_material.end()){
                charge_record();
                selection=result.by_material.try_emplace(key).first;
            }
            const auto row=result.faces.size();
            charge_record(2);
            selection->second.rows.push_back(row);
            for(const auto& tag:tags){
                charge_node();
                auto& buckets=selection->second.by_tag;
                auto found=buckets.find(tag.value);
                if(found==buckets.end()){
                    charge_record(1+tag.value.size());
                    found=buckets.try_emplace(tag.value).first;
                }
                charge_record();
                found->second.push_back(row);
            }
            const auto side=[&](std::size_t i){
                charge_record(1+bodies[i]->material.value.size());
                return CylindricalActiveMaterialSide{{layers[i],bodies[i]->id},bodies[i]->material,sigmas[i]};
            };
            result.faces.push_back({{side(0),side(1)},geometry,direction,std::move(tags),std::move(origin)});
        };
        const auto append_native=[&](const HierarchyLevel& level,const ImplicitTopologySnapshot& source,const std::vector<const Body*>& active){
            for(const auto& face:source.faces()){
                charge_node();
                if(face.role!=FaceRole::MaterialInterface)continue;
                const auto side=[&](std::size_t s){
                    require(face.sides[s].fragment.has_value(),"an original active EB needs both true source sides",face.geometry.key());
                    return active[checked(source.fragment(*face.sides[s].fragment))->id.ordinal()];
                };
                for(const auto& tag:face.surface_tags)charge_record(1+tag.value.size());
                append({side(0),side(1)},{level.layer(),level.layer()},{face.sides[0].sigma,face.sides[1].sigma},
                    face.geometry,checked(source.finite_direction(face.id)),face.surface_tags,face.id);
            }
        };
        // Retain the original singleton enumeration and allowance. A layer
        // with several active windows uses the already certified body map.
        std::size_t band_singletons=0;
        if(data.band_sources)for(std::size_t i=0;i<data.levels.size();++i)
            band_singletons+=data.sources[i].has_value()&&data.band_sources->host_side(data.levels[i].layer().ml).has_value();
        const bool multiple=data.band_sources&&data.band_sources->windows().size()!=band_singletons;
        for(std::size_t i=0;i<data.levels.size();++i){
            charge_node();
            const auto& level=data.levels[i];
            if(i==0&&!data.top_windows.empty()){
                for(const auto& window:data.top_windows){
                    charge_node();
                    append_native(level,window.snapshot,index_window_roots(level,window.snapshot,window.bodies));
                }
                continue;
            }
            const auto side=multiple?data.band_sources->host_side(level.layer().ml):std::nullopt;
            if(!side){
                if(data.sources[i])append_native(level,*data.sources[i],index_active_roots(level,*data.sources[i]));
                continue;
            }
            const auto& windows=data.band_sources->windows();
            for(std::size_t w=0;w<windows.size();++w){
                charge_node();
                const auto& window=windows[w];
                if(window.scope.fine.has_value()!=(*side==1))continue;
                append_native(level,window.snapshot,index_window_roots(level,window.snapshot,data.band_active.at(w)));
            }
        }
        for(std::size_t i=0;i<data.pieces.size();++i){
            charge_node();
            const auto& piece=data.pieces[i];
            if(piece.role!=FaceRole::MaterialInterface)continue;
            const auto& a=piece.sides[0];
            const auto& b=piece.sides[1];
            const std::array<const Body*,2> bodies{&active_body(hierarchy,a.active,piece.geometry.key()),
                &active_body(hierarchy,b.active,piece.geometry.key())};
            append(bodies,{a.active.layer,b.active.layer},{a.original.sigma,b.original.sigma},
                piece.geometry,piece.direction,cross_layer_tags(piece,bodies,work),i);
        }
        result.used=difference(work.used,before);
        return success(CylindricalActiveMaterialInterfaceIndexAccess::publish(std::move(result)));
    }catch(const Failure& error){return failure<CylindricalActiveMaterialFaces>(error);}
}

Result<CylindricalActiveMaterialFaces> index_cylindrical_active_material_faces(
    const CylindricalMLHierarchy& hierarchy,const AnalysisBudget& budget){
    return build_active_material_interface_index(hierarchy,budget);
}
} // namespace detail

Result<CylindricalActiveMaterialInterfaceIndex> build_active_material_interface_index(
    const CylindricalMLHierarchy& hierarchy,const AnalysisBudget& budget){
    detail::AnalysisWork work{budget,{}};
    return detail::index_cylindrical_active_material_faces_with_work(hierarchy,work);
}

const CylindricalMLHierarchy& CylindricalActiveMaterialInterfaceIndex::hierarchy()const noexcept{return data_->hierarchy;}
const std::vector<CylindricalActiveMaterialFace>& CylindricalActiveMaterialInterfaceIndex::faces()const noexcept{return data_->faces;}
const AnalysisConsumption& CylindricalActiveMaterialInterfaceIndex::consumption()const noexcept{return data_->used;}

const std::vector<std::size_t>& CylindricalActiveMaterialInterfaceIndex::select(const MaterialId& a,const MaterialId& b,
    std::optional<std::string_view> tag)const noexcept{
    static const std::vector<std::size_t> empty;
    const auto found=data_->by_material.find(material_key(a,b));
    if(found==data_->by_material.end())return empty;
    if(!tag)return found->second.rows;
    const auto selected=found->second.by_tag.find(*tag);
    return selected==found->second.by_tag.end()?empty:selected->second;
}

Result<OutwardNormalQuery> CylindricalActiveMaterialFace::outward_normals(std::size_t side,const ExactPhysicalPoint& point,
    NormalQueryRequest request)const{
    if(side>=sides.size())return {std::nullopt,{{"FINITE_INCIDENCE_SIDE","active material face side is outside its pair",geometry.key()}}};
    return detail::finite_outward_normals(direction,sides[side].sigma,point,std::move(request));
}
}

// 2026-12-04 23:39 +08:00 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-04 23:46 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:42 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 00:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:00 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 15:12 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-05 16:15 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
