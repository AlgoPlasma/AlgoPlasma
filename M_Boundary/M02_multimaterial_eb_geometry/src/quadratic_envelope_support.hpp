// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "quadratic_storage.hpp"

namespace algoplasma::geometry::implicit::detail::quad {

// Decode finite supports from an EnvelopeCut. The event retains the proved
// diagonal and strict corner owners. A wall mask selects corners of a single
// sign, whereas an EB mask selects whole mixed tetrahedra.
struct EnvelopeSupport {
    using Exact=mpq_class;
    using Point=std::array<Exact,3>;
    const QuadraticConnectivity& mesh;
    Point low,width;
    Byte minus=0;
    unsigned diagonal;

    EnvelopeSupport(const ConnectivityData& data,LocalIndex cell,const Event& event)
        :mesh(*data.quadratic),diagonal(event.diagonal()){
        for(int a=0;a<3;++a){
            const auto& edges=data.grid.exact_edges[a];
            low[a]=Exact(edges[cell[a]]);
            width[a]=Exact(edges[cell[a]+1])-low[a];
        }
        for(unsigned i=0;i<8;++i)
            if(event.owner[0][i]!=absent)minus|=1u<<i;
    }

    // The shared quadratic terms cancel. Affine dominance on the vertices
    // proves dominance throughout the selected hull. Ties along seams give
    // identical restrictions. Sign ownership comes only from the event.
    const Quadratic* branch(Byte vertices)const{
        for(const auto& candidate:mesh.forms){
            bool active=true;
            for(const auto& other:mesh.forms){
                if(&candidate==&other)continue;
                Exact base=Exact(candidate.constant.mpq())-Exact(other.constant.mpq());
                Point step;
                for(int a=0;a<3;++a){
                    const Exact slope=Exact(candidate.linear[a].mpq())-Exact(other.linear[a].mpq());
                    base+=slope*low[a];
                    step[a]=slope*width[a];
                }
                for(unsigned i=0;i<8;++i)if(vertices&(1u<<i)){
                    Exact difference=base;
                    for(int a=0;a<3;++a)if(i&(1u<<a))difference+=step[a];
                    if(mesh.maximum ? difference<0 : difference>0){active=false;break;}
                }
                if(!active)break;
            }
            if(active)return &candidate;
        }
        return nullptr;
    }

    // Interior flags and wall restrictions use the same stored triangulation
    // as EnvelopeCut::parts. Match a wall component even when it consists of
    // two triangles with just one common strict corner.
    template<class Visit> void pieces(int axis,bool upper,Byte mask,Visit visit)const{
        if(axis==3){
            unsigned index=0;
            simplices(diagonal,[&](Byte tetrahedron){
                if(mask&(1u<<index))visit(tetrahedron);
                ++index;
            });
        }else{
            const unsigned fixed=1u<<axis;
            const auto parts=EnvelopeCut{minus,Byte(diagonal)}.parts(fixed,upper?fixed:0);
            for(auto triangle:parts.triangles)if(triangle&mask)visit(triangle);
        }
    }

    // Quadratic Bernstein data on one simplex. The mixed entry on edge
    // (i,j) is (level[i]+level[j]-sum_{a in i^j} bend[a])/2.
    struct Restriction {
        std::array<Exact,8> level{};
        Point bend,gradient,curvature;
        Exact polar(unsigned i,unsigned j)const{
            Exact twice=level[i]+level[j];
            for(int a=0;a<3;++a)if((i^j)&(1u<<a))twice-=bend[a];
            return twice/2;
        }
    };
    Restriction restrict_to(const Quadratic& q,Byte vertices)const{
        Restriction out;
        Exact base(q.constant.mpq());
        Point increment;
        for(int a=0;a<3;++a){
            const Exact square(q.square[a].mpq()),linear(q.linear[a].mpq());
            base+=low[a]*(linear+square*low[a]);
            out.gradient[a]=linear+2*square*low[a];
            out.curvature[a]=2*square;
            out.bend[a]=square*width[a]*width[a];
            increment[a]=out.gradient[a]*width[a]+out.bend[a];
        }
        for(unsigned i=0;i<8;++i)if(vertices&(1u<<i)){
            out.level[i]=base;
            for(int a=0;a<3;++a)if(i&(1u<<a))out.level[i]+=increment[a];
        }
        return out;
    }
};
} // namespace algoplasma::geometry::implicit::detail::quad

// 2026-12-25 17:56 +0800 | Kunpeng Zhong | create (Codex-assisted)
