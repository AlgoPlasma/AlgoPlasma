// SPDX-License-Identifier: GPL-3.0-only
#include "moments_detail.hpp"
#include "integration_planar.hpp"
#include <variant>

namespace algoplasma::geometry::implicit {
namespace detail {
namespace {
using Face=::algoplasma::geometry::implicit::HierarchyFaceRecord;
using Source=HierarchyImmediateFaceSource;
using Polygon=std::vector<ExactPhysicalPoint>;
using Vertices=std::vector<integration::RecordedPoint>;

template<class T>T require(Result<T> r){
    if(!r)throw MomentFailure{r.diagnostics.at(0)};
    return std::move(*r.value);
}

bool same(LayerKey a,LayerKey b){return a.ml==b.ml&&a.mg==b.mg;}

struct Cache {
    MomentWork& w;
    // The retained reference already owns the stable key. Reusing it as
    // the index key avoids another string view per direct face. Equal text
    // still requires the exact same finite-support owner.
    struct ByKey {
        bool operator()(const GeometricFaceRef& a,const GeometricFaceRef& b)const noexcept {
            return a.key()<b.key();
        }
    };
    std::multimap<GeometricFaceRef,MomentPair,ByKey> faces;
    std::map<Vertices,MomentPair> polygons;
    explicit Cache(MomentWork& work):w(work){}

    const MomentPair& get(const GeometricFaceRef& geometry,const ImplicitFaceDirection& dir){
        const auto range=faces.equal_range(geometry);
        for(auto it=range.first;it!=range.second;++it)
            if(it->first.finite_support().same_owner(geometry.finite_support()))
                return it->second;
        w.charge(sizeof(decltype(faces)::value_type)+4*sizeof(void*));
        auto face=native(w,geometry,dir);
        return faces.emplace_hint(range.second,geometry,std::move(face))->second;
    }

