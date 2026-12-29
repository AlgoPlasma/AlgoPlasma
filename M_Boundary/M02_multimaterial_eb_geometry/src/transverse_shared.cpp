// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
    void transverse_shared(TransverseBuilder& b){
        auto& c=*b.context;
        auto& w=b.w();
        std::map<CellKey,std::size_t> index;
        for(std::size_t ci=0;ci<c.cells.size();++ci){
            w.record(16);
            index.emplace(c.cells[ci].key,ci);
        }
        for(std::size_t ci=0;ci<c.cells.size();++ci)for(unsigned axis=0;axis<3;++axis){
            auto next=c.cells[ci].key;
            if(next.index[axis]+1==b.request.grid.first_cell[axis]+static_cast<std::int64_t>(c.grid.cell_shape[axis]))continue;
            ++next.index[axis];
            TransverseShared shared;
            shared.cells={
                ci,index.at(next)
            };
            shared.face={
                next.grid,next.version,next.layer,static_cast<int>(axis),next.index[axis],{
                }
            };
            unsigned t=0;
            for(unsigned a=0;a<3;++a)if(a!=axis)shared.face.tangent_index[t++]=next.index[a];
            w.record(24);
            c.shared.push_back(std::move(shared));
        }
        std::sort(c.shared.begin(),c.shared.end(),[&](const auto& a,const auto& z){
            w.comparison();return a.face<z.face;
        });
        w.record(w.product(c.shared.size(),8));
        std::vector<TransversePlaneResult> results(c.shared.size());
        transverse_stage(b,c.shared.size(),b.execution->faces,[&](std::size_t i,AnalysisWork& work){
            const auto& shared=c.shared[i];results[i]=transverse_physical_plane(b,shared.face,{
                shared.cells[0],shared.cells[1]
            },work);
        });
        for(std::size_t i=0;i<results.size();++i){
            auto first=c.faces.size();
            transverse_append_plane(b,std::move(results[i]));
            for(std::size_t face=first;face<c.faces.size();++face){
                b.relation();
                c.shared[i].pieces.push_back(face);
            }
        }
    }
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
