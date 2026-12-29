// SPDX-License-Identifier: GPL-3.0-only
#include "planar_product_detail.hpp"
#include <algorithm>
#include <limits>
#include <map>
#include <set>
namespace algoplasma::geometry::implicit::detail {
namespace {
void issue(ProductData& out,const Diagnostic& d){out.completeness=LineCompleteness::Partial;out.diagnostics.push_back(d);}
void capacity(std::size_t a,std::size_t b,const AnalysisWork& work) {
    if(a&&b>std::numeric_limits<std::size_t>::max()/a)
        fail("PRODUCT_RECORD_OVERFLOW","stratified product size overflows size_t","product");
    if(a*b>remaining_resource(work,AnalysisResource::Records))
        fail("ANALYSIS_RECORD_BUDGET","stratified product exceeds remaining parent record budget","product");
}
Sign trace_sign(const std::vector<TraceSign>& signs,const TraceKey& key) {
    auto it=std::find_if(signs.begin(),signs.end(),[&](const auto& s){return s.trace==key;});
    if(it==signs.end()||it->sign==Sign::Unresolved)fail("PRODUCT_AXIS_SIGN","complete axis lacks a required original fiber sign",key.value);
    return it->sign;
}
Sign multiply(Sign a,Sign b) {
    if(a==Sign::Unresolved||b==Sign::Unresolved)return Sign::Unresolved;
    if(a==Sign::Zero||b==Sign::Zero)return Sign::Zero;
    return a==b?Sign::Positive:Sign::Negative;
}
const std::vector<TraceSign>& point_signs(const TraceOverlay& overlay,EndpointRef ref) {
    if(ref.kind==EndpointKind::Root)return overlay.roots().at(ref.root).signs;
    return overlay.endpoint_events().at(ref.kind==EndpointKind::RequestLower?0:1).signs;
}
void axis_parts(ProductAxis& axis,AnalysisWork& work) {
    if(!axis.overlay) {
        capacity(3,1,work);charge_record(3);
        axis.parts={{0,0,true,{EndpointKind::RequestLower,0},{EndpointKind::RequestLower,0},{}},
                    {1,1,false,{EndpointKind::RequestLower,0},{EndpointKind::RequestUpper,0},{}},
                    {2,0,true,{EndpointKind::RequestUpper,0},{EndpointKind::RequestUpper,0},{}}};return;
    }
    const auto& overlay=*axis.overlay;const auto& intervals=overlay.open_intervals();
    if(intervals.empty())fail("PRODUCT_EMPTY_AXIS","complete axis must contain a positive-length open interval","product");
    capacity(intervals.size(),2,work);capacity(2*intervals.size()+1,1,work);
    for(std::size_t i=0;i<intervals.size();++i) {
        const auto& interval=intervals[i];
        charge_record();axis.parts.push_back({axis.parts.size(),0,i==0,interval.lower,interval.lower,point_signs(overlay,interval.lower)});
        charge_record();axis.parts.push_back({axis.parts.size(),1,false,interval.lower,interval.upper,interval.signs});
    }
    auto upper=intervals.back().upper;
    charge_record();axis.parts.push_back({axis.parts.size(),0,true,upper,upper,point_signs(overlay,upper)});
}
void build(ProductData& out,const std::vector<std::string>& keys,AnalysisWork& work) {
    std::map<std::string,std::size_t> cache;
    std::array<TraceOverlayRequest,2> fibers;
    for(std::size_t i=0;i<out.request.planes.size();++i) {
        const auto& plane=out.request.planes[i];std::size_t analysis;auto found=cache.find(keys[i]);
        if(found==cache.end()) {
            charge_record();++out.used.plane_analyses;
            auto a=analyze_product(out.definition,out.request,plane,work,out.used.witness_candidates);
            analysis=out.analyses.size();out.analyses.push_back(std::move(a));cache.emplace(keys[i],analysis);
        } else {analysis=found->second;++out.used.plane_cache_hits;record_cache_hit(work);}
        charge_record();PlaneEntry entry{plane,analysis,{}};const auto& a=out.analyses[analysis];
        if(a.route==ProductRoute::WholeZero){charge_record();out.zero.push_back({plane.key,2});}
        if(a.witness) {
            if(out.used.derived_roles>16-2||out.used.derived_roles>work.budget.maximum_traces||2>work.budget.maximum_traces-out.used.derived_roles)
                fail("PRODUCT_FIBER_ROLE_BUDGET","derived original-fiber roles exceed their shared bound",plane.key.value);
            for(int axis=0;axis<2;++axis) {
                TraceKey key{"product_fiber_"+std::to_string(i)+"_"+std::to_string(axis)};
                auto b=*a.fibers[axis];b.fixed[3-out.request.axes[0]-out.request.axes[1]]=plane.fixed;
                charge_record();fibers[axis].traces.push_back({key,plane.source,std::move(b),plane.role});
                entry.fibers[axis]=key;++out.used.derived_roles;
            }
        }
        out.planes.push_back(std::move(entry));
    }
    for(int axis=0;axis<2;++axis) {
        if(!fibers[axis].traces.empty()) {
            fibers[axis].budget=work.budget;auto result=overlay_with_work(out.definition,std::move(fibers[axis]),work);
            if(!result){rethrow_numeric_environment_failure(result.diagnostics);fail(result.diagnostics.front().code,result.diagnostics.front().message,"product");}
            charge_record();out.axes[axis].overlay=std::move(*result.value);
            const auto& overlay=*out.axes[axis].overlay;
            if(overlay.completeness()!=LineCompleteness::Complete) {
                out.diagnostics.insert(out.diagnostics.end(),overlay.diagnostics().begin(),overlay.diagnostics().end());
                fail("PRODUCT_AXIS_PARTIAL","a required original-fiber axis partition is incomplete","product");
            }
            if(!overlay.zero_traces().empty())fail("PRODUCT_ZERO_PLATFORM","an original representative fiber has a nonzero-length zero part","product");
        }
        axis_parts(out.axes[axis],work);
    }
    auto nu=out.axes[0].parts.size(),nv=out.axes[1].parts.size();
    capacity(nu,nv,work);auto count=nu*nv;
    // Both published main records are charged before either vector allocation.
    capacity(count,2,work);charge_record(2*count);out.strata.reserve(count);out.supports.reserve(count);
    for(std::size_t i=0;i<nu;++i)for(std::size_t j=0;j<nv;++j) {
        const auto& u=out.axes[0].parts[i];const auto& v=out.axes[1].parts[j];
        StratifiedCell s;s.id=out.strata.size();s.dimension=u.dimension+v.dimension;s.request_interior=!u.request_boundary&&!v.request_boundary;
        for(const auto& plane:out.planes) {
            const auto& a=out.analyses[plane.analysis];auto sign=a.entire_sign;
            if(a.witness)sign=multiply(multiply(trace_sign(u.signs,*plane.fibers[0]),trace_sign(v.signs,*plane.fibers[1])),a.witness->sign);
            if(sign==Sign::Unresolved)fail("PRODUCT_STRATUM_SIGN","a complete stratum requires every plane sign",plane.spec.key.value);
            // Sign vectors are bounded payload of the owning geometry record.
            s.signs.push_back({plane.spec.key,sign});
        }
        out.supports.push_back({s.id,{i,j}});out.strata.push_back(std::move(s));
    }
    auto link=[&](std::size_t upper,std::size_t lower) {
        charge_record(2);out.strata[upper].boundary.push_back(lower);out.strata[lower].cofaces.push_back(upper);
    };
    for(std::size_t i=0;i<nu;++i)for(std::size_t j=0;j<nv;++j) {
        auto id=i*nv+j;
        if(out.axes[0].parts[i].dimension){link(id,(i-1)*nv+j);link(id,(i+1)*nv+j);}
        if(out.axes[1].parts[j].dimension){link(id,i*nv+j-1);link(id,i*nv+j+1);}
    }
    out.completeness=LineCompleteness::Complete;
}
int endpoint_order(const ProductData& data,int axis,const std::string& parameter,EndpointRef endpoint) {
    if(endpoint.kind==EndpointKind::RequestLower)return compare_parameters(parameter,data.request.lower[axis]);
    if(endpoint.kind==EndpointKind::RequestUpper)return compare_parameters(parameter,data.request.upper[axis]);
    const auto& root=data.axes[axis].overlay->roots().at(endpoint.root).roots.front().root;
    auto result=compare_parameter_root(parameter,root.support,&root.location);
    return result==RootOrder::Less?-1:result==RootOrder::Greater?1:result==RootOrder::Equal?0:2;
}
std::optional<std::size_t> axis_location(const ProductData& data,int axis,const std::string& parameter) {
    const auto& parts=data.axes[axis].parts;
    // Inspect exact nodes in their certified order; reliable cached enclosures
    // avoid refinement when the decimal lies strictly outside an enclosure.
    for(std::size_t i=0;i<parts.size();i+=2) {
        int order=endpoint_order(data,axis,parameter,parts[i].lower);
        if(order==2)return std::nullopt;
        if(order==0)return i;
        if(order<0)return i-1;
    }
    return std::nullopt;
}
}
ProductPointQuery product_query(const ProductData& data,const std::array<std::string,2>& point,AnalysisWork& work) {
    ProductPointQuery out;auto before=work.used;
    try {
        bool boundary=false;
        for(int axis=0;axis<2;++axis) {
            int lower=compare_parameters(point[axis],data.request.lower[axis]),upper=compare_parameters(point[axis],data.request.upper[axis]);
            if(lower<0||upper>0){out.state=ProductPointState::Outside;out.consumption=difference(work.used,before);return out;}
            boundary|=lower==0||upper==0;
        }
        if(data.completeness!=LineCompleteness::Complete)fail("PRODUCT_QUERY_PARTIAL","base partition is incomplete","product query");
        auto u=axis_location(data,0,point[0]),v=axis_location(data,1,point[1]);
        if(!u||!v)fail("PRODUCT_QUERY_ORDER_UNRESOLVED","cannot prove point position against a scalar root","product query");
        auto id=*u*data.axes[1].parts.size()+*v;const auto& s=data.strata.at(id);
        out.state=boundary?ProductPointState::RequestBoundary:ProductPointState::InteriorStratum;
        out.stratum=id;out.dimension=s.dimension;out.signs=s.signs;
        for(const auto& layer:data.zero)out.zero_layers.push_back(layer.trace);
    }catch(const Failure& e){out.diagnostics.push_back(e.diagnostic);}
    out.consumption=difference(work.used,before);return out;
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
LineCompleteness ProductPartition::completeness()const noexcept{return data_->completeness;}
const ProductRequest& ProductPartition::request()const noexcept{return data_->request;}
const std::vector<PlaneEntry>& ProductPartition::planes()const noexcept{return data_->planes;}
const std::vector<PlaneAnalysis>& ProductPartition::analyses()const noexcept{return data_->analyses;}
const std::array<ProductAxis,2>& ProductPartition::axes()const noexcept{return data_->axes;}
const std::vector<StratifiedCell>& ProductPartition::strata()const noexcept{return data_->strata;}
const std::vector<ProductCellSupport>& ProductPartition::supports()const noexcept{return data_->supports;}
const std::vector<ProductZeroLayer>& ProductPartition::zero_layers()const noexcept{return data_->zero;}
const ProductConsumption& ProductPartition::consumption()const noexcept{return data_->used;}
const std::vector<Diagnostic>& ProductPartition::diagnostics()const noexcept{return data_->diagnostics;}
Result<ProductPointQuery> ProductPartition::query(const std::array<std::string,2>& point,const AnalysisBudget& budget)const {
    using namespace detail;try {
        for(const auto& token:point)original_rational(token,4096);
        AnalysisWork work{budget,{}};AnalysisScope scope(work);return success(product_query(*data_,point,work));
    }catch(const Failure& e){return failure<ProductPointQuery>(e);}
}
Result<ProductPartition> detail::product_with_work(const CheckedDefinition& definition,ProductRequest request,AnalysisWork& work) {
    using namespace detail;try {
        if(request.planes.empty()||request.planes.size()>8||request.planes.size()>request.maximum_planes)
            fail("PRODUCT_PLANE_COUNT","requires 1..8 plane roles within the requested bound","product");
        if(request.maximum_witness_candidates>64)fail("PRODUCT_WITNESS_LIMIT","witness candidate bound must not exceed 64","product");
        std::set<TraceKey> unique;std::vector<std::string> keys;
        for(const auto& plane:request.planes) {
            if(plane.key.value.empty()||!unique.insert(plane.key).second)fail("PRODUCT_TRACE_KEY","plane keys must be nonempty and unique","product");
            keys.push_back(plane_identity(definition,request,plane));
        }
        auto out=std::make_shared<ProductData>(ProductData{definition,std::move(request),LineCompleteness::Partial,{},{},{},{},{},{},{},{}});
        auto before=work.used;AnalysisScope scope(work);
        try {build(*out,keys,work);}catch(const Failure& e){issue(*out,e.diagnostic);}
        if(work.failure)issue(*out,*work.failure);
        out->used.work=difference(work.used,before);return success(ProductAccess::product(std::move(out)));
    }catch(const Failure& e){return failure<ProductPartition>(e);}
}
Result<ProductPartition> partition_product(const CheckedDefinition& d,ProductRequest r){detail::AnalysisWork work{r.budget,{}};return detail::product_with_work(d,std::move(r),work);}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
