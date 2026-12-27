// SPDX-License-Identifier: GPL-3.0-only
#include "moments_detail.hpp"

namespace algoplasma::geometry::implicit {
using detail::MomentAccess;
namespace {
template<class T> Result<T> invalid(const char* code,const char* message){
    return {std::nullopt,{{code,message,"moment lookup"}}};
}
template<std::size_t D> std::optional<std::size_t> index(std::array<unsigned,D> a,unsigned degree){
    detail::Power p{};
    for(unsigned i=0;i<D;++i){
        if(a[i]>degree)return {};
        degree-=a[i];
        p[i]=a[i];
    }
    return detail::offset(D,p);
}
std::size_t row(const detail::MomentTable&,std::size_t i){return i;}
template<class Tag> std::size_t row(const detail::MomentTable& t,const ImplicitId<Tag>& id){
    const auto* owner=id.namespace_key();
    return owner&&t.identity&&(owner==t.identity||*owner==*t.identity)?id.ordinal():std::size_t(-1);
}
}

template<std::size_t D> std::array<double,D> VolumeMoments<D>::center()const noexcept{return center_;}
template<std::size_t D> std::array<double,D> FaceMoments<D>::center()const noexcept{return center_;}
template<std::size_t D> Result<double> VolumeMoments<D>::at(std::array<unsigned,D> a)const{
    auto i=index(a,(tensor_?tensor_->degrees:data_->requested).volume);
    if(!i)return invalid<double>("MOMENT_DEGREE","volume degree was not requested");
    if constexpr(D==3)if(tensor_)return {tensor_->read(-1,position_,a,*i),{}};
    return {data_->scalar[*i],{}};
}
template<std::size_t D> Result<double> FaceMoments<D>::area(std::array<unsigned,D> a)const{
    auto i=index(a,(tensor_?tensor_->degrees:data_->requested).area);
    if(!i)return invalid<double>("MOMENT_DEGREE","surface degree was not requested");
    if constexpr(D==3)if(tensor_)return {tensor_->read(axis_,position_,a,*i),{}};
    return {data_->scalar[*i],{}};
}
template<std::size_t D> Result<std::array<double,3>> FaceMoments<D>::normal(std::array<unsigned,D> a)const{
    auto i=index(a,(tensor_?tensor_->degrees:data_->requested).normal);
    if(!i)return invalid<std::array<double,3>>("MOMENT_DEGREE","normal degree was not requested");
    if constexpr(D==3)if(tensor_){
        std::array<double,3> normal{};
        normal[axis_]=tensor_->read(axis_,position_,a,*i);
        return {normal,{}};
    }
    return {data_->vector(*i),{}};
}
template<class View> Result<View> MomentAccess::read(const std::vector<detail::MomentPair>& v,std::size_t i,unsigned family){
    if(i>=v.size())return invalid<View>("MOMENT_ADDRESS","entity does not belong to this moment table");
    if(!v[i][family])return invalid<View>("MOMENT_FAMILY","coordinate family was not prepared");
    View result(v[i][family]);
    std::copy_n(v[i][family]->center.begin(),result.center_.size(),result.center_.begin());
    return {std::move(result),{}};
}

template<class View> Result<View> MomentAccess::cartesian(const detail::MomentTable& t,
                                                           const detail::Key& key,unsigned family){
    auto missing=[](){return invalid<View>("MOMENT_ADDRESS","entity does not belong to this moment table");};
    const auto& rows=*t.cartesian;
    const auto& [anchor,axis,local]=key;
    if(axis < -1 || axis>3)return missing();
    auto found=rows.exceptions.find(key);
    if(found!=rows.exceptions.end()){
        if(family)return invalid<View>("MOMENT_FAMILY","coordinate family was not prepared");
        View result(found->second[0]);
        std::copy_n(found->second[0]->center.begin(),result.center_.size(),result.center_.begin());
        return {std::move(result),{}};
    }
    if(local||axis==3)return missing();
    std::array<std::size_t,3> position{};
    std::array<double,3> center{};
    for(int d=0;d<3;++d){
        const auto& a=rows.regular->grid[d][axis==d];
        // Unsigned difference avoids signed overflow for foreign keys.
        const auto i=std::uint64_t(anchor[d])-std::uint64_t(rows.first[d]);
        if(i>=a.size())return missing();
        position[d]=i;
        center[d]=a[i].center;
    }
    if(family)return invalid<View>("MOMENT_FAMILY","coordinate family was not prepared");
    View result(nullptr);
    result.tensor_=rows.regular;
    result.position_=position;
    if constexpr(std::is_same_v<View,FaceMoments<3>>)result.axis_=axis;
    std::copy_n(center.begin(),result.center_.size(),result.center_.begin());
    return {std::move(result),{}};
}
template<class G> const MomentReport& PreparedMoments<G>::report()const noexcept{return table_->report;}
template<class G> const MomentRequest& PreparedMoments<G>::request()const noexcept{return table_->request;}
template<class G> Result<VolumeMoments<3>> PreparedMoments<G>::volume(Body id)const{
    if constexpr(compact){
        return MomentAccess::cartesian<VolumeMoments<3>>(*table_,{id.cell,-1,id.local},0);
    }else return MomentAccess::read<VolumeMoments<3>>(table_->volumes,row(*table_,id),0);
}
template<class G> Result<VolumeMoments<2>> PreparedMoments<G>::rz_volume(Body id)const{
    if constexpr(compact){
        return MomentAccess::cartesian<VolumeMoments<2>>(*table_,{id.cell,-1,id.local},1);
    }else return MomentAccess::read<VolumeMoments<2>>(table_->volumes,row(*table_,id),1);
}
template<class G> Result<FaceMoments<3>> PreparedMoments<G>::face(Face id)const{
    if constexpr(compact){
        if(id.axis<0)return invalid<FaceMoments<3>>("MOMENT_ADDRESS","invalid compact face axis");
        return MomentAccess::cartesian<FaceMoments<3>>(*table_,{id.anchor,id.axis,id.local},0);
    }else return MomentAccess::read<FaceMoments<3>>(table_->faces,row(*table_,id),0);
}
template<class G> Result<FaceMoments<2>> PreparedMoments<G>::rz_face(Face id)const{
    if constexpr(compact){
        if(id.axis<0)return invalid<FaceMoments<2>>("MOMENT_ADDRESS","invalid compact face axis");
        return MomentAccess::cartesian<FaceMoments<2>>(*table_,{id.anchor,id.axis,id.local},1);
    }else return MomentAccess::read<FaceMoments<2>>(table_->faces,row(*table_,id),1);
}
template<class G> const MomentReport& PreparedHierarchy<G>::report()const noexcept{return table_->report;}
template<class G> Result<LayerMoments> PreparedHierarchy<G>::level(unsigned ml)const{
    const auto it=table_->levels.find(ml);
    if(it==table_->levels.end())return invalid<LayerMoments>("MOMENT_LAYER","unknown ML");
    return {it->second,{}};
}
template<class G> Result<FaceMoments<3>> PreparedHierarchy<G>::interface_piece(std::size_t i)const{
    return MomentAccess::read<FaceMoments<3>>(table_->pieces,i,0);
}
template<class G> Result<FaceMoments<2>> PreparedHierarchy<G>::rz_interface_piece(std::size_t i)const{
    return MomentAccess::read<FaceMoments<2>>(table_->pieces,i,1);
}
namespace {
template<std::size_t D>
Result<FaceMoments<D>> active(const detail::MomentStack& t,const std::variant<ImplicitFaceId,std::size_t>& origin){
    constexpr unsigned family=D==3?0:1;
    if(auto i=std::get_if<std::size_t>(&origin)){
        if(*i>=t.material.size()||!t.material[*i])
            return invalid<FaceMoments<D>>("MOMENT_ADDRESS","unknown active material piece");
        return MomentAccess::read<FaceMoments<D>>(t.pieces,*i,family);
    }
    const auto& face=std::get<ImplicitFaceId>(origin);
    if(face.valid()){
        auto it=t.active.find({*face.namespace_key(),face.ordinal()});
        if(it!=t.active.end()){
            auto [ml,row]=it->second;
            return MomentAccess::read<FaceMoments<D>>(MomentAccess::table(t.levels.at(ml)).faces,row,family);
        }
    }
    return invalid<FaceMoments<D>>("MOMENT_ADDRESS","unknown active material face");
}
}
template<class G> Result<FaceMoments<3>> PreparedHierarchy<G>::active_face(const Origin& o)const{
    return active<3>(*table_,o);
}
template<class G> Result<FaceMoments<2>> PreparedHierarchy<G>::rz_active_face(const Origin& o)const{
    return active<2>(*table_,o);
}
template class VolumeMoments<2>;
template class VolumeMoments<3>;
template class FaceMoments<2>;
template class FaceMoments<3>;
template class PreparedMoments<MaterialConnectivity>;
template class PreparedMoments<ImplicitTopologySnapshot>;
template class PreparedMoments<HierarchyLevel>;
template class PreparedHierarchy<CartesianMLHierarchy>;
template class PreparedHierarchy<CylindricalMLHierarchy>;
template class PreparedHierarchy<MLMaterialTopology>;
template class PreparedHierarchy<CylindricalMLMaterialTopology>;
} // namespace algoplasma::geometry::implicit

// 2026-12-25 18:15 +0800 | Kunpeng Zhong | create (Codex-assisted)
