// SPDX-License-Identifier: GPL-3.0-only
#include "material_connectivity_detail.hpp"
#include "quadratic_connectivity.hpp"
#include "convex_connectivity.hpp"
#include <stdexcept>

namespace algoplasma::geometry::implicit {
namespace detail {
std::size_t ConnectivityData::row(LocalIndex p)const{
    auto n=grid.cell_shape;
    n[runs.axis]=runs.cell_repeats.size();
    return (p[0]*n[1]+p[1])*n[2]+p[2];
}
LocalIndex ConnectivityData::index(std::size_t row)const{
    auto n=grid.cell_shape;
    n[runs.axis]=runs.cell_repeats.size();
    return {row/n[2]/n[1],(row/n[2])%n[1],row%n[2]};
}
LocalIndex ConnectivityData::checked(ConnectivityIndex cell)const{
    LocalIndex p;
    for(int a=0;a<3;++a){
        const auto first=grid.original.first_cell[a];
        if(cell[a]<first||cell[a]>=first+static_cast<std::int64_t>(grid.cell_shape[a]))
            throw std::out_of_range("material connectivity cell");
        p[a]=static_cast<std::size_t>(cell[a]-first);
    }
    return p;
}
}

CellFragments::CellFragments(const detail::ConnectivityData* data,ConnectivityIndex cell,
        std::size_t first,std::size_t count):data_(data),cell_(cell),first_(first),count_(count){}
ConnectivityFragment CellFragments::operator[](std::size_t local)const{
    if(local>=count_)throw std::out_of_range("material connectivity local fragment");
    const auto slot=count_==1?first_:(data_->quadratic?std::size_t(local>=first_):data_->multiple[first_+local]);
    const auto& label=data_->labels[slot];
    return {{cell_,local},*label.material,label.confirmed_regions};
}
MaterialConnectivity::MaterialConnectivity(std::shared_ptr<const detail::ConnectivityData> data)
    :data_(std::move(data)){}
const CartesianGrid3& MaterialConnectivity::grid()const noexcept{return data_->grid.original;}
const ConnectivityStatistics& MaterialConnectivity::statistics()const noexcept{return data_->stats;}
CellFragments MaterialConnectivity::fragments_at(ConnectivityIndex cell)const{
    auto p=data_->checked(cell);
    if(data_->uniform)return {data_.get(),cell,0,1};
    if(data_->quadratic){
        const auto view=detail::quadratic_cell(*data_->quadratic,p);
        return {data_.get(),cell,view.first,view.count};
    }
    const auto& runs=data_->runs;
    p[runs.axis]=runs.cells[p[runs.axis]];
    const auto row=data_->row(p);
    const auto record=data_->convex?data_->convex->cell(row):data_->cells[row];
    return {data_.get(),cell,record.first,record.count};
}

void MaterialConnectivity::walk(const FragmentAddress* body,void* context,Callback callback)const{
    static const std::vector<SurfaceTag> empty;
    // The visitor may reassign the public handle while this walk is active.
    const auto keep_alive=data_;
    const auto& data=*keep_alive;
    if(data.quadratic){
        detail::walk_quadratic(data,body,context,callback);
        return;
    }
    const auto& runs=data.runs;
    const auto& n=data.grid.cell_shape;
    const auto& first=data.grid.original.first_cell;
    const auto emit=[&](const ConnectivityFace& face){
        if(!body){callback(context,face,0);return;}
        for(unsigned side=0;side<2;++side){
            const auto& owner=face.sides[side];
            if(owner&&owner->local==body->local&&owner->cell==body->cell)callback(context,face,side);
        }
    };
    const auto visit=[&](detail::LocalIndex p){
        auto rep=p;
        if(!data.uniform)rep[runs.axis]=runs.cells[p[runs.axis]];
        const auto row=data.uniform?0:data.row(rep);
        const auto cell=data.convex?data.convex->cell(row):data.cells[row];
        if(body&&body->local>=cell.count)throw std::out_of_range("material connectivity local fragment");
        auto physical=first;
        for(int a=0;a<3;++a)physical[a]+=static_cast<std::int64_t>(p[a]);
        const auto faces=[&](int axis,bool high){
            auto anchor=physical;
            // Compute addresses on the real grid. An interior knot in a
            // repeated run can point to a different representative cell.
            if(high)++anchor[axis];
            const bool lower=axis==3||p[axis]+high>0;
            const bool upper=axis==3||p[axis]+high<n[axis];
            auto low=anchor;
            if(axis!=3&&lower)--low[axis];
            std::array<std::optional<FragmentAddress>,2> sides{};
            if(lower)sides[0]=FragmentAddress{low,0};
            if(upper)sides[1]=FragmentAddress{anchor,0};
            const auto slot=data.face_slot(p,rep,cell.derived,axis,high);
            if(slot.implicit){
                const auto role=lower&&upper?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior;
                emit({{anchor,axis,0},role,sides,nullptr,empty});
                return;
            }
            const auto& group=data.exceptions.at({slot.key,axis});
            for(std::size_t local=0;local<group.size();++local){
                const auto& stored=group[local];
                auto owners=sides;
                if(stored.reversed)std::swap(owners[0],owners[1]);
                for(unsigned s=0;s<2;++s)if(owners[s])owners[s]->local=stored.local[s];
                const SourceId* source=nullptr;
                if(stored.role==FaceRole::MaterialInterface){
                    if(data.convex)source=&data.convex->source;
                    else{
                        const auto& g=*data.geometry;
                        source=&detail::sweep_patch_source(g,g.patches[stored.patches.front()]);
                    }
                }
                emit({{anchor,axis,local},stored.role,owners,source,
                      source?data.surfaces[stored.surface].tags:empty});
            }
        };
        for(int a=0;a<3;++a){
            if(body||!p[a])faces(a,false);
            faces(a,true);
        }
        if(cell.special&64)faces(3,false);
    };
    if(body){visit(data.checked(body->cell));return;}
    for(std::size_t i=0;i<n[0];++i)
        for(std::size_t j=0;j<n[1];++j)
            for(std::size_t k=0;k<n[2];++k)visit({i,j,k});
}
} // namespace algoplasma::geometry::implicit

// 2026-12-17 15:44 +0800 | Kunpeng Zhong | create (Codex-assisted)
// 2026-12-17 15:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-17 15:58 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-17 16:25 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-19 23:51 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 00:13 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:54 +0800 | Kunpeng Zhong | edit (Codex-assisted)
