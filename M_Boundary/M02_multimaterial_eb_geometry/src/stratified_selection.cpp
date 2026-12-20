// SPDX-License-Identifier: GPL-3.0-only
#include "planar_product_detail.hpp"
#include "planar_affine_detail.hpp"
#include "planar_algebraic_detail.hpp"
#include <algorithm>
#include <array>
#include <map>
#include <numeric>
#include <set>
#include <type_traits>
namespace algoplasma::geometry::implicit::detail {
namespace {
void validate_selector(const StrictSelector& selector,const std::vector<PlaneTraceSpec>& planes) {
    if(selector.nodes.empty()||selector.nodes.size()>128||selector.root>=selector.nodes.size())
        fail("SELECTOR_SIZE","selector requires 1..128 nodes and a valid root","selector");
    std::set<TraceKey> keys;for(const auto& p:planes)keys.insert(p.key);
    std::array<unsigned,128> depth{};
    for(std::size_t i=0;i<selector.nodes.size();++i) {
        const auto& n=selector.nodes[i];
        if(n.op==SelectorOp::Atom) {
            if(!keys.count(n.trace)||(n.sign!=Sign::Negative&&n.sign!=Sign::Positive))
                fail("SELECTOR_ATOM","strict atoms require a known plane key and Negative/Positive sign","selector");
            depth[i]=1;
        } else if(n.op==SelectorOp::And||n.op==SelectorOp::Or) {
            if(n.a>=i||n.b>=i)fail("SELECTOR_ORDER","children must precede their parent","selector");
            depth[i]=1+std::max(depth[n.a],depth[n.b]);
        } else fail("SELECTOR_OPERATION","unknown selector operation","selector");
        if(depth[i]>32)fail("SELECTOR_DEPTH","selector depth exceeds 32","selector");
    }
}
bool evaluate_selector(const StrictSelector& selector,const StratifiedCell& cell) {
    std::array<bool,128> value{};
    for(std::size_t i=0;i<selector.nodes.size();++i) {
        charge_node();const auto& n=selector.nodes[i];
        if(n.op==SelectorOp::Atom) {
            auto sign=std::find_if(cell.signs.begin(),cell.signs.end(),[&](const auto& x){return x.trace==n.trace;});
            if(sign==cell.signs.end()||sign->sign==Sign::Unresolved)
                fail("SELECTOR_SIGN_UNRESOLVED","an atom's original plane sign is unresolved","selector");
            value[i]=sign->sign==n.sign;
        } else value[i]=n.op==SelectorOp::And?value[n.a]&&value[n.b]:value[n.a]||value[n.b];
    }
    return value[selector.root];
}
/// Deliberately independent of product axes, root layout and rectangular support.
/// Connectivity is entirely the incidence of the actual selected strata.
void select_cells(const std::vector<StratifiedCell>& cells,SelectionData& out) {
    const auto count=cells.size();
    // Validate the whole generating incidence, including unselected strata and
    // true face-to-isolated-point links. Closure is its transitive reachability.
    for(std::size_t i=0;i<count;++i){
        const auto& c=cells[i];
        if(c.id!=i||c.dimension<0||c.dimension>2)fail("STRATIFICATION_ID","invalid local cell id or dimension","selection");
        for(auto b:c.boundary)if(b>=count||cells[b].dimension>=c.dimension||std::find(cells[b].cofaces.begin(),cells[b].cofaces.end(),i)==cells[b].cofaces.end())
            fail("STRATIFICATION_INCIDENCE","invalid or asymmetric descending boundary incidence","selection");
        for(auto p:c.cofaces)if(p>=count||cells[p].dimension<=c.dimension||std::find(cells[p].boundary.begin(),cells[p].boundary.end(),i)==cells[p].boundary.end())
            fail("STRATIFICATION_INCIDENCE","invalid or asymmetric ascending coface incidence","selection");
    }
    charge_record(count);std::vector<std::size_t> parent(count);std::iota(parent.begin(),parent.end(),0);
    charge_record(count);std::vector<bool> selected(count,false);
    charge_record(count);out.membership.resize(count);
    auto find=[&](std::size_t p){while(parent[p]!=p){parent[p]=parent[parent[p]];p=parent[p];}return p;};
    for(std::size_t i=0;i<count;++i) {
        if(cells[i].id!=i||cells[i].dimension<0||cells[i].dimension>2)
            fail("STRATIFICATION_ID","invalid local cell id or dimension","selection");
        if(cells[i].request_interior)selected[i]=evaluate_selector(out.selector,cells[i]);
    }
    for(std::size_t i=0;i<count;++i)if(selected[i]) {
        for(auto b:cells[i].boundary) {
            if(b>=count||cells[b].dimension>=cells[i].dimension)
                fail("STRATIFICATION_INCIDENCE","invalid immediate boundary incidence","selection");
            if(selected[b])parent[find(i)]=find(b);
        }
        if(cells[i].dimension<2)for(auto c:cells[i].cofaces) {
            if(c>=count||cells[c].dimension<=cells[i].dimension||!selected[c])
                fail("SELECTOR_OPEN_INVARIANT","a selected interior seam has an incompatible incident coface","selection");
        }
    }
    std::map<std::size_t,std::size_t> components;
    for(std::size_t i=0;i<count;++i)if(selected[i]) {
        auto root=find(i);auto found=components.find(root);std::size_t component;
        if(found==components.end()) {
            component=out.components.size();charge_record(2);out.components.push_back({component,{}});components.emplace(root,component);
        } else component=found->second;
        out.membership[i]=component;charge_record();out.components[component].strata.push_back(i);
    }
    // Propagate closure associations down incidence without unioning across an
    // unselected face. A zero point or line can bound several components.
    charge_record(count);std::vector<std::vector<std::size_t>> closure(count);
    for(std::size_t i=0;i<count;++i)if(out.membership[i]){charge_record();closure[i].push_back(*out.membership[i]);}
    for(int dimension=2;dimension>0;--dimension)for(std::size_t i=0;i<count;++i)if(cells[i].dimension==dimension) {
        for(auto b:cells[i].boundary)for(auto c:closure[i]) {
            auto& target=closure[b];if(std::find(target.begin(),target.end(),c)==target.end()){charge_record();target.push_back(c);}
        }
    }
    for(std::size_t i=0;i<count;++i)if(!selected[i]&&!closure[i].empty()) {
        charge_record();out.boundary.push_back({i,std::move(closure[i])});
    }
    out.completeness=LineCompleteness::Complete;
}
}
Result<StratifiedSelection> select_owner_with_work(StratifiedOwner owner,StrictSelector selector,AnalysisWork& work) {
    try {
        std::visit([&](const auto& owned){validate_selector(selector,owned->request.planes);},owner);
        auto out=std::make_shared<SelectionData>();out->base=std::move(owner);out->selector=std::move(selector);
        auto before=work.used;AnalysisScope scope(work);
        try {
            std::visit([&](const auto& owned){
                if(owned->completeness!=LineCompleteness::Complete)
                    fail("SELECTOR_BASE_PARTIAL","selection retains the incomplete base state","selection");
                select_cells(owned->strata,*out);
            },out->base);
        }catch(const Failure& e){out->completeness=LineCompleteness::Partial;out->diagnostics.push_back(e.diagnostic);}
        if(work.failure){out->completeness=LineCompleteness::Partial;out->diagnostics.push_back(*work.failure);}
        out->used=difference(work.used,before);return success(SelectionAccess::selection(std::move(out)));
    }catch(const Failure& e){return failure<StratifiedSelection>(e);}
}
Result<ProductSelection> select_with_work(const ProductPartition& base,StrictSelector selector,AnalysisWork& work) {
    return select_owner_with_work(ProductAccess::owned(base),std::move(selector),work);
}
Result<AffineSelection> select_with_work(const AffinePartition& base,StrictSelector selector,AnalysisWork& work) {
    return select_owner_with_work(AffineAccess::owned(base),std::move(selector),work);
}
Result<AlgebraicSelection> select_with_work(const AlgebraicPartition& base,StrictSelector selector,AnalysisWork& work){return select_owner_with_work(AlgebraicAccess::owned(base),std::move(selector),work);}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
LineCompleteness StratifiedSelection::completeness()const noexcept{return data_->completeness;}
const StrictSelector& StratifiedSelection::selector()const noexcept{return data_->selector;}
const std::vector<SelectedComponent>& StratifiedSelection::components()const noexcept{return data_->components;}
const std::vector<SelectionBoundary>& StratifiedSelection::boundary()const noexcept{return data_->boundary;}
const AnalysisConsumption& StratifiedSelection::consumption()const noexcept{return data_->used;}
const std::vector<Diagnostic>& StratifiedSelection::diagnostics()const noexcept{return data_->diagnostics;}
Result<ProductSelection> select_product(const ProductPartition& p,StrictSelector s,const AnalysisBudget& budget) {
    detail::AnalysisWork work{budget,{}};return detail::select_with_work(p,std::move(s),work);
}
Result<AffineSelection> select_affine(const AffinePartition& p,StrictSelector s,const AnalysisBudget& budget) {
    detail::AnalysisWork work{budget,{}};return detail::select_with_work(p,std::move(s),work);
}
Result<AlgebraicSelection> select_algebraic(const AlgebraicPartition& p,StrictSelector s,const AnalysisBudget& budget){detail::AnalysisWork work{budget,{}};return detail::select_with_work(p,std::move(s),work);}
Result<SelectionPointQuery> detail::selection_query_with_work(const StratifiedSelection& selection,const std::array<std::string,2>& point,AnalysisWork& work) {
    using namespace detail;try {const auto data=SelectionAccess::owned(selection);auto before=work.used;
        std::visit([&](const auto& owned){
            using T=typename std::decay_t<decltype(owned)>::element_type;
            for(const auto& token:point) {
                if constexpr(std::is_same_v<T,const ProductData>)original_rational(token,4096);
                else affine_coordinate(token,owned->request.maximum_derived_bits);
            }
        },data->base);
        AnalysisScope scope(work);SelectionPointQuery out;
        try {
        if(data->completeness!=LineCompleteness::Complete) {
            out.diagnostics.push_back({"SELECTION_QUERY_PARTIAL","selection is incomplete","selection query"});return success(std::move(out));
        }
        auto base=std::visit([&](const auto& owned){
            using T=typename std::decay_t<decltype(owned)>::element_type;
            if constexpr(std::is_same_v<T,const ProductData>)return product_query(*owned,point,work);
            else if constexpr(std::is_same_v<T,const AffineData>)return affine_query(*owned,point,work);
            else return static_cast<StratifiedPointQuery>(algebraic_query(*owned,point,work));
        },data->base);out.stratum=base.stratum;out.signs=std::move(base.signs);out.diagnostics=std::move(base.diagnostics);
        if(base.state==ProductPointState::Outside)out.state=SelectionPointState::Outside;
        else if(base.state==ProductPointState::RequestBoundary){out.state=SelectionPointState::RequestBoundary;out.dimension=base.dimension;}
        else if(base.state==ProductPointState::InteriorStratum) {
            if(data->membership.at(*base.stratum)) {
                out.state=SelectionPointState::Interior;out.dimension=2;out.component=data->membership[*base.stratum];
            } else {out.state=SelectionPointState::NotSelected;out.dimension=base.dimension;}
        }
        if(base.stratum&&!out.component)for(const auto& b:data->boundary)if(b.stratum==*base.stratum){charge_record(b.components.size());out.boundary_components=b.components;break;}
        }catch(const Failure& e){out.state=SelectionPointState::Unresolved;out.dimension=-1;out.component.reset();out.boundary_components.clear();out.diagnostics.push_back(e.diagnostic);}
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){return failure<SelectionPointQuery>(e);}
}
Result<SelectionPointQuery> StratifiedSelection::query(const std::array<std::string,2>& point,const AnalysisBudget& budget)const {detail::AnalysisWork work{budget,{}};return detail::selection_query_with_work(*this,point,work);}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 18:58 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-04 19:38 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
