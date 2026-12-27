// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_geometry_detail.hpp"
#include <stdexcept>
namespace algoplasma::geometry::implicit::detail::geometry_internal {
bool stopped(AnalysisWork& w){return support_internal::stopped(w);}
std::string owned_key(std::initializer_list<std::string_view> parts,std::size_t maximum,Work& w){
    std::size_t n=0;for(auto p:parts){std::size_t digits=1;for(auto k=p.size();k>=10;k/=10){w.node();++digits;}n=w.sum(n,w.sum(p.size(),digits+1));}
    // Prepay the owned parts, output and bounded growth before either allocation.
    w.record(w.sum(w.product(4,n),parts.size()));
    support_internal::require(n<=maximum,"GEOMETRY_KEY_BUDGET","complete key character cap before constructing parts");
    std::vector<std::string> owned;owned.reserve(parts.size());for(auto p:parts)owned.emplace_back(p);
    return checked_key(owned,maximum);
}
ExactPhysicalPoint point(const P3& p,Work& w){return {Coordinates::XYZ,w.codec(p)};}
Q decimal_number(const std::string& s,Work& w){
    w.record(w.sum(s.size(),w.product(2,w.limits.input_bits+16)));
    try{return w.derived(text(original_rational(s,w.limits.input_bits)));}
    catch(const Failure& e){if(w.work.failure)throw;throw support_internal::InputError{e.diagnostic};}
}
P3 parse_point(const PhysicalPoint& p,Work& w){
    if(p.coordinates!=Coordinates::XYZ) support_internal::reject("GEOMETRY_POINT_COORDINATES","XYZ physical point required");
    P3 q;
    for(unsigned a=0;a<3;++a){w.node();q[a]=decimal_number(p.values[a],w);}
    return q;
}
namespace {
Q exact_input_number(const std::string& text,Work& w){
    // Public exact coordinates cover our own bounded derived output domain.
    // Validate untrusted syntax independently of the trusted cached codec;
    // decimal coordinates and feature parameters retain their older gates.
    const auto digits=w.sum(w.limits.derived_bits/3,2);
    const auto maximum=w.sum(w.product(2,digits),3);
    if(text.empty()||text.size()>maximum)
        support_internal::reject("GEOMETRY_POINT_NUMBER","bounded integer or numerator/positive-denominator required");
    const auto slash=text.find('/');
    auto integer=[&](std::size_t begin,std::size_t end,bool numerator){
        if(numerator&&begin<end&&(text[begin]=='-'||text[begin]=='+'))++begin;
        if(begin==end||end-begin>digits)return false;
        for(;begin<end;++begin){w.node();if(text[begin]<'0'||text[begin]>'9')return false;}
        return true;
    };
    if(!integer(0,slash==std::string::npos?text.size():slash,true)||
       (slash!=std::string::npos&&(text.find('/',slash+1)!=std::string::npos||
                                 !integer(slash+1,text.size(),false))))
        support_internal::reject("GEOMETRY_POINT_NUMBER","integer or numerator/positive-denominator required");
    // The bounded raw text also bounds both temporary integers before their
    // reduction. Pay for that storage before GMP constructs either integer.
    w.record(w.product(4,w.sum(text.size(),16)));
    Q value;const char* input=text.c_str();if(*input=='+')++input;
    if(mpq_set_str(value.mpq(),input,10)!=0||mpz_sgn(mpq_denref(value.mpq()))<=0)
        support_internal::reject("GEOMETRY_POINT_NUMBER","positive nonzero denominator required");
    mpq_canonicalize(value.mpq());
    if(Work::number_bits(value)>w.limits.derived_bits)
        support_internal::reject("GEOMETRY_POINT_BITS","normalized exact coordinate exceeds derived bit limit");
    w.number(value);return value;
}
}
P3 parse_point(const ExactPhysicalPoint& p,Work& w){
    if(p.coordinates!=Coordinates::XYZ) support_internal::reject("GEOMETRY_POINT_COORDINATES","XYZ physical point required");
    return parse_physical_coordinates(p,w);
}
P3 parse_physical_coordinates(const ExactPhysicalPoint& p,Work& w){
    P3 q;
    // Validate every axis before any outside/support decision. Denominator sign
    // is part of the exact public grammar, unlike the internal canonical codec.
    for(unsigned a=0;a<3;++a){
        w.node();q[a]=exact_input_number(p.values[a],w);
    }
    return q;
}
P3 derived_point(const ExactPhysicalPoint& p,Work& w){
    support_internal::require(p.coordinates==Coordinates::XYZ,"GEOMETRY_CACHED_COORDINATES","owned finite support coordinates must be XYZ");P3 q;for(unsigned a=0;a<3;++a)q[a]=w.derived(p.values[a]);return q;
}
std::string point_key(const P3& p,Work& w){auto a=w.codec(p);return checked_key({a[0],a[1],a[2]},4194304);}
std::string edge_key(const P3& a,const P3& b,Work& w){auto x=point_key(a,w),y=point_key(b,w);w.comparison();if(y<x)std::swap(x,y);return checked_key({x,y},4194304);}
bool on_segment(const P3& p,const P3& a,const P3& b,Work& w,bool* endpoint){
    std::optional<Q> t;
    for(unsigned i=0;i<3;++i){w.comparison();if(a[i]!=b[i]){t=w.div(w.add(p[i],-a[i]),w.add(b[i],-a[i]));break;}}
    if(!t){if(endpoint)*endpoint=true;w.comparison();return p==a;}
    w.comparison();if(*t<0||*t>1)return false;
    for(unsigned i=0;i<3;++i){w.comparison();if(w.add(a[i],w.mul(*t,w.add(b[i],-a[i])))!=p[i])return false;}
    if(endpoint)*endpoint=*t==0||*t==1;
    return true;
}
namespace {
// Import copies a large number of exact values into owning public
// records. Bound each signed decimal numerator and positive denominator
// separately, and serialize directly into the prepaid result string.
std::string encode(const Q& value,Work& w){
    w.number(value);
    const auto n=mpq_numref(value.mpq());
    const auto d=mpq_denref(value.mpq());
    const auto count=mpz_sizeinbase(n,10)+(mpz_sgn(n)<0)+
        (mpz_cmp_ui(d,1)==0?0:1+mpz_sizeinbase(d,10));
    w.record(count+1);
    std::string out(count,'0');
    mpz_get_str(out.data(),10,n);
    if(mpz_cmp_ui(d,1)!=0){
        const auto split=std::char_traits<char>::length(out.c_str());
        out[split]='/';
        mpz_get_str(out.data()+split+1,10,d);
    }
    out.resize(std::char_traits<char>::length(out.c_str()));
    return out;
}
template<std::size_t N>std::array<std::string,N> coefficients(const std::array<Q,N>& a,Work& w){std::array<std::string,N> r;for(std::size_t i=0;i<N;++i)r[i]=encode(a[i],w);return r;}
PiecewiseFiniteDomain domain(const PatchMembership& d,Work& w){
    PiecewiseFiniteDomain r;w.record(d.relative_interior_uses.size()+d.closure_uses.size()+d.native.size());
    r.relative_interior_uses=d.relative_interior_uses;r.closure_uses=d.closure_uses;
    for(const auto& n:d.native){w.record(n.incident_volumes.size());r.native.push_back({{n.owner_slot,n.native_ordinal,n.dimension},n.own_mark,n.outside_box,n.incident_volumes});}return r;
}
PiecewiseRootGuardOccurrence occurrence(const PiecewiseSupportRef& s,std::size_t i,Work& w){
    const auto& b=s.root_guard_occurrences().at(i);PiecewiseRootGuardOccurrence r;
    r.support_ordinal=i;r.c1_source_index=b.c1_source_index;r.candidate=b.candidate;r.guard=b.guard;r.plane=b.plane;
    r.original_coefficients=coefficients(b.original_coefficients,w);if(b.original_relation)r.relation=*b.original_relation==PiecewiseRelation::LessEqualZero?PiecewiseGuardRelation::LessEqualZero:PiecewiseGuardRelation::GreaterEqualZero;
    r.canonical_multiplier=encode(b.canonical_multiplier,w);return r;
}
}
PiecewiseProofDomain proof_domain(const PiecewiseSupportRef& s,std::size_t ci,Work& w){
    const auto& cell=s.cells().at(ci);const auto& ch=s.charts().at(cell.face.chart);const auto& f=ch.faces.at(cell.face.ordinal);const auto& pl=s.planes().at(ch.plane);
    PiecewiseProofDomain r;r.surface_cell=ci;r.chart=cell.face.chart;r.chart_face=cell.face.ordinal;r.drop_axis=pl.drop_axis;r.kept_axes=pl.kept_axes;
    r.canonical_plane=coefficients(pl.canonical,w);r.seed=point(cell.seed,w);r.domain=domain(cell.domain,w);
    std::set<std::size_t> vertices;
    auto add_vertex=[&](std::size_t v){w.node();w.record();vertices.insert(v);};
    auto cycles=[&](const std::vector<std::size_t>& src,std::vector<PiecewiseProofCycle>& dst){
        w.record(src.size());for(auto i:src){w.node();const auto& c=ch.cycles.at(i);PiecewiseProofCycle p;w.record(c.halfedges.size()*2);p.halfedges=c.halfedges;
            for(auto h:c.halfedges){w.node();auto v=ch.halfedges.at(h).source;p.vertices.push_back(v);add_vertex(v);}dst.push_back(std::move(p));}
    };
    cycles(f.outer_cycles,r.outer_cycles);cycles(f.inner_cycles,r.inner_cycles);
    w.record(f.isolated_vertices.size());r.isolated_vertices=f.isolated_vertices;for(auto v:f.isolated_vertices)add_vertex(v);
    w.record(vertices.size());for(auto v:vertices){w.node();r.boundary_vertices.emplace_back(v,point(ch.vertices.at(v).point3,w));}return r;
}
PiecewiseRuleSupportFact rule_support_fact(const LocalRuleSupportRef& owner,std::size_t decision,Work& w){
    const auto& d=owner.decisions().at(decision);PiecewiseRuleSupportFact r;r.universe_index=d.universe_index;r.assignments_examined=d.assignments_examined;r.supported=d.kind==LocalRuleSupportKind::Supported;r.exhaustive=d.exhaustive;
            w.record(owner.universe().size());for(const auto& u:owner.universe()){w.node();w.record(u.source.value.size());r.universe.push_back({u.source,u.declaration_index});}
            w.record(owner.alphabets().size());for(const auto& alphabet:owner.alphabets()){w.record(alphabet.size());r.alphabets.push_back(alphabet);}
            for(unsigned context=0;context<3;++context){w.record(owner.signs()[context].size());r.signs[context]=owner.signs()[context];w.record(owner.actual_contexts()[context].rules.size());for(const auto& entry:owner.actual_contexts()[context].rules){w.node();w.record(entry.region.value.size()+entry.material.value.size());r.actual_rule_truths[context].push_back({entry.region,entry.material,static_cast<PiecewiseRuleTruth>(entry.truth)});}}
            for(unsigned side=0;side<2;++side){const auto& region=owner.adjacent_regions()[side];w.record(region.region.value.size()+region.material.value.size()+1);r.adjacent_regions[side]={region.region,region.material,region.rule_index};}
            if(d.witness){PiecewiseRuleWitness p;p.adjacent_region=d.witness->adjacent_region;p.negative_truth=static_cast<PiecewiseRuleTruth>(d.witness->negative_truth);p.positive_truth=static_cast<PiecewiseRuleTruth>(d.witness->positive_truth);w.record(d.witness->other_signs.size());for(const auto& x:d.witness->other_signs){w.node();p.other_signs.emplace_back(owner.universe().at(x.universe_index).source,x.sign);}r.witness=std::move(p);}return r;
}
void import_facts(PiecewiseGeometryContext& c,Work& w){
    const auto& s=c.support;w.record(s.source_evidence().size()*2);
    for(std::size_t ei=0;ei<s.source_evidence().size();++ei){w.node();const auto& e=s.source_evidence()[ei];const auto& a=s.sources().at(e.c1_source_index);
        PiecewiseSourceFact f;f.source=a.source;f.declaration_index=a.declaration_index;f.c1_source_index=e.c1_source_index;f.source_evidence=ei;f.surface_cell=e.surface_cell;f.chart=s.cells().at(e.surface_cell).face.chart;
        const auto& proof=s.material_owner().sources().at(e.c1_source_index).proof;f.original_root_node=proof.root_node();w.record(proof.candidates().size());
        for(std::size_t candidate=0;candidate<proof.candidates().size();++candidate){w.node();const auto& old=proof.candidates()[candidate];PiecewiseOriginalCandidate original;original.candidate=candidate;w.record(4+old.constraints.size()+old.choices.size());original.coefficients=old.coefficients;
            for(const auto& constraint:old.constraints){w.node();w.record(4+constraint.occurrence.size());original.constraints.push_back({constraint.coefficients,constraint.relation==PiecewiseRelation::LessEqualZero?PiecewiseGuardRelation::LessEqualZero:PiecewiseGuardRelation::GreaterEqualZero,constraint.node,constraint.occurrence});}
            for(const auto& choice:old.choices){w.node();w.record(choice.operation.size()+choice.location.size()+choice.occurrence.size()+1);original.choices.push_back({choice.node,choice.operand,choice.operation,choice.location,choice.factor,choice.alternative,choice.occurrence});}f.original_candidates.push_back(std::move(original));}
        f.actual_signs=e.actual_signs;f.whole_face_value=coefficients(e.whole_face_value,w);f.geometry=static_cast<PiecewiseSourceGeometry>(e.geometry);
        f.differentiability=static_cast<PiecewiseDifferentiability>(e.differentiability);f.logic=static_cast<PiecewiseLogicalDisposition>(e.logic);f.effective=e.effective;
        if(e.original_sides)f.original_sides=std::array<unsigned,2>{static_cast<unsigned>(e.original_sides->negative),static_cast<unsigned>(e.original_sides->positive)};
        w.record(e.branches.size()+e.exclusions.size()+e.distinct_body_gradients.size()+e.positive_ray_keys.size());
        for(auto x:e.exclusions)f.exclusions.push_back(static_cast<PiecewiseSourceExclusion>(x));
        for(const auto& g:e.distinct_body_gradients)f.distinct_body_gradients.push_back(coefficients(g,w));
        for(const auto& g:e.positive_ray_keys)f.positive_ray_keys.push_back(coefficients(g,w));
        for(const auto& b:e.branches){w.node();PiecewiseBranchFact p;p.candidate=b.candidate;p.face_active=b.face_active;p.minus_active=b.minus_active;p.plus_active=b.plus_active;p.minus_observed=b.minus_observed;p.plus_observed=b.plus_observed;p.exposure=static_cast<PiecewiseExposure>(b.exposure);p.original_gradient=coefficients(b.original_gradient,w);p.direction_state=static_cast<PiecewiseGradientState>(b.direction_state);if(b.root_to_chart_plane)p.root_to_chart_plane=encode(*b.root_to_chart_plane,w);
            w.record(b.restrictions.size()*2);for(auto ri:b.restrictions){w.node();const auto& old=s.restrictions().at(ri);PiecewiseAffineRestriction r;r.support_ordinal=ri;r.surface_cell=old.surface_cell;r.occurrence=occurrence(s,old.root_guard_occurrence,w);r.coefficients=coefficients(old.coefficients,w);r.kind=static_cast<PiecewiseRestrictionKind>(old.kind);r.seed_value=encode(old.seed_value,w);if(old.constant_value)r.constant_value=encode(*old.constant_value,w);
                w.record(old.boundary_vertex_values.size());for(const auto& v:old.boundary_vertex_values){w.node();r.boundary_vertex_values.emplace_back(v.first,encode(v.second,w));}p.restrictions.push_back(f.restrictions.size());f.restrictions.push_back(std::move(r));}
            f.branches.push_back(std::move(p));
        }
        const auto& cell=s.cells().at(e.surface_cell);
        if(e.rule_decision){support_internal::require(cell.rule_support.has_value(),"GEOMETRY_RULE_OWNER","source decision requires its actual C3 owner");const auto& owner=*cell.rule_support;f.rule_support=rule_support_fact(owner,*e.rule_decision,w);}
        c.facts.push_back(std::move(f));c.fact_domains.push_back(proof_domain(s,e.surface_cell,w));
    }
    w.record(s.edges().size()+s.vertices().size()*2);c.edge_features.resize(s.edges().size());c.vertex_features.resize(s.vertices().size());c.suppressed_vertices.resize(s.vertices().size(),false);
    for(std::size_t i=0;i<s.edges().size();++i){w.node();const auto& e=s.edges()[i];PiecewiseFeatureRecord f;f.key=checked_key({"edge",edge_key(e.source,e.target,w)},4194304);f.dimension=1;w.record(3+e.actual_closure_components.size()+e.independent_contact_pairs.size());f.segments.push_back({point(e.source,w),point(e.target,w),{i}});f.points={point(e.source,w),point(e.target,w)};
        for(auto a:e.actual_closure_components)f.closure_components.push_back({a.owner_slot,a.component});
        for(auto p:e.independent_contact_pairs)f.independent_contact_pairs.push_back({{p.first.owner_slot,p.first.component},{p.second.owner_slot,p.second.component}});
        c.edge_features[i]=c.features.size();w.record();c.features.push_back(std::move(f));
    }
    for(std::size_t i=0;i<s.vertices().size();++i){w.node();const auto& v=s.vertices()[i];PiecewiseFeatureRecord f;f.key=checked_key({"vertex",point_key(v.point,w)},4194304);f.dimension=0;w.record(2+v.actual_closure_components.size()+v.independent_contact_pairs.size());f.points.push_back(point(v.point,w));f.backing_vertices.push_back(i);for(auto a:v.actual_closure_components)f.closure_components.push_back({a.owner_slot,a.component});for(auto p:v.independent_contact_pairs)f.independent_contact_pairs.push_back({{p.first.owner_slot,p.first.component},{p.second.owner_slot,p.second.component}});c.vertex_features[i]=c.features.size();w.record();c.features.push_back(std::move(f));}
}
namespace {
std::vector<PiecewiseBoundaryCycle> freeze_cycles(std::shared_ptr<const PiecewiseGeometryContext> c,const std::vector<GeometryRawCycle>& raw,Work& w){
    std::vector<PiecewiseBoundaryCycle> out;w.record(raw.size());for(const auto& r:raw){PiecewiseBoundaryCycle p;p.inner=r.inner;w.record(r.uses.size());for(auto i:r.uses){w.node();p.uses.push_back(PiecewiseGeometryAccess::occurrence(c,i));}out.push_back(std::move(p));}return out;
}
std::vector<PiecewisePointOccurrence> freeze_points(std::shared_ptr<const PiecewiseGeometryContext> c,const std::vector<std::size_t>& raw,Work& w){std::vector<PiecewisePointOccurrence> r;w.record(raw.size());for(auto i:raw){w.node();r.push_back({PiecewiseGeometryAccess::occurrence(c,i)});}return r;}
}
PiecewiseFaceSupportRef freeze_face(std::shared_ptr<const PiecewiseGeometryContext> c,std::size_t index,Work& w){
    const auto& r=c->faces.at(index);w.record();auto d=std::make_shared<PiecewiseFaceData>();d->owner=c;d->ordinal=index;d->cycles=freeze_cycles(c,r.cycles,w);d->isolated=freeze_points(c,r.isolated,w);
    w.record(r.pieces.size()+r.internal_features.size());
    for(auto i:r.pieces){w.node();const auto& p=c->pieces.at(i);w.record();auto q=std::make_shared<PiecewisePieceData>();q->owner=c;q->ordinal=i;q->cycles=freeze_cycles(c,p.cycles,w);q->isolated=freeze_points(c,p.isolated,w);w.record(p.facts.size());for(auto fi:p.facts){w.node();q->facts.push_back(PiecewiseGeometryAccess::fact(c,fi));}d->pieces.push_back(PiecewiseGeometryAccess::piece(std::move(q)));}
    for(auto i:r.internal_features){w.node();d->internal.push_back(PiecewiseGeometryAccess::feature(c,i));}return PiecewiseGeometryAccess::face(std::move(d));
}
PiecewiseFaceSupportRef restrict_box_face(const PiecewiseFaceSupportRef& original,
    const std::vector<std::size_t>& cells,std::size_t maximum_key,Work& w){
    const auto& old=PiecewiseGeometryAccess::get(original);
    if(cells==old.record().cells)return original;
    const auto& c=*old.owner;
    const auto& support=c.support;
    support_internal::require(!cells.empty(),"GEOMETRY_FACE_SELECTION","a finite selection must retain original chart cells");
    support_internal::require(old.isolated.empty(),"GEOMETRY_FACE_SELECTION_UNSUPPORTED",
        "restricted box faces with original detached punctures require their own finite selection");
    const auto chart_id=support.cells().at(cells.front()).face.chart;
    const auto& chart=support.charts().at(chart_id);
    std::set<std::size_t> selected;
    std::map<std::size_t,std::size_t> real_uses;
    for(const auto cell:cells){
        w.node();
        const auto& geometry=support.cells().at(cell);
        const auto& atom=chart.faces.at(geometry.face.ordinal);
        const auto& all=old.record().cells;
        const auto from_original=[&](auto i){w.comparison();return i==cell;};
        support_internal::require(std::any_of(all.begin(),all.end(),from_original)&&geometry.face.chart==chart_id&&
            geometry.kind==SurfaceCellKind::BoxBoundary&&atom.outer_cycles.size()==1&&atom.inner_cycles.empty()&&atom.isolated_vertices.empty()&&
            selected.insert(cell).second,"GEOMETRY_FACE_SELECTION_UNSUPPORTED","selection requires distinct original simple coplanar box chart cells");
        w.record();
    }
    // Reuse the actual chart occurrence even if it was removed from the
    // exterior boundary of the larger original face.
    for(std::size_t i=0;i<c.occurrences.size();++i){
        w.node();
        const auto& use=c.occurrences[i];
        if(use.chart!=chart_id||!selected.count(use.surface_cell)||c.features[use.feature].dimension!=1||
            !use.backing_occurrences.empty())continue;
        w.record();
        real_uses.emplace(use.halfedge,i);
    }
    // Retain original slit banks: a native exterior occurrence cannot be
    // cancelled merely because the new selection has both incident cells.
    std::set<std::size_t> kept_original;
    for(const auto& cycle:old.cycles)for(const auto& use:cycle.uses){
        for(std::size_t i=0;i<use.atomic_occurrence_count();++i){
            w.node();w.record();
            const auto atom=use.atomic_occurrence(i);
            if(atom.record().chart==chart_id)kept_original.insert(atom.record().halfedge);
        }
    }
    auto internal=[&](std::size_t h){
        w.comparison();
        const auto twin=chart.halfedges[h].twin;
        return real_uses.count(twin)&&!kept_original.count(h)&&!kept_original.count(twin);
    };
    std::set<std::size_t> visited;
    std::vector<GeometryRawCycle> cycles;
    for(const auto& [start,original_use]:real_uses){
        w.node();
        if(internal(start)||visited.count(start))continue;
        GeometryRawCycle cycle;
        auto current=start;
        do{
            w.node();w.record(2);
            support_internal::require(visited.insert(current).second,"GEOMETRY_FACE_SELECTION_BOUNDARY","original boundary must have a unique directed continuation");
            cycle.uses.push_back(real_uses.at(current));
            current=chart.halfedges[current].next;
            for(std::size_t step=0;internal(current);++step){
                w.node();
                support_internal::require(step<real_uses.size(),"GEOMETRY_FACE_SELECTION_BOUNDARY","selected box boundary rotation did not terminate");
                current=chart.halfedges[chart.halfedges[current].twin].next;
            }
        }while(current!=start);
        if(c.occurrences[original_use].reversed_in_chart)std::reverse(cycle.uses.begin(),cycle.uses.end());
        w.record();
        cycles.push_back(std::move(cycle));
    }
    support_internal::require(cycles.size()==1,"GEOMETRY_FACE_SELECTION_UNSUPPORTED","this finite selection requires one complete connected boundary ring");
    std::string cell_key;
    for(auto cell:cells){auto text=std::to_string(cell);w.record(text.size()+1);cell_key+=text;cell_key+=",";}
    auto key=owned_key({original.key(),"original-box-face-selection",cell_key},maximum_key,w);
    w.record(w.sum(w.product(cells.size(),2),w.sum(key.size(),5)));
    auto face_record=std::make_shared<GeometryFaceRecord>();
    face_record->key=key;face_record->cells=cells;
    auto piece_record=std::make_shared<GeometryPieceRecord>();
    piece_record->key=std::move(key);piece_record->cells=cells;
    piece_record->plane=original.pieces().front().planar_view();
    w.record(cells.size());
    for(auto cell:cells){
        w.node();
        piece_record->domains.push_back(proof_domain(support,cell,w));
        const auto& facts=support.cells()[cell].source_evidence;
        w.record(facts.size());
        piece_record->facts.insert(piece_record->facts.end(),facts.begin(),facts.end());
    }
    auto piece=std::make_shared<PiecewisePieceData>();
    piece->owner=old.owner;piece->selection=piece_record;
    piece->cycles=freeze_cycles(old.owner,cycles,w);
    w.record(piece_record->facts.size());
    for(auto fact:piece_record->facts){w.node();piece->facts.push_back(PiecewiseGeometryAccess::fact(old.owner,fact));}
    auto face=std::make_shared<PiecewiseFaceData>();
    face->owner=old.owner;face->selection=face_record;
    face->cycles=freeze_cycles(old.owner,cycles,w);
    w.record();
    face->pieces.push_back(PiecewiseGeometryAccess::piece(std::move(piece)));
    return PiecewiseGeometryAccess::face(std::move(face));
}

} // namespace algoplasma::geometry::implicit::detail::geometry_internal

