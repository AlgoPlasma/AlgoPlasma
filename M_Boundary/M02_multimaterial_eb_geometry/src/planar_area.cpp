// SPDX-License-Identifier: GPL-3.0-only
#include "area_support_detail.hpp"
#include <algorithm>
#include <type_traits>
namespace algoplasma::geometry::implicit::detail {
namespace {
bool contains(const std::vector<std::size_t>& ids,std::size_t target){return std::find(ids.begin(),ids.end(),target)!=ids.end();}
std::vector<std::size_t> regions(const PlanarBoundaryPoint& p){charge_record(p.negative_regions.size()+p.positive_regions.size());auto ids=p.negative_regions;ids.insert(ids.end(),p.positive_regions.begin(),p.positive_regions.end());return ids;}
std::vector<std::size_t> regions(const BoundaryIntervalIncidence& p){std::vector<std::size_t> ids;if(p.negative_region){charge_record();ids.push_back(*p.negative_region);}if(p.positive_region){charge_record();ids.push_back(*p.positive_region);}return ids;}
void append_boundary(AreaData& out,AreaBoundaryKind kind,int dimension,std::size_t entity,std::size_t trace,const std::vector<RectangleEdge>& edges,const std::vector<std::size_t>& associated) {
    charge_record(1+edges.size()+associated.size());auto data=std::make_shared<AreaBoundaryData>();data->owner=out.owner;data->kind=kind;data->dimension=dimension;data->entity=entity;data->trace=trace;data->edges=std::move(edges);data->associated=std::move(associated);
    if(auto ordinary=std::get_if<std::shared_ptr<const PlanarData>>(&out.owner))data->ordinary=PlanarAccess::planar(*ordinary);
    else std::visit([&](const auto& base){using T=typename std::decay_t<decltype(base)>::element_type;
        if constexpr(std::is_same_v<T,const ProductData>)data->product=ProductAccess::product(base);
        else if constexpr(std::is_same_v<T,const AffineData>)data->affine=AffineAccess::affine(base);
        else data->algebraic=AlgebraicAccess::algebraic(base);},std::get<std::shared_ptr<const SelectionData>>(out.owner)->base);
    out.boundary.push_back(AreaAccess::boundary(std::move(data)));
}
std::vector<RectangleEdge> stratum_edges(const ProductData& base,std::size_t entity) {
    std::vector<RectangleEdge> edges;for(int a=0;a<2;++a){auto part=base.supports[entity].axis_parts[a];if(part==0)edges.push_back(static_cast<RectangleEdge>(2*a));else if(part+1==base.axes[a].parts.size())edges.push_back(static_cast<RectangleEdge>(2*a+1));}
    return edges;
}
std::vector<RectangleEdge> stratum_edges(const AffineData& base,std::size_t entity) {
    std::vector<RectangleEdge> edges;const auto& points=base.supports[entity].vertices;
    for(int a=0;a<2;++a)for(int upper=0;upper<2;++upper){auto bound=original_rational(upper?base.request.upper[a]:base.request.lower[a],4096);bool all=true;for(const auto& p:points)all&=Rational(p.coordinates[a])==bound;if(all)edges.push_back(static_cast<RectangleEdge>(2*a+upper));}
    return edges;
}
std::vector<RectangleEdge> stratum_edges(const AlgebraicData& base,std::size_t entity){const auto& edges=base.supports.at(entity).request_edges;charge_record(edges.size());return edges;}
Result<PlanarAreaSupport> selected_area(StratifiedOwner expected,const StratifiedSelection& selection,std::size_t component,AnalysisWork& work) {
    try {
        auto owner=SelectionAccess::owned(selection);bool same=expected.index()==owner->base.index()&&std::visit([&](const auto& p){using P=std::decay_t<decltype(p)>;auto found=std::get_if<P>(&owner->base);return found&&found->get()==p.get();},expected);
        if(!same)fail("AREA_OWNER","selection and partition must share identical immutable backing data","area");
        if(owner->completeness!=LineCompleteness::Complete||component>=owner->components.size())fail("AREA_COMPONENT","requires complete selection and valid component","area");
        auto before=work.used;AnalysisScope scope(work);charge_record();auto out=std::make_shared<AreaData>();out->owner=owner;out->component=component;
        std::visit([&](const auto& base){
            if(base->completeness!=LineCompleteness::Complete)fail("AREA_PARTIAL","base partition is incomplete","area");
            using T=typename std::decay_t<decltype(base)>::element_type;
            if constexpr(std::is_same_v<T,const ProductData>)out->backend=AreaBackend::Product;
            else if constexpr(std::is_same_v<T,const AffineData>)out->backend=AreaBackend::Affine;
            else out->backend=AreaBackend::Algebraic;
            out->axes=base->request.axes;out->lower=base->request.lower;out->upper=base->request.upper;
            charge_record(base->request.planes.size());out->traces=base->request.planes;
            for(const auto& b:owner->boundary)if(contains(b.components,component))append_boundary(*out,AreaBoundaryKind::Stratum,base->strata[b.stratum].dimension,b.stratum,0,stratum_edges(*base,b.stratum),b.components);
        },owner->base);
        out->used=difference(work.used,before);return success(AreaAccess::area(std::move(out)));
    }catch(const Failure& e){return failure<PlanarAreaSupport>(e);}
}
int line_endpoint(const LinePartition& line,const std::string& point,EndpointRef endpoint) {
    if(endpoint.kind==EndpointKind::RequestLower)return compare_parameters(point,line.request().binding.lower);
    if(endpoint.kind==EndpointKind::RequestUpper)return compare_parameters(point,line.request().binding.upper);
    const auto& root=line.roots()[endpoint.root];auto order=compare_parameter_root(point,root.support,&root.location);
    return order==RootOrder::Unresolved?2:order==RootOrder::Less?-1:order==RootOrder::Greater?1:0;
}
}
Result<PlanarAreaSupport> area_with_work(const PlanarPartition& partition,std::size_t component,AnalysisWork& work) {
    try {
        auto owner=PlanarAccess::owned(partition);if(owner->completeness!=LineCompleteness::Complete||component>=owner->regions.size())fail("AREA_COMPONENT","requires complete ordinary partition and valid strict region","area");
        auto before=work.used;AnalysisScope scope(work);charge_record();auto out=std::make_shared<AreaData>();out->owner=owner;out->component=component;const auto& r=partition.request();out->axes=r.axes;out->lower=r.lower;out->upper=r.upper;out->embedding=AreaEmbedding{3-r.axes[0]-r.axes[1],r.fixed};
        charge_record();out->traces={{{"ordinary:"+r.source.value},r.source,r.fixed,"ordinary plane"}};
        for(const auto& curve:owner->curves)if(curve.negative_region==component||curve.positive_region==component)append_boundary(*out,AreaBoundaryKind::OrdinaryCurve,1,curve.id,0,{}, {curve.negative_region,curve.positive_region});
        for(std::size_t t=0;t<owner->boundary.size();++t)for(const auto& incidence:owner->boundary[t].incidence){auto ids=regions(incidence);if(contains(ids,component))append_boundary(*out,AreaBoundaryKind::RequestInterval,1,incidence.interval,t,{owner->boundary[t].edge},std::move(ids));}
        for(const auto& point:owner->points){auto ids=regions(point);if(contains(ids,component))append_boundary(*out,AreaBoundaryKind::RequestPoint,0,point.id,0,point.edges,std::move(ids));}
        out->used=difference(work.used,before);return success(AreaAccess::area(std::move(out)));
    }catch(const Failure& e){return failure<PlanarAreaSupport>(e);}
}
Result<PlanarAreaSupport> area_with_work(const ProductPartition& p,const ProductSelection& s,std::size_t c,AnalysisWork& w){return selected_area(ProductAccess::owned(p),s,c,w);}
Result<PlanarAreaSupport> area_with_work(const AffinePartition& p,const AffineSelection& s,std::size_t c,AnalysisWork& w){return selected_area(AffineAccess::owned(p),s,c,w);}
Result<PlanarAreaSupport> area_with_work(const AlgebraicPartition& p,const AlgebraicSelection& s,std::size_t c,AnalysisWork& w){return selected_area(AlgebraicAccess::owned(p),s,c,w);}
Result<AreaPointQuery> area_query_with_work(const PlanarAreaSupport& support,const std::array<std::string,2>& point,AnalysisWork& work) {
    try {
        const auto data=AreaAccess::owned(support);
        for(const auto& token:point) {
            if(data->backend==AreaBackend::Ordinary||data->backend==AreaBackend::Product)original_rational(token,4096);
            else {auto owner=std::get<std::shared_ptr<const SelectionData>>(data->owner);std::visit([&](const auto& base){
                using T=typename std::decay_t<decltype(base)>::element_type;
                if constexpr(std::is_same_v<T,const ProductData>)original_rational(token,4096);
                else affine_coordinate(token,base->request.maximum_derived_bits);},owner->base);}
        }
        auto before=work.used;AnalysisScope scope(work);AreaPointQuery out;
        try {
            if(auto owner=std::get_if<std::shared_ptr<const PlanarData>>(&data->owner)) {
                auto partition=PlanarAccess::planar(*owner);auto parent=planar_query_with_work(partition,point,work);rethrow_numeric_environment_failure(parent.diagnostics);if(!parent)fail(parent.diagnostics.front().code,parent.diagnostics.front().message,"area query");const auto& q=*parent.value;out.diagnostics=q.diagnostics;out.request_edges=q.edges;Sign sign=Sign::Unresolved;
                if(q.state==PlanarPointState::Outside)out.state=AreaPointState::Outside;
                else if(q.state==PlanarPointState::InteriorRegion) {out.state=*q.region==data->component?AreaPointState::Interior:AreaPointState::Outside;out.entity=q.region;sign=(*owner)->regions[*q.region].sign;if(out.state==AreaPointState::Interior){out.dimension=2;out.associated_components={data->component};}}
                else if(q.state==PlanarPointState::InteriorCurve) {const auto& c=(*owner)->curves[*q.curve];out.associated_components={c.negative_region,c.positive_region};out.entity=q.curve;out.boundary_kind=AreaBoundaryKind::OrdinaryCurve;sign=Sign::Zero;out.dimension=1;out.state=contains(out.associated_components,data->component)?AreaPointState::Boundary:AreaPointState::Outside;}
                else if(q.state==PlanarPointState::Boundary) {
                    if(q.boundary_point){const auto& p=(*owner)->points[*q.boundary_point];out.associated_components=regions(p);out.entity=p.id;out.boundary_kind=AreaBoundaryKind::RequestPoint;out.dimension=0;sign=p.source_sign;}
                    else {
                        bool found=false;for(const auto& edge:q.edges)for(const auto& trace:(*owner)->boundary)if(trace.edge==edge) {
                            auto active=1-edge_coordinate(edge).first;
                            for(const auto& incidence:trace.incidence){const auto& interval=trace.partition.open_intervals()[incidence.interval];auto lower=line_endpoint(trace.partition,point[active],interval.lower),upper=line_endpoint(trace.partition,point[active],interval.upper);
                                if(lower==2||upper==2)fail("AREA_BOUNDARY_UNRESOLVED","cannot order point in original request-edge intervals","area query");
                                if(lower>0&&upper<0){out.associated_components=regions(incidence);out.entity=incidence.interval;out.boundary_kind=AreaBoundaryKind::RequestInterval;out.dimension=1;sign=interval.signs.front().sign;found=true;break;}}
                        }
                        if(!found)fail("AREA_BOUNDARY_UNRESOLVED","no complete boundary interval contains this non-feature point","area query");
                    }
                    out.state=contains(out.associated_components,data->component)?AreaPointState::Boundary:AreaPointState::Outside;
                } else if(q.state==PlanarPointState::ZeroLayer)out.state=AreaPointState::Outside;
                if(sign!=Sign::Unresolved)out.signs.push_back({data->traces[0].key,sign});
            } else {
                auto selected_owner=std::get<std::shared_ptr<const SelectionData>>(data->owner);auto q=selection_query_with_work(SelectionAccess::selection(selected_owner),point,work);rethrow_numeric_environment_failure(q.diagnostics);if(!q)fail(q.diagnostics.front().code,q.diagnostics.front().message,"area query");
                out.entity=q.value->stratum;out.signs=std::move(q.value->signs);out.diagnostics=std::move(q.value->diagnostics);
                if(q.value->state==SelectionPointState::Interior) {out.state=q.value->component==data->component?AreaPointState::Interior:AreaPointState::Outside;if(out.state==AreaPointState::Interior){charge_record();out.dimension=2;out.associated_components={data->component};}}
                else if(q.value->state==SelectionPointState::Outside)out.state=AreaPointState::Outside;
                else if(q.value->state==SelectionPointState::RequestBoundary||q.value->state==SelectionPointState::NotSelected) {
                    out.associated_components=std::move(q.value->boundary_components);out.state=contains(out.associated_components,data->component)?AreaPointState::Boundary:AreaPointState::Outside;out.boundary_kind=AreaBoundaryKind::Stratum;out.dimension=q.value->dimension;
                    if(out.entity)std::visit([&](const auto& base){out.request_edges=stratum_edges(*base,*out.entity);},selected_owner->base);
                }
            }
            if(out.state==AreaPointState::Outside)out.dimension=-1;
        }catch(const Failure& e){out.state=AreaPointState::Unresolved;out.dimension=-1;out.diagnostics.push_back(e.diagnostic);}
        out.consumption=difference(work.used,before);return success(std::move(out));
    }catch(const Failure& e){return failure<AreaPointQuery>(e);}
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
AreaBackend PlanarAreaSupport::backend()const noexcept{return data_->backend;}
const std::array<int,2>& PlanarAreaSupport::axes()const noexcept{return data_->axes;}
const std::array<std::string,2>& PlanarAreaSupport::lower()const noexcept{return data_->lower;}
const std::array<std::string,2>& PlanarAreaSupport::upper()const noexcept{return data_->upper;}
std::size_t PlanarAreaSupport::component()const noexcept{return data_->component;}
const std::vector<PlaneTraceSpec>& PlanarAreaSupport::traces()const noexcept{return data_->traces;}
const std::optional<AreaEmbedding>& PlanarAreaSupport::embedding()const noexcept{return data_->embedding;}
const std::vector<AreaBoundaryRef>& PlanarAreaSupport::boundary()const noexcept{return data_->boundary;}
const AnalysisConsumption& PlanarAreaSupport::consumption()const noexcept{return data_->used;}
Result<PlanarAreaSupport> area_support(const PlanarPartition& p,std::size_t c,const AnalysisBudget& b){detail::AnalysisWork w{b,{}};return detail::area_with_work(p,c,w);}
Result<PlanarAreaSupport> area_support(const ProductPartition& p,const ProductSelection& s,std::size_t c,const AnalysisBudget& b){detail::AnalysisWork w{b,{}};return detail::area_with_work(p,s,c,w);}
Result<PlanarAreaSupport> area_support(const AffinePartition& p,const AffineSelection& s,std::size_t c,const AnalysisBudget& b){detail::AnalysisWork w{b,{}};return detail::area_with_work(p,s,c,w);}
Result<PlanarAreaSupport> area_support(const AlgebraicPartition& p,const AlgebraicSelection& s,std::size_t c,const AnalysisBudget& b){detail::AnalysisWork w{b,{}};return detail::area_with_work(p,s,c,w);}
Result<AreaPointQuery> PlanarAreaSupport::query(const std::array<std::string,2>& p,const AnalysisBudget& b)const{detail::AnalysisWork w{b,{}};return detail::area_query_with_work(*this,p,w);}
Result<AreaWitness> PlanarAreaSupport::witness(const AreaWitnessBudget& b)const{detail::AnalysisWork w{b.work,{}};return detail::witness_with_work(*this,b,w);}
AreaBoundaryKind AreaBoundaryRef::kind()const noexcept{return data_->kind;}
int AreaBoundaryRef::dimension()const noexcept{return data_->dimension;}
std::size_t AreaBoundaryRef::entity()const noexcept{return data_->entity;}
const std::vector<RectangleEdge>& AreaBoundaryRef::request_edges()const noexcept{return data_->edges;}
const std::vector<std::size_t>& AreaBoundaryRef::associated_components()const noexcept{return data_->associated;}
const PlanarPartition* AreaBoundaryRef::ordinary_partition()const noexcept{return data_->ordinary?&*data_->ordinary:nullptr;}
const ProductPartition* AreaBoundaryRef::product_partition()const noexcept{return data_->product?&*data_->product:nullptr;}
const AffinePartition* AreaBoundaryRef::affine_partition()const noexcept{return data_->affine?&*data_->affine:nullptr;}
const AlgebraicPartition* AreaBoundaryRef::algebraic_partition()const noexcept{return data_->algebraic?&*data_->algebraic:nullptr;}
const PlanarCurve* AreaBoundaryRef::ordinary_curve()const noexcept{return data_->ordinary&&data_->kind==AreaBoundaryKind::OrdinaryCurve?&data_->ordinary->curves()[data_->entity]:nullptr;}
const PlanarBoundaryTrace* AreaBoundaryRef::ordinary_trace()const noexcept{return data_->ordinary&&data_->kind==AreaBoundaryKind::RequestInterval?&data_->ordinary->boundary_traces()[data_->trace]:nullptr;}
const OpenInterval* AreaBoundaryRef::ordinary_interval()const noexcept{auto p=ordinary_trace();return p?&p->partition.open_intervals()[data_->entity]:nullptr;}
const PlanarBoundaryPoint* AreaBoundaryRef::ordinary_point()const noexcept{return data_->ordinary&&data_->kind==AreaBoundaryKind::RequestPoint?&data_->ordinary->boundary_points()[data_->entity]:nullptr;}
const StratifiedCell* AreaBoundaryRef::stratum()const noexcept{return data_->product?&data_->product->strata()[data_->entity]:data_->affine?&data_->affine->strata()[data_->entity]:data_->algebraic?&data_->algebraic->strata()[data_->entity]:nullptr;}
const ProductCellSupport* AreaBoundaryRef::product_support()const noexcept{return data_->product?&data_->product->supports()[data_->entity]:nullptr;}
const AffineCellSupport* AreaBoundaryRef::affine_support()const noexcept{return data_->affine?&data_->affine->supports()[data_->entity]:nullptr;}
const AlgebraicCellSupport* AreaBoundaryRef::algebraic_support()const noexcept{return data_->algebraic?&data_->algebraic->supports()[data_->entity]:nullptr;}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
