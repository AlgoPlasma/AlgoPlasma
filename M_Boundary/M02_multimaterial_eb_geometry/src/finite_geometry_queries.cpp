// SPDX-License-Identifier: GPL-3.0-only
#include "oblique_affine_support.hpp"
#include "ordered_root_support_detail.hpp"
#include "area_support_detail.hpp"
namespace algoplasma::geometry::implicit::detail {
Rational recorded_original_rational(const std::string&,std::size_t);
}
namespace algoplasma::geometry::implicit::detail::finite_internal {
std::optional<std::string> exact_decimal(const Q& q,Work& w){
    w.record(w.sum(w.product(8,Work::number_bits(q)),32));
    mpz_t denominator,numerator,power_value;mpz_inits(denominator,numerator,power_value,nullptr);
    struct Clear {mpz_ptr a,b,c;~Clear(){mpz_clears(a,b,c,nullptr);}} clear{denominator,numerator,power_value};
    mpz_set(denominator,mpq_denref(q.mpq()));mpz_set(numerator,mpq_numref(q.mpq()));
    unsigned two=0,five=0;while(mpz_divisible_ui_p(denominator,2)){w.node();mpz_divexact_ui(denominator,denominator,2);++two;}
    while(mpz_divisible_ui_p(denominator,5)){w.node();mpz_divexact_ui(denominator,denominator,5);++five;}
    if(mpz_cmp_ui(denominator,1)!=0)return {};
    auto digits=std::max(two,five);if(digits>4096)return {};
    w.record(w.sum(w.product(4,digits),32));
    mpz_ui_pow_ui(power_value,2,digits-two);mpz_mul(numerator,numerator,power_value);
    mpz_ui_pow_ui(power_value,5,digits-five);mpz_mul(numerator,numerator,power_value);
    bool negative=mpz_sgn(numerator)<0;if(negative)mpz_neg(numerator,numerator);
    std::string out(mpz_sizeinbase(numerator,10)+2,'\0');mpz_get_str(out.data(),10,numerator);out.resize(std::char_traits<char>::length(out.c_str()));
    if(digits){if(out.size()<=digits)out.insert(0,digits+1-out.size(),'0');out.insert(out.size()-digits,1,'.');}
    if(negative)out.insert(out.begin(),'-');
    // This converter emits only syntactically valid, exponent-free decimals.
    // <=256 bytes also bounds (significant digits + fractional shift)*4 below
    // the old4096-bit coefficient gate and keeps a finite binary64 enclosure.
    // Longer exact rationals retain their Q value and use the proofs below;
    // representation admission never catches a numeric error or resets work.
    if(out.size()>Limits::numeric_bytes)return {};
    return out;
}
Q native_decimal(const std::string& token,Work& w){
    const auto original=recorded_original_rational(token,w.limits.input_bits);
    const auto exact=original.get_mp();
    const auto bits=std::max(mpz_sizeinbase(mpq_numref(exact),2),mpz_sizeinbase(mpq_denref(exact),2));
    w.record(w.sum(w.product(2,bits),1));
    Q result;
    mpq_set(result.mpq(),exact);
    w.number(result,true);
    return result;
}
namespace {
RootOrder exact_order(const Q& a,const Q& b,Work& w){
    w.comparison();return a<b?RootOrder::Less:a>b?RootOrder::Greater:RootOrder::Equal;
}
RootOrder exact_root_order(const Q& coordinate,const RootSupport& root,const RootLocation* known,Work& w){
    if(known){
        const auto lower=w.derived(known->lower),upper=w.derived(known->upper);
        if(exact_order(coordinate,lower,w)==RootOrder::Less)return RootOrder::Less;
        if(exact_order(coordinate,upper,w)==RootOrder::Greater)return RootOrder::Greater;
        if(lower==upper)return RootOrder::Equal;
    }
    // Compare the caller's rational address against the original scalar
    // endpoint. Nonterminating rationals never pass through a decimal codec.
    Rational exact;mpq_set(exact.get_mp(),coordinate.mpq());
    w.record(w.sum(w.product(2,w.number_bits(coordinate)),1));
    auto result=compare_roots(rational_root(exact,"exact finite area parameter",outward(exact,exact)),root);
    rethrow_numeric_environment_failure(result.diagnostics);
    return result?*result.value:RootOrder::Unresolved;
}
std::optional<std::size_t> product_axis_part(const ProductData& base,int axis,const Q& coordinate,Work& w){
    const auto& parts=base.axes[axis];
    for(std::size_t at=0;at<parts.parts.size();at+=2){
        w.node();const auto endpoint=parts.parts[at].lower;RootOrder order;
        if(endpoint.kind==EndpointKind::Root){
            const auto& root=parts.overlay->roots().at(endpoint.root).roots.front().root;
            order=exact_root_order(coordinate,root.support,&root.location,w);
        }else{
            const auto terminal=geometry_internal::decimal_number(endpoint.kind==EndpointKind::RequestLower?
                base.request.lower[axis]:base.request.upper[axis],w);
            order=exact_order(coordinate,terminal,w);
        }
        if(order==RootOrder::Unresolved)return {};
        if(order==RootOrder::Equal)return at;
        if(order==RootOrder::Less)return at?std::optional<std::size_t>(at-1):std::nullopt;
    }
    return {};
}

AreaPointQuery product_area_exact(const AreaData& area,const SelectionData& selection,const ProductData& base,
    const std::array<Q,2>& p,Work& w){
    AreaPointQuery out;out.state=AreaPointState::Outside;
    for(int axis=0;axis<2;++axis){
        const auto lower=geometry_internal::decimal_number(base.request.lower[axis],w);
        const auto upper=geometry_internal::decimal_number(base.request.upper[axis],w);
        w.comparison();if(p[axis]<lower||p[axis]>upper)return out;
    }
    const auto u=product_axis_part(base,0,p[0],w),v=product_axis_part(base,1,p[1],w);
    if(!u||!v){
        out.state=AreaPointState::Unresolved;w.record();
        out.diagnostics.push_back({"FINITE_EXACT_PRODUCT_UNRESOLVED","no certified scalar stratum contains the exact rational coordinate","finite area"});
        return out;
    }
    const auto& stratum=base.strata.at(*u*base.axes[1].parts.size()+*v);
    if(selection.membership[stratum.id]==area.component){
        out.state=AreaPointState::Interior;out.dimension=2;w.record();out.associated_components.push_back(area.component);
    }else{
        for(const auto& boundary:selection.boundary){
            w.node();if(boundary.stratum!=stratum.id)continue;
            for(auto component:boundary.components)if(component==area.component){
                w.record();out.associated_components.push_back(component);out.state=AreaPointState::Boundary;
                out.dimension=stratum.dimension;out.boundary_kind=AreaBoundaryKind::Stratum;
            }
            break;
        }
    }
    if(out.state!=AreaPointState::Outside){out.entity=stratum.id;w.record(stratum.signs.size());out.signs=stratum.signs;}
    return out;
}

AreaPointQuery ordinary_boundary_exact(const PlanarData& owner,std::size_t component,const std::array<Q,2>& p,
    std::vector<RectangleEdge> edges,Work& w){
    AreaPointQuery out;out.state=AreaPointState::Outside;out.request_edges=std::move(edges);
    bool uncertain=false;
    const auto accept=[&](std::size_t entity,int dimension,AreaBoundaryKind kind){
        out.state=AreaPointState::Boundary;out.dimension=dimension;out.entity=entity;out.boundary_kind=kind;
        w.record();out.associated_components.push_back(component);
    };
    const auto contains=[&](const auto& labels){
        for(auto label:labels){w.node();if(label==component)return true;}return false;
    };
    for(const auto& point:owner.points){
        w.node();bool equal=true,unknown=false;
        for(std::size_t a=0;a<2;++a){
            const auto& q=point.coordinates[a];
            const auto order=q.decimal?exact_order(p[a],native_decimal(*q.decimal,w),w):
                exact_root_order(p[a],*q.root,point.roots.empty()?nullptr:&point.roots.front().root.location,w);
            unknown|=order==RootOrder::Unresolved;
            if(order==RootOrder::Less||order==RootOrder::Greater){equal=false;break;}
        }
        if(!equal)continue;
        if(unknown){uncertain=true;continue;}
        if(contains(point.negative_regions)||contains(point.positive_regions))accept(point.id,0,AreaBoundaryKind::RequestPoint);
        return out;
    }
    if(!uncertain&&out.request_edges.size()==1){
        for(const auto& trace:owner.boundary)if(trace.edge==out.request_edges.front()){
            const auto axis=1-edge_coordinate(trace.edge).first;
            const auto order=[&](EndpointRef end){
                if(end.kind==EndpointKind::Root){
                    const auto& root=trace.partition.roots()[end.root];
                    return exact_root_order(p[axis],root.support,&root.location,w);
                }
                const auto& binding=trace.partition.request().binding;
                const auto& token=end.kind==EndpointKind::RequestLower?binding.lower:binding.upper;
                return exact_order(p[axis],native_decimal(token,w),w);
            };
            for(const auto& incidence:trace.incidence){
                w.node();const auto& interval=trace.partition.open_intervals()[incidence.interval];
                if(order(interval.lower)!=RootOrder::Greater||order(interval.upper)!=RootOrder::Less)continue;
                if(incidence.negative_region==component||incidence.positive_region==component)
                    accept(incidence.interval,1,AreaBoundaryKind::RequestInterval);
                return out;
            }
        }
    }
    out.state=AreaPointState::Unresolved;w.record();
    out.diagnostics.push_back({"FINITE_EXACT_AREA_UNRESOLVED","original boundary event or interval could not be resolved against the rational point","finite area"});
    return out;
}

AreaPointQuery ordinary_interior_exact(const PlanarData& owner,std::size_t component,const Q& p,Sign sign,Work& w){
    AreaPointQuery out;out.state=AreaPointState::Outside;
    const auto& context=*owner.context;const auto& selected=owner.regions.at(component);
    if((sign==Sign::Negative||sign==Sign::Positive)&&sign!=selected.sign)return out;
    const auto compare=[&](EndpointRef end){
        if(end.kind==EndpointKind::Root){
            const auto& root=context.overlay->roots().at(end.root).roots.front().root;
            return exact_root_order(p,root.support,&root.location,w);
        }
        const auto& token=end.kind==EndpointKind::RequestLower?context.request.lower[context.parameter]:context.request.upper[context.parameter];
        return exact_order(p,native_decimal(token,w),w);
    };
    const auto in_projection=[&](const ProjectionComponent& projection){
        const auto lower=compare(projection.lower),upper=compare(projection.upper);
        if(lower==RootOrder::Less||upper==RootOrder::Greater)return std::optional<bool>(false);
        if(lower==RootOrder::Unresolved||upper==RootOrder::Unresolved)return std::optional<bool>{};
        return std::optional<bool>(lower==RootOrder::Greater&&upper==RootOrder::Less);
    };

    if(sign==Sign::Negative||sign==Sign::Positive){
        // A strict point in its selected projected interval belongs to this
        // connected region by the original strict monotone fiber proof.
        const auto match=context.entire_sign==sign?std::optional<bool>(true):in_projection(selected.projection);
        if(match){
            if(*match){out.state=AreaPointState::Interior;out.dimension=2;out.entity=component;w.record();out.associated_components.push_back(component);}
            return out;
        }
    }else if(sign==Sign::Zero&&context.monotone){
        bool uncertain=false;
        for(const auto& curve:owner.curves){
            w.node();if(curve.negative_region!=component&&curve.positive_region!=component)continue;
            const auto match=in_projection(curve.support.projection());
            if(!match){uncertain=true;continue;}
            if(*match){
                out.state=AreaPointState::Boundary;out.dimension=1;out.entity=curve.id;out.boundary_kind=AreaBoundaryKind::OrdinaryCurve;
                w.record(2);out.associated_components={curve.negative_region,curve.positive_region};return out;
            }
        }
        if(!uncertain)return out;
    }
    out.state=AreaPointState::Unresolved;w.record();
    out.diagnostics.push_back({"FINITE_EXACT_AREA_UNRESOLVED","original strict sign or projected component needs additional rational point evidence","finite area"});
    return out;
}
}
Result<AreaPointQuery> area_exact(const PlanarAreaSupport& area,const std::array<Q,2>& p,AnalysisWork& work,const SourceSupportRef* source,const P3* physical){
    geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    if(area.backend()==AreaBackend::Affine||area.backend()==AreaBackend::Algebraic)
        return area_query_with_work(area,{w.text(p[0]),w.text(p[1])},work);
    auto a=exact_decimal(p[0],w),b=exact_decimal(p[1],w);
    if(a&&b)return area_query_with_work(area,{*a,*b},work);
    // Exact full-rectangle certificate from the cached selected strata. Every
    // request-interior stratum, including seams/points, must be in this same
    // actual component. This does not infer membership from the scope box.
    auto data=AreaAccess::owned(area);
    if(source&&physical)if(auto ordinary=std::get_if<std::shared_ptr<const PlanarData>>(&data->owner)){
        const auto& owner=**ordinary;const auto& context=*owner.context;
        support_internal::require(owner.completeness==LineCompleteness::Complete&&source->source()==context.request.source&&
            &SupportAccess::definition(source->definition())==&SupportAccess::definition(context.definition),"FINITE_AREA_SOURCE","exact point sign must belong to this actual original area owner");
        const auto& axes=context.request.axes;int third=3-axes[0]-axes[1];
        support_internal::require((*physical)[axes[0]]==p[0]&&(*physical)[axes[1]]==p[1]&&(*physical)[third]==native_decimal(context.request.fixed,w),"FINITE_AREA_BINDING","exact sign uses the actual fixed plane and projection");
        std::vector<RectangleEdge> edges;
        for(unsigned k=0;k<2;++k){
            const auto lo=native_decimal(area.lower()[k],w),hi=native_decimal(area.upper()[k],w);
            w.comparison();
            if(p[k]<lo||p[k]>hi){AreaPointQuery out;out.state=AreaPointState::Outside;return success(std::move(out));}
            if(p[k]==lo||p[k]==hi){w.record();edges.push_back(static_cast<RectangleEdge>(2*k+(p[k]==hi)));}
        }
        if(!edges.empty())return success(ordinary_boundary_exact(owner,data->component,p,std::move(edges),w));
        auto original=source_with_work(*source,*physical,work);if(!original)return {std::nullopt,original.diagnostics};
        const auto& evidence=*original.value;
        AreaPointQuery q;
        if(evidence.state==GeometryQueryState::Stopped){q.diagnostics=evidence.diagnostics;return success(std::move(q));}
        Sign sign=Sign::Unresolved;
        if(evidence.domain==Domain::Valid){
            if(evidence.exact_value){auto value=w.derived(*evidence.exact_value);sign=value<0?Sign::Negative:value>0?Sign::Positive:Sign::Zero;}
            else if(evidence.value){const auto& b=*evidence.value;sign=b.lower>0?Sign::Positive:b.upper<0?Sign::Negative:b.lower==0&&b.upper==0?Sign::Zero:Sign::Unresolved;}
        }
        return success(ordinary_interior_exact(owner,data->component,p[context.parameter],sign,w));
    }
    if(auto selected=std::get_if<std::shared_ptr<const SelectionData>>(&data->owner)){
        if(auto product=std::get_if<std::shared_ptr<const ProductData>>(&(*selected)->base))
            return success(product_area_exact(*data,**selected,**product,p,w));
        bool full=true;
        std::visit([&](const auto& base){for(std::size_t i=0;i<base->strata.size();++i){w.node();if(base->strata[i].request_interior&&(*selected)->membership[i]!=data->component)full=false;}},(*selected)->base);
        if(full){AreaPointQuery out;out.state=AreaPointState::Interior;out.dimension=2;
            for(unsigned k=0;k<2;++k){auto lo=geometry_internal::decimal_number(area.lower()[k],w),hi=geometry_internal::decimal_number(area.upper()[k],w);w.comparison();
                if(p[k]<lo||p[k]>hi){out.state=AreaPointState::Outside;out.dimension=-1;break;}
                if(p[k]==lo||p[k]==hi){out.state=AreaPointState::Boundary;--out.dimension;}}
            if(out.state!=AreaPointState::Outside){w.record();out.associated_components.push_back(data->component);}return success(std::move(out));
        }
    }
    AreaPointQuery out;out.diagnostics.push_back({"FINITE_EXACT_AREA_UNRESOLVED","original area backend has no applicable exact rational point adapter","finite area"});return success(std::move(out));
}
namespace {
bool legacy_scope(const GeometricFaceRef& g,const P3& p,Work& w,bool& boundary){
    boundary=false;
    if(auto root=g.cell_root()){
        for(unsigned k=0;k<3;++k){auto lo=geometry_internal::decimal_number(root->request().lower[k],w),hi=geometry_internal::decimal_number(root->request().upper[k],w);w.comparison();if(p[k]<lo||p[k]>hi)return false;boundary|=p[k]==lo||p[k]==hi;}return true;
    }
    const auto& c=g.grid_patch()?g.grid_patch()->chart():g.whole_zero()->chart();
    if(p[c.normal_axis]!=native_decimal(c.fixed,w))return false;
    for(unsigned k=0;k<2;++k){auto lo=native_decimal(c.lower[k],w),hi=native_decimal(c.upper[k],w);auto q=p[c.axes[k]];w.comparison();if(q<lo||q>hi)return false;boundary|=q==lo||q==hi;}return true;
}
Result<bool> occurrence_hit(const FiniteBoundaryOccurrenceRef& ref,const P3& p,AnalysisWork& work,FiniteFaceQuery& out){
    if(auto u=oblique_internal::use(ref))return success(oblique_internal::hit(*u->geometry->oblique,p,work));
    geometry_internal::Ledger ledger(work);auto& w=ledger.w;
    if(auto raw=ref.piecewise_occurrence()){auto q=geometry_internal::feature_query_with_work(raw->feature(),p,work);if(!q)return {std::nullopt,q.diagnostics};if(q.value->state!=GeometryQueryState::Complete){out.state=q.value->state;out.diagnostics=q.value->diagnostics;}return success(q.value->state==GeometryQueryState::Complete&&q.value->hit);}
    if(auto raw=ref.shared_occurrence()){auto a=geometry_internal::derived_point(raw->record().source,w),b=geometry_internal::derived_point(raw->record().target,w);return success(geometry_internal::on_segment(p,a,b,w));}
    return success(false);
}
}
Result<FiniteFaceQuery> query_with_work(const FiniteFaceSupportRef& ref,const P3& p,AnalysisWork& work){
    auto before=work.used;if(geometry_internal::stopped(work))return success(stopped<FiniteFaceQuery>(work,before));FiniteFaceQuery out;
    try{
        AnalysisScope scope(work);geometry_internal::Ledger ledger(work);auto& w=ledger.w;auto g=ref.original_geometry();
        if(auto ordered=ordered_face(g))return ordered_face_query(ref,*ordered,p,work);
        out.boundary_provenance=ref.boundary_capability();
        if(auto original=g.piecewise_support()){
            auto r=geometry_internal::face_query_with_work(*original,p,work);if(!r)return {std::nullopt,r.diagnostics};const auto& q=*r.value;
            if(q.state!=GeometryQueryState::Complete){out.state=q.state;out.diagnostics=q.diagnostics;out.consumption=difference(work.used,before);return success(std::move(out));}
            out.state=q.state;out.location=q.location;out.outside_scope=q.outside_box;out.boundary=q.boundary;out.crease=q.crease;out.artificial_seam=q.artificial_seam;out.lowest_atom_dimension=q.lowest_atom_dimension;
            for(const auto& h:q.pieces){w.record(h.source_facts.size()+1);auto piece=ref.piece(piece_position(ref,h.piece,w));FinitePieceHit hit{piece,h.relation,{}};for(auto s:h.source_facts)hit.sources.push_back(piece.source(s));out.pieces.push_back(std::move(hit));}
            for(const auto& f:original->internal_features()){auto qf=geometry_internal::feature_query_with_work(f,p,work);if(!qf)return {std::nullopt,qf.diagnostics};if(qf.value->state!=GeometryQueryState::Complete){out.state=qf.value->state;out.diagnostics=qf.value->diagnostics;}if(qf.value->state==GeometryQueryState::Complete&&qf.value->hit){w.record();out.internal_features.push_back(FiniteAccess::feature(f));}}
        }else if(auto original=g.shared_support()){
            auto r=shared_geometry_internal::query_with_work(*original,p,work);if(!r)return {std::nullopt,r.diagnostics};const auto& q=*r.value;
            if(q.state!=GeometryQueryState::Complete){out.state=q.state;out.diagnostics=q.diagnostics;out.consumption=difference(work.used,before);return success(std::move(out));}
            out.state=q.state;out.location=q.location;out.outside_scope=q.outside_rectangle;out.boundary=q.boundary;out.artificial_seam=q.artificial_seam;out.lowest_atom_dimension=q.lowest_atom_dimension;
            for(const auto& h:q.pieces){w.record(h.source_facts.size()+1);auto piece=ref.piece(piece_position(ref,h.piece,w));FinitePieceHit hit{piece,q.boundary?SupportRelation::ClosureOnly:SupportRelation::RelativeDomain,{}};for(auto s:h.source_facts)hit.sources.push_back(piece.source(s));out.pieces.push_back(std::move(hit));}
        }else{
            bool edge=false;out.state=GeometryQueryState::Complete;
            if(!legacy_scope(g,p,w,edge)){out.location=FacePointState::Outside;out.outside_scope=true;}
            else{
                AreaPointQuery membership;bool on_surface=true;
                if(auto root=g.cell_root()){
                    const auto original=ref.piece(0).source(0);
                    auto source=source_with_work(original,p,work);if(!source)return {std::nullopt,source.diagnostics};const auto& value=*source.value;
                    if(value.state==GeometryQueryState::Stopped)return success(stopped<FiniteFaceQuery>(work,before));
                    bool zero=value.exact_value? w.derived(*value.exact_value)==0:value.value&&value.value->lower==0&&value.value->upper==0;
                    bool nonzero=value.exact_value?!zero:value.value&&(value.value->lower>0||value.value->upper<0);
                    if(value.domain!=Domain::Valid||(!zero&&!nonzero)){out.state=GeometryQueryState::Unresolved;out.diagnostics=value.diagnostics;out.diagnostics.push_back({"FINITE_ROOT_MEMBERSHIP_UNRESOLVED","exact original root membership is not proved","finite face"});on_surface=false;}
                    else if(nonzero){out.location=FacePointState::Outside;on_surface=false;}
                    if(on_surface){
                        const auto& area=root->projection();
                        const auto axes=g.owning_cell()->projection_axes();
                        const std::array projected{p[axes[0]],p[axes[1]]};
                        auto cap=p;
                        const auto& embedding=area.embedding();
                        if(embedding)cap[embedding->fixed_axis]=geometry_internal::decimal_number(embedding->fixed,w);
                        auto r=embedding?area_exact(area,projected,work,&original,&cap):area_exact(area,projected,work);
                        if(!r)return {std::nullopt,r.diagnostics};
                        membership=std::move(*r.value);
                    }
                }else if(auto patch=g.grid_patch()){
                    auto source=ref.piece(0).source(0);
                    auto r=area_exact(patch->area(),{p[patch->chart().axes[0]],p[patch->chart().axes[1]]},work,&source,&p);if(!r)return {std::nullopt,r.diagnostics};membership=std::move(*r.value);
                }else{
                    const auto& chart=g.whole_zero()->chart();int edges=0;
                    for(unsigned k=0;k<2;++k){auto lo=geometry_internal::decimal_number(chart.lower[k],w),hi=geometry_internal::decimal_number(chart.upper[k],w);edges+=p[chart.axes[k]]==lo||p[chart.axes[k]]==hi;}
                    membership.state=edges?AreaPointState::Boundary:AreaPointState::Interior;membership.dimension=2-edges;
                }
                if(on_surface){
                    if(membership.state==AreaPointState::Unresolved){out.state=GeometryQueryState::Unresolved;out.diagnostics=std::move(membership.diagnostics);}
                    else if(membership.state==AreaPointState::Outside)out.location=FacePointState::Outside;
                    else{out.boundary=edge||membership.state==AreaPointState::Boundary;out.location=out.boundary?FacePointState::Boundary:FacePointState::Interior;out.lowest_atom_dimension=membership.dimension;w.record(2);out.pieces.push_back({ref.piece(0),out.boundary?SupportRelation::ClosureOnly:SupportRelation::RelativeDomain,{ref.piece(0).source(0)}});}
                }
            }
        }
        if(out.state==GeometryQueryState::Complete){
            for(std::size_t c=0;c<ref.cycle_count();++c)for(std::size_t u=0;u<ref.cycle_use_count(c);++u){w.node();auto occurrence=ref.cycle_use(c,u);auto hit=occurrence_hit(occurrence,p,work,out);if(!hit)return {std::nullopt,hit.diagnostics};if(*hit.value){w.record();out.boundary_occurrences.push_back(std::move(occurrence));}}
            for(std::size_t i=0;i<ref.isolated_count();++i){auto occurrence=ref.isolated(i);auto hit=occurrence_hit(occurrence,p,work,out);if(!hit)return {std::nullopt,hit.diagnostics};if(*hit.value){w.record();out.boundary_occurrences.push_back(std::move(occurrence));}}
        }
        if(geometry_internal::stopped(work))return success(stopped<FiniteFaceQuery>(work,before));
        w.record();out.owner=ref;
    }catch(const Failure& e){rethrow_numeric_environment_failure({e.diagnostic});support_internal::latch(work,e.diagnostic);out=stopped<FiniteFaceQuery>(work,before);}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 21:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-06 16:40 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:24 +0800 | Kunpeng Zhong | edit (Codex-assisted)
