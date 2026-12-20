// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_side_binding_detail.hpp"
#include <algorithm>
#include <numeric>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
namespace {
// Compare every field of the versioned carrier. Only arc ordinals are
// stored, so a long grid name is never copied into the index.
bool carrier_less(const BoundaryCarrier& a,const BoundaryCarrier& b){
    charge_node();
    if(a.index()!=b.index())return a.index()<b.index();
    if(const auto* f=std::get_if<GridFaceKey>(&a))return *f < std::get<GridFaceKey>(b);
    if(const auto* e=std::get_if<GridEdgeKey>(&a)){
        const auto& q=std::get<GridEdgeKey>(b);
        return std::tie(e->grid,e->version,e->layer.ml,e->layer.mg,e->axis,e->interval_index,e->fixed_index)<
               std::tie(q.grid,q.version,q.layer.ml,q.layer.mg,q.axis,q.interval_index,q.fixed_index);
    }
    const auto& p=std::get<GridVertexKey>(a);
    const auto& q=std::get<GridVertexKey>(b);
    return std::tie(p.grid,p.version,p.layer.ml,p.layer.mg,p.index)<
           std::tie(q.grid,q.version,q.layer.ml,q.layer.mg,q.index);
}
const BoundaryAtomRef& canonical_ordinary_atom(const ComplexBuilder& b,const GridFaceKey& face,std::size_t curve) {
    const BoundaryAtomRef* selected=nullptr;
    for(const auto& atom:b.preparation().atoms()) {
        if(atom.dimension()!=1 || !atom.face().grid_patch() || !std::holds_alternative<GridFaceKey>(atom.carrier())) continue;
        if(!(std::get<GridFaceKey>(atom.carrier())==face)) continue;
        auto boundary=atom.area_boundary();
        if(!boundary || !boundary->ordinary_curve() || boundary->ordinary_curve()->id!=curve) continue;
        if(!selected || atom_origin_key(atom)<atom_origin_key(*selected)) selected=&atom;
    }
    if(!selected) fail("COMPLEX_CANONICAL_CURVE","canonical ordinary curve has no actual original boundary occurrence","matching");
    return *selected;
}
ScalarRootRef product_root(const ComplexInput& input,const ProductPartition& p,int axis,EndpointRef endpoint,TraceKey trace) {
    if(endpoint.kind!=EndpointKind::Root) fail("COMPLEX_FACTOR_ROOT","interior factor line requires an original axis root","matching");
    const auto& overlay=*p.axes()[axis].overlay;
    const auto& event=overlay.roots().at(endpoint.root);
    const TraceRootRef* root=nullptr;
    for(const auto& candidate:event.roots) if(candidate.trace==trace) root=&candidate;
    if(!root) fail("COMPLEX_FACTOR_ROOT","factor root event has no actual plane fiber contribution","matching");
    const TraceEntry* entry=nullptr;
    for(const auto& candidate:overlay.traces()) if(candidate.spec.key==trace) entry=&candidate;
    if(!entry) fail("COMPLEX_FACTOR_ROOT","factor trace has no original analysis index","matching");
    const auto& line=overlay.analyses().at(entry->analysis);
    auto address=scalar_address(line.request(),input.request.preparation.maximum_address_characters,
        input.request.preparation.maximum_coordinate_bits);
    auto found=input.comparisons.analyses.find(address);
    if(found==input.comparisons.analyses.end()) fail("COMPLEX_FACTOR_ROOT","factor analysis is missing from I owning registry","matching");
    return actual_root(found->second,root->root.id);
}
Sign trace_sign(const StratifiedCell& s,TraceKey trace) {
    for(const auto& value:s.signs) if(value.trace==trace) return value.sign;
    return Sign::Unresolved;
}
void add_canonical_arcs(ComplexBuilder& b) {
    const auto& prep=b.preparation();
    for(const auto& edge:prep.edges()) {
        CurveQuerySource query;
        query.kind=CurveQueryKind::GridEdge;
        query.edge=edge;
        charge_record();
        b.arcs.push_back({checked_key({"grid-edge",edge_address(edge.key)}),edge.key,edge.key.axis,std::move(query),
            {BoundaryAccess::rational(edge.analysis.exact_lower()),BoundaryAccess::rational(edge.analysis.exact_upper())},{},{}});
    }
    for(const auto& face:prep.assembly().faces()) {
        if(auto ordinary=face.analysis.ordinary_partition()) {
            for(const auto& curve:ordinary->curves()) {
                const auto& atom=canonical_ordinary_atom(b,face.key,curve.id);
                auto axis=curve.support.parameter_axis();
                CurveQuerySource query;
                query.kind=CurveQueryKind::Ordinary;
                query.face=face.analysis;query.ordinary=curve.support;query.chart=face.chart;
                charge_record();
                b.arcs.push_back({checked_key({"face-arc",face_address(face.key),"ordinary",std::to_string(curve.id)}),
                    face.key,axis,std::move(query),
                    {atom.endpoints()->at(0).coordinates()[axis],atom.endpoints()->at(1).coordinates()[axis]},{},{}});
            }
        } else if(auto product=face.analysis.product_partition()) {
            if(product->planes().size()!=1) fail("COMPLEX_CANONICAL_PLANE","canonical physical face must contain one original plane","matching");
            if(!product->zero_layers().empty()) continue;
            const auto& plane=product->planes().front();
            std::set<std::string> seen;
            for(const auto& s:product->strata()) {
                if(s.dimension!=1 || !s.request_interior || trace_sign(s,plane.spec.key)!=Sign::Zero) continue;
                const auto& support=product->supports().at(s.id);
                int constant=product->axes()[0].parts[support.axis_parts[0]].dimension==0?0:1;
                int free=1-constant;
                const auto& part=product->axes()[constant].parts[support.axis_parts[constant]];
                auto root=product_root(*b.out.input,*product,constant,part.lower,*plane.fibers[constant]);
                auto coordinate=BoundaryAccess::coordinate(root);
                auto key=checked_key({"face-arc",face_address(face.key),"factor",std::to_string(constant),coordinate_key(coordinate)});
                if(seen.count(key)) continue;
                charge_record();seen.insert(key);
                CurveQuerySource query;
                query.kind=CurveQueryKind::Product;
                query.face=face.analysis;query.chart=face.chart;query.constant_root=root;
                query.constant_coordinate=coordinate;query.constant_axis=face.chart.axes[constant];
                charge_record();
                b.arcs.push_back({std::move(key),face.key,face.chart.axes[free],std::move(query),
                    {BoundaryAccess::rational(original_coordinate(face.chart.lower[free])),
                     BoundaryAccess::rational(original_coordinate(face.chart.upper[free]))},{},{}});
            }
        } else if(auto affine=face.analysis.affine_partition()) {
            if(!affine->zero_layers().empty()) continue;
            const auto& plane=affine->planes().front();
            const auto& coefficients=affine->analyses().at(plane.analysis);
            int local=Rational(coefficients.coefficients[1])!=0?0:1;
            std::optional<Rational> lower,upper;
            for(const auto& s:affine->strata()) {
                if(s.dimension!=1 || !s.request_interior || trace_sign(s,plane.spec.key)!=Sign::Zero) continue;
                for(const auto& vertex:affine->supports().at(s.id).vertices) {
                    Rational q(vertex.coordinates[local]);
                    if(!lower || q<*lower) lower=q;
                    if(!upper || q>*upper) upper=q;
                }
            }
            if(!lower || !upper || *lower>=*upper) continue;
            CurveQuerySource query;
            query.kind=CurveQueryKind::Affine;
            query.face=face.analysis;query.chart=face.chart;query.affine=coefficients;
            charge_record();
            b.arcs.push_back({checked_key({"face-arc",face_address(face.key),"affine"}),face.key,
                face.chart.axes[local],std::move(query),
                {BoundaryAccess::rational(text(*lower)),BoundaryAccess::rational(text(*upper))},{},{}});
        }
    }
}
enum class PhysicalKind { RootGraph, Separated, Affine };
struct PhysicalSupport {
    PhysicalKind kind;
    std::optional<int> fiber;
    std::optional<Bounds> derivative;
    std::optional<AffineCoefficients> affine;
    std::optional<ProductPartition> product;
    std::optional<std::size_t> plane;
};
PhysicalSupport physical_support(const BoundaryAtomRef& atom,const FaceChart& chart) {
    const auto& boundary=*atom.area_boundary();
    if(atom.lift()==BoundaryLiftKind::SideRoot) {
        const auto& cell=*atom.face().owning_cell();
        const auto& evidence=*cell.monotonicity();
        if(evidence.axis==chart.normal_axis) fail("COMPLEX_SIDE_CHART","side lifting requires a physical tangential fiber","matching");
        return {PhysicalKind::RootGraph,evidence.axis,evidence.derivative,{},{},{}};
    }
    if(auto curve=boundary.ordinary_curve()) {
        const auto& owner=*boundary.ordinary_partition();
        const auto& request=owner.request();
        if(owner.completeness()!=LineCompleteness::Complete||!owner.monotonicity()||request.axes!=chart.axes||
           !same_coordinate(request.fixed,chart.fixed))
            fail("COMPLEX_PHYSICAL_PLANE","ordinary trace must belong to the actual bounded physical zero plane","matching");
        for(std::size_t i=0;i<2;++i){
            charge_comparison();
            if(!same_coordinate(request.lower[i],chart.lower[i])||!same_coordinate(request.upper[i],chart.upper[i]))
                fail("COMPLEX_PHYSICAL_PLANE","ordinary trace differs from the actual closed physical rectangle","matching");
        }
        const auto& evidence=*owner.monotonicity();
        return {PhysicalKind::RootGraph,curve->support.fiber_axis(),evidence.derivative,{},{},{}};
    }
    auto endpoint=atom.endpoint_trace();
    if(auto p=boundary.product_partition()) {
        std::optional<std::size_t> plane;
        for(std::size_t i=0;i<p->planes().size();++i)
            if(!endpoint || p->planes()[i].spec.key==*endpoint) {plane=i;break;}
        if(!plane) fail("COMPLEX_PHYSICAL_PLANE","lifted product boundary lacks its actual endpoint plane","matching");
        const auto& entry=p->planes()[*plane];
        if(!same_coordinate(entry.spec.fixed,chart.fixed) || p->request().axes!=chart.axes ||
           trace_sign(*boundary.stratum(),entry.spec.key)!=Sign::Zero)
            fail("COMPLEX_PHYSICAL_PLANE","product proof is not the lifted physical zero plane","matching");
        return {PhysicalKind::Separated,{},{},{},*p,plane};
    }
    if(auto p=boundary.affine_partition()) {
        const AffinePlaneEntry* plane=nullptr;
        for(const auto& entry:p->planes()) if(!endpoint || entry.spec.key==*endpoint) {plane=&entry;break;}
        if(!plane || !same_coordinate(plane->spec.fixed,chart.fixed) || p->request().axes!=chart.axes ||
           trace_sign(*boundary.stratum(),plane->spec.key)!=Sign::Zero)
            fail("COMPLEX_PHYSICAL_PLANE","affine proof is not the actual restricted physical zero plane","matching");
        return {PhysicalKind::Affine,{},{},p->analyses().at(plane->analysis),{}, {}};
    }
    fail("COMPLEX_CORRESPONDENCE_UNSUPPORTED","original physical support has no accepted correspondence route","matching");
}
int strict_sign(Bounds b) {
    if(b.lower>0) return 1;
    if(b.upper<0) return -1;
    fail("COMPLEX_MONOTONICITY","correspondence requires a closed-domain strict derivative","matching");
}
int affine_direction(const AffineCoefficients& a,const FaceChart& chart,int native,int canonical) {
    if(native==canonical) return 1;
    int p=chart.axes[0]==canonical?0:1;
    int t=chart.axes[0]==native?0:1;
    Rational x(a.coefficients[p]),y(a.coefficients[t]);
    if(x==0 || y==0) fail("COMPLEX_AFFINE_CHART","a varying affine parameter cannot map through a constant axis","matching");
    return -(x>0?1:-1)*(y>0?1:-1);
}
} // namespace
void collect_canonical_arcs(ComplexBuilder& b){
    add_canonical_arcs(b);
    std::sort(b.arcs.begin(),b.arcs.end(),[](const auto& a,const auto& c){return a.key<c.key;});
}
std::optional<AtomMatch> match_physical_arc(ComplexBuilder& b,const BoundaryAtomRef& atom,ArcClass& arc) {
    if(arc.query.kind==CurveQueryKind::Ordinary&&
       (atom.lift()==BoundaryLiftKind::MinimumEndpoint||atom.lift()==BoundaryLiftKind::MaximumEndpoint)&&
       atom.area_boundary()&&atom.area_boundary()->algebraic_partition())
        return retained_endpoint_match(b,atom,arc);
    int direction=1;
    std::optional<SupportMatchCertificate> certificate;
    std::vector<CoordinateProof> endpoint_proofs;
    if(auto edge=std::get_if<GridEdgeKey>(&arc.carrier)) {
        if(*atom.parameter_axis()!=edge->axis) fail("COMPLEX_EDGE_PARAMETER","grid-edge atom must use its exact physical active axis","matching");
    } else {
        const auto& chart=arc.query.chart;
        auto physical=physical_support(atom,chart);
        SupportMatchKind kind=SupportMatchKind::SameRootGraph;
        if(arc.query.kind==CurveQueryKind::Ordinary) {
            const auto& canonical=*arc.query.face->ordinary_partition()->monotonicity();
            if(physical.kind==PhysicalKind::RootGraph) {
                strict_sign(*physical.derivative);
                if(*atom.parameter_axis()!=arc.axis) {
                    if(*physical.fiber!=arc.axis || canonical.source_axis!=*atom.parameter_axis())
                        fail("COMPLEX_CHART_UNSUPPORTED","different charts do not have two strict physical tangent axes","matching");
                    direction=-strict_sign(*physical.derivative)*strict_sign(canonical.derivative);
                    kind=SupportMatchKind::MonotoneChartChange;
                }
            } else if(physical.kind==PhysicalKind::Separated) {
                if(*atom.parameter_axis()!=arc.axis) fail("COMPLEX_FACTOR_DERIVATIVE","a separated zero line cannot vary along a strictly signed fiber","matching");
                kind=SupportMatchKind::SeparatedRootLine;
            } else {
                direction=affine_direction(*physical.affine,chart,*atom.parameter_axis(),arc.axis);
                kind=SupportMatchKind::AffineLine;
            }
        } else if(arc.query.kind==CurveQueryKind::Product) {
            if(physical.kind==PhysicalKind::RootGraph) {
                if(*physical.fiber!=arc.query.constant_axis || *atom.parameter_axis()!=arc.axis)
                    fail("COMPLEX_FACTOR_CHART","strict physical root graph does not match the separated root-line axes","matching");
                strict_sign(*physical.derivative);
            } else if(physical.kind==PhysicalKind::Affine) {
                int free=chart.axes[0]==arc.axis?0:1;
                if(Rational(physical.affine->coefficients[free])!=0) return std::nullopt;
            } else if(*atom.parameter_axis()!=arc.axis) return std::nullopt;
            for(const auto& endpoint:*atom.endpoints()) {
                CoordinateProof proof;
                auto result=b.roots.compare(endpoint.coordinates()[arc.query.constant_axis],*arc.query.constant_coordinate,&proof);
                if(result==RootOrder::Unresolved) fail("COMPLEX_COMPARISON_UNRESOLVED","cannot prove fixed factor coordinate correspondence","matching");
                if(result!=RootOrder::Equal) return std::nullopt;
                charge_record();endpoint_proofs.push_back(std::move(proof));
            }
            kind=SupportMatchKind::SeparatedRootLine;
        } else {
            const auto& a=*arc.query.affine;
            if(physical.kind==PhysicalKind::Separated) {
                int free=chart.axes[0]==*atom.parameter_axis()?0:1;
                if(Rational(a.coefficients[free])!=0) return std::nullopt;
            }
            direction=affine_direction(a,chart,*atom.parameter_axis(),arc.axis);
            kind=SupportMatchKind::AffineLine;
        }
        std::array<BoundaryCoordinate,2> domain{
            atom.endpoints()->at(direction>0?0:1).coordinates()[arc.axis],
            atom.endpoints()->at(direction>0?1:0).coordinates()[arc.axis]};
        certificate=SupportMatchCertificate{kind,atom,*arc.query.face,arc.axis,direction,domain,{},{}};
    }
    auto first=atom.endpoints()->at(direction>0?0:1);
    auto second=atom.endpoints()->at(direction>0?1:0);
    auto lower=first.coordinates()[arc.axis];
    auto upper=second.coordinates()[arc.axis];
    if(b.order(lower,upper)>=0) fail("COMPLEX_PARAMETER_INVARIANT","proved monotone chart has reversed or zero image interval","matching");
    CoordinateProof lower_proof,upper_proof;
    auto lower_order=b.roots.compare(lower,arc.full_domain[0],&lower_proof);
    auto upper_order=b.roots.compare(upper,arc.full_domain[1],&upper_proof);
    if(lower_order==RootOrder::Unresolved || upper_order==RootOrder::Unresolved)
        fail("COMPLEX_COMPARISON_UNRESOLVED","cannot prove the exact original atom image lies in the canonical arc trim","matching");
    if(lower_order==RootOrder::Less || upper_order==RootOrder::Greater) return std::nullopt;
    if(certificate) {
        charge_record(2);endpoint_proofs.push_back(std::move(lower_proof));endpoint_proofs.push_back(std::move(upper_proof));
        certificate->endpoint_proofs=std::move(endpoint_proofs);
    }
    return AtomMatch{atom,{b.point_map.at(first.id().value),b.point_map.at(second.id().value)},
        {lower,upper},direction,std::move(certificate)};
}
void register_point_classes(ComplexBuilder& b) {
    const auto& source=b.preparation().points();
    charge_record(source.size());
    b.point_map.assign(source.size(),static_cast<std::size_t>(-1));
    // The separate order vector owns another temporary work ref per point.
    charge_record(source.size());
    std::vector<std::size_t> order(source.size());
    std::iota(order.begin(),order.end(),0);
    if(b.request().reverse_internal_traversal) std::reverse(order.begin(),order.end());
    std::sort(order.begin(),order.end(),[&](auto a,auto c){return point_origin_key(source[a])<point_origin_key(source[c]);});
    std::map<std::string,std::vector<std::size_t>> carriers;
    for(auto index:order) {
        if(!legacy_point(b,index))continue;
        const auto& point=source[index];
        b.location.point=point.id();b.location.carrier=point.carrier();
        auto key=carrier_key(point.carrier());
        auto found=carriers.find(key);
        if(found==carriers.end()) {charge_record();found=carriers.emplace(key,std::vector<std::size_t>{}).first;}
        std::optional<std::size_t> equal;
        for(auto id:found->second) {
            b.candidate();
            auto& candidate=b.points[id];
            b.location.other_point=candidate.origins.front().id();
            std::vector<CoordinateProof> proofs;
            bool same=true,uncertain=false;
            for(int axis=0;axis<3;++axis) {
                CoordinateProof proof;
                auto result=b.roots.compare(candidate.coordinates[axis],point.coordinates()[axis],&proof);
                if(result==RootOrder::Less || result==RootOrder::Greater) {same=false;break;}
                uncertain|=result==RootOrder::Unresolved;
                charge_record();proofs.push_back(std::move(proof));
            }
            if(!same) continue;
            if(uncertain) fail("COMPLEX_COMPARISON_UNRESOLVED","cannot prove equality or separation of joint original points","point classes");
            if(++b.proofs>b.request().maximum_proofs) fail("COMPLEX_PROOF_BUDGET","point equality proofs exceed quota","point classes");
            charge_record(2);
            candidate.equalities.push_back({candidate.origins.front(),point,std::move(proofs)});
            candidate.origins.push_back(point);equal=id;break;
        }
        if(!equal) {
            charge_record(3);
            equal=b.points.size();
            b.points.push_back({point_origin_key(point),point.carrier(),point.coordinates(),{point},{},
                std::holds_alternative<GridVertexKey>(point.carrier()),{}});
            found->second.push_back(*equal);
        }
        b.point_map[index]=*equal;
    }
    // Original isolated edge roots are semantic events. Whole-zero trims obtain
    // their necessity from changing actual uses during common refinement.
    for(const auto& event:b.preparation().edge_events()) {
        if(event.kind!=EdgeEventKind::OriginalRoot) continue;
        auto found=carriers.find(carrier_key(BoundaryCarrier{event.edge}));
        if(found==carriers.end()) continue; // Request-end roots are grid vertices.
        bool matched=false;
        for(auto id:found->second) {
            b.candidate();
            if(b.order(b.points[id].coordinates[event.edge.axis],event.coordinate)==0) {
                b.points[id].mandatory=true;matched=true;break;
            }
        }
        if(!matched) {
            auto analysis=event.original_root->analysis();
            const auto& r=analysis.partition().roots()[event.original_root->ordinal()];
            if(!r.request_lower && !r.request_upper) fail("COMPLEX_EDGE_ROOT_COVERAGE","isolated original edge root has no joint original boundary point","point classes");
        }
    }
}
void match_original_atoms(ComplexBuilder& b) {
    if(b.arcs.empty())collect_canonical_arcs(b);
    std::vector<BoundaryAtomRef> atoms;
    for(const auto& atom:b.preparation().atoms()) if(atom.dimension()==1&&legacy_atom(b,atom.id().value)) {charge_record();atoms.push_back(atom);}
    if(b.request().reverse_internal_traversal) std::reverse(atoms.begin(),atoms.end());
    std::sort(atoms.begin(),atoms.end(),[](const auto& a,const auto& c){return atom_origin_key(a)<atom_origin_key(c);});
    // Preserve the original encoding limits, candidate order, ambiguity
    // checks and certificates. Validate each temporary encoding once.
    std::vector<std::size_t> index;
    if(!atoms.empty()){
        charge_record(b.arcs.size());
        index.reserve(b.arcs.size());
        for(std::size_t i=0;i<b.arcs.size();++i){
            charge_node();
            (void)carrier_key(b.arcs[i].carrier);
            index.push_back(i);
        }
        std::sort(index.begin(),index.end(),[&](std::size_t i,std::size_t j){
            const auto& x=b.arcs[i].carrier;
            const auto& y=b.arcs[j].carrier;
            return carrier_less(x,y)||(!carrier_less(y,x)&&i<j);
        });
    }
    for(const auto& atom:atoms) {
        b.location.atom=atom.id();b.location.face=atom.face().id();b.location.carrier=atom.carrier();
        std::optional<std::pair<std::size_t,AtomMatch>> selected;
        const auto& key=atom.carrier();
        if(!index.empty())(void)carrier_key(key);
        auto pos=std::lower_bound(index.begin(),index.end(),key,[&](std::size_t i,const auto& target){
            return carrier_less(b.arcs[i].carrier,target);
        });
        for(;pos!=index.end()&&!carrier_less(key,b.arcs[*pos].carrier);++pos){
            const auto i=*pos;
            auto& arc=b.arcs[i];
            b.candidate();
            auto match=match_physical_arc(b,atom,arc);
            if(!match) continue;
            if(selected) fail("COMPLEX_MATCH_MULTIPLE","one original open atom maps to multiple canonical branches","matching");
            selected=std::make_pair(i,std::move(*match));
        }
        if(!selected) fail("COMPLEX_CORRESPONDENCE_UNSUPPORTED","no complete physical support correspondence for original atom","matching");
        auto& arc=b.arcs[selected->first];
        if(selected->second.certificate && ++b.proofs>b.request().maximum_proofs)
            fail("COMPLEX_PROOF_BUDGET","support correspondence certificates exceed quota","matching");
        charge_record();arc.atoms.push_back(std::move(selected->second));
    }
    b.arcs.erase(std::remove_if(b.arcs.begin(),b.arcs.end(),[](const auto& arc){return arc.atoms.empty();}),b.arcs.end());
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 15:59 +0800 | Kunpeng Zhong | edit (Codex-assisted)
