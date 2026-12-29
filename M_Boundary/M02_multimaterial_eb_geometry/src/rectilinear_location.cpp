// SPDX-License-Identifier: GPL-3.0-only
#include "rectilinear_geometry.hpp"
#include "connectivity_location.hpp"

namespace algoplasma::geometry::implicit::detail {
void locate_rectilinear(ConnectivityLocation& at){
    const auto& data=at.data;
    const auto& g=*data.rectilinear;
    const auto row=data.row(at.index);
    const auto& cell=data.cells[row];
    auto& w=at.w;
    const auto contains=[&](LocalIndex lower,unsigned axis){
        for(unsigned a=0;a<3;++a){
            const auto& knots=g.knots[a];
            const auto x=w.derived(knots.at(lower[a]));
            w.comparison();
            if(a==axis){
                if(at.point[a]!=x)return false;
            }else{
                w.comparison();
                if(at.point[a]<x||at.point[a]>w.derived(knots.at(lower[a]+1)))return false;
            }
        }
        return true;
    };
    if(cell.count==1)at.volume(0);
    else{
        w.record(cell.count);
        std::vector<bool> seen(cell.count);
        for(const auto& brick:g.cuts.at(row)){
            w.node();
            if(!seen[brick.fragment]&&contains(brick.corner,3))seen[brick.fragment]=true;
        }
        for(std::size_t i=0;i<seen.size();++i)if(seen[i])at.volume(i);
    }
    for(unsigned side=0;side<=6;++side){
        if(side==6?!(cell.special&64):!(at.walls&(1u<<side)))continue;
        const auto slot=data.face_slot(at.index,at.index,cell.derived,side/2,side%2);
        if(slot.implicit){at.face(side,0);continue;}
        const auto& group=data.exceptions.at({slot.key,side/2});
        for(std::size_t local=0;local<group.size();++local){
            const auto& face=group[local];
            ConnectivityFaceHit* hit=nullptr;
            unsigned directions=0;
            for(auto index:face.patches){
                w.node();
                const auto& tile=g.tiles.at(index);
                if(!contains(tile.corner,tile.axis))continue;
                if(face.role!=FaceRole::MaterialInterface){at.face(side,local);break;}
                if(!hit)hit=&at.face(side,local,&g.sources.at(face.surface));
                // A crease can expose several signed coordinate rays. An
                // inactive analysis seam cannot add a duplicate branch.
                const auto bit=1u<<(2*tile.axis+(tile.direction>0));
                if(directions&bit)continue;
                directions|=bit;
                geometry_internal::P3 ray{};
                ray[tile.axis]=tile.direction;
                w.record();
                hit->reference_normals.push_back(at.normal(ray));
            }
        }
    }
}
}

// 2026-12-26 17:06 +0800 | Kunpeng Zhong | create (Codex-assisted)
