// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_curve_restrictions_detail.hpp"
#include "local_cell_analysis_detail.hpp"

namespace algoplasma::geometry::implicit::detail {
struct AdaptiveCurveInventory {
    AdaptiveLeafCoverRef cover;
    std::shared_ptr<const AdaptiveLeafFaceInventory> finite_inventory;
    std::vector<AdaptiveCurvePiece> pieces;
    std::vector<AdaptiveCurveContact> contacts;
    std::vector<AdaptiveCurveRootTrack> roots;
    std::vector<AdaptiveCurveAreaTrack> areas;
};

namespace {
using local_cell_internal::account_text;

void account(const AlgebraicPolynomial& p){
    for(const auto& term:p.terms){charge_node();charge_record();account_text(term.coefficient);}
}
void account(const AlgebraicPointSupport& p){
    account(p.carrier);charge_record(2);
    account_text(p.x.lower);account_text(p.x.upper);
    for(const auto& coefficient:p.x.polynomial){charge_node();account_text(coefficient);}
}

template<class T,class F>
bool equal_rows(const std::vector<T>& a,const std::vector<T>& b,F compare){
    charge_comparison();
    if(a.size()!=b.size())return false;
    for(std::size_t i=0;i<a.size();++i){charge_node();if(!compare(a[i],b[i]))return false;}
    return true;
}

bool equal_polynomial(const AlgebraicPolynomial& a,const AlgebraicPolynomial& b){
    return equal_rows(a.terms,b.terms,[](const auto& l,const auto& r){return l.u==r.u&&l.v==r.v&&l.coefficient==r.coefficient;});
}

bool equal_point(const AlgebraicPointSupport& a,const AlgebraicPointSupport& b){
    return a.fiber_ordinal==b.fiber_ordinal&&a.x.lower==b.x.lower&&a.x.upper==b.x.upper&&
        equal_rows(a.x.polynomial,b.x.polynomial,[](const auto& l,const auto& r){return l==r;})&&equal_polynomial(a.carrier,b.carrier);
}

bool equal_point(const AdaptiveCurvePoint& a,const AdaptiveCurvePoint& b){
    return a.plane==b.plane&&equal_point(a.point,b.point);
}

bool equal_arc(const JointArcSupport& a,const JointArcSupport& b){
    return a.vertical==b.vertical&&a.interior_branch==b.interior_branch&&a.endpoint_branches==b.endpoint_branches&&
        equal_polynomial(a.carrier,b.carrier)&&equal_point(a.endpoints[0],b.endpoints[0])&&equal_point(a.endpoints[1],b.endpoints[1]);
}

template<class Use>
bool equal_area(const Use& a,const Use& b){
    return a.patch==b.patch&&a.boundary==b.boundary&& &a.patch_support.sides()==&b.patch_support.sides()&&
        &a.occurrence.request_edges()==&b.occurrence.request_edges();
}

bool equal_root(const std::optional<AdaptiveCurveRootUse>& a,const std::optional<AdaptiveCurveRootUse>& b){
    if(!a||!b)return !a&&!b;
    return a->leaf==b->leaf&&a->surface==b->surface&&a->boundary==b->boundary&&a->regions==b->regions&&
        a->parameter_axis==b->parameter_axis&&a->direction==b->direction&&a->lift==b->lift&&
        a->surface_support.id()==b->surface_support.id()&&CellAccess::owned(a->surface_support)==CellAccess::owned(b->surface_support)&&
        &a->occurrence.request_edges()==&b->occurrence.request_edges();
}

bool equal_piece(const AdaptiveCurvePiece& a,const AdaptiveCurvePiece& b){
    return a.face==b.face&&a.plane==b.plane&&a.parameter_axis==b.parameter_axis&&a.swapped==b.swapped&&a.whole_zero_line==b.whole_zero_line&&
        equal_arc(a.arc,b.arc)&&equal_point(a.endpoints[0],b.endpoints[0])&&equal_point(a.endpoints[1],b.endpoints[1])&&
        a.wall_banks==b.wall_banks&&a.cap_seam==b.cap_seam&&equal_root(a.roots[0],b.roots[0])&&equal_root(a.roots[1],b.roots[1])&&
        equal_rows(a.areas,b.areas,[](const auto& first,const auto& second){
            return equal_area(first,second)&&first.parameter_axis==second.parameter_axis&&first.direction==second.direction;
        });
}

bool equal_contact(const AdaptiveCurveContact& a,const AdaptiveCurveContact& b){
    return a.face==b.face&&a.kind==b.kind&&a.point.has_value()==b.point.has_value()&&a.zero.has_value()==b.zero.has_value()&&
        (!a.point||equal_point(*a.point,*b.point))&&(!a.zero||&a.zero->boundary()==&b.zero->boundary())&&
        equal_rows(a.area_occurrences,b.area_occurrences,[](const auto& first,const auto& second){return equal_area(first,second);});
}

bool equal_indices(const std::vector<std::size_t>& a,const std::vector<std::size_t>& b){
    return equal_rows(a,b,[](auto first,auto second){return first==second;});
}

void require_inventory(bool valid){
    if(!valid)fail("ADAPTIVE_CURVE_INVENTORY","mother requires the producer's complete original curve and occurrence inventory","adaptive curve inventory");
}
}

void AdaptiveCurveInventoryAccess::seal(AdaptiveCurveOutcome& out){
    charge_record();
    for(const auto& piece:out.pieces){
        charge_node();charge_record(8+piece.areas.size());account(piece.arc.carrier);
        for(const auto& point:piece.arc.endpoints)account(point);
        for(const auto& point:piece.endpoints)account(point.point);
    }
    for(const auto& contact:out.contacts){
        charge_node();charge_record(3+contact.area_occurrences.size());
        if(contact.point)account(contact.point->point);
    }
    for(const auto& track:out.root_tracks){charge_node();charge_record(2+track.pieces.size());}
    for(const auto& track:out.area_tracks){charge_node();charge_record(2+track.pieces.size());}
    out.inventory_=std::make_shared<const AdaptiveCurveInventory>(AdaptiveCurveInventory{
        out.cover,out.finite_inventory,out.pieces,out.contacts,out.root_tracks,out.area_tracks});
}

void validate_adaptive_curve_inventory_with_work(const AdaptiveCurveOutcome& curves,AnalysisWork& work){
    check_leaf_source_work(work);AnalysisScope scope(work);
    const auto* source=AdaptiveCurveInventoryAccess::original(curves);
    require_inventory(curves.complete&&curves.diagnostics.empty()&&!curves.failed_face&&!curves.failed_root&&source&&
        &curves.cover.nodes()==&source->cover.nodes()&&curves.finite_inventory==source->finite_inventory);
    require_inventory(equal_rows(curves.pieces,source->pieces,equal_piece)&&equal_rows(curves.contacts,source->contacts,equal_contact));
    require_inventory(equal_rows(curves.root_tracks,source->roots,[](const auto& a,const auto& b){
        return a.leaf==b.leaf&&a.surface==b.surface&&a.boundary==b.boundary&&a.normal_axis==b.normal_axis&&
            a.parameter_axis==b.parameter_axis&&equal_indices(a.pieces,b.pieces);
    }));
    require_inventory(equal_rows(curves.area_tracks,source->areas,[](const auto& a,const auto& b){
        return a.face==b.face&&a.patch==b.patch&&a.boundary==b.boundary&&a.parameter_axis==b.parameter_axis&&equal_indices(a.pieces,b.pieces);
    }));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)
