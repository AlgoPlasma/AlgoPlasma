// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_cut_detail.hpp"
#include "algebraic_joint.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "implicit_logic_detail.hpp"
#include "planar_affine_detail.hpp"
#include <map>
#include <numeric>

namespace algoplasma::geometry::implicit::detail {
AlgebraicRootAddress cylindrical_rational_root(const Rational& q){
    charge_record(4);const auto value=text(q);
    Integer negative_numerator,denominator;
    mpz_neg(negative_numerator.get_mp(),mpq_numref(q.get_mp()));
    mpz_set(denominator.get_mp(),mpq_denref(q.get_mp()));
    return {{text(negative_numerator),text(denominator)},value,value};
}
namespace {
constexpr const char* location="cylindrical vertical section";
[[noreturn]] void raise(const Diagnostic& d){fail(d.code,d.message,d.location);}
template<class Answer> auto take(Answer result){
    if(!result)raise(result.diagnostics.front());
    return std::move(*result.value);
}
void require(bool valid,const char* code,const char* message){
    if(!valid)fail(code,message,location);
}
using FaceKind=CylindricalCutFaceKind;
using Slot=std::optional<std::size_t>;
using Sides=std::array<Slot,2>;
using RaySpan=std::array<Rational,2>;
constexpr std::array<RectangleEdge,4> first_ray{RectangleEdge::SecondLower,RectangleEdge::FirstUpper,
    RectangleEdge::SecondUpper,RectangleEdge::FirstLower};
constexpr std::array<RectangleEdge,4> last_ray{RectangleEdge::FirstLower,RectangleEdge::SecondLower,
    RectangleEdge::FirstUpper,RectangleEdge::SecondUpper};

const AlgebraicPointSupport& endpoint(const AlgebraicPartition& atlas,std::size_t arc,unsigned e){
    return *atlas.supports()[atlas.supports()[arc].arc->endpoints[e]].point;
}
std::size_t representative(std::vector<CylindricalCutFragment>& fragments,std::size_t i){
    while(fragments[i].component!=i){
        charge_node();const auto p=fragments[i].component;
        fragments[i].component=fragments[p].component;i=fragments[i].component;
    }
    return i;
}

class Publisher {
public:
    Publisher(CylindricalCutTopology& graph,AnalysisWork& work):graph_(graph),work_(work){}
    void run(){
        publish_fragments();
        for(std::size_t j=0;j<4;++j)embedded(j);
        for(std::size_t f=0;f<graph_.grid.faces.size();++f){
            charge_node();const auto& face=graph_.grid.faces[f];
            switch(static_cast<CylindricalAxis>(face.key.axis)){
            case CylindricalAxis::Radial:radial(f,face);break;
            case CylindricalAxis::Angular:angular(f,face);break;
            case CylindricalAxis::Axial:axial(f,face);break;
            }
        }
        for(std::size_t i=0;i<graph_.fragments.size();++i){
            charge_node();auto& fragment=graph_.fragments[i];
            fragment.component=representative(graph_.fragments,i);graph_.component_count+=fragment.component==i;
            require(!fragment.incidences.empty(),"CYLINDRICAL_SECTION_INCIDENCE","material fragment has no finite boundary");
        }
    }
private:
    CylindricalCutTopology& graph_;
    AnalysisWork& work_;
    std::vector<Sides> cell_fragments_;
    struct RayPiece {
        std::size_t sign;
        RaySpan span;
        std::vector<std::size_t> right,left;
    };
    std::array<std::optional<std::vector<RayPiece>>,4> ray_parts_;
    std::array<std::array<std::optional<std::vector<std::vector<std::size_t>>>,2>,4> circle_parts_;

