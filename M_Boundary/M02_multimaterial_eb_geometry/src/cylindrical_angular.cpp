// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_angular.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "independent_section_proof.hpp"
#include <map>

namespace algoplasma::geometry::implicit::detail {
namespace {
template<class T>T take(Result<T> r){
    if(!r){
        const auto& d=r.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*r.value);
}
void require(bool ok,const char* why){
    if(!ok)fail("CYLINDRICAL_ANGULAR_REGION",why,"angular material partition");
}
Rational fraction(CylindricalTurn ray){
    return Rational(static_cast<unsigned long>(ray.numerator()),static_cast<unsigned long>(ray.denominator()));
}
struct Order {
    bool operator()(CylindricalTurn a,CylindricalTurn b)const{
        charge_comparison();return fraction(a)<fraction(b);
    }
};
struct HalfPlane {
    CylindricalTurn rising,falling;
    // The open sector immediately counterclockwise of t has the sign
    // given by membership in the directed, half-open positive semicircle.
    Sign after(CylindricalTurn t)const{
        Order less;
        const bool positive=less(rising,falling)?(!less(t,rising)&&less(t,falling)):
                                                   (!less(t,rising)||less(t,falling));
        return positive?Sign::Positive:Sign::Negative;
    }
};
using Planes=std::array<CylindricalSectionPlane,2>;
using Partition=std::array<HalfPlane,2>;
struct Transition {
    std::optional<unsigned> source;
    int orientation=1;
};
using Changes=std::map<CylindricalTurn,Transition,Order>;
struct Slice {
    std::size_t host;
    bool inserted;
    Transition transition;
    std::size_t label;
};
struct Layout {
    std::vector<CylindricalTurn> knots;
    std::vector<Slice> slices;
    std::array<MaterialQuery,4> labels;
};
std::optional<Partition> partition(const Planes& planes){
    Partition proof;
    for(unsigned j=0;j<2;++j){
        const auto& c=planes[j].coefficients;
        if(c[2]!=0)return {};
        // The angular derivative at (b,-a) is a²+b² before normalization.
        // Use the same exact-ray test as physical point addressing.
        const auto rising=exact_cylindrical_direction(c[1],-c[0]);
        const auto falling=exact_cylindrical_direction(-c[1],c[0]);
        if(!rising||!falling)return {};
        proof[j]={*rising,*falling};
    }
    if(proof[0].rising==proof[1].rising||proof[0].rising==proof[1].falling)return {};
    return proof;
}
SectionSigns after(const Partition& proof,CylindricalTurn t){
    return {proof[0].after(t),proof[1].after(t)};
}
Layout layout(const CheckedDefinition& def,const Planes& planes,const Partition& proof,
              const CylindricalGrid& host,AnalysisWork& w){
    const auto classify=[&](SectionSigns s){
        return interpret_section_signs(def,planes[0].source,planes[1].source,s,w);
    };
    Layout out;
    charge_record(4);
    for(unsigned j=0;j<4;++j){
        auto q=classify({j&2?Sign::Positive:Sign::Negative,j&1?Sign::Positive:Sign::Negative});
        if(q.state==MaterialState::RuleOverlap||q.state==MaterialState::RuleGap){
            const auto& why=q.diagnostics.front();
            fail(why.code,why.message,host.request.id+"/angular quadrant/"+std::to_string(j)+"/"+why.location);
        }
        require(q.state==MaterialState::Interior&&q.material&&q.confirmed_regions.size()==1,
                "a strict angular interval needs a unique material and region");
        out.labels[j]=std::move(q);
    }
    Changes changes;
    // Evaluate each physical transition once. A hidden source ray is
    // removed only if the original rule also proves passage on the ray.
    for(unsigned j=0;j<2;++j)for(int orientation:{1,-1}){
        const auto t=orientation>0?proof[j].rising:proof[j].falling;
        auto seam=after(proof,t);
        const auto hi=*seam.quadrant(),lo=hi^(j?1u:2u);
        const auto& left=out.labels[lo];const auto& right=out.labels[hi];
        charge_comparison();
        if(left.material!=right.material){
            charge_record();
            require(changes.emplace(t,Transition{j,orientation}).second,"coincident angular transitions");
        }else{
            (j?seam.transverse:seam.axial)=Sign::Zero;
            const auto zero=classify(seam);
            require(left.confirmed_regions==right.confirmed_regions&&zero.state==MaterialState::Interior&&
                    zero.material==left.material&&zero.confirmed_regions==left.confirmed_regions,
                    "the original zero sheet does not certify an open passage");
        }
    }
    if(changes.empty()&&!host.axis_segments.empty()){
        const auto axis=classify({Sign::Zero,Sign::Zero});
        require(axis.state==MaterialState::Interior&&axis.material==out.labels[0].material&&
                axis.confirmed_regions==out.labels[0].confirmed_regions,
                "an isolated axial zero needs separate evidence");
    }
    require(changes.empty()||host.shape[1]>1||changes.count(CylindricalTurn{}),
            "a single host sector with an interior seam requires a cyclic region quotient");
    auto next=changes.begin();
    for(std::size_t j=0;j<host.shape[1];++j){
        const auto emit=[&](CylindricalTurn t,bool inserted,Transition change){
            charge_record(2);
            out.knots.push_back(t);
            out.slices.push_back({j,inserted,change,*after(proof,t).quadrant()});
        };
        const auto a=host.turn(j),b=host.turn(j+1);
        Transition on_host;
        if(next!=changes.end()&&next->first==a)on_host=(next++)->second;
        emit(a,false,on_host);
        while(next!=changes.end()&&Order{}(next->first,b)){
            require(Order{}(a,next->first),"a private ray fell outside its host sector");
            emit(next->first,true,next->second);
            ++next;
        }
    }
    require(next==changes.end(),"a positive-area transition was not bound");
    charge_record();out.knots.emplace_back(1,1);
    return out;
}
void bind(const Layout& layout,CylindricalPureTopology& out,CylindricalAngularSupport& support){
    const auto& host=support.host;
    for(const auto& cell:out.grid.cells){
        charge_node();
        const auto& i=cell.offset;
        const auto& slice=layout.slices.at(i[1]);
        const auto& m=layout.labels.at(slice.label);
        charge_record(5+m.material->value.size()+m.confirmed_regions.front().value.size());
        const auto row=out.fragments.size();
        out.fragments.push_back({row,*m.material,m.confirmed_regions.front(),row});
        support.host_cells.push_back((i[0]*host.shape[1]+slice.host)*host.shape[2]+i[2]);
    }
    for(const auto& wall:out.grid.faces){
        charge_node();charge_record(3);
        const auto dir=static_cast<unsigned>(wall.key.axis);
        const auto* slice=dir==1?&layout.slices.at(wall.knot):nullptr;
        const auto low=wall.occurrences[0],high=wall.occurrences[1];
        const auto change=slice?slice->transition:Transition{};
        const bool different=low&&high&&out.fragments[low->cell].material!=out.fragments[high->cell].material;
        require(bool(change.source)==different,"source and material transition disagree");
        std::optional<std::size_t> carrier;
        if(!slice||!slice->inserted){
            const auto owner=support.host_cells.at(low?low->cell:high->cell);
            carrier=host.cells.at(owner).faces[2*dir+bool(low)];
            require(bool(carrier),"unbound host face");
        }
        support.faces.push_back({carrier,change.source,change.orientation});
    }
    connect_cylindrical_cells(out);
}
}
Result<AngularCandidate> build_angular_regions_with_work(CylindricalPureTopology&& out,std::size_t maximum_fragments,
    const std::vector<SourceId>& sources,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        ScopedMpfrEnvironment numeric("angular support");
        if(sources.size()!=2)return success(AngularCandidate{});
        const auto& definition=out.definition;
        Planes planes;
        for(unsigned j=0;j<2;++j){
            auto result=cylindrical_section_plane_with_work(definition,sources[j],work);
            if(!result&&!work.failure&&result.diagnostics.front().code=="CYLINDRICAL_SECTION_PLANE")
                return success(AngularCandidate{});
            planes[j]=take(std::move(result));
        }
        const auto proof=partition(planes);
        if(!proof)return success(AngularCandidate{});
        auto host=std::move(out.grid);
        const auto& request=host.request;
        const auto slices=layout(definition,planes,*proof,host,work);
        CylindricalGridRequest inner{request.id,request.version,request.layer,{},{},slices.slices.size(),{},
            maximum_fragments,request.maximum_faces,request.maximum_incidences,request.maximum_axis_segments};
        out.grid=take(angular_support_grid_with_work(inner,host,slices.knots,work));
        out.fragments.clear();
        charge_record(2);
        for(auto i:out.active_sources)if(!out.periodic_sources.empty())out.periodic_sources.at(i)=true;
        auto support=std::make_shared<CylindricalAngularSupport>(
            CylindricalAngularSupport{std::move(host),std::move(planes),{},{}});
        out.angular=support;
        bind(slices,out,*support);
        return success(AngularCandidate{std::make_shared<const CylindricalPureTopology>(std::move(out))});
    }catch(const Failure& e){return failure<AngularCandidate>(e);}
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-20 00:44 +0800 | Kunpeng Zhong | create (Codex-assisted)

// 2026-12-20 00:55 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:00 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 01:03 +0800 | Kunpeng Zhong | edit (Codex-assisted)
