// SPDX-License-Identifier: GPL-3.0-only
#include "quadratic_domain.hpp"
#include "snapshot_charts.hpp"
#include "adaptive_mother_geometry.hpp"
#include "boundary_preparation_detail.hpp"
#include "quadratic_envelope.hpp"
#include "finite_geometry_detail.hpp"
#include "area_support_detail.hpp"
#include <algorithm>
#include <limits>

namespace algoplasma::geometry::implicit::detail {
struct QuadraticDomain {
    quad::Quadratic form;
    std::array<std::optional<std::string>,3> stationary;
    struct Component {int axis;bool upper;};
    std::map<const AreaData*,Component> components;
};

namespace {
using root_relation::Q;
using geometry_internal::Work;
using Point=std::array<Q,3>;
// The retained original partition supplies exactly two connected components.
// A separating station must miss the entire selected set. With one strict
// witness on each side, both half-boxes then exhaust their own component.
std::optional<int> separator(const QuadraticDomain& domain,Point lower,Point upper,
                             const std::array<int,2>& axes,Sign sign,Work& w){
    const auto& form=domain.form;
    for(auto axis:axes){
        if(!domain.stationary[axis])continue;
        const auto turn=w.parse(*domain.stationary[axis]);
        if(turn<=lower[axis]||turn>=upper[axis])continue;
        Q low=form.constant,high=low;
        for(int k=0;k<3;++k){
            const auto eval=[&](const Q& x){return w.mul(x,w.add(form.linear[k],w.mul(form.square[k],x)));};
            const Q left=k==axis?turn:lower[k],right=k==axis?turn:upper[k];
            auto lo=eval(left),hi=eval(right);
            if(lo>hi)std::swap(lo,hi);
            if(domain.stationary[k]){
                const Q t=w.parse(*domain.stationary[k]);
                if(left<t&&t<right){const auto y=eval(t);lo=std::min(lo,y);hi=std::max(hi,y);}
            }
            low=w.add(low,lo);high=w.add(high,hi);
        }
        if(sign==Sign::Positive?high<=0:sign==Sign::Negative?low>=0:(low>0||high<0))return axis;
    }
    return {};
}
void bind_pair(QuadraticDomain& domain,int axis,const std::array<const PlanarAreaSupport*,2>& areas,
               const std::array<const AreaWitness*,2>& points,Work& w){
    const auto turn=w.parse(*domain.stationary[axis]);
    std::array<bool,2> high{};
    for(int i=0;i<2;++i){
        const auto& axes=areas[i]->axes();
        if((axes[0]!=axis&&axes[1]!=axis)||!points[i]->certified||
           points[i]->component!=areas[i]->component())return;
        const auto value=finite_internal::native_decimal(points[i]->point[axes[0]!=axis],w);
        if(value==turn)return;
        high[i]=value>turn;
    }
    if(high[0]==high[1])return;
    w.record(4);
    for(int i=0;i<2;++i)domain.components.emplace(AreaAccess::owned(*areas[i]).get(),
        QuadraticDomain::Component{axis,high[i]});
}
void certify_components(QuadraticDomain& domain,const CartesianFaceAssembly& assembly,Work& w){
    for(const auto& wall:assembly.faces()){
        if(wall.patches.size()<2)continue;
        for(const auto sign:{Sign::Negative,Sign::Positive}){
            const FacePatchSupport* parts[2]{};
            std::size_t count=0;
            for(const auto id:wall.patches){
                const auto& p=assembly.patches().at(id);
                if(p.sign==sign&&count++<2)parts[count-1]=&p.support;
            }
            if(count!=2)continue;
            const auto& chart=wall.chart;
            Point lo,hi;
            lo[chart.normal_axis]=hi[chart.normal_axis]=finite_internal::native_decimal(chart.fixed,w);
            for(int i=0;i<2;++i){
                lo[chart.axes[i]]=finite_internal::native_decimal(chart.lower[i],w);
                hi[chart.axes[i]]=finite_internal::native_decimal(chart.upper[i],w);
            }
            if(const auto axis=separator(domain,lo,hi,chart.axes,sign,w))
                bind_pair(domain,*axis,{&parts[0]->area(),&parts[1]->area()},
                          {&parts[0]->witness(),&parts[1]->witness()},w);
        }
    }
    for(const auto& cell:assembly.cells()){
        const auto& roots=cell.partition.root_surfaces();
        if(roots.size()!=2)continue;
        const auto& req=cell.partition.request();
        Point lo,hi;
        for(int a=0;a<3;++a){
            lo[a]=finite_internal::native_decimal(req.lower[a],w);
            hi[a]=finite_internal::native_decimal(req.upper[a],w);
        }
        const auto axis=separator(domain,lo,hi,cell.partition.projection_axes(),Sign::Unresolved,w);
        if(!axis)continue;
        const std::array<const PlanarAreaSupport*,2> areas{&roots[0].support.projection(),&roots[1].support.projection()};
        AreaWitnessBudget opts;opts.work=w.work.budget;
        auto a=witness_with_work(*areas[0],opts,w.work);
        auto b=witness_with_work(*areas[1],opts,w.work);
        if(w.work.failure)fail(w.work.failure->code,w.work.failure->message,w.work.failure->location);
        rethrow_numeric_environment_failure(a.diagnostics);
        rethrow_numeric_environment_failure(b.diagnostics);
        if(a&&b)bind_pair(domain,*axis,areas,{&*a.value,&*b.value},w);
    }
}
}

bool definite_quadratic(const QuadraticDomain& domain){
    const auto& square=domain.form.square;
    return (square[0]>0&&square[1]>0&&square[2]>0)||(square[0]<0&&square[1]<0&&square[2]<0);
}

std::shared_ptr<const QuadraticDomain> certify_quadratic_domain(
    const CheckedDefinition& definition,const SourceId& source,AnalysisWork& work){
    return certify_quadratic_domain(definition,source,work,nullptr);
}
std::shared_ptr<const QuadraticDomain> certify_quadratic_domain(
    const CheckedDefinition& definition,const SourceId& source,AnalysisWork& work,const CartesianFaceAssembly* assembly,
    bool affine_carrier){
    if(definition.input().coordinates!=Coordinates::XYZ)return {};
    geometry_internal::Ledger ledger(work);
    ledger.limits.proof_records=std::numeric_limits<std::size_t>::max();
    RootRelationLimits limits;
    root_relation::Algebra math(limits,ledger.w);
    try{
        root_relation::Lowering lowering(definition,math);
        const auto field=lowering.source(source);
        auto form=quad::decode(field,lowering);
        if(!form)return {};
        const auto zero=[](const auto& a){return a==0;};
        if(std::all_of(form->square.begin(),form->square.end(),zero)&&
           (!affine_carrier||std::all_of(form->linear.begin(),form->linear.end(),zero)))return {};
        charge_record(10);
        auto domain=std::make_shared<QuadraticDomain>();
        domain->form=std::move(*form);
        for(int a=0;a<3;++a)if(domain->form.square[a]!=0){
            const auto p=math.divide(math.negate(domain->form.linear[a]),math.multiply(2,domain->form.square[a]));
            domain->stationary[a]=math.text(p);
        }
        if(assembly)certify_components(*domain,*assembly,ledger.w);
        return domain;
    }catch(const root_relation::NonCertificate&){
        if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
        return {};
    }
}

namespace {
std::optional<Sign> wall_sign(const MotherGeometryContext& owner,const MotherFaceGeometry& face){
    std::optional<Sign> result;
    for(const auto id:face.children){
        const auto* piece=owner.source_faces.at(id).grid_patch();
        if(!piece||(result&&piece->sign()!=*result))return {};
        result=piece->sign();
    }
    return result;
}
std::optional<QuadraticPatch> adaptive_patch(const MotherFaceAddress& address){
    const auto& owner=*address.owner;
    if(!owner.adaptive||!owner.adaptive->quadratic||owner.private_carrier())return {};
    const auto& domain=*owner.adaptive->quadratic;
    const auto& current=owner.faces.at(address.face);
    Sign sign=Sign::Unresolved;
    if(current.root_plane){
        sign=wall_sign(owner,current).value_or(Sign::Unresolved);
        if(sign!=Sign::Positive&&sign!=Sign::Negative)return {};
    }
    // Different formal openings on the same side must never be collapsed
    // into a single sign integral. The complete root cover proves exhaustion.
    for(const auto& f:owner.faces)if(&f!=&current&&f.root_plane==current.root_plane){
        if(!f.root_plane)return {};
        const auto other=wall_sign(owner,f);
        if(!other||*other==sign)return {};
    }
    QuadraticPatch result{&domain.form,{},{},domain.stationary};
    for(int a=0;a<3;++a){
        result.lower[a]=owner.grid.exact_edges[a].front();
        result.upper[a]=owner.grid.exact_edges[a].back();
    }
    if(current.root_plane){
        const auto plane=*current.root_plane;
        const auto axis=result.axis=int(plane/2);
        if(plane%2)result.lower[axis]=result.upper[axis];
        else result.upper[axis]=result.lower[axis];
        result.positive=sign==Sign::Positive;
    }else if(!current.source_zero)return {};
    return result;
}
}

std::optional<QuadraticPatch> quadratic_patch(const GeometricFaceRef& face){
    if(auto ordered=ordered_face(face)){
        if(auto address=ordered->mother())return adaptive_patch(*address);
        return {};
    }
    const auto& stored=BoundaryAccess::get(face);
    if(!stored.input||!stored.input->charts||!stored.input->charts->quadratic)return {};
    const auto& domain=*stored.input->charts->quadratic;
    const auto& assembly=stored.input->assembly;
    const auto& grid=assembly.descriptor();
    QuadraticPatch result{&domain.form,{},{},domain.stationary};
    std::array<std::int64_t,3> indices;
    const PlanarAreaSupport* repeated=nullptr;
    if(const auto* patch=face.grid_patch()){
        const auto id=stored.id.value;
        if(id>=assembly.patches().size())return {};
        const auto& original=assembly.patches()[id];
        if(original.sign!=Sign::Positive&&original.sign!=Sign::Negative)return {};
        const auto& host=assembly.faces().at(original.face);
        for(const auto index:host.patches)
            if(index!=id&&assembly.patches().at(index).sign==original.sign)repeated=&patch->area();
        result.positive=original.sign==Sign::Positive;
        const auto& key=patch->key();
        result.axis=key.axis;
        for(int a=0,j=0;a<3;++a)indices[a]=a==key.axis?key.fixed_index:key.tangent_index[j++];
    }else if(face.cell_root()&&stored.owner&&stored.cell){
        if(stored.owner->root_surfaces().size()!=1)repeated=&face.cell_root()->projection();
        indices=stored.cell->index;
    }else return {};
    for(int a=0;a<3;++a){
        const auto i=static_cast<std::size_t>(indices[a]-grid.original.first_cell[a]);
        result.lower[a]=grid.exact_edges[a].at(i);
        result.upper[a]=grid.exact_edges[a].at(i+(a!=result.axis));
    }
    if(repeated){
        const auto part=domain.components.find(AreaAccess::owned(*repeated).get());
        if(part==domain.components.end())return {};
        const auto [axis,upper]=part->second;
        (upper?result.lower:result.upper)[axis]=*domain.stationary[axis];
    }
    return result;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 18:22 +0800 | Kunpeng Zhong | create (Codex-assisted)
