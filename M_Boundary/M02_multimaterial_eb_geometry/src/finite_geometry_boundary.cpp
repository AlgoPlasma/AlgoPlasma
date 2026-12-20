// SPDX-License-Identifier: GPL-3.0-only
#include "oblique_affine_support.hpp"
#include "ordered_root_support_detail.hpp"
#include "curve_view_detail.hpp"
#include "transverse_union_detail.hpp"
#include "mother_geometry_detail.hpp"
#include "cylindrical_public_detail.hpp"
#include <stdexcept>
namespace algoplasma::geometry::implicit {
FiniteCapability FiniteFaceSupportRef::boundary_capability()const noexcept{
    if(detail::oblique_internal::ring(*this))return FiniteCapability::Complete;
    return detail::ordered_face(geometry_)||geometry_.piecewise_support()||geometry_.shared_support()?FiniteCapability::Complete:FiniteCapability::Partial;
}
std::size_t FiniteFaceSupportRef::cycle_count()const noexcept{
    if(detail::oblique_internal::ring(*this))return 1;
    if(auto p=detail::ordered_face(geometry_)){return detail::ordered_face_record(*p).cycles.size();}
    if(auto p=geometry_.piecewise_support())return p->boundary_cycles().size();
    if(auto p=geometry_.shared_support())return p->boundary_cycles().size();
    return 0;
}
bool FiniteFaceSupportRef::cycle_inner(std::size_t c)const{
    if(detail::oblique_internal::ring(*this)&&c==0)return false;
    if(auto p=detail::ordered_face(geometry_))return detail::ordered_face_record(*p).inner.at(c);
    if(auto p=geometry_.piecewise_support())return p->boundary_cycles().at(c).inner;
    if(auto p=geometry_.shared_support())return p->boundary_cycles().at(c).inner;
    throw std::out_of_range("legacy physical cycles unavailable; use original boundary");
}
std::size_t FiniteFaceSupportRef::cycle_use_count(std::size_t c)const{
    if(auto p=detail::oblique_internal::ring(*this)){if(c==0)return p->edges.size();}
    if(auto p=detail::ordered_face(geometry_))return detail::ordered_face_record(*p).cycles.at(c).size();
    if(auto p=geometry_.piecewise_support())return p->boundary_cycles().at(c).uses.size();
    if(auto p=geometry_.shared_support())return p->boundary_cycles().at(c).uses.size();
    throw std::out_of_range("legacy physical cycles unavailable");
}
FiniteBoundaryOccurrenceRef FiniteFaceSupportRef::cycle_use(std::size_t c,std::size_t u)const{
    if(u>=cycle_use_count(c))throw std::out_of_range("finite cycle use");
    return {*this,0,c,u};
}
std::size_t FiniteFaceSupportRef::isolated_count()const noexcept{
    if(auto p=detail::ordered_face(geometry_)){return detail::ordered_face_record(*p).isolated.size();}
    if(auto p=geometry_.piecewise_support())return p->isolated_boundary_points().size();
    if(auto p=geometry_.shared_support())return p->isolated_boundary_points().size();
    return 0;
}
FiniteBoundaryOccurrenceRef FiniteFaceSupportRef::isolated(std::size_t i)const{
    if(i>=isolated_count())throw std::out_of_range("finite isolated occurrence");
    return {*this,1,0,i};
}
std::size_t FiniteFaceSupportRef::original_boundary_count()const noexcept{
    if(auto p=detail::cylindrical_face(geometry_))return detail::cylindrical_original_use_count(*p);
    if(auto p=detail::ordered_face(geometry_)){const auto& face=detail::ordered_face_record(*p);if(!face.original_occurrences.empty())return face.original_occurrences.size();std::size_t n=0;for(const auto& cycle:face.cycles)n+=cycle.size();return n+face.isolated.size();}
    if(auto p=geometry_.grid_patch())return p->area().boundary().size();
    if(auto p=geometry_.cell_root())return p->projection_boundary().size();
    if(auto p=geometry_.whole_zero())return p->boundary().size();
    return 0;
}
FiniteBoundaryOccurrenceRef FiniteFaceSupportRef::original_boundary(std::size_t i)const{
    if(auto p=detail::cylindrical_face(geometry_))return detail::cylindrical_original_use(*this,*p,i);
    if(i>=original_boundary_count())throw std::out_of_range("finite original boundary");
    if(auto p=detail::ordered_face(geometry_))if(!detail::ordered_face_record(*p).original_occurrences.empty())return {*this,3,0,detail::ordered_face_record(*p).original_occurrences.at(i)};
    return {*this,2,0,i};
}
std::size_t FiniteFaceSupportRef::internal_feature_count()const noexcept{
    if(auto p=detail::cylindrical_face(geometry_))return detail::cylindrical_internal_feature_count(*p);
    if(auto p=detail::ordered_face(geometry_)){
        if(auto m=p->mother())return m->owner->faces[m->face].internal.size();
        if(auto u=p->material_union())return u->owner->faces[u->face].internal.size();
    }
    if(auto p=geometry_.piecewise_support())return p->internal_features().size();
    return 0;
}
FiniteFeatureRef FiniteFaceSupportRef::internal_feature(std::size_t i)const{
    if(auto p=detail::cylindrical_face(geometry_))return detail::FiniteAccess::feature(detail::cylindrical_internal_feature(*p,i));
    if(auto p=detail::ordered_face(geometry_)){
        if(auto m=p->mother())return detail::FiniteAccess::feature(std::make_shared<const detail::OrderedFeatureRef>(detail::MotherFeatureAddress{m->owner,m->owner->faces[m->face].internal.at(i)}));
        if(auto u=p->material_union())return detail::FiniteAccess::feature(std::make_shared<const detail::OrderedFeatureRef>(detail::TransverseUnionFeatureAddress{u->owner,u->owner->faces[u->face].internal.at(i)}));
    }
    if(auto p=geometry_.piecewise_support())return FiniteFeatureRef(p->internal_features().at(i));
    throw std::out_of_range("finite internal feature");
}
std::optional<PiecewiseBoundaryOccurrenceRef> FiniteBoundaryOccurrenceRef::piecewise_occurrence()const{
    if(auto p=detail::FiniteAccess::geometry(face_).piecewise_support()){
        if(kind_==0)return p->boundary_cycles().at(cycle_).uses.at(use_);
        if(kind_==1)return p->isolated_boundary_points().at(use_).occurrence;
    }return {};
}
std::optional<SharedBoundaryOccurrenceRef> FiniteBoundaryOccurrenceRef::shared_occurrence()const{
    if(auto p=detail::FiniteAccess::geometry(face_).shared_support()){
        if(kind_==0)return p->boundary_cycles().at(cycle_).uses.at(use_);
        if(kind_==1)return p->isolated_boundary_points().at(use_).occurrence;
    }return {};
}
const AreaBoundaryRef* FiniteBoundaryOccurrenceRef::legacy_area_boundary()const noexcept{
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_));p&&p->mother()){
        if(p->mother()->owner->private_carrier())return nullptr;
        const auto& use=detail::mother_occurrence(*this);return use.original.size()==1?use.original[0].legacy_area_boundary():nullptr;
    }
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_))){const auto& occurrence=detail::ordered_occurrences(*p)[detail::ordered_occurrence_index(*this)];return occurrence.original.size()==1?&occurrence.original[0]:nullptr;}
    if(kind_!=2)return nullptr;
    const auto& g=detail::FiniteAccess::geometry(face_);
    if(auto p=g.grid_patch())return &p->area().boundary()[use_];
    if(auto p=g.cell_root())return &p->projection_boundary()[use_];
    return nullptr;
}
const FaceRectangleBoundary* FiniteBoundaryOccurrenceRef::legacy_rectangle()const noexcept{
    if(kind_==2)if(auto p=detail::FiniteAccess::geometry(face_).whole_zero())return &p->boundary()[use_];
    return nullptr;
}
int FiniteBoundaryOccurrenceRef::dimension()const noexcept{
    if(auto u=detail::oblique_internal::use(*this))return u->geometry->oblique->dimension;
    if(auto p=detail::cylindrical_face(face_.original_geometry()))return detail::cylindrical_use_dimension(*p,use_);
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_));p&&p->mother())return p->mother()->owner->features[detail::mother_occurrence(*this).feature].finite.dimension;
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_))){const auto& use=detail::ordered_occurrences(*p)[detail::ordered_occurrence_index(*this)];return detail::ordered_feature_record(detail::ordered_feature_ref(*p,use.feature)).dimension;}
    if(auto p=piecewise_occurrence())return p->feature().dimension();
    if(auto p=shared_occurrence())return p->record().halfedge?1:0;
    if(auto p=legacy_area_boundary())return p->dimension();
    if(auto p=legacy_rectangle())return p->dimension;
    return -1;
}
std::optional<FiniteFeatureRef> FiniteBoundaryOccurrenceRef::feature()const{
    if(auto u=detail::oblique_internal::use(*this))return detail::FiniteAccess::feature(u->geometry);
    if(auto p=detail::cylindrical_face(face_.original_geometry()))return detail::FiniteAccess::feature(detail::cylindrical_use_feature(*p,use_));
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_));p&&p->mother()){
        const auto& owner=p->mother()->owner;const auto feature=detail::mother_occurrence(*this).feature;
        if(const auto* match=detail::mother_feature_transport(*owner,feature))
            return detail::FiniteAccess::feature(std::make_shared<const detail::OrderedFeatureRef>(match->target));
        return detail::FiniteAccess::feature(std::make_shared<const detail::OrderedFeatureRef>(detail::MotherFeatureAddress{owner,feature}));
    }
    if(auto p=piecewise_occurrence())return detail::FiniteAccess::feature(p->feature());
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_))){const auto& use=detail::ordered_occurrences(*p)[detail::ordered_occurrence_index(*this)];return detail::FiniteAccess::feature(std::make_shared<const detail::OrderedFeatureRef>(detail::ordered_feature_ref(*p,use.feature)));}
    return {};
}
std::optional<int> FiniteBoundaryOccurrenceRef::parameter_direction()const{
    if(auto u=detail::oblique_internal::use(*this))return u->direction;
    if(auto p=detail::cylindrical_face(face_.original_geometry()))return detail::cylindrical_use_direction(*p,use_);
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_));p&&p->mother()){
        const auto& native=detail::mother_occurrence(*this);
        const auto* match=detail::mother_feature_transport(*p->mother()->owner,native.feature);
        return native.parameter_direction*(match?match->direction:1);
    }
    if(auto p=piecewise_occurrence())return p->feature().dimension()==0?0:p->record().direction;
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_)))return detail::ordered_occurrences(*p)[detail::ordered_occurrence_index(*this)].parameter_direction;
    return {};
}
FiniteCapability FiniteBoundaryOccurrenceRef::provenance_capability()const noexcept{return !detail::ordered_face(detail::FiniteAccess::geometry(face_))&&kind_==2?FiniteCapability::Partial:FiniteCapability::Complete;}
bool FiniteBoundaryOccurrenceRef::same_object(const FiniteBoundaryOccurrenceRef& p)const noexcept{
    if(auto a=detail::ordered_face(detail::FiniteAccess::geometry(face_))){auto z=detail::ordered_face(detail::FiniteAccess::geometry(p.face_));return z&&detail::ordered_owner(*a)==detail::ordered_owner(*z)&&detail::ordered_occurrence_index(*this)==detail::ordered_occurrence_index(p);}
    if(auto a=piecewise_occurrence()){auto b=p.piecewise_occurrence();return b&&a->same_owner(*b)&&a->ordinal()==b->ordinal();}
    if(auto a=shared_occurrence()){auto b=p.shared_occurrence();return b&&a->same_owner(*b)&&a->ordinal()==b->ordinal();}
    return face_.same_owner(p.face_)&&kind_==p.kind_&&cycle_==p.cycle_&&use_==p.use_;
}
const PiecewiseFeatureRef* FiniteFeatureRef::piecewise_support()const noexcept{return std::get_if<PiecewiseFeatureRef>(&support_);}
Result<CurveView> FiniteFeatureRef::curve_view(const AnalysisBudget& budget)const{
    if(auto a=detail::oblique_internal::data(*this))return detail::ImplicitTopologyAccess::feature(*a).curve_view(budget);
    std::optional<detail::CurveViewBackend> backend;
    if(dimension()==1){if(auto p=piecewise_support())backend=*p;else if(auto q=std::get_if<std::shared_ptr<const detail::OrderedFeatureRef>>(&support_))backend=**q;}
    return detail::curve_view_internal::make_view(key(),std::move(backend),budget);
}
const std::string& FiniteFeatureRef::key()const noexcept{
    if(auto a=detail::oblique_internal::data(*this))return (*a)->key;
    if(auto p=piecewise_support())return p->key();
    if(auto p=std::get_if<std::shared_ptr<const detail::CylindricalFeatureRef>>(&support_))return (*p)->key;
    return detail::ordered_feature_record(*std::get<std::shared_ptr<const detail::OrderedFeatureRef>>(support_)).key;
}
int FiniteFeatureRef::dimension()const noexcept{
    if(auto a=detail::oblique_internal::data(*this))return (*a)->oblique->dimension;
    if(auto p=piecewise_support())return p->dimension();
    if(auto p=std::get_if<std::shared_ptr<const detail::CylindricalFeatureRef>>(&support_))return (*p)->dimension;
    return detail::ordered_feature_record(*std::get<std::shared_ptr<const detail::OrderedFeatureRef>>(support_)).dimension;
}
bool FiniteFeatureRef::closed()const noexcept{
    if(detail::oblique_internal::data(*this))return false;
    if(auto p=piecewise_support())return p->record().closed;
    if(auto p=std::get_if<std::shared_ptr<const detail::CylindricalFeatureRef>>(&support_))return detail::cylindrical_feature_closed(**p);
    return detail::ordered_closed(*std::get<std::shared_ptr<const detail::OrderedFeatureRef>>(support_));
}
bool FiniteFeatureRef::same_owner(const FiniteFeatureRef& p)const noexcept{
    if(support_.index()!=p.support_.index())return false;
    if(auto a=detail::oblique_internal::data(*this))
        return (*a)->oblique->plane==(*detail::oblique_internal::data(p))->oblique->plane;
    if(auto a=piecewise_support())return a->same_owner(*p.piecewise_support());
    if(auto a=std::get_if<std::shared_ptr<const detail::CylindricalFeatureRef>>(&support_))
        return (*a)->owner==std::get<std::shared_ptr<const detail::CylindricalFeatureRef>>(p.support_)->owner;
    return detail::ordered_owner(*std::get<std::shared_ptr<const detail::OrderedFeatureRef>>(support_))==detail::ordered_owner(*std::get<std::shared_ptr<const detail::OrderedFeatureRef>>(p.support_));
}
std::weak_ptr<const void> FiniteFeatureRef::lifetime()const noexcept{
    if(auto a=detail::oblique_internal::data(*this))return (*a)->oblique->plane;
    if(auto p=piecewise_support())return p->lifetime();
    if(auto p=std::get_if<std::shared_ptr<const detail::CylindricalFeatureRef>>(&support_))return (*p)->owner;
    return detail::ordered_owner(*std::get<std::shared_ptr<const detail::OrderedFeatureRef>>(support_));
}
Result<FiniteFeatureQuery> FiniteFeatureRef::query(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{
    if(auto a=detail::oblique_internal::data(*this)){
        auto r=detail::ImplicitTopologyAccess::feature(*a).query(p,b);
        if(!r)return {std::nullopt,r.diagnostics};
        auto& q=*r.value;
        return detail::success(FiniteFeatureQuery{q.state,q.hit,q.boundary,std::move(q.position),q.consumption,std::move(q.diagnostics)});
    }
    if(auto c=std::get_if<std::shared_ptr<const detail::CylindricalFeatureRef>>(&support_)){
        auto result=detail::cylindrical_feature_query(**c,p,b);
        if(!result)return {std::nullopt,result.diagnostics};
        auto& hit=*result.value;
        return detail::success(FiniteFeatureQuery{hit.state,hit.hit,hit.boundary,std::move(hit.position),hit.consumption,std::move(hit.diagnostics)});
    }
    return detail::finite_internal::public_query<FiniteFeatureQuery>(p,b,[&](const auto& q,auto& w)->Result<FiniteFeatureQuery>{
        auto r=piecewise_support()?detail::geometry_internal::feature_query_with_work(*piecewise_support(),q,w):detail::ordered_feature_query(*std::get<std::shared_ptr<const detail::OrderedFeatureRef>>(support_),q,w);if(!r)return {std::nullopt,r.diagnostics};
        FiniteFeatureQuery out;out.state=r.value->state;out.hit=r.value->hit;out.boundary=r.value->boundary;
        out.position=std::move(r.value->position);out.consumption=r.value->consumption;out.diagnostics=std::move(r.value->diagnostics);return detail::success(std::move(out));
    });
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 21:02 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:27 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)
