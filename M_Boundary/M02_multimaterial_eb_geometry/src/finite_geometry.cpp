// SPDX-License-Identifier: GPL-3.0-only
#include "oblique_affine_support.hpp"
#include "cartesian_faces_detail.hpp"
#include "implicit_equivalence.hpp"
#include "ordered_root_support_detail.hpp"
#include "ordered_clip_detail.hpp"
#include "transverse_detail.hpp"
#include "transverse_union_detail.hpp"
#include "mother_geometry_detail.hpp"
#include "signed_factor_plane.hpp"
#include "curved_rim_signs.hpp"
#include "section_sweep_detail.hpp"
#include "coupled_fiber_geometry.hpp"
#include "convex_charts.hpp"
#include "cylindrical_public_detail.hpp"
#include <stdexcept>
namespace algoplasma::geometry::implicit::detail::finite_internal {
const CheckedDefinition& definition(const GeometricFaceRef& g)noexcept{
    if(auto p=cylindrical_face(g))return cylindrical_definition(*p->owner);
    if(auto p=ordered_face(g))return ordered_definition(*p);
    if(auto p=g.piecewise_support())return p->definition();
    if(auto p=g.shared_support())return p->definition();
    const auto& d=BoundaryAccess::get(g);
    if(!d.input&&d.owner)return field_owner(CellAccess::get(*d.owner).context->definition);
    return field_owner(FacesAccess::get(d.input->assembly).input->definition);
}
std::size_t piece_position(const FiniteFaceSupportRef& f,std::size_t ordinal,Work& w){
    auto g=f.original_geometry();
    for(std::size_t i=0;i<f.piece_count();++i){
        w.comparison();
        if(auto p=g.piecewise_support()){if(p->pieces()[i].ordinal()==ordinal)return i;}
        else if(auto p=g.shared_support()){if(p->pieces()[i].ordinal()==ordinal)return i;}
        else if(cylindrical_face(g)){if(ordinal==i)return i;}
        else if(auto ordered=ordered_face(g);ordered&&(ordered->material_union()||ordered->mother())){if(ordinal==i)return i;}else if(ordinal==0)return 0;
    }
    fail("FINITE_PIECE_OWNER","hit does not belong to the actual complete face","finite geometry");
}
}
namespace algoplasma::geometry::implicit {
FiniteFaceSupportRef GeometricFaceRef::finite_support()const{return FiniteFaceSupportRef(*this);}
Result<FiniteFaceQuery> GeometricFaceRef::query(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{return finite_support().query(p,b);}
const std::string& FiniteFaceSupportRef::key()const noexcept{return geometry_.key();}
const CheckedDefinition* FiniteFaceSupportRef::analytic_definition()const noexcept{
    const auto* p=detail::cylindrical_face(geometry_);
    if(p&&detail::cylindrical_nodal(*p->owner))return nullptr;
    return &detail::finite_internal::definition(geometry_);
}
const CheckedDefinition& FiniteFaceSupportRef::definition()const{
    if(const auto* d=analytic_definition())return *d;
    throw std::logic_error("a nodal field has no analytic definition");
}
const GridFaceKey* FiniteFaceSupportRef::grid_face()const noexcept{return geometry_.grid_face();}
const CellKey* FiniteFaceSupportRef::cell()const noexcept{return geometry_.cell();}
std::size_t FiniteFaceSupportRef::piece_count()const noexcept{
    if(auto p=detail::cylindrical_face(geometry_))return detail::cylindrical_face_piece_count(*p);
    if(auto p=detail::ordered_face(geometry_))if(auto m=p->mother())return m->owner->faces[m->face].children.size();
    if(auto p=detail::ordered_face(geometry_))if(auto u=p->material_union())return u->owner->faces[u->face].pieces.size();
    if(auto p=geometry_.piecewise_support())return p->pieces().size();
    if(auto p=geometry_.shared_support())return p->pieces().size();
    return 1;
}
FiniteFacePieceRef FiniteFaceSupportRef::piece(std::size_t n)const{
    if(n>=piece_count())throw std::out_of_range("finite piece");
    return FiniteFacePieceRef(*this,n);
}
bool FiniteFaceSupportRef::same_owner(const FiniteFaceSupportRef& p)const noexcept{return
    &detail::BoundaryAccess::get(detail::oblique_internal::original(geometry_))==
    &detail::BoundaryAccess::get(detail::oblique_internal::original(p.geometry_));}
std::weak_ptr<const void> FiniteFaceSupportRef::lifetime()const noexcept{return detail::BoundaryAccess::owned(detail::oblique_internal::original(geometry_));}
std::optional<PiecewiseFacePieceRef> FiniteFacePieceRef::piecewise_piece()const{
    if(auto p=face_.original_geometry().piecewise_support())return p->pieces().at(index_);
    return {};
}
std::optional<SharedFacePieceRef> FiniteFacePieceRef::shared_piece()const{
    if(auto p=face_.original_geometry().shared_support())return p->pieces().at(index_);
    return {};
}
const RootSurfaceSupport* FiniteFacePieceRef::root_surface()const noexcept{auto g=detail::FiniteAccess::geometry(face_);if(auto p=detail::ordered_face(g))if(auto m=p->mother())return m->owner->private_carrier()?nullptr:detail::mother_piece(*m,index_).root_surface();if(auto p=detail::ordered_face(g)){if(auto u=p->material_union())if(u->owner->faces[u->face].role!=FaceRole::MaterialInterface)return nullptr;auto original=detail::ordered_piece_face(*p,index_);const auto& f=detail::ordered_face_record(original);if(!f.source)return nullptr;for(std::size_t slot=0;slot<source_count();++slot)if(detail::ordered_source_effective(original,slot))return &detail::ordered_source(original,slot).root;return nullptr;}return g.cell_root();}
const PlanarAreaSupport* FiniteFacePieceRef::planar_area()const noexcept{
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_)))if(auto m=p->mother())return m->owner->private_carrier()?nullptr:detail::mother_piece(*m,index_).planar_area();
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_))){auto original=detail::ordered_piece_face(*p,index_);const auto& f=detail::ordered_face_record(original);return f.area?&*f.area:&detail::ordered_source(original,0).root.projection();}
    if(auto p=detail::FiniteAccess::geometry(face_).grid_patch())return &p->area();
    return nullptr;
}
std::size_t FiniteFacePieceRef::source_count()const noexcept{
    if(auto p=detail::cylindrical_face(face_.original_geometry()))return detail::cylindrical_face_source_count(*p,index_);
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_)))if(auto m=p->mother()){
        if(m->owner->coupled_fiber)return m->owner->coupled_fiber->topology.faces[m->face].source.has_value();
        if(m->owner->envelope)return m->owner->faces[m->face].source_zero;
        return m->owner->section_sweep?1:detail::mother_piece(*m,index_).source_count();
    }
    if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(face_))){auto original=detail::ordered_piece_face(*p,index_);p=&original;if(auto transverse=p->transverse())return transverse->owner->faces[transverse->face].source_slots.size();if(auto clipped=p->clipped())return clipped->owner->faces[clipped->piece].source_slots.size();const auto& slots=detail::ordered_face_record(*p).source_indices;return slots.empty()?2:slots.size();}
    if(auto p=detail::FiniteAccess::geometry(face_).piecewise_support())return p->pieces()[index_].source_facts().size();
    if(auto p=detail::FiniteAccess::geometry(face_).shared_support())return p->pieces()[index_].source_facts().size();
    return 1;
}
SourceSupportRef FiniteFacePieceRef::source(std::size_t n)const{
    if(n>=source_count())throw std::out_of_range("finite source");
    return SourceSupportRef(*this,n);
}
bool FiniteFacePieceRef::same_object(const FiniteFacePieceRef& p)const noexcept{return face_.same_owner(p.face_)&&index_==p.index_;}
std::optional<PieceSourceFactRef> SourceSupportRef::piecewise_fact()const{
    if(auto p=piece_.piecewise_piece())return p->source_facts().at(index_);
    return {};
}
std::optional<SharedSourceFactRef> SourceSupportRef::shared_fact()const{
    if(auto p=piece_.shared_piece())return p->source_facts().at(index_);
    return {};
}
const SourceId& SourceSupportRef::source()const noexcept{
    auto g=detail::FiniteAccess::geometry(piece_.face());
    if(auto p=detail::cylindrical_face(g))return detail::cylindrical_face_source(*p,piece_.index(),index_);
    if(auto p=detail::ordered_face(g))if(auto m=p->mother()){
        if(const auto& sweep=m->owner->section_sweep){
            const auto patch=m->owner->faces[m->face].children[piece_.index()];
            return detail::sweep_patch_source(*sweep,sweep->patches[patch]);
        }
        if(const auto& fiber=m->owner->coupled_fiber)return *fiber->topology.faces[m->face].source;
        if(const auto& atlas=m->owner->envelope)return atlas->shell.data->convex->source;
        return m->owner->strict_section?m->owner->strict_section->source:m->owner->curved_rim?m->owner->curved_rim->source:
            m->owner->signed_factor?m->owner->signed_factor->source:detail::mother_piece(*m,piece_.index()).source(index_).source();
    }
    if(auto p=detail::ordered_face(g))return detail::ordered_source(detail::ordered_piece_face(*p,piece_.index()),index_).id;
    if(auto p=g.piecewise_support())return p->pieces()[piece_.index()].source_facts()[index_].record().source;
    if(auto p=g.shared_support())return p->pieces()[piece_.index()].source_facts()[index_].record().source;
    if(auto p=g.cell_root())return p->gradient_source();
    if(auto p=g.whole_zero())return p->evidence().source;
    if(const auto& d=detail::BoundaryAccess::get(g);!d.input&&d.owner)return d.owner->request().source;
    return detail::BoundaryAccess::get(g).input->request.faces.source;
}
const CheckedDefinition* SourceSupportRef::analytic_definition()const noexcept{return piece_.face().analytic_definition();}
const CheckedDefinition& SourceSupportRef::definition()const{return piece_.face().definition();}
std::size_t SourceSupportRef::declaration_index()const noexcept{
    if(auto p=piecewise_fact())return p->record().declaration_index;
    if(auto p=shared_fact())return p->record().declaration_index;
    const auto* d=analytic_definition();
    if(!d)return 0; // The unique P1 source of this owner.
    return detail::SupportAccess::definition(*d).functions.find(source().value)->second;
}
bool SourceSupportRef::effective()const noexcept{
    if(auto p=detail::cylindrical_face(piece_.face().original_geometry()))return detail::cylindrical_face_embedded(*p);
    if(auto p=detail::ordered_face(piece_.face().original_geometry()))if(auto m=p->mother())return m->owner->private_carrier()?m->owner->faces[m->face].source_zero:detail::mother_piece(*m,piece_.index()).source(index_).effective();
    if(auto p=piecewise_fact())return p->record().effective;
    if(auto p=shared_fact())return p->record().effective;
    auto g=piece_.face().original_geometry();if(auto p=detail::ordered_face(g)){if(auto u=p->material_union())if(u->owner->faces[u->face].role!=FaceRole::MaterialInterface)return false;return detail::ordered_source_effective(detail::ordered_piece_face(*p,piece_.index()),index_);}return g.cell_root()||g.whole_zero();
}
FiniteCapability SourceSupportRef::provenance_capability()const noexcept{
    if(detail::oblique_internal::ring(piece_.face()))return FiniteCapability::Complete;
    if(detail::cylindrical_face(piece_.face().original_geometry()))return FiniteCapability::Complete;
    if(auto p=detail::ordered_face(piece_.face().original_geometry()))if(auto m=p->mother())return m->owner->private_carrier()?FiniteCapability::Complete:detail::mother_piece(*m,piece_.index()).source(index_).provenance_capability();
    if(detail::ordered_face(detail::FiniteAccess::geometry(piece_.face())))return FiniteCapability::Complete;
    if(piecewise_fact()||shared_fact()||root_surface()||piece_.face().original_geometry().whole_zero())return FiniteCapability::Complete;
    return FiniteCapability::Partial;
}
const RootSurfaceSupport* SourceSupportRef::root_surface()const noexcept{if(auto p=detail::ordered_face(piece_.face().original_geometry()))if(auto m=p->mother())return m->owner->private_carrier()?nullptr:detail::mother_piece(*m,piece_.index()).source(index_).root_surface();if(auto p=detail::ordered_face(detail::FiniteAccess::geometry(piece_.face())))return &detail::ordered_source(detail::ordered_piece_face(*p,piece_.index()),index_).root;return piece_.root_surface();}
std::optional<FaceAnalysis> SourceSupportRef::face_analysis()const{
    if(detail::oblique_internal::ring(piece_.face())){
        const auto geometry=piece_.face().original_geometry();
        if(auto patch=geometry.grid_patch())return detail::FacesAccess::analysis(*patch);
    }
    if(auto p=detail::ordered_face(piece_.face().original_geometry()))if(auto m=p->mother()){
        if(m->owner->private_carrier())return {};
        return detail::mother_piece(*m,piece_.index()).source(index_).face_analysis();
    }
    if(auto p=detail::FiniteAccess::geometry(piece_.face()).whole_zero())return p->analysis();
    return {};
}
bool SourceSupportRef::same_object(const SourceSupportRef& p)const noexcept{
    if(auto a=piecewise_fact()){auto b=p.piecewise_fact();return b&&a->same_owner(*b)&&a->ordinal()==b->ordinal();}
    if(auto a=shared_fact()){auto b=p.shared_fact();return b&&a->same_owner(*b)&&a->certificate_ordinal()==b->certificate_ordinal()&&a->certificate_source_ordinal()==b->certificate_source_ordinal();}
    return piece_.same_object(p.piece_)&&index_==p.index_;
}
Result<FiniteFaceQuery> FiniteFaceSupportRef::query(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{
    if(auto f=detail::cylindrical_face(geometry_))return detail::cylindrical_public_query<FiniteFaceQuery>(p,b,[&](const auto& q,auto& w){return detail::cylindrical_face_query(*this,*f,q,p.coordinates,w);});
    return detail::finite_internal::public_query<FiniteFaceQuery>(p,b,[&](const auto& q,auto& w){return detail::finite_internal::query_with_work(*this,q,w);});
}
Result<FiniteSourceQuery> SourceSupportRef::query(const ExactPhysicalPoint& p,const AnalysisBudget& b)const{
    if(auto f=detail::cylindrical_face(piece_.face().original_geometry()))return detail::cylindrical_public_query<FiniteSourceQuery>(p,b,[&](const auto& q,auto& w){return detail::cylindrical_source_query(*this,*f,q,p.coordinates,w);});
    return detail::finite_internal::public_query<FiniteSourceQuery>(p,b,[&](const auto& q,auto& w){return detail::finite_internal::source_with_work(*this,q,w);});
}
Result<FiniteOriginalNormalQuery> FiniteFaceSupportRef::effective_normals(const ExactPhysicalPoint& p,NormalQueryRequest r)const{
    if(auto f=detail::cylindrical_face(geometry_))return detail::cylindrical_public_query<FiniteOriginalNormalQuery>(p,r.budget,[&](const auto& q,auto& w){return detail::cylindrical_original_normals(*this,*f,q,p.coordinates,r,w);});
    return detail::finite_internal::public_query<FiniteOriginalNormalQuery>(p,r.budget,[&](const auto& q,auto& w){return detail::finite_internal::normals_with_work(*this,q,r,w);});
}
}

// 2026-12-26 21:41 +0800 | Kunpeng Zhong | edit (Codex-assisted)
