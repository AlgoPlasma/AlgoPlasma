// SPDX-License-Identifier: GPL-3.0-only
#include "boundary_planned_detail.hpp"
#include "boundary_handoff_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
void quota(std::size_t size,std::size_t maximum,const char* code) {
    if(size>=maximum) fail(code,"relation quota exhausted before allocation","coverage");
}
bool contains_node(const ArcClass& arc,std::size_t point) {
    return std::find(arc.nodes.begin(),arc.nodes.end(),point)!=arc.nodes.end();
}
void check_chain(ComplexBuilder& b,const std::vector<BoundaryRestriction>& pieces,
                 const std::array<BoundaryCoordinate,2>& full,bool native) {
    if(pieces.empty()) fail("COMPLEX_COVERAGE_EMPTY","required open support has no original restriction chain","coverage");
    auto endpoint=[&](const BoundaryRestriction& p,int i)->const BoundaryCoordinate& {
        return native?p.original_domain()[i]:p.chart_domain()[i];
    };
    if(b.order(endpoint(pieces.front(),0),full[0]) || b.order(endpoint(pieces.back(),1),full[1]))
        fail("COMPLEX_COVERAGE_ENDS","restriction chain does not reach both exact original limits","coverage");
    for(std::size_t i=1;i<pieces.size();++i)
        if(b.order(endpoint(pieces[i-1],1),endpoint(pieces[i],0)))
            fail("COMPLEX_COVERAGE_GAP","restriction chain has an overlap or a gap","coverage");
}
}
void build_coverage(ComplexBuilder& b) {
    const auto& atoms=b.preparation().atoms();
    charge_record(atoms.size());
    b.out.coverage.reserve(atoms.size());
    for(const auto& atom:atoms) b.out.coverage.push_back({atom,{},{},{}});
    std::size_t restriction_count=0;
    for(const auto& curve:b.out.curves) {
        if(ComplexAccess::get(curve.charts().front()).query.kind==CurveQueryKind::Algebraic)continue;
        const auto& chart=*curve.single_chart();
        std::map<std::size_t,std::vector<BoundaryRestriction>> per_face;
        for(const auto& backing:chart.backing_pieces()) {
            quota(restriction_count,b.request().maximum_restrictions,"COMPLEX_RESTRICTION_BUDGET");
            charge_record(4);
            if(backing.correspondence) charge_match_copy(*backing.correspondence);
            auto data=std::make_shared<ComplexRestrictionData>(ComplexRestrictionData{{restriction_count++},
                backing.atom,curve,0,chart,backing.chart_domain,backing.original_domain,backing.endpoint_geometry,
                backing.parameter_direction,backing.correspondence});
            auto restriction=ComplexAccess::restriction(std::move(data));
            b.out.coverage.at(backing.atom.id().value).open_intervals.push_back(restriction);
            auto id=backing.atom.face().id().value;
            auto list=per_face.find(id);
            if(list==per_face.end()) {charge_record();list=per_face.emplace(id,std::vector<BoundaryRestriction>{}).first;}
            list->second.push_back(std::move(restriction));
        }
        for(auto& item:per_face) {
            auto& pieces=item.second;
            std::sort(pieces.begin(),pieces.end(),[&](const auto& x,const auto& y) {
                return b.order(x.chart_domain()[0],y.chart_domain()[0])<0;
            });
            // A logical occurrence is a complete, nonoverlapping germ chain.
            // Multiple overlapping occurrences require a sector certificate;
            // they must never be silently collapsed into a unique face set.
            std::array<BoundaryCoordinate,2> domain{
                chart.domain()[0],chart.domain()[1]};
            check_chain(b,pieces,domain,false);
            int direction=pieces.front().parameter_direction();
            auto axis=pieces.front().atom().parameter_axis();
            for(const auto& piece:pieces)
                if(piece.atom().parameter_axis()!=axis || piece.parameter_direction()!=direction) direction=0;
            quota(b.out.uses.size(),b.request().maximum_uses,"COMPLEX_USE_BUDGET");
            auto face=pieces.front().atom().face();
            auto occurrence=checked_key({face.key(),curve.key(),"boundary-chain"});
            charge_record();
            b.out.uses.push_back({{b.out.uses.size()},face,curve,std::move(occurrence),direction,std::move(pieces)});
        }
    }
    collect_planned_coverage(b,restriction_count);
    for(auto& coverage:b.out.coverage) {
        const auto& atom=coverage.atom;
        if(!legacy_atom(b,atom.id().value))continue;
        b.location.atom=atom.id();b.location.face=atom.face().id();b.location.carrier=atom.carrier();
        if(atom.dimension()==1) {
            auto& pieces=coverage.open_intervals;
            std::sort(pieces.begin(),pieces.end(),[&](const auto& x,const auto& y) {
                return b.order(x.original_domain()[0],y.original_domain()[0])<0;
            });
            int axis=*atom.parameter_axis();
            std::array<BoundaryCoordinate,2> full{atom.endpoints()->at(0).coordinates()[axis],
                                                atom.endpoints()->at(1).coordinates()[axis]};
            check_chain(b,pieces,full,true);
            for(std::size_t i=1;i<pieces.size();++i) {
                const auto& coordinate=pieces[i].original_domain()[0];
                std::optional<BoundaryVertexRef> vertex;
                for(const auto& candidate:*pieces[i].curve().end_occurrences())
                    if(b.order(candidate.vertex.coordinates()[axis],coordinate)==0) vertex=candidate.vertex;
                if(!vertex) fail("COMPLEX_CUT_VERTEX","an interior subdivision of an original open atom needs its formal cut point","coverage");
                charge_record();coverage.interior_cuts.push_back({pieces[i].endpoint_geometry()[pieces[i].parameter_direction()>0?0:1],coordinate,*vertex});
            }
        } else {
            auto node=b.point_map.at(atom.point()->id().value);
            auto& point=b.points[node];
            if(point.vertex) {
                charge_record();coverage.point=BoundaryPointMapping{atom,CurvePointGeometry{*atom.point()},*point.vertex};
            } else {
                const PublishedSpan* target=nullptr;
                for(const auto& span:b.published) {
                    const auto& arc=b.arcs[span.arc];
                    if(!contains_node(arc,node)) continue;
                    const auto& coordinate=point.coordinates[arc.axis];
                    if(b.order(b.points[span.lower].coordinates[arc.axis],coordinate)<0 &&
                       b.order(coordinate,b.points[span.upper].coordinates[arc.axis])<0) {
                        if(target) fail("COMPLEX_AUX_BRANCH","an auxiliary original point cannot be removed across distinct curve branches","coverage");
                        target=&span;
                    }
                }
                if(!target) fail("COMPLEX_AUX_COVERAGE","removed auxiliary point lacks a complete continuous feature backing","coverage");
                charge_record();coverage.point=BoundaryPointMapping{atom,CurvePointGeometry{*atom.point()},CurveInteriorAddress{target->curve,0,
                    point.coordinates[target->curve.single_chart()->parameter_axis()]}};
            }
        }
    }
    // Point uses are local boundary sectors, not the number of edge-end refs.
    // For the accepted regular sectors a face has exactly two incident germs;
    // isolated original points remain separate zero-dimensional occurrences.
    for(const auto& vertex:b.out.vertices) {
        if(b.out.planned_relations&&!handoff_point_use_owner(b,vertex))continue;
        const PointClass* point=nullptr;
        for(const auto& p:b.points) if(p.vertex && p.vertex->id()==vertex.id()) {point=&p;break;}
        if(!point) fail("COMPLEX_POINT_REGISTRY","canonical vertex has no joint original class","point uses");
        std::map<std::size_t,std::vector<FacePointBranch>> per_face;
        for(const auto& use:b.out.uses) {
            const auto& ends=use.curve.end_occurrences();
            if(!ends)continue;
            for(std::size_t endpoint=0;endpoint<2;++endpoint){
            if((*ends)[endpoint].vertex.id()!=vertex.id())continue;
            auto id=use.face.id().value;
            auto found=per_face.find(id);
            if(found==per_face.end()) {charge_record();found=per_face.emplace(id,std::vector<FacePointBranch>{}).first;}
            charge_record();found->second.push_back({use.id,endpoint});}

        }
        for(const auto& origin:point->origins) if(!per_face.count(origin.face().id().value)) {
            charge_record();per_face.emplace(origin.face().id().value,std::vector<FacePointBranch>{});
        }
        for(auto& item:per_face) {
            auto face=b.preparation().faces().at(item.first);
            auto& branches=item.second;
            if(!branches.empty() && branches.size()!=2)
                fail("COMPLEX_POINT_SECTOR_UNSUPPORTED","face vertex has more than one unproved local boundary sector","point uses");
            std::vector<BoundaryPointRef> origins;
            for(const auto& p:point->origins) if(p.face().id()==face.id()) {charge_record();origins.push_back(p);}
            std::vector<BoundaryAtomRef> cuts;
            for(const auto& coverage:b.out.coverage) if(coverage.atom.face().id()==face.id())
                for(const auto& cut:coverage.interior_cuts) if(auto v=std::get_if<BoundaryVertexRef>(&cut.target);v&&v->id()==vertex.id()) {
                    charge_record();cuts.push_back(coverage.atom);
                }
            if(origins.empty() && cuts.empty())
                fail("COMPLEX_POINT_SECTOR_EVIDENCE","face point occurrence lacks original endpoint or full-atom cut evidence","point uses");
            if(b.handoff)certify_handoff_point_use_with_work(b,face,vertex,branches,b.out.point_uses.size());
            quota(b.out.point_uses.size(),b.request().maximum_point_uses,"COMPLEX_POINT_USE_BUDGET");
            auto key=checked_key({face.key(),vertex.key(),"boundary-sector"});
            charge_record();
            b.out.point_uses.push_back({{b.out.point_uses.size()},face,vertex,std::move(key),branches.empty(),
                std::move(branches),std::move(origins),std::move(cuts)});
        }
    }
    publish_planned_point_uses(b);
}
namespace {
const BoundaryPointRef& actual_geometry(ComplexBuilder& b,const CurvePointGeometry& geometry){
    const auto* p=std::get_if<BoundaryPointRef>(&geometry);
    b.require(p&&p->id().value<b.preparation().points().size(),"COMPLEX_POINT_GEOMETRY","C0 needs an actual original preparation point");
    b.require(&p->evidence()==&b.preparation().points()[p->id().value].evidence(),"COMPLEX_POINT_GEOMETRY_OWNER","point geometry must retain its actual preparation owner");return *p;
}
void validate_target(ComplexBuilder& b,const CurvePointGeometry& geometry,const BoundaryPointTarget& target){
    const auto& point=actual_geometry(b,geometry);
    if(auto vertex=std::get_if<BoundaryVertexRef>(&target)){
        b.require(vertex->id().value<b.out.vertices.size()&&ComplexAccess::get(*vertex).input.get()==b.out.input.get(),"COMPLEX_TARGET_OWNER","point target must be a vertex in the actual complex");
        for(int axis=0;axis<3;++axis)b.require(b.order(point.coordinates()[axis],vertex->coordinates()[axis])==0,"COMPLEX_TARGET_POINT","vertex target must equal its actual point geometry");
    }else{
        const auto& address=std::get<CurveInteriorAddress>(target);
        b.require(address.curve.id().value<b.out.curves.size()&&ComplexAccess::get(address.curve).input.get()==b.out.input.get()&&address.chart<address.curve.charts().size(),"COMPLEX_TARGET_OWNER","curve target must retain its actual curve and chart");
        const auto& chart=address.curve.charts()[address.chart];
        b.require(b.order(address.parameter,point.coordinates()[chart.parameter_axis()])==0&&b.order(address.parameter,chart.domain()[0])>0&&b.order(address.parameter,chart.domain()[1])<0,"COMPLEX_TARGET_PARAMETER","C0 interior target must have the exact original parameter inside its chart");
        auto node=b.point_map.at(point.id().value);const auto& span=b.published.at(address.curve.id().value);bool on=false;
        for(auto original:b.arcs.at(span.arc).nodes){charge_node();on|=original==node;}
        b.require(on,"COMPLEX_TARGET_SUPPORT","interior target must retain its proved original support membership");
    }
}
}
void validate_complex(ComplexBuilder& b) {
    if(b.out.input->planned){validate_planned_complex(b);return;}
    b.require(b.out.coverage.size()==b.preparation().atoms().size(),"COMPLEX_COVERAGE_COUNT","every original atom occurrence requires one coverage record");
    for(const auto& curve:b.out.curves) {
        charge_node();
        b.require(curve.topology()==CurveTopology::Open&&curve.single_chart()&&curve.end_occurrences(),"COMPLEX_CHART_CAPABILITY","C0 publishes complete Open single-chart support only");
        const auto& chart=*curve.single_chart();
        const auto& ends=*curve.end_occurrences();
        b.require(ends[0].chart==0&&ends[0].end==ChartEnd::Lower&&ends[1].chart==0&&ends[1].end==ChartEnd::Upper&&chart.direction()==1,"COMPLEX_END_OCCURRENCES","Open endpoints must refer to actual lower/upper chart occurrences");
        for(std::size_t i=0;i<2;++i){const auto* point=std::get_if<BoundaryPointRef>(&chart.endpoints()[i]);b.require(point!=nullptr,"COMPLEX_END_GEOMETRY","C0 endpoints retain real original point geometry");for(int axis=0;axis<3;++axis)b.require(b.order(point->coordinates()[axis],ends[i].vertex.coordinates()[axis])==0,"COMPLEX_END_GEOMETRY","formal end occurrence must match its proved chart endpoint");}
        b.require(!chart.backing_pieces().empty(),"COMPLEX_CURVE_BACKING","every canonical feature requires full original backing");
        bool used=false;
        for(const auto& use:b.out.uses) if(use.curve.id()==curve.id()) used=true;
        b.require(used,"COMPLEX_UNUSED_CURVE","canonical feature has no actual face occurrence");
        for(const auto& piece:chart.backing_pieces()) {
            for(const auto& geometry:piece.endpoint_geometry)b.require(std::holds_alternative<BoundaryPointRef>(geometry),"COMPLEX_PIECE_POINTS","C0 restriction endpoints retain actual original point geometry");
            if(!piece.correspondence)
                b.require(std::holds_alternative<GridEdgeKey>(curve.carrier()) && carrier_key(piece.atom.carrier())==carrier_key(curve.carrier()),
                    "COMPLEX_GRID_EDGE_PROOF","a correspondence-free piece must have the exact same physical edge carrier");
        }
    }
    for(const auto& coverage:b.out.coverage) {
        charge_node();
        if(coverage.atom.dimension()==0){b.require(coverage.point.has_value() && coverage.open_intervals.empty(),"COMPLEX_POINT_COVERAGE","point atoms use a tagged exact point map only");validate_target(b,coverage.point->geometry,coverage.point->target);}
        else {b.require(!coverage.point && coverage.interior_cuts.size()+1==coverage.open_intervals.size(),"COMPLEX_OPEN_COVERAGE","open pieces plus the explicit interior cut points cover each original open atom");for(const auto& cut:coverage.interior_cuts){validate_target(b,cut.geometry,cut.target);b.require(b.order(cut.original_parameter,actual_geometry(b,cut.geometry).coordinates()[*coverage.atom.parameter_axis()])==0,"COMPLEX_CUT_PARAMETER","cut must preserve its exact native parameter");}}
    }
    for(const auto& use:b.out.uses) {
        charge_node();
        b.require(!use.pieces.empty(),"COMPLEX_USE_BACKING","every logical face use requires its full restriction chain");
        for(const auto& piece:use.pieces){
            b.require(piece.atom().face().id()==use.face.id() && piece.curve().id()==use.curve.id(),"COMPLEX_USE_OWNER","logical uses must retain their actual original face and feature");
            b.require(piece.chart_index()<piece.curve().charts().size()&&&ComplexAccess::get(piece.chart())==&ComplexAccess::get(piece.curve().charts()[piece.chart_index()]),"COMPLEX_RESTRICTION_CHART","restriction chart must belong to its actual complete curve");
            for(int end=0;end<2;++end){const auto& p=actual_geometry(b,piece.endpoint_geometry()[end]);
                b.require(b.order(p.coordinates()[piece.chart().parameter_axis()],piece.chart_domain()[end])==0&&b.order(p.coordinates()[*piece.atom().parameter_axis()],piece.original_domain()[piece.parameter_direction()>0?end:1-end])==0,"COMPLEX_RESTRICTION_GEOMETRY","restriction domains must match the actual correlated endpoint geometry");}
        }
    }
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