namespace algoplasma::geometry::implicit {
PieceSourceFactRef::PieceSourceFactRef(std::shared_ptr<const detail::PiecewiseGeometryContext> p,std::size_t i):owner_(std::move(p)),ordinal_(i){}
const PiecewiseSourceFact& PieceSourceFactRef::record()const noexcept{return owner_->facts[ordinal_];}
const CellKey& PieceSourceFactRef::cell()const noexcept{return owner_->cell;}
const CellKey& PiecewiseBoundaryOccurrenceRef::cell()const noexcept{return owner_->cell;}
const PiecewiseProofDomain& PieceSourceFactRef::proof_domain()const noexcept{return owner_->fact_domains[ordinal_];}
const CheckedDefinition& PieceSourceFactRef::definition()const noexcept{return owner_->support.material_owner().definition();}
std::weak_ptr<const void> PieceSourceFactRef::lifetime()const noexcept{return owner_;}
bool PieceSourceFactRef::same_owner(const PieceSourceFactRef& r)const noexcept{return owner_==r.owner_;}
PiecewiseFeatureRef::PiecewiseFeatureRef(std::shared_ptr<const detail::PiecewiseGeometryContext> p,std::size_t i):owner_(std::move(p)),ordinal_(i){}
const PiecewiseFeatureRecord& PiecewiseFeatureRef::record()const noexcept{return owner_->features[ordinal_];}
const std::string& PiecewiseFeatureRef::key()const noexcept{return record().key;}
int PiecewiseFeatureRef::dimension()const noexcept{return record().dimension;}
std::weak_ptr<const void> PiecewiseFeatureRef::lifetime()const noexcept{return owner_;}
bool PiecewiseFeatureRef::same_owner(const PiecewiseFeatureRef& r)const noexcept{return owner_==r.owner_;}
PiecewiseBoundaryOccurrenceRef::PiecewiseBoundaryOccurrenceRef(std::shared_ptr<const detail::PiecewiseGeometryContext> p,std::size_t i):owner_(std::move(p)),ordinal_(i){}
const PiecewiseBoundaryOccurrence& PiecewiseBoundaryOccurrenceRef::record()const noexcept{return owner_->occurrences[ordinal_];}
PiecewiseFeatureRef PiecewiseBoundaryOccurrenceRef::feature()const{return detail::PiecewiseGeometryAccess::feature(owner_,record().feature);}
std::size_t PiecewiseBoundaryOccurrenceRef::atomic_occurrence_count()const noexcept{return record().backing_occurrences.empty()?1:record().backing_occurrences.size();}
PiecewiseBoundaryOccurrenceRef PiecewiseBoundaryOccurrenceRef::atomic_occurrence(std::size_t i)const{
    if(record().backing_occurrences.empty()){if(i)throw std::out_of_range("atomic occurrence index outside actual use");return *this;}
    auto ordinal=record().backing_occurrences.at(i);(void)owner_->occurrences.at(ordinal);return detail::PiecewiseGeometryAccess::occurrence(owner_,ordinal);
}
std::size_t PiecewiseBoundaryOccurrenceRef::incident_occurrence_count()const noexcept{return record().incident_occurrences.size();}
PiecewiseBoundaryOccurrenceRef PiecewiseBoundaryOccurrenceRef::incident_occurrence(std::size_t i)const{auto ordinal=record().incident_occurrences.at(i);(void)owner_->occurrences.at(ordinal);return detail::PiecewiseGeometryAccess::occurrence(owner_,ordinal);}
std::optional<std::array<PiecewiseBoundaryOccurrenceRef,2>> PiecewiseBoundaryOccurrenceRef::endpoints()const{
    const auto& r=record();if(owner_->features.at(r.feature).dimension==0)return std::nullopt;
    for(auto i:r.endpoint_occurrences){const auto& p=owner_->occurrences.at(i);if(owner_->features.at(p.feature).dimension!=0)detail::fail("GEOMETRY_ENDPOINT_OWNER","endpoint occurrence must refer to its actual point feature","boundary occurrence");}
    return std::array<PiecewiseBoundaryOccurrenceRef,2>{detail::PiecewiseGeometryAccess::occurrence(owner_,r.endpoint_occurrences[0]),detail::PiecewiseGeometryAccess::occurrence(owner_,r.endpoint_occurrences[1])};
}
std::weak_ptr<const void> PiecewiseBoundaryOccurrenceRef::lifetime()const noexcept{return owner_;}
bool PiecewiseBoundaryOccurrenceRef::same_owner(const PiecewiseBoundaryOccurrenceRef& r)const noexcept{return owner_==r.owner_;}
PiecewiseFacePieceRef::PiecewiseFacePieceRef(std::shared_ptr<const detail::PiecewisePieceData> p):data_(std::move(p)){}
const std::string& PiecewiseFacePieceRef::key()const noexcept{return data_->record().key;}
std::size_t PiecewiseFacePieceRef::ordinal()const noexcept{return data_->ordinal;}
const std::vector<PiecewiseBoundaryCycle>& PiecewiseFacePieceRef::boundary_cycles()const noexcept{return data_->cycles;}
const std::vector<PiecewisePointOccurrence>& PiecewiseFacePieceRef::isolated_boundary_points()const noexcept{return data_->isolated;}
const std::optional<PiecewisePlanarView>& PiecewiseFacePieceRef::planar_view()const noexcept{return data_->record().plane;}
const std::vector<PiecewiseProofDomain>& PiecewiseFacePieceRef::proof_domains()const noexcept{return data_->record().domains;}
const std::vector<PieceSourceFactRef>& PiecewiseFacePieceRef::source_facts()const noexcept{return data_->facts;}
std::weak_ptr<const void> PiecewiseFacePieceRef::lifetime()const noexcept{
    if(data_->selection)return data_->selection;
    return data_->owner;
}
PiecewiseFaceSupportRef::PiecewiseFaceSupportRef(std::shared_ptr<const detail::PiecewiseFaceData> p):data_(std::move(p)){}
const std::string& PiecewiseFaceSupportRef::key()const noexcept{return data_->record().key;}
const CheckedDefinition& PiecewiseFaceSupportRef::definition()const noexcept{return data_->owner->support.material_owner().definition();}
std::size_t PiecewiseFaceSupportRef::ordinal()const noexcept{return data_->ordinal;}
const std::vector<PiecewiseFacePieceRef>& PiecewiseFaceSupportRef::pieces()const noexcept{return data_->pieces;}
const std::vector<PiecewiseFeatureRef>& PiecewiseFaceSupportRef::internal_features()const noexcept{return data_->internal;}
const std::vector<PiecewiseBoundaryCycle>& PiecewiseFaceSupportRef::boundary_cycles()const noexcept{return data_->cycles;}
const std::vector<PiecewisePointOccurrence>& PiecewiseFaceSupportRef::isolated_boundary_points()const noexcept{return data_->isolated;}
bool PiecewiseFaceSupportRef::same_owner(const PiecewiseFaceSupportRef& r)const noexcept{
    if(data_->selection||r.data_->selection)return data_->selection==r.data_->selection;
    return data_->owner==r.data_->owner;
}
std::weak_ptr<const void> PiecewiseFaceSupportRef::lifetime()const noexcept{
    if(data_->selection)return data_->selection;
    return data_->owner;
}
PiecewiseVolumeSupportRef::PiecewiseVolumeSupportRef(std::shared_ptr<const detail::PiecewiseVolumeData> p):data_(std::move(p)){}
const std::string& PiecewiseVolumeSupportRef::key()const noexcept{return data_->key;}
const MaterialId& PiecewiseVolumeSupportRef::material()const noexcept{return data_->material;}
const CellKey& PiecewiseVolumeSupportRef::cell()const noexcept{return data_->cell;}
const CheckedDefinition& PiecewiseVolumeSupportRef::definition()const noexcept{return data_->component.owner().material_owner().definition();}
const std::array<std::string,3>& PiecewiseVolumeSupportRef::lower()const noexcept{return data_->component.owner().material_owner().request().lower;}
const std::array<std::string,3>& PiecewiseVolumeSupportRef::upper()const noexcept{return data_->component.owner().material_owner().request().upper;}
PiecewiseComponentAddress PiecewiseVolumeSupportRef::component_address()const noexcept{return data_->address;}
std::weak_ptr<const void> PiecewiseVolumeSupportRef::lifetime()const noexcept{return data_->component.lifetime();}
} // namespace algoplasma::geometry::implicit

// 2026-12-26 19:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)
