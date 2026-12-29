// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_support_internal.hpp"

namespace algoplasma::geometry::implicit::detail::support_internal {
namespace {
[[noreturn]] void dependency_stop(const std::vector<Diagnostic>& ds){
    require(!ds.empty(),"SUPPORT_DEPENDENCY","unresolved native query lacks a diagnostic");const auto& d=ds.front();fail(d.code,d.message,d.location);
}
void copy_membership(PatchMembership& target,const PatchMembership& source,Work& w){
    std::size_t n=source.relative_interior_uses.size()+source.closure_uses.size()+source.native.size();
    for(const auto& f:source.native){w.node();n=w.sum(n,f.incident_volumes.size());}w.record(n);target=source;
}
std::vector<PiecewiseComponentPointOutcome> component_queries(const std::vector<PiecewiseComponentsRef>& owners,const P3& p,Work& w){
    auto coordinates=w.codec(p);w.record(owners.size());std::vector<PiecewiseComponentPointOutcome> out;out.reserve(owners.size());
    for(const auto& c:owners){
        w.node();w.location();auto q=piecewise_component_query_with_work(c,coordinates,w.work,&c.material_owner());
        if(q.state==PiecewiseComponentPointState::Unresolved)dependency_stop(q.diagnostics);
        out.push_back(std::move(q));
    }
    return out;
}
SideFact side_fact(const Geometry& geometry,const P3& p,const std::vector<PiecewiseComponentPointOutcome>& queries,Work& w){
    SideFact side;side.germ=p;const bool outside=outside_box(geometry,p,w);
    for(std::size_t oi=0;oi<queries.size();++oi){
        w.node();const auto& q=queries[oi];
        if(!outside)require(!q.outside_box&&q.native_dimension==3,"SUPPORT_SIDE_DIMENSION","germ is not an actual native 3D open cell");
        if(q.state!=PiecewiseComponentPointState::Interior)continue;
        require(!outside&&q.interior_component&&q.native_ordinal&&!side.component,"SUPPORT_SIDE_OVERLAP","side scope, uniqueness or component missing");
        side.kind=SideKind::MaterialComponent;side.component=ComponentAddress{oi,*q.interior_component};side.native_volume=q.native_ordinal;
    }
    require(outside||side.component.has_value(),"SUPPORT_SIDE_GAP","no actual material at an interior side germ");return side;
}
TwoSidedCertificate side_certificate_impl(const PiecewiseSupportData& data,std::size_t ci,const P3& p,const PatchMembership& base,Work& w){
    const auto& g=data.geometry;TwoSidedCertificate out;out.seed=p;const auto axis=g.planes[ci].drop_axis;std::optional<Q> limit;
    w.record(g.planes.size());out.all_plane_crossings.reserve(g.planes.size());
    for(std::size_t pi=0;pi<g.planes.size();++pi){
        w.node();const auto& f=g.planes[pi];PlaneCrossing row;row.plane=pi;
        row.value_at_seed=equation(f.canonical,p,w);row.derivative_along_drop_axis=f.canonical[axis];
        if(pi==ci){require(row.value_at_seed==0,"SUPPORT_GERM","seed leaves its chart plane");row.kind=CrossingKind::AtOrigin;}
        else{
            require(row.value_at_seed!=0,"SUPPORT_GERM_BREAKSET","relative-open face seed lies on another noncoincident plane");
            if(row.derivative_along_drop_axis!=0){
                row.parameter=w.div(-row.value_at_seed,row.derivative_along_drop_axis);
                row.kind=*row.parameter<0?CrossingKind::NegativeHit:CrossingKind::PositiveHit;
                auto distance=*row.parameter<0?-*row.parameter:*row.parameter;if(!limit||distance<*limit)limit=distance;
            }
        }
        out.all_plane_crossings.push_back(std::move(row));
    }
    require(limit&&*limit>0,"SUPPORT_GERM","finite box supplies no strict side bound");out.step=w.mul(*limit,Q(1,2));
    P3 minus=p,plus=p;minus[axis]=w.add(minus[axis],-out.step);plus[axis]=w.add(plus[axis],out.step);
    for(const auto& row:out.all_plane_crossings){
        w.node();auto mv=equation(g.planes[row.plane].canonical,minus,w),pv=equation(g.planes[row.plane].canonical,plus,w);
        require(mv!=0&&pv!=0,"SUPPORT_GERM","side germ touches a break or box plane");
        if(row.parameter)require(out.step<(*row.parameter<0?-*row.parameter:*row.parameter),"SUPPORT_GERM","side step crosses a break plane");
    }
    auto mq=component_queries(data.components,minus,w),pq=component_queries(data.components,plus,w);
    out.sides={side_fact(g,minus,mq,w),side_fact(g,plus,pq,w)};
    for(const auto& native:base.native){
        w.node();if(native.dimension!=2||native.outside_box)continue;
        require(native.native_ordinal&&native.owner_slot<g.native.size(),"SUPPORT_SIDE_OWNER","base native facet owner");
        const auto& patch=g.native[native.owner_slot].patches().at(*native.native_ordinal);
        const auto& volume_map=data.components[native.owner_slot].volume_components();
        for(const auto* qs:{&mq,&pq}){
            w.node();const auto& q=qs->at(native.owner_slot);if(q.outside_box)continue;
            require(q.native_dimension==3&&q.native_ordinal,"SUPPORT_SIDE_VOLUME","actual side volume missing");
            auto v=*q.native_ordinal;require(v==patch.volume||v==patch.opposite_volume,"SUPPORT_SIDE_VOLUME","germ volume is not incident to the base facet");
            require(v<volume_map.size()&&volume_map[v]==q.interior_component,"SUPPORT_SIDE_COMPONENT","germ component disagrees with actual volume map");
        }
    }
    return out;
}
void append_cell(std::vector<std::size_t>& cells,std::optional<std::size_t> id,const PiecewiseSupportData& data,Work& w){
    if(!id||!physical(data.cells[*id]))return;
    for(auto old:cells){w.comparison();if(old==*id)return;}
    w.record();cells.push_back(*id);
}
bool pair_matches(const ComponentAddress& a,const ComponentAddress& b,const ComponentAddress& c,const ComponentAddress& d){
    return (same_component(a,c)&&same_component(b,d))||(same_component(a,d)&&same_component(b,c));
}
template<class Record>void contact_facts(Record& record,const PiecewiseSupportData& data,Work& w){
    for(std::size_t i=0;i<record.actual_closure_components.size();++i)for(std::size_t j=i+1;j<record.actual_closure_components.size();++j){
        w.node();auto a=record.actual_closure_components[i],b=record.actual_closure_components[j];bool represented=false;
        for(auto ci:record.incident_surface_cells){
            w.node();const auto& c=data.cells[ci];if(c.kind!=SurfaceCellKind::InternalInterface)continue;
            const auto& sides=c.two_sided->sides;w.comparison();represented|=pair_matches(a,b,*sides[0].component,*sides[1].component);
        }
        if(!represented){w.record();record.independent_contact_pairs.push_back({a,b});}
    }
    record.independent_contact=!record.independent_contact_pairs.empty();
}
} // namespace
TwoSidedCertificate side_certificate(const PiecewiseSupportData& data,std::size_t ci,const P3& p,const PatchMembership& base,Work& w){
    return side_certificate_impl(data,ci,p,base,w);
}
PatchMembership native_membership(const Geometry& g,const P3& p,Work& w){
    PatchMembership out;auto coordinates=w.codec(p);w.record(g.native.size());
    for(std::size_t oi=0;oi<g.native.size();++oi){
        w.node();const auto& owner=g.native[oi];BoundedNefExecution execution{w.work,{}, {}};w.location();
        auto q=bounded_nef_structure_locate(owner,coordinates,execution);
        if(q.member==BoundedTruth::Unresolved)dependency_stop(q.diagnostics);
        NativeCellFact fact;fact.owner_slot=oi;fact.dimension=q.dimension;fact.native_ordinal=q.ordinal;
        fact.own_mark=q.member==BoundedTruth::True;fact.outside_box=q.outside_box;
        w.record(q.incident_volumes.size());fact.incident_volumes=std::move(q.incident_volumes);out.native.push_back(std::move(fact));
        if(!q.ordinal||q.outside_box)continue;
        for(std::size_t ui=0;ui<g.uses.size();++ui){
            w.node();const auto& use=g.uses[ui];if(use.owner_slot!=oi)continue;const auto& patch=owner.patches()[use.patch];bool interior=false,closed=false;
            if(q.dimension==2){interior=*q.ordinal==use.patch||*q.ordinal==patch.twin;closed=interior;}
            else if(q.dimension==1){
                for(const auto& cycle:patch.cycles)for(auto edge:cycle.edges){w.comparison();closed|=edge==*q.ordinal||owner.edges()[edge].twin==*q.ordinal;}
            }else if(q.dimension==0){
                for(const auto& cycle:patch.cycles){w.node();closed|=cycle.isolated_vertex==q.ordinal;for(auto edge:cycle.edges){w.comparison();const auto& e=owner.edges()[edge];closed|=e.source==*q.ordinal||e.target==*q.ordinal;}}
            }
            if(interior){w.record();out.relative_interior_uses.push_back(ui);}if(closed){w.record();out.closure_uses.push_back(ui);}
        }
    }
    return out;
}
std::vector<ComponentAddress> closure_components(const std::vector<PiecewiseComponentsRef>& owners,const P3& p,Work& w){
    auto queries=component_queries(owners,p,w);std::vector<ComponentAddress> out;
    for(std::size_t oi=0;oi<queries.size();++oi)for(auto c:queries[oi].closure_components){w.node();w.record();out.push_back({oi,c});}
    return out;
}
void label_geometry(PiecewiseSupportData& data,Work& w){
    w.progress.stage=PiecewiseSupportStage::Labels;auto& g=data.geometry;
    for(std::size_t ci=0;ci<g.charts.size();++ci){
        auto& chart=g.charts[ci];
        for(auto& v:chart.vertices){w.node();v.domain=native_membership(g,v.point3,w);}
        for(std::size_t hi=0;hi<chart.halfedges.size();++hi){
            w.node();auto& e=chart.halfedges[hi];if(hi>e.twin)continue;
            auto p=scale3(add3(chart.vertices[e.source].point3,chart.vertices[e.target].point3,w),Q(1,2),w);
            e.domain=native_membership(g,p,w);copy_membership(chart.halfedges[e.twin].domain,e.domain,w);
        }
        for(std::size_t fi=0;fi<chart.faces.size();++fi){
            w.node();auto& face=chart.faces[fi];if(face.unbounded)continue;
            SurfaceCellRecord cell;cell.face={ci,fi};cell.seed=face_seed(g,ci,fi,w);cell.domain=native_membership(g,cell.seed,w);
            if(!outside_box(g,cell.seed,w)){
                auto certificate=side_certificate(data,ci,cell.seed,cell.domain,w);
                const auto& a=certificate.sides[0];const auto& b=certificate.sides[1];
                if(a.kind==SideKind::Exterior||b.kind==SideKind::Exterior){
                    require(!cell.domain.relative_interior_uses.empty(),"SUPPORT_FINITE_DOMAIN","box face lacks actual finite native support");
                    cell.kind=SurfaceCellKind::BoxBoundary;cell.readiness=InterfaceReadiness::MissingBoxSide;
                }else if(a.component->owner_slot!=b.component->owner_slot){
                    for(const auto& side:certificate.sides){
                        bool actual=false;for(auto ui:cell.domain.relative_interior_uses){w.node();actual|=g.uses[ui].owner_slot==side.component->owner_slot;}
                        require(actual,"SUPPORT_FINITE_DOMAIN","two-sided material interface lacks the actual finite facet domain");
                    }
                    cell.kind=SurfaceCellKind::InternalInterface;cell.readiness=InterfaceReadiness::NoEffectiveDirection;
                }else{
                    require(same_component(*a.component,*b.component),"SUPPORT_SIDE_COMPONENT","same material has different components across an auxiliary 2D cell");
                    cell.kind=SurfaceCellKind::AuxiliaryOnly;
                }
                cell.two_sided=std::move(certificate);
            }
            w.record();face.surface_cell=data.cells.size();data.cells.push_back(std::move(cell));++w.progress.completed_cells;
        }
    }
}
void link_features(PiecewiseSupportData& data,Work& w){
    auto& g=data.geometry;std::map<P3,std::size_t> points;std::map<std::pair<P3,P3>,std::size_t> edges;
    for(std::size_t ci=0;ci<g.charts.size();++ci){
        const auto& chart=g.charts[ci];
        for(std::size_t vi=0;vi<chart.vertices.size();++vi){
            w.node();const auto& v=chart.vertices[vi];w.comparison();auto it=points.find(v.point3);
            if(it==points.end()){w.record(2);it=points.emplace(v.point3,data.vertices.size()).first;SupportVertexRecord p;p.point=v.point3;copy_membership(p.finite_membership,v.domain,w);data.vertices.push_back(std::move(p));}
            auto& p=data.vertices[it->second];w.record();p.chart_vertices.push_back({ci,vi});
            for(auto h:v.outgoing_halfedges){w.node();append_cell(p.incident_surface_cells,chart.faces[chart.halfedges[h].face].surface_cell,data,w);}
            for(auto f:v.isolated_in_faces){w.node();append_cell(p.incident_surface_cells,chart.faces[f].surface_cell,data,w);}
        }
        for(std::size_t hi=0;hi<chart.halfedges.size();++hi){
            w.node();const auto& h=chart.halfedges[hi];if(hi>h.twin)continue;
            auto pair=std::minmax(chart.vertices[h.source].point3,chart.vertices[h.target].point3);w.comparison();auto it=edges.find(pair);
            if(it==edges.end()){w.record(2);it=edges.emplace(pair,data.edges.size()).first;SupportEdgeRecord edge;edge.source=pair.first;edge.target=pair.second;copy_membership(edge.finite_membership,h.domain,w);data.edges.push_back(std::move(edge));}
            auto& edge=data.edges[it->second];w.record();edge.chart_halfedges.push_back({ci,hi});
            append_cell(edge.incident_surface_cells,chart.faces[h.face].surface_cell,data,w);
            append_cell(edge.incident_surface_cells,chart.faces[chart.halfedges[h.twin].face].surface_cell,data,w);
        }
    }
    for(std::size_t ei=0;ei<data.edges.size();++ei){
        w.node();auto& edge=data.edges[ei];auto mid=scale3(add3(edge.source,edge.target,w),Q(1,2),w);
        edge.actual_closure_components=closure_components(data.components,mid,w);contact_facts(edge,data,w);
        if(!outside_box(g,mid,w)){
            std::set<std::size_t> actual;for(const auto& h:edge.chart_halfedges){w.node();w.record();require(actual.insert(h.chart).second,"SUPPORT_LINE_COVERAGE","duplicate global atom in one chart");}
            for(std::size_t ci=0;ci<g.planes.size();++ci){w.node();if(equation(g.planes[ci].canonical,edge.source,w)==0&&equation(g.planes[ci].canonical,edge.target,w)==0)require(actual.count(ci)!=0,"SUPPORT_LINE_COVERAGE","shared line atom lacks a containing chart");}
        }
        for(std::size_t i=0;i<edge.incident_surface_cells.size();++i)for(std::size_t j=i+1;j<edge.incident_surface_cells.size();++j){
            w.node();auto a=edge.incident_surface_cells[i],b=edge.incident_surface_cells[j];const auto& ca=data.cells[a];const auto& cb=data.cells[b];
            if(ca.kind!=SurfaceCellKind::InternalInterface||cb.kind!=SurfaceCellKind::InternalInterface)continue;
            const auto& as=ca.two_sided->sides;const auto& bs=cb.two_sided->sides;
            if(!pair_matches(*as[0].component,*as[1].component,*bs[0].component,*bs[1].component))continue;
            IncidentCellPair relation;relation.first_cell=a;relation.second_cell=b;
            relation.side_permutation=same_component(*as[0].component,*bs[0].component)?std::array<unsigned,2>{0,1}:std::array<unsigned,2>{1,0};
            relation.geometry=ca.face.chart==cb.face.chart?PairGeometry::CoplanarContinuation:PairGeometry::Crease;
            relation.auxiliary_seam=relation.geometry==PairGeometry::CoplanarContinuation;w.record();edge.continuations.push_back(relation);
        }
        for(const auto& p:{edge.source,edge.target}){w.comparison();auto it=points.find(p);require(it!=points.end(),"SUPPORT_POINT_COVERAGE","global edge endpoint absent");w.record();data.vertices[it->second].incident_edges.push_back(ei);}
    }
    for(auto& p:data.vertices){w.node();p.actual_closure_components=closure_components(data.components,p.point,w);contact_facts(p,data,w);}
}
} // namespace algoplasma::geometry::implicit::detail::support_internal

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
