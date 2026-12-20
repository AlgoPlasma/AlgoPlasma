// SPDX-License-Identifier: GPL-3.0-only
#include "oblique_affine_support.hpp"
#include "implicit_topology_detail.hpp"
#include "ordered_root_support_detail.hpp"
#include "piecewise_geometry_detail.hpp"
#include "assembled_geometry_detail.hpp"
#include "curve_view_detail.hpp"
#include "transverse_detail.hpp"
#include "transverse_union_detail.hpp"
#include "single_source_material_detail.hpp"
#include "mother_geometry_detail.hpp"
#include "cylindrical_public_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
FragmentVolumeRef fragment_volume(std::shared_ptr<const std::string> identity,const CellKey& cell,const VolumeSupport& support,std::size_t maximum,bool metered) {
    auto key=metered?single_source_owned_key({*identity,"volume",cell_address(cell),std::to_string(support.id())},maximum):checked_key({*identity,"volume",cell_address(cell),std::to_string(support.id())},4194304);
    charge_record();
    auto data=std::make_shared<const FragmentVolumeData>(FragmentVolumeData{std::move(key),
        {Coordinates::XYZ,cell,support.request().lower,support.request().upper},support});
    return ImplicitTopologyAccess::volume(std::move(data));
}
FeatureGeometryRef feature_geometry(std::shared_ptr<const std::string> identity,const BoundaryVertexRef& vertex,std::size_t maximum,bool metered) {
    auto key=metered?single_source_owned_key({*identity,"point",vertex.key()},maximum):checked_key({*identity,"point",vertex.key()},4194304);
    charge_record();
    return ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{std::move(key),vertex}));
}
FeatureGeometryRef feature_geometry(std::shared_ptr<const std::string> identity,const BoundaryCurveRef& curve,std::size_t maximum,bool metered) {
    auto key=metered?single_source_owned_key({*identity,"curve",curve.key()},maximum):checked_key({*identity,"curve",curve.key()},4194304);
    charge_record();
    return ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{std::move(key),curve}));
}
Result<FragmentPointQuery> fragment_query_with_work(const FragmentVolumeRef& ref,const PhysicalPoint& point,AnalysisWork& work) {
    const auto before=work.used;
    FragmentPointQuery out;
    const auto& support=ImplicitTopologyAccess::get(ref).support;
    if(auto cylinder=std::get_if<CylindricalVolumeRef>(&support))return cylindrical_volume_query(*cylinder,point,work);
    if(auto ordered=std::get_if<OrderedVolumeRef>(&support)){
        if(auto m=ordered->mother())return mother_volume_query(*m,point,work);
        if(geometry_internal::stopped(work)){if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
        try{AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto p=geometry_internal::parse_point(point,ledger.w);auto result=ordered_volume_query(*ordered,p,work);if(result)result.value->consumption=difference(work.used,before);return result;}
        catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
        catch(const Failure& e){
            if(is_numeric_environment_failure(e.diagnostic)||!work.failure)return failure<FragmentPointQuery>(e);
            return success(finite_internal::stopped<FragmentPointQuery>(work,before));
        }
    }
    if(auto piecewise=std::get_if<PiecewiseVolumeSupportRef>(&support)){
        if(geometry_internal::stopped(work)){if(work.failure)out.diagnostics.push_back(*work.failure);return success(std::move(out));}
        try{
            AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto point3=geometry_internal::parse_point(point,ledger.w);auto result=geometry_internal::volume_query_with_work(*piecewise,point3,work);
            if(!result)return {std::nullopt,result.diagnostics};
            out.state=static_cast<FragmentPointState>(result.value->state);out.diagnostics=std::move(result.value->diagnostics);
        }catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
        catch(const Failure& e){if(!work.failure)return failure<FragmentPointQuery>(e);out=FragmentPointQuery{};out.diagnostics.push_back(*work.failure);}
        out.consumption=difference(work.used,before);return success(std::move(out));
    }
    try {
        AnalysisScope scope(work);
        const auto& data=ImplicitTopologyAccess::get(ref);
        if(point.coordinates!=Coordinates::XYZ || data.scope.coordinates!=Coordinates::XYZ)
            fail("TOPOLOGY_COORDINATES_UNSUPPORTED","this complete support backend accepts explicit XYZ source coordinates only","volume query");
        auto result=volume_query_with_work(std::get<VolumeSupport>(data.support),point.values,work);
        if(!result) out.diagnostics=result.diagnostics;
        else {
            const auto& query=*result.value;
            switch(query.state) {
            case CellPointState::Interior:out.state=FragmentPointState::Interior;break;
            case CellPointState::Boundary:out.state=FragmentPointState::Boundary;break;
            case CellPointState::Outside:out.state=FragmentPointState::Outside;break;
            case CellPointState::Unresolved:break;
            }
            out.diagnostics=query.diagnostics;
        }
    } catch(const support_internal::InputError& e){return {std::nullopt,{e.diagnostic}};}
    catch(const Failure& e) {out.diagnostics.push_back(e.diagnostic);}
    if(work.failure) out.diagnostics.push_back(*work.failure);
    out.consumption=difference(work.used,before);
    return success(std::move(out));
}
} // namespace algoplasma::geometry::implicit::detail
namespace algoplasma::geometry::implicit {
const std::string& FragmentVolumeRef::key() const noexcept{return data_->key;}
const FragmentCellScope& FragmentVolumeRef::scope() const noexcept{return data_->scope;}
const VolumeSupport* FragmentVolumeRef::single_cell_support() const noexcept{return std::get_if<VolumeSupport>(&data_->support);}
Result<FragmentPointQuery> FragmentVolumeRef::query(const PhysicalPoint& point,const AnalysisBudget& budget) const {
    detail::AnalysisWork work{budget,{}};
    return detail::fragment_query_with_work(*this,point,work);
}
const PiecewiseVolumeSupportRef* FragmentVolumeRef::piecewise_support()const noexcept{return std::get_if<PiecewiseVolumeSupportRef>(&data_->support);}
Result<FragmentPointQuery> FragmentVolumeRef::query_exact(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{
    if(data_->oblique)return detail::finite_internal::public_query<FragmentPointQuery>(p,b,
        [&](const auto& point,auto& work){return detail::oblique_internal::volume_at(*data_,point,work);});
    if(auto cylinder=std::get_if<detail::CylindricalVolumeRef>(&data_->support))return detail::cylindrical_volume_query(*cylinder,p,b);
    if(auto ordered=std::get_if<detail::OrderedVolumeRef>(&data_->support))
        return detail::finite_internal::public_query<FragmentPointQuery>(p,b,[&](const auto& point,auto& work){return detail::ordered_volume_query(*ordered,point,work);});
    auto support=piecewise_support();if(!support)return {std::nullopt,{{"TOPOLOGY_EXACT_UNSUPPORTED","legacy volume retains its original decimal query contract","fragment"}}};
    auto q=support->query(p,b);if(!q)return {std::nullopt,q.diagnostics};FragmentPointQuery out;out.state=static_cast<FragmentPointState>(q.value->state);out.consumption=q.value->consumption;out.diagnostics=std::move(q.value->diagnostics);return detail::success(std::move(out));
}
const PiecewiseFeatureRef* FeatureGeometryRef::piecewise_support()const noexcept{return std::get_if<PiecewiseFeatureRef>(&data_->support);}
Result<CurveView> FeatureGeometryRef::curve_view(const AnalysisBudget& budget)const{
    std::optional<detail::CurveViewBackend> support;
    if(dimension()==1)std::visit([&](const auto& p){using T=std::decay_t<decltype(p)>;if constexpr(!std::is_same_v<T,BoundaryVertexRef>&&!std::is_same_v<T,std::shared_ptr<const detail::CylindricalFeatureRef>>)support=p;},data_->support);
    return detail::curve_view_internal::make_view(key(),std::move(support),budget);
}
const AssembledFeatureSupportRef* FeatureGeometryRef::assembled_support()const noexcept{return std::get_if<AssembledFeatureSupportRef>(&data_->support);}
Result<PiecewiseFeatureQuery> FeatureGeometryRef::query(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{
    if(data_->oblique)return detail::finite_internal::public_query<PiecewiseFeatureQuery>(p,b,
        [&](const auto& point,auto& work){return detail::oblique_internal::feature_at(*data_->oblique,point,work);});
    if(auto c=std::get_if<std::shared_ptr<const detail::CylindricalFeatureRef>>(&data_->support))return detail::cylindrical_feature_query(**c,p,b);
    if(auto ordered=std::get_if<detail::OrderedFeatureRef>(&data_->support))return detail::finite_internal::public_query<PiecewiseFeatureQuery>(p,b,[&](const auto& q,auto& w){return detail::ordered_feature_query(*ordered,q,w);});
    if(auto support=piecewise_support())return support->query(p,b);
    if(auto support=assembled_support())return support->query(p,b);
    return {std::nullopt,{{"TOPOLOGY_EXACT_UNSUPPORTED","no complete exact piecewise feature backend","feature"}}};}
const std::string& FeatureGeometryRef::key() const noexcept{return data_->key;}
int FeatureGeometryRef::dimension() const noexcept{if(auto c=std::get_if<std::shared_ptr<const detail::CylindricalFeatureRef>>(&data_->support))return (*c)->dimension;if(auto p=std::get_if<detail::OrderedFeatureRef>(&data_->support))return detail::ordered_feature_record(*p).dimension;if(auto p=assembled_support())return p->dimension();if(auto p=std::get_if<PiecewiseFeatureRef>(&data_->support))return p->dimension();return std::holds_alternative<BoundaryVertexRef>(data_->support)?0:1;}
const BoundaryVertexRef* FeatureGeometryRef::boundary_vertex() const noexcept{return std::get_if<BoundaryVertexRef>(&data_->support);}
const BoundaryCurveRef* FeatureGeometryRef::boundary_curve() const noexcept{return std::get_if<BoundaryCurveRef>(&data_->support);}
Result<BoundaryPosition> FeatureGeometryRef::locate_vertex(const std::string& width,const AnalysisBudget& budget) const {
    if(auto c=std::get_if<std::shared_ptr<const detail::CylindricalFeatureRef>>(&data_->support))return detail::cylindrical_vertex_position(**c,width,budget);
    if(auto ordered=std::get_if<detail::OrderedFeatureRef>(&data_->support)){detail::AnalysisWork work{budget,{}};return detail::ordered_vertex_position(*ordered,width,work);}
    if(auto vertex=boundary_vertex()) return vertex->locate(width,budget);
    return {std::nullopt,{{"TOPOLOGY_FEATURE_UNSUPPORTED","no complete vertex backend for this geometry","feature query"}}};
}
Result<BoundaryCurveLocation> FeatureGeometryRef::locate_curve(std::size_t chart,const std::string& p,const std::string& width,const AnalysisBudget& budget)const{
    if(auto ordered=std::get_if<detail::OrderedFeatureRef>(&data_->support)){detail::AnalysisWork work{budget,{}};return detail::ordered_curve_position(*ordered,chart,p,width,work);}
    if(auto curve=boundary_curve())return curve->query(chart,p,width,budget);
    return {std::nullopt,{{"TOPOLOGY_FEATURE_UNSUPPORTED","no complete curve backend for this geometry","feature query"}}};
}
Result<BoundaryCurveLocation> FeatureGeometryRef::locate_curve(const std::string& parameter,const std::string& width,const AnalysisBudget& budget) const {
    if(auto ordered=std::get_if<detail::OrderedFeatureRef>(&data_->support)){if(auto m=ordered->mother()){if(detail::mother_chart_count(*m)!=1)return {std::nullopt,{{"TOPOLOGY_FEATURE_UNSUPPORTED","explicit chart required for complete multi-chart curve","feature query"}}};detail::AnalysisWork work{budget,{}};return detail::ordered_curve_position(*ordered,0,parameter,width,work);}if((ordered->material_union()?ordered->material_union()->owner->features[ordered->material_union()->feature].geometry.arcs.size():ordered->transverse()?ordered->transverse()->owner->features[ordered->transverse()->feature].arcs.size():detail::ordered_feature_record(*ordered).arcs.size())!=1)return {std::nullopt,{{"TOPOLOGY_FEATURE_UNSUPPORTED","explicit chart required for complete multi-chart curve","feature query"}}};detail::AnalysisWork work{budget,{}};return detail::ordered_curve_position(*ordered,0,parameter,width,work);}
    if(auto curve=boundary_curve()) return curve->query(parameter,width,budget);
    return {std::nullopt,{{"TOPOLOGY_FEATURE_UNSUPPORTED","no complete single-chart curve backend for this geometry","feature query"}}};
}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)