    const CylindricalSectionArea& area(std::size_t fragment)const{
        const auto& f=graph_.fragments[fragment];
        const auto j=graph_.grid.cells[f.cell].offset[1];
        return *graph_.footprints[j].areas[f.area];
    }
    void publish_fragments(){
        charge_record(2*graph_.grid.cells.size());cell_fragments_.resize(graph_.grid.cells.size());
        for(std::size_t c=0;c<graph_.grid.cells.size();++c){
            charge_node();const auto j=graph_.grid.cells[c].offset[1];
            for(std::size_t sign=0;sign<2;++sign){
                if(!graph_.footprints[j].areas[sign])continue;
                const auto id=graph_.fragments.size();charge_record(4);
                cell_fragments_[c][sign]=id;graph_.fragments.push_back({c,sign,id,{}});
            }
        }
    }
    Sides grid_sides(const CylindricalFace& f,std::size_t sign)const{
        Sides sides{};
        for(std::size_t s=0;s<2;++s)if(f.occurrences[s]){
            sides[s]=cell_fragments_[f.occurrences[s]->cell][sign];
            require(sides[s].has_value(),"CYLINDRICAL_SECTION_INCIDENCE","actual opening lacks its incident material fragment");
        }
        return sides;
    }
    void use(CylindricalCutFace face,const Sides& fragments){
        const auto id=graph_.faces.size();charge_record(9);
        require(fragments[0]||fragments[1],"CYLINDRICAL_SECTION_INCIDENCE","face needs an actual incident volume");
        if(fragments[0]&&fragments[1]){
            const bool same=area(*fragments[0]).material==area(*fragments[1]).material;
            require(same==(face.kind!=FaceKind::Embedded),"CYLINDRICAL_SECTION_INCIDENCE",
                "adjacent side material evidence must agree with the physical role of this face");
            if(same){
                const auto a=representative(graph_.fragments,*fragments[0]),b=representative(graph_.fragments,*fragments[1]);
                if(a!=b)graph_.fragments[std::max(a,b)].component=std::min(a,b);
            }
        }
        for(std::size_t i=0;i<2;++i)if(fragments[i]){
            charge_record(5);face.incidences[i]=graph_.incidences.size();
            graph_.fragments[*fragments[i]].incidences.push_back(graph_.incidences.size());
            graph_.incidences.push_back({*fragments[i],id,i?-1:1});
        }
        graph_.faces.push_back(std::move(face));
    }
    std::vector<std::size_t> arcs(std::size_t sector,std::size_t sign,const std::optional<RectangleEdge>& ray,FaceKind kind)const{
        const auto& atlas=graph_.footprints[sector];
        const auto& owner=atlas.areas[sign];
        if(!owner)return {};
        std::vector<std::size_t> out;
        for(const auto& support:atlas.partition.supports()){
            charge_node();
            if(!support.arc||owner->membership[support.stratum]!=CylindricalLocation::Boundary)continue;
            const auto& evidence=atlas.partition.strata()[support.stratum].signs;
            const bool matches=kind==FaceKind::Angular?
                std::find(support.request_edges.begin(),support.request_edges.end(),*ray)!=support.request_edges.end():
                kind==FaceKind::Embedded?evidence[0].sign==Sign::Negative&&evidence[1].sign==Sign::Zero&&support.request_edges.empty():
                evidence[0].sign==Sign::Zero&&evidence[1].sign==(sign?Sign::Positive:Sign::Negative);
            if(matches){charge_record();out.push_back(support.stratum);}
        }
        return out;
    }
    void embedded(std::size_t sector){
        const auto& atlas=graph_.footprints[sector];
        if(!atlas.areas[0]||!atlas.areas[1])return;
        const auto spans=arcs(sector,0,{},FaceKind::Embedded);
        require(!spans.empty()&&arcs(sector,1,{},FaceKind::Embedded)==spans,
            "CYLINDRICAL_SECTION_INCIDENCE","the two true original sides must cover the same native planar segment");
        const auto nz=graph_.grid.shape[2];
        for(std::size_t k=0;k<nz;++k){
            charge_node();charge_record(spans.size());
            use({FaceKind::Embedded,{},sector,k,0,spans,{},{},{}},cell_fragments_[sector*nz+k]);
        }
    }
    std::vector<std::vector<std::size_t>> circle_runs(std::size_t sector,std::size_t sign)const{
        const auto& atlas=graph_.footprints[sector].partition;auto spans=arcs(sector,sign,{},FaceKind::Radial);
        charge_record(spans.size());std::vector<std::size_t> parent(spans.size());
        std::iota(parent.begin(),parent.end(),0);
        const auto root=[&](std::size_t i){while(parent[i]!=i){charge_node();i=parent[i];}return i;};
        std::map<std::size_t,std::size_t> uses;
        for(std::size_t i=0;i<spans.size();++i)
            for(const auto p:atlas.supports()[spans[i]].arc->endpoints){
                charge_node();
                if(atlas.strata()[p].signs[1].sign!=(sign?Sign::Positive:Sign::Negative))continue;
                charge_record(2);const auto [prior,inserted]=uses.emplace(p,i);
                if(!inserted){const auto a=root(i),b=root(prior->second);parent[std::max(a,b)]=std::min(a,b);}
            }
        charge_record(spans.size());std::vector<std::vector<std::size_t>> out(spans.size());
        for(std::size_t i=0;i<spans.size();++i){charge_node();charge_record();out[root(i)].push_back(spans[i]);}
        out.erase(std::remove_if(out.begin(),out.end(),[](const auto& span){return span.empty();}),out.end());
        return out;
    }
    void radial(std::size_t f,const CylindricalFace& face){
        const auto j=face.tangential_cells[0],k=face.tangential_cells[1];
        for(std::size_t sign=0;sign<2;++sign){
            auto& runs=circle_parts_[j][sign];
            if(!runs)runs=circle_runs(j,sign);
            if(runs->empty())continue;
            const auto sides=grid_sides(face,sign);
            for(const auto& run:*runs){
                charge_record(run.size());
                use({FaceKind::Radial,f,j,k,sign,run,{},{},{},runs->size()>1},sides);
            }
        }
    }
    void validate_ray(std::vector<std::size_t>& spans,std::size_t sector,std::size_t knot,const RaySpan& span){
        require(!spans.empty(),"CYLINDRICAL_SECTION_RAY","common ray has no actual coverage on one of its sectors");
        const auto& atlas=graph_.footprints[sector].partition;
        const auto free_axis=static_cast<int>(knot%2);
        const bool positive=knot<2;const unsigned first=positive?0:1,last=1-first;
        AlgebraicJointWorkspace kernel(work_,atlas.request());
        const auto compare=[&](const AlgebraicPointSupport& a,const AlgebraicPointSupport& b){
            const auto order=take(kernel.compare_coordinates(a,free_axis,b,free_axis));
            return positive?order:-order;
        };
        std::sort(spans.begin(),spans.end(),[&](auto a,auto b){return compare(endpoint(atlas,a,first),endpoint(atlas,b,first))<0;});
        const auto lo=cylindrical_rational_root(positive?span[0]:-span[0]),hi=cylindrical_rational_root(positive?span[1]:-span[1]);
        require(take(kernel.compare_coordinate_to_root(endpoint(atlas,spans.front(),first),free_axis,lo))==0&&
            take(kernel.compare_coordinate_to_root(endpoint(atlas,spans.back(),last),free_axis,hi))==0,
            "CYLINDRICAL_SECTION_RAY","actual native ray traces do not share the unchanged exact physical ends");
        for(std::size_t i=1;i<spans.size();++i){
            charge_node();require(compare(endpoint(atlas,spans[i-1],last),endpoint(atlas,spans[i],first))==0,
                "CYLINDRICAL_SECTION_RAY","an actual common ray has a missing or overlapping open interval");
        }
    }
    std::vector<RayPiece> ray_parts(std::size_t j){
        const auto prior=(j+3)%4;
        const auto& R=graph_.grid.radial_edges.back();const auto& a=graph_.plane.coefficients;
        const Rational slope=j>=2?-a[j%2]:a[j%2],offset=a[2];
        require(slope!=0||offset!=0,"CYLINDRICAL_SECTION_RAY","an original zero plane coincident with a full background ray needs its own finite role");
        charge_record(2);std::vector<Rational> cuts{Rational(0),R};
        if(slope!=0){
            const auto root=affine_div(-offset,slope,8192);
            if(root>0&&root<R){charge_record();cuts.insert(cuts.begin()+1,root);}
        }
        std::vector<RayPiece> out;
        for(std::size_t i=1;i<cuts.size();++i){
            charge_node();const RaySpan span{cuts[i-1],cuts[i]};
            const auto sample=affine_add(affine_mul(slope,(span[0]+span[1])/2,8192),offset,8192);
            require(sample!=0,"CYLINDRICAL_SECTION_RAY","an ordinary angular opening must have nonzero original material sign");
            const std::size_t sign=sample>0;
            auto right=arcs(j,sign,first_ray[j],FaceKind::Angular);
            auto left=arcs(prior,sign,last_ray[prior],FaceKind::Angular);
            validate_ray(right,j,j,span);validate_ray(left,prior,j,span);
            charge_record(5);out.push_back({sign,span,std::move(right),std::move(left)});
        }
        return out;
    }
    void angular(std::size_t f,const CylindricalFace& face){
        const auto j=face.knot,k=face.tangential_cells[1];
        auto& plan=ray_parts_[j];
        if(!plan)plan=ray_parts(j);
        // The native open ray is proved once. Each actual axial layer binds
        // the same trim to its own physical fragments and face occurrence.
        for(const auto& part:*plan){
            charge_record(part.right.size()+part.left.size());
            use({FaceKind::Angular,f,j,k,part.sign,part.right,part.left,part.span,{}},grid_sides(face,part.sign));
        }
    }
    void axial(std::size_t f,const CylindricalFace& face){
        const auto j=face.tangential_cells[1];
        for(std::size_t sign=0;sign<2;++sign)if(graph_.footprints[j].areas[sign])
            use({FaceKind::Axial,f,j,face.knot,sign,{},{},{},{}},grid_sides(face,sign));
    }
};
}
Result<std::shared_ptr<const CylindricalCutTopology>> build_cylindrical_cut_with_work(
    const CheckedDefinition& definition,const CylindricalGridRequest& request,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure)raise(*work.failure);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        CylindricalMpfrEnvironment mpfr(location);
        auto grid=take(build_cylindrical_grid_with_work(request,work));
        require(grid.shape[0]==1&&grid.shape[1]==4&&grid.radial_edges.front()==0,
            "CYLINDRICAL_SECTION_SCOPE","exact first cut requires four quarter-disk sectors in one solid radial ring");
        auto needed=take(rule_sources_with_work(definition,work));
        if(!needed.complete)raise(needed.diagnostics.front());
        require(needed.sources.size()==1,"CYLINDRICAL_SECTION_RULE","exact first cut requires one original active material source");
        auto plane=take(cylindrical_section_plane_with_work(definition,needed.sources.front(),work));
        auto projection=cylindrical_footprints(definition,grid,plane,work);
        const auto rows=SupportAccess::definition(definition).nodes.size();
        charge_record(3*rows);
        for(std::size_t i=0;i<rows;++i)charge_node();
        auto original=take(prepare(definition));
        CylindricalCutTopology out{definition,std::move(grid),std::move(plane),std::move(original),
            std::move(projection),{},{},{},0};
        Publisher(out,work).run();
        return success(std::make_shared<const CylindricalCutTopology>(std::move(out)));
    }catch(const Failure& e){return failure<std::shared_ptr<const CylindricalCutTopology>>(e);}
}
}

// 2026-12-02 17:54 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:55 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:57 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 17:59 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:01 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 18:02 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
