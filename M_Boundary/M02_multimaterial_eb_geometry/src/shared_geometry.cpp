// SPDX-License-Identifier: GPL-3.0-only
#include "shared_geometry_detail.hpp"
#include "boundary_preparation_detail.hpp"
#include <limits>
namespace algoplasma::geometry::implicit::detail::shared_geometry_internal {
namespace {
template<std::size_t N>std::array<std::string,N> coefficients(const std::array<SupportQ,N>& a,Work& w){std::array<std::string,N> r;for(std::size_t i=0;i<N;++i)r[i]=w.text(a[i]);return r;}
PiecewiseVolumeSupportRef volume(const PiecewiseGeometryContext& c,const ComponentAddress& a,Work& w){
    const auto& owner=c.support.component_owners().at(a.owner_slot);auto material=owner.material_owner().material(owner.material_index());const auto& id=material.id();
    w.record(w.product(4,w.sum(c.cell.grid.size(),w.sum(c.cell.version.size(),256))));
    auto cell=cell_address(c.cell);w.record(64);auto owner_text=std::to_string(a.owner_slot),component_text=std::to_string(a.component);auto key=geometry_internal::owned_key({*c.identity,"scoped-component",cell,owner_text,component_text},4194304,w);w.record(key.size()+id.value.size()+4);
    return PiecewiseGeometryAccess::volume(std::make_shared<const PiecewiseVolumeData>(PiecewiseVolumeData{owner.component(a.component),std::move(key),c.cell,{a.owner_slot,a.component},std::move(id)}));
}
MaterialQuery copy_query(const MaterialQuery& q,Work& w){
    std::size_t n=16;if(q.material)n=w.sum(n,q.material->value.size()+1);for(const auto& r:q.confirmed_regions)n=w.sum(n,r.value.size()+1);for(const auto& s:q.zero_sources)n=w.sum(n,s.value.size()+1);for(const auto& s:q.unresolved_sources)n=w.sum(n,s.value.size()+1);for(const auto& d:q.diagnostics)n=w.sum(n,d.code.size()+d.message.size()+d.location.size()+1);w.record(n);return q;
}
SharedGermCertificate germ(const TwoSidedCertificate& c,Work& w){
    SharedGermCertificate r;r.seed=geometry_internal::point(c.seed,w);r.step=w.text(c.step);w.record(c.all_plane_crossings.size());
    for(const auto& x:c.all_plane_crossings){SharedPlaneCrossing p;p.original_plane=x.plane;p.value=w.text(x.value_at_seed);p.derivative=w.text(x.derivative_along_drop_axis);p.kind=static_cast<unsigned>(x.kind);if(x.parameter)p.parameter=w.text(*x.parameter);r.all_plane_crossings.push_back(std::move(p));}
    for(unsigned side=0;side<2;++side){const auto& x=c.sides[side];auto& y=r.sides[side];y.exterior=x.kind==SideKind::Exterior;if(x.component)y.component=PiecewiseComponentAddress{x.component->owner_slot,x.component->component};y.native_volume=x.native_volume;y.germ=geometry_internal::point(x.germ,w);}return r;
}
}
std::shared_ptr<SharedGeometryContext> import_shared_geometry(SharedFaceRef support,std::array<std::shared_ptr<const PiecewiseGeometryContext>,2> originals,AnalysisWork& work){
    if(geometry_internal::stopped(work))fail(work.failure->code,work.failure->message,work.failure->location);
    AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    for(unsigned side=0;side<2;++side)support_internal::require(originals[side]&&originals[side]->support.same_owner(support.owners()[side].support)&&originals[side]->cell==support.owners()[side].cell,"SHARED_VIEW_OWNER","shared facade requires the actual two original geometry contexts");
    w.record();auto out=std::make_shared<SharedGeometryContext>(std::move(support),std::move(originals));const auto& raw=out->support;const auto& chart=raw.atlas();const auto& plane=SharedFaceAccess::get(raw).geometry.planes[0];
    auto count=raw.paired_certificates().size();w.record(count*2+raw.atoms().size()*3);out->domains.resize(count);out->facts.resize(count);out->piece_keys.resize(raw.atoms().size());out->piece_cycles.resize(raw.atoms().size());out->piece_isolated.resize(raw.atoms().size());
    for(std::size_t ci=0;ci<count;++ci){
        w.node();const auto& old=raw.paired_certificates()[ci];auto& d=out->domains[ci];d.overlay_face=old.overlay_face;d.certificate=ci;d.original_surface_cells=old.original_surface_cells;d.planar.canonical_plane=coefficients(plane.canonical,w);d.planar.drop_axis=plane.drop_axis;d.planar.kept_axes=plane.kept_axes;
        const auto& face=chart.faces.at(old.overlay_face);std::set<std::size_t> vertices;
        auto cycles=[&](const auto& list,auto& result){w.record(list.size());for(auto cy:list){PiecewiseProofCycle c;w.record(chart.cycles[cy].halfedges.size()*2);for(auto h:chart.cycles[cy].halfedges){c.halfedges.push_back(h);auto v=chart.halfedges[h].source;c.vertices.push_back(v);w.record();vertices.insert(v);}result.push_back(std::move(c));}};
        cycles(face.outer_cycles,d.outer_cycles);cycles(face.inner_cycles,d.inner_cycles);w.record(face.isolated_vertices.size());d.isolated_vertices=face.isolated_vertices;for(auto v:face.isolated_vertices){w.record();vertices.insert(v);}w.record(vertices.size());for(auto v:vertices)d.boundary_vertices.emplace_back(v,geometry_internal::point(chart.vertices[v].point3,w));
        for(unsigned side=0;side<2;++side){d.donor_germs[side]=germ(old.donor_germs[side],w);w.record();d.components.push_back(volume(*out->originals[side],old.components[side].local,w));d.original_face_contexts[side]=copy_query(old.original_face_contexts[side].original_interpretation->query,w);d.original_body_contexts[side]=copy_query(old.original_body_contexts[side].original_interpretation->query,w);}
        w.record(old.restrictions.size());for(const auto& x:old.restrictions){SharedRestrictionFact r;r.cell_side=x.cell_side;r.original_root_guard=x.original_root_guard;r.overlay_face=x.overlay_face;r.coefficients=coefficients(x.coefficients,w);r.kind=static_cast<PiecewiseRestrictionKind>(x.kind);r.seed_value=w.text(x.seed_value);w.record(x.boundary_vertex_values.size());for(const auto& v:x.boundary_vertex_values)r.boundary_vertex_values.emplace_back(v.first,w.text(v.second));d.restrictions.push_back(std::move(r));}
        w.record(old.sources.size());for(std::size_t si=0;si<old.sources.size();++si){
            const auto& x=old.sources[si];::algoplasma::geometry::implicit::SharedSourceFact f;w.record(x.source.value.size());f.source=x.source;f.declaration_index=x.declaration_index;f.certificate=ci;f.certificate_source=si;f.original_c1_sources=x.original_c1_sources;f.original_c4_evidence=x.original_c4_evidence;f.actual_signs=x.actual_signs;f.whole_face_value=coefficients(x.whole_face_value,w);f.geometry=static_cast<PiecewiseSourceGeometry>(x.geometry);f.differentiability=static_cast<PiecewiseDifferentiability>(x.differentiability);f.spatial_source_sides=x.source_negative_positive_cell_sides;f.effective=x.effective;
            w.record(x.candidates.size()+x.exclusions.size()+x.distinct_body_gradients.size()+x.positive_ray_keys.size());
            for(const auto& b:x.candidates){::algoplasma::geometry::implicit::SharedCandidateFact c;c.cell_side=b.cell_side;c.original_candidate=b.original_candidate;c.face_active=b.face_active;c.body_active=b.body_active;w.record(b.restrictions.size());c.restrictions=b.restrictions;c.original_gradient=coefficients(b.original_gradient,w);if(b.root_to_shared_plane)c.root_to_shared_plane=w.text(*b.root_to_shared_plane);f.candidates.push_back(std::move(c));}
            for(auto e:x.exclusions){f.exclusions.push_back(static_cast<PiecewiseSourceExclusion>(e));}
            for(const auto& g:x.distinct_body_gradients){f.distinct_body_gradients.push_back(coefficients(g,w));}
            for(const auto& g:x.positive_ray_keys)f.positive_ray_keys.push_back(coefficients(g,w));
            if(x.rule_decision){support_internal::require(old.rule_support.has_value(),"SHARED_VIEW_C3","paired decision must retain actual paired C3");f.rule_support=geometry_internal::rule_support_fact(*old.rule_support,*x.rule_decision,w);}out->facts[ci].push_back(std::move(f));
        }
    }
    const auto absent=std::numeric_limits<std::size_t>::max();
    auto point=[&](std::size_t piece,std::size_t vertex,std::size_t sector,bool isolated){
        auto key=std::make_tuple(piece,vertex,sector);auto found=out->point_occurrences.find(key);if(found!=out->point_occurrences.end())return found->second;
        SharedBoundaryOccurrence r;r.piece=piece;r.overlay_face=raw.atoms()[piece].overlay_face;r.vertex=vertex;if(sector!=absent)r.sector_halfedge=sector;r.isolated=isolated;r.source=r.target=geometry_internal::point(chart.vertices[vertex].point3,w);w.record(2);auto n=out->occurrences.size();out->occurrences.push_back(std::move(r));out->point_occurrences.emplace(key,n);return n;
    };
    for(std::size_t pi=0;pi<raw.atoms().size();++pi){
        const auto& atom=raw.atoms()[pi];w.record(32);auto face_text=std::to_string(atom.overlay_face);out->piece_keys[pi]=geometry_internal::owned_key({raw.key(),"overlay-piece",face_text},4194304,w);const auto& face=chart.faces[atom.overlay_face];
        for(const auto* list:{&face.outer_cycles,&face.inner_cycles})for(auto cy:*list){std::vector<std::size_t> uses;w.record(chart.cycles[cy].halfedges.size());for(auto h:chart.cycles[cy].halfedges){const auto& e=chart.halfedges[h];SharedBoundaryOccurrence r;r.piece=pi;r.overlay_face=atom.overlay_face;r.halfedge=h;r.cycle=cy;r.sector_halfedge=h;r.source=geometry_internal::point(chart.vertices[e.source].point3,w);r.target=geometry_internal::point(chart.vertices[e.target].point3,w);r.endpoint_occurrences={point(pi,e.source,h,false),point(pi,e.target,e.next,false)};w.record(2);auto n=out->occurrences.size();out->occurrences.push_back(std::move(r));out->halfedge_occurrences.emplace(h,n);uses.push_back(n);}w.record();out->piece_cycles[pi].push_back(std::move(uses));}
        for(auto v:face.isolated_vertices){auto n=point(pi,v,absent,true);w.record();out->piece_isolated[pi].push_back(n);}
    }
    for(const auto& group:raw.groups())for(auto v:group.isolated_boundary_vertices){
        std::optional<std::size_t> piece;for(auto pi:group.atoms){for(auto h:chart.vertices[v].outgoing_halfedges)if(chart.halfedges[h].face==raw.atoms()[pi].overlay_face)piece=pi;for(auto f:chart.vertices[v].isolated_in_faces)if(f==raw.atoms()[pi].overlay_face)piece=pi;}support_internal::require(piece.has_value(),"SHARED_VIEW_PUNCTURE","group isolated boundary must retain a real incident overlay piece");point(*piece,v,absent,true);
    }
    return out;
}
SharedFaceSupportRef freeze_shared_group(std::shared_ptr<const SharedGeometryContext> context,std::size_t group,Work& w){
    const auto& raw=context->support;const auto& record=raw.groups().at(group);w.record();auto face=std::make_shared<SharedSupportData>();face->owner=context;face->group=group;w.record(32);auto group_text=std::to_string(group);face->key=geometry_internal::owned_key({raw.key(),"group",group_text},4194304,w);w.record(record.atoms.size());
    for(auto pi:record.atoms){w.record();auto p=std::make_shared<SharedPieceData>();p->owner=context;p->ordinal=pi;auto ci=raw.atoms()[pi].certificate;w.record(context->facts[ci].size());for(std::size_t si=0;si<context->facts[ci].size();++si)p->facts.push_back(SharedGeometryAccess::fact(context,ci,si));for(const auto& cy:context->piece_cycles[pi]){::algoplasma::geometry::implicit::SharedBoundaryCycle c;w.record(cy.size());for(auto oi:cy)c.uses.push_back(SharedGeometryAccess::occurrence(context,oi));auto original=context->occurrences[cy.front()].cycle;const auto& f=raw.atlas().faces[raw.atoms()[pi].overlay_face];c.inner=std::find(f.inner_cycles.begin(),f.inner_cycles.end(),*original)!=f.inner_cycles.end();w.record();p->cycles.push_back(std::move(c));}for(auto oi:context->piece_isolated[pi]){w.record();p->isolated.push_back({SharedGeometryAccess::occurrence(context,oi)});}face->pieces.push_back(SharedGeometryAccess::piece(std::move(p)));}
    for(auto ci:record.boundary_cycles){::algoplasma::geometry::implicit::SharedBoundaryCycle c;c.inner=raw.group_cycles()[ci].inner;w.record(raw.group_cycles()[ci].halfedges.size());for(auto h:raw.group_cycles()[ci].halfedges)c.uses.push_back(SharedGeometryAccess::occurrence(context,context->halfedge_occurrences.at(h)));w.record();face->cycles.push_back(std::move(c));}
    for(auto v:record.isolated_boundary_vertices){std::optional<std::size_t> oi;for(auto pi:record.atoms){auto it=context->point_occurrences.find({pi,v,std::numeric_limits<std::size_t>::max()});if(it!=context->point_occurrences.end())oi=it->second;}support_internal::require(oi.has_value(),"SHARED_VIEW_PUNCTURE","frozen group puncture missing its actual occurrence");w.record();face->isolated.push_back({SharedGeometryAccess::occurrence(context,*oi)});}
    return SharedGeometryAccess::face(std::move(face));
}
} // namespace algoplasma::geometry::implicit::detail::shared_geometry_internal
namespace algoplasma::geometry::implicit {
SharedSourceFactRef::SharedSourceFactRef(std::shared_ptr<const detail::SharedGeometryContext> p,std::size_t c,std::size_t s):owner_(std::move(p)),certificate_(c),source_(s){}
const SharedSourceFact& SharedSourceFactRef::record()const noexcept{return owner_->facts[certificate_][source_];}
const SharedFaceProofDomain& SharedSourceFactRef::proof_domain()const noexcept{return owner_->domains[certificate_];}
PieceSourceFactRef SharedSourceFactRef::original_source(unsigned side)const{if(side>1)throw std::out_of_range("spatial cell side must be0/1");return detail::PiecewiseGeometryAccess::fact(owner_->originals[side],record().original_c4_evidence[side]);}
std::weak_ptr<const void> SharedSourceFactRef::lifetime()const noexcept{return owner_;}bool SharedSourceFactRef::same_owner(const SharedSourceFactRef& r)const noexcept{return owner_==r.owner_;}
SharedBoundaryOccurrenceRef::SharedBoundaryOccurrenceRef(std::shared_ptr<const detail::SharedGeometryContext> p,std::size_t n):owner_(std::move(p)),ordinal_(n){}
const SharedBoundaryOccurrence& SharedBoundaryOccurrenceRef::record()const noexcept{return owner_->occurrences[ordinal_];}
std::optional<std::array<SharedBoundaryOccurrenceRef,2>> SharedBoundaryOccurrenceRef::endpoints()const{if(!record().halfedge)return {};return std::array<SharedBoundaryOccurrenceRef,2>{detail::SharedGeometryAccess::occurrence(owner_,record().endpoint_occurrences[0]),detail::SharedGeometryAccess::occurrence(owner_,record().endpoint_occurrences[1])};}
std::weak_ptr<const void> SharedBoundaryOccurrenceRef::lifetime()const noexcept{return owner_;}bool SharedBoundaryOccurrenceRef::same_owner(const SharedBoundaryOccurrenceRef& r)const noexcept{return owner_==r.owner_;}
SharedFacePieceRef::SharedFacePieceRef(std::shared_ptr<const detail::SharedPieceData> p):data_(std::move(p)){}
std::size_t SharedFacePieceRef::ordinal()const noexcept{return data_->ordinal;}const std::string& SharedFacePieceRef::key()const noexcept{return data_->owner->piece_keys[data_->ordinal];}
const SharedFaceProofDomain& SharedFacePieceRef::proof_domain()const noexcept{return data_->owner->domains[data_->owner->support.atoms()[data_->ordinal].certificate];}
const PiecewisePlanarView& SharedFacePieceRef::planar_view()const noexcept{return proof_domain().planar;}
const std::vector<SharedSourceFactRef>& SharedFacePieceRef::source_facts()const noexcept{return data_->facts;}
const std::vector<SharedBoundaryCycle>& SharedFacePieceRef::boundary_cycles()const noexcept{return data_->cycles;}
const std::vector<SharedPointOccurrence>& SharedFacePieceRef::isolated_boundary_points()const noexcept{return data_->isolated;}
std::weak_ptr<const void> SharedFacePieceRef::lifetime()const noexcept{return data_->owner;}
SharedFaceSupportRef::SharedFaceSupportRef(std::shared_ptr<const detail::SharedSupportData> p):data_(std::move(p)){}
const std::string& SharedFaceSupportRef::key()const noexcept{return data_->key;}const CheckedDefinition& SharedFaceSupportRef::definition()const noexcept{return data_->owner->originals[0]->support.material_owner().definition();}
const GridFaceKey& SharedFaceSupportRef::grid_face()const noexcept{return data_->owner->support.face();}const CellKey& SharedFaceSupportRef::cell(unsigned s)const{return data_->owner->support.owners().at(s).cell;}
const std::vector<SharedFacePieceRef>& SharedFaceSupportRef::pieces()const noexcept{return data_->pieces;}const std::vector<SharedBoundaryCycle>& SharedFaceSupportRef::boundary_cycles()const noexcept{return data_->cycles;}const std::vector<SharedPointOccurrence>& SharedFaceSupportRef::isolated_boundary_points()const noexcept{return data_->isolated;}
std::weak_ptr<const void> SharedFaceSupportRef::lifetime()const noexcept{return data_->owner;}bool SharedFaceSupportRef::same_owner(const SharedFaceSupportRef& r)const noexcept{return data_->owner==r.data_->owner;}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