    // G.T supplies polygons only on Cartesian host planes, in physical XYZ.
    // Their ordinary reference ray is the increasing grid axis.
    const MomentPair& get(const Polygon& points){
        Vertices key;
        std::size_t bytes=sizeof(MomentPair)+sizeof(Vertices)+4*sizeof(void*);
        for(const auto& p:points){
            bytes+=sizeof(p.values);
            for(const auto& x:p.values)bytes+=x.size()+1;
        }
        w.workspace(bytes);
        key.reserve(points.size());
        for(const auto& p:points)key.push_back(p.values);
        auto it=polygons.find(key);
        if(it!=polygons.end())return it->second;
        w.charge(bytes);
        if(points.size()<3)throw integration::MissingSupport("empty interface polygon");
        Vec ray{};
        for(unsigned i=0;i<3;++i)
            if(std::all_of(points.begin(),points.end(),[&](const auto& p){
                return p.values[i]==points.front().values[i];
            }))ray[i]=1;
        integration::Surface s;
        integration::recorded_polygon(s,key,ray);
        return polygons.emplace(std::move(key),integrate(w,s)).first->second;
    }
    const MomentPair& range(const Source& s,const Face& f){
        if(auto g=std::get_if<GeometricFaceRef>(&s.geometry))return get(*g,f.direction);
        if(f.role==FaceRole::MaterialInterface)
            throw integration::MissingSupport("polygon has no EB reference binding");
        return get(std::get<Polygon>(s.geometry));
    }
};

using Ranges=std::map<std::size_t,std::vector<Source>>;
// Plan the finite coverage before visiting direct leaves. A native formal
// opening can be partitioned into several actual common pieces.
Ranges partitions(MomentWork& w,const HierarchyLevel& parent){
    Ranges ranges;
    if(!parent.source()||parent.layer().mg)return ranges;
    for(std::size_t i=0;i<parent.faces().size();++i){
        if(!parent.faces()[i].ml_interface)continue;
        for(auto& s:require(parent.immediate_face_sources(i))){
            w.charge(2*sizeof(Source)+4*sizeof(void*));
            if(auto ring=std::get_if<Polygon>(&s.geometry))for(const auto& p:*ring){
                w.charge(sizeof(p));
                for(const auto& x:p.values)w.charge(x.size()+1);
            }
            ranges[s.face_row].push_back(std::move(s));
        }
    }
    return ranges;
}

MomentPair formal_face(Cache& cache,const HierarchyLevel& level,std::size_t i,
                       const MomentTable* source,const Ranges& ranges){
    const auto& f=level.faces()[i];
    auto& w=cache.w;
    auto sources=require(level.immediate_face_sources(i));
    Contributions parts;
    if(sources.empty()){
        if(level.layer().mg)throw integration::MissingSupport("MG face has no immediate source");
        const auto it=ranges.find(i);
        if(it==ranges.end())return cache.get(f.geometry,f.direction);
        for(const auto& s:it->second)parts.push_back({&cache.range(s,f),1});
        if(parts.size()==1)return *parts[0].moments;
    }else{
        if(!source||!level.source())throw integration::MissingSupport("missing immediate layer");
        for(const auto& s:sources){
            const auto& donor=level.source()->faces().at(s.face_row);
            const auto g=std::get_if<GeometricFaceRef>(&s.geometry);
            const bool whole=g&&g->finite_support().same_owner(donor.geometry.finite_support());
            if(level.layer().mg&&!whole)
                throw integration::MissingSupport("MG contribution is not an inherited whole face");
            const auto& data=whole?source->faces.at(s.face_row):cache.range(s,donor);
            parts.push_back({&data,s.source_to_face_sign});
        }
    }
    return aggregate(w,parts,true);
}

LayerMoments build(Cache& cache,const HierarchyLevel& level,const LayerMoments* previous,const Ranges& ranges){
    auto& w=cache.w;
    const auto key=level.layer();
    const auto where="ML"+std::to_string(key.ml)+"/MG"+std::to_string(key.mg);
    const auto* source=previous?&MomentAccess::table(*previous):nullptr;
    if(level.source()&&(!source||level.source()->identity_key()!=*source->identity||
                       !same(level.source()->layer(),previous->topology().layer())))
        reject("MOMENT_LAYER","incompatible immediate source",where);
    auto table=std::make_shared<MomentTable>();
    table->identity=&level.identity_key();
    table->request=w.request;
    w.charge(level.faces().size()*(sizeof(MomentPair)+2*sizeof(Contribution))+
             level.fragments().size()*(sizeof(MomentPair)+sizeof(Contributions)));
    table->faces.reserve(level.faces().size());
    std::vector<Contributions> shells(level.fragments().size());
    for(std::size_t i=0;i<level.faces().size();++i){
        w.location=where+"/face/"+std::to_string(i);
        table->faces.push_back(formal_face(cache,level,i,source,ranges));
        for(const auto& side:level.faces()[i].sides){
            if(!side.fragment||(side.layer&&!same(*side.layer,key)))continue;
            const auto id=*side.fragment;
            if(id.ordinal()>=level.fragments().size()||level.fragments()[id.ordinal()].id!=id)
                reject("MOMENT_LAYER","invalid incidence on layer",w.location);
            shells[id.ordinal()].push_back({&table->faces.back(),side.sigma});
        }
    }
    table->volumes.reserve(shells.size());
    for(const auto& body:level.fragments()){
        const auto i=body.id.ordinal();
        w.location=where+"/fragment/"+std::to_string(i);
        if(body.children.empty()){
            if(key.mg||level.cells().at(body.cell).covered)
                reject("MOMENT_LAYER","inherited fragment lacks children",w.location);
            table->volumes.push_back(recover(w,shells[i]));
        }else{
            Contributions children;
            for(const auto& child:body.children){
                if(!previous||!same(child.layer,previous->topology().layer())||
                   !previous->topology().fragment(child.fragment))
                    reject("MOMENT_LAYER","invalid child source",w.location);
                children.push_back({&source->volumes.at(child.fragment.ordinal()),1});
            }
            table->volumes.push_back(aggregate(w,children,false));
            check_closure(w,shells[i],table->volumes.back());
        }
    }
    table->report=w.report;
    return MomentAccess::graph(level,table);
}

LayerMoments chain(Cache& cache,const HierarchyLevel& target,const Ranges& ranges={}){
    if(!target.source())return build(cache,target,nullptr,ranges);
    auto previous=chain(cache,*target.source(),partitions(cache.w,target));
    return build(cache,target,&previous,ranges);
}

MomentPair active(Cache& cache,const MLInterfacePiece& piece,const MomentStack& stack){
    if(auto p=piece.geometry.exact_polygon()){
        if(!piece.geometry.native_support())return cache.get(*p);
    }
    const auto* native=piece.geometry.native_support();
    if(!native||!piece.formal_faces[1])throw integration::MissingSupport("unbound Cartesian ML piece");
    const auto& level=stack.levels.at(piece.sides[1].active.layer.ml);
    const auto& face=level.topology().faces().at(*piece.formal_faces[1]);
    return cache.get(*native,face.direction);
}
template<class Piece> MomentPair active(Cache& cache,const Piece& piece,const MomentStack&){
    return cache.get(piece.geometry,ImplicitFaceDirection{});
}
template<class G>
auto stack(const G& graph,const MomentRequest& req){
    return publish<PreparedHierarchy<G>>(req,[&](MomentWork& w){
        Cache cache(w);
        auto data=std::make_shared<MomentStack>();
        auto add=[&](const HierarchyLevel& level,const HierarchyLevel* parent){
            const auto* previous=level.source()?&data->levels.at(level.source()->layer().ml):nullptr;
            data->levels.emplace(level.layer().ml,build(cache,level,previous,parent?partitions(w,*parent):Ranges{}));
            for(std::size_t i=0;i<level.faces().size();++i){
                const auto& f=level.faces()[i];
                if(f.ml_interface||f.role!=FaceRole::MaterialInterface||!f.original_face.valid())continue;
                const auto direct=[&](const auto& s){
                    if(!s.fragment||(s.layer&&!same(*s.layer,level.layer())))return false;
                    auto row=level.fragments().at(s.fragment->ordinal()).cell;
                    return !level.cells().at(row).covered;
                };
                if(!direct(f.sides[0])||!direct(f.sides[1]))continue;
                w.charge(sizeof(MomentStack::Native)+sizeof(MomentStack::Address)+4*sizeof(void*));
                data->active.emplace(MomentStack::Native{*f.original_face.namespace_key(),f.original_face.ordinal()},
                                     MomentStack::Address{level.layer().ml,i});
            }
        };
        if constexpr(std::is_same_v<G,MLMaterialTopology>||std::is_same_v<G,CylindricalMLMaterialTopology>){
            add(graph.fine(),&graph.coarse());add(graph.coarse(),nullptr);
        }else{
            const auto& levels=graph.levels();
            for(auto i=levels.size();i-->0;)add(levels[i],i?&levels[i-1]:nullptr);
        }
        const auto append=[&](const auto& pieces){
            w.charge(pieces.size()*(sizeof(MomentPair)+sizeof(unsigned char)));
            data->pieces.reserve(pieces.size());
            data->material.reserve(pieces.size());
            for(const auto& piece:pieces){
                w.location="interface/"+std::to_string(data->pieces.size());
                data->pieces.push_back(active(cache,piece,*data));
                data->material.push_back(piece.role==FaceRole::MaterialInterface);
            }
        };
        if constexpr(std::is_same_v<G,CylindricalMLMaterialTopology>){
            if(graph.connection())append(graph.connection()->interface_pieces());
        }else append(graph.interface_pieces());
        data->report=w.report;
        return MomentAccess::stack(graph,data);
    });
}
}
}

Result<LayerMoments> prepare_moments(const HierarchyLevel& graph,const MomentRequest& req){
    return detail::publish<LayerMoments>(req,[&](detail::MomentWork& w){
        detail::Cache cache(w);
        return detail::chain(cache,graph);
    });
}
Result<LayerMoments> prepare_moments(const LayerMoments& previous,const HierarchyLevel& target){
    return detail::publish<LayerMoments>(previous.request(),[&](detail::MomentWork& w){
        if(!target.source()||target.layer().ml!=previous.topology().layer().ml||
            target.layer().mg!=previous.topology().layer().mg+1)
            detail::reject("MOMENT_LAYER","expected next MG level","coarsening");
        detail::Cache cache(w);
        return detail::build(cache,target,&previous,{});
    });
}
Result<LayerMoments> prepare_moments(const PreparedMoments<ImplicitTopologySnapshot>& src,const HierarchyLevel& base){
    return detail::publish<LayerMoments>(src.request(),[&](detail::MomentWork& w){
        const auto& graph=src.topology();
        if(base.source()||base.layer().mg||base.identity_key()!=graph.identity_key()||
           base.fragments().size()!=graph.fragments().size()||base.faces().size()!=graph.faces().size())
            detail::reject("MOMENT_LAYER","incompatible MG base","binding");
        for(const auto& b:base.fragments())
            if(b.roots.size()!=1||b.roots.front().fragment!=graph.fragments().at(b.id.ordinal()).id)
                detail::reject("MOMENT_LAYER","incompatible original fragment","binding");
        for(std::size_t i=0;i<base.faces().size();++i)
            if(base.faces()[i].original_face!=graph.faces()[i].id)
                detail::reject("MOMENT_LAYER","incompatible original face","binding");
        const auto& old=detail::MomentAccess::table(src);
        w.charge((old.faces.size()+old.volumes.size())*sizeof(detail::MomentPair));
        auto t=std::make_shared<detail::MomentTable>();
        t->request=src.request();t->identity=&base.identity_key();
        t->faces=old.faces;t->volumes=old.volumes;
        w.report.inherited_faces=t->faces.size();w.report.inherited_volumes=t->volumes.size();
        t->report=w.report;
        return detail::MomentAccess::graph(base,t);
    });
}
Result<PreparedHierarchy<CartesianMLHierarchy>> prepare_moments(const CartesianMLHierarchy& g,const MomentRequest& r){
    return detail::stack(g,r);
}
Result<PreparedHierarchy<CylindricalMLHierarchy>> prepare_moments(const CylindricalMLHierarchy& g,const MomentRequest& r){
    return detail::stack(g,r);
}
Result<PreparedHierarchy<MLMaterialTopology>> prepare_moments(const MLMaterialTopology& g,const MomentRequest& r){
    return detail::stack(g,r);
}
Result<PreparedHierarchy<CylindricalMLMaterialTopology>> prepare_moments(const CylindricalMLMaterialTopology& g,const MomentRequest& r){
    return detail::stack(g,r);
}
} // namespace algoplasma::geometry::implicit

// 2026-12-27 14:10 +0800 | Kunpeng Zhong | create (Codex-assisted)
