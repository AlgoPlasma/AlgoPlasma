// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_root_support_detail.hpp"
#include <algorithm>
#include <map>
#include <set>
namespace algoplasma::geometry::implicit::detail {
namespace {
using geometry_internal::Q;
template<class T>T require(JointOperation<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result.value){const auto& e=result.diagnostics.at(0);fail(e.code,e.message,e.location);}
    return std::move(*result.value);
}
int local_axis(const FaceChart& chart,int physical){return chart.axes[0]==physical?0:chart.axes[1]==physical?1:-1;}
AlgebraicRootAddress rational_root(const std::string& decimal,geometry_internal::Work& w){
    auto q=geometry_internal::decimal_number(decimal,w);auto value=w.text(q);w.record(4);
    return {{w.text(-Q(q.numerator())),w.text(Q(q.denominator()))},value,value};
}
bool same_point(const OrderedRootContext& c,const OrderedPointOrigin& a,const OrderedPointOrigin& z,AnalysisWork& work,geometry_internal::Work& w){
    const auto& p=c.planes[a.plane];const auto& q=c.planes[z.plane];
    const auto& first=*p.partition.supports().at(a.stratum).point;const auto& second=*q.partition.supports().at(z.stratum).point;
    AlgebraicJointWorkspace kernel(work,p.partition.request());
    for(int axis=0;axis<3;++axis){
        w.comparison();int la=local_axis(p.chart,axis),lz=local_axis(q.chart,axis);int order;
        if(la<0&&lz<0)order=compare_parameters(p.chart.fixed,q.chart.fixed);
        else if(la<0)order=-require(kernel.compare_coordinate_to_root(second,lz,rational_root(p.chart.fixed,w)));
        else if(lz<0)order=require(kernel.compare_coordinate_to_root(first,la,rational_root(q.chart.fixed,w)));
        else order=require(kernel.compare_coordinates(first,la,second,lz));
        if(order)return false;
    }
    return true;
}
int orientation(const FaceChart& chart){
    std::array<int,3> order{chart.axes[0],chart.axes[1],chart.normal_axis};int sign=1;
    for(unsigned a=0;a<3;++a)for(unsigned z=a+1;z<3;++z)if(order[a]>order[z])sign=-sign;
    return sign;
}
std::optional<std::size_t> zero_source(const OrderedPlane& plane,std::size_t stratum){
    std::optional<std::size_t> source;
    for(unsigned s=0;s<2;++s)for(const auto& fact:plane.partition.strata()[stratum].signs)if(fact.trace==plane.partition.planes()[s].spec.key&&fact.sign==Sign::Zero){
        support_internal::require(!source,"ORDERED_BOUNDARY_CROSSING","a root boundary arc cannot belong to two strictly separated source graphs");source=s;
    }
    return source;
}
void cycles(OrderedBuilder& b,std::size_t face,const std::vector<std::size_t>& occurrences){
    auto& c=*b.context;std::set<std::size_t> left;for(auto oi:occurrences){b.w().record();left.insert(oi);}
    while(!left.empty()){
        b.w().record();std::vector<std::size_t> cycle;auto start=*left.begin();auto current=start;
        auto initial=c.occurrences[start].endpoint_features[0];
        for(;;){
            b.w().node();support_internal::require(left.erase(current)==1,"ORDERED_WALK_COVERAGE","one actual directed boundary occurrence is consumed once");b.w().record();cycle.push_back(current);
            auto target=c.occurrences[current].endpoint_features[1];if(target==initial)break;
            std::optional<std::size_t> next;
            for(auto oi:left){b.w().comparison();if(c.occurrences[oi].endpoint_features[0]==target){support_internal::require(!next,"ORDERED_WALK_SECTOR_UNRESOLVED","unambiguous actual directed sector continuation required");next=oi;}}
            support_internal::require(next.has_value(),"ORDERED_WALK_OPEN","complete finite face boundary must close through actual endpoint identities");current=*next;
        }
        c.faces[face].cycles.push_back(std::move(cycle));c.faces[face].inner.push_back(false);
    }
}
}
bool ordered_points_equal(const OrderedRootContext& c,const OrderedPointOrigin& a,const OrderedPointOrigin& z,AnalysisWork& work,geometry_internal::Work& w){return same_point(c,a,z,work,w);}
void ordered_boundaries(OrderedBuilder& b){
    auto& c=*b.context;auto& w=b.w();
    std::map<std::pair<std::size_t,std::size_t>,std::size_t> point_map,arc_map;
    // Match original point coordinates with the existing exact joint kernel.
    // Isolating bounds, native chart IDs and printed JSON are never identities.
    for(std::size_t pi=0;pi<c.planes.size();++pi){const auto& plane=c.planes[pi];
        for(const auto& raw:plane.partition.strata())if(raw.dimension==0){
            w.node();OrderedPointOrigin origin{pi,raw.id};std::optional<std::size_t> equal;
            for(std::size_t fi=0;fi<c.features.size();++fi)if(c.features[fi].dimension==0&&same_point(c,origin,c.features[fi].points[0],b.work,w)){equal=fi;break;}
            if(!equal){b.limit(c.features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");OrderedFeature f;f.key=b.key("point/plane/"+std::to_string(pi)+"/stratum/"+std::to_string(raw.id));f.dimension=0;
                // Interior algebraic critical events are parameter seams. A
                // point on a physical background edge is a real junction.
                f.physical=!plane.partition.supports()[raw.id].request_edges.empty();w.record();c.features.push_back(std::move(f));equal=c.features.size()-1;
            }
            w.record(2);c.features[*equal].points.push_back(origin);point_map.emplace(std::make_pair(pi,raw.id),*equal);
        }
    }
    std::map<std::pair<std::size_t,std::size_t>,std::size_t> root_features;
    std::map<std::array<std::size_t,2>,std::size_t> edge_features;
    for(std::size_t pi=0;pi<c.planes.size();++pi){const auto& plane=c.planes[pi];
        for(const auto& raw:plane.partition.strata())if(raw.dimension==1){
            const auto& support=*plane.partition.supports()[raw.id].arc;
            bool needed=false;
            for(const auto& face:c.faces)if(face.plane==pi)for(const auto& boundary:face.area->boundary())needed|=boundary.dimension()==1&&boundary.entity()==raw.id;
            if(!needed)continue;
            auto a=point_map.at({pi,support.endpoints[0]}),z=point_map.at({pi,support.endpoints[1]});
            std::optional<std::size_t> feature;
            auto source=zero_source(plane,raw.id);
            if(source){auto found=root_features.find({pi,*source});if(found!=root_features.end())feature=found->second;}
            else{auto ends=std::minmax(a,z);auto found=edge_features.find({ends.first,ends.second});if(found!=edge_features.end())feature=found->second;}
            if(!feature){b.limit(c.features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");OrderedFeature f;f.dimension=1;f.key=b.key(source?"root-curve/plane/"+std::to_string(pi)+"/source/"+std::to_string(*source):"background-edge/points/"+std::to_string(std::min(a,z))+"/"+std::to_string(std::max(a,z)));w.record();c.features.push_back(std::move(f));feature=c.features.size()-1;
                if(source){w.record();root_features.emplace(std::make_pair(pi,*source),*feature);}else{auto ends=std::minmax(a,z);w.record();edge_features.emplace(std::array<std::size_t,2>{ends.first,ends.second},*feature);}
            }
            auto& complete=c.features[*feature];
            int parameter=-1;
            AlgebraicJointWorkspace kernel(b.work,plane.partition.request());
            const auto& first=*plane.partition.supports()[support.endpoints[0]].point;
            const auto& second=*plane.partition.supports()[support.endpoints[1]].point;
            int direction=0;
            for(unsigned local=0;local<2;++local){int physical=plane.chart.axes[local];if(source&&physical==c.axis)continue;auto order=require(kernel.compare_coordinates(first,local,second,local));if(order){parameter=physical;direction=order<0?1:-1;break;}}
            support_internal::require(parameter>=0&&direction,"ORDERED_CURVE_PARAMETER","actual strict complete-curve parameter is required");
            support_internal::require(complete.parameter_axis<0||complete.parameter_axis==parameter,"ORDERED_CURVE_PARAMETER","all native charts must retain the same complete-curve parameter orientation");complete.parameter_axis=parameter;
            w.record(2);complete.arcs.push_back({pi,raw.id,{a,z},direction});arc_map.emplace(std::make_pair(pi,raw.id),*feature);
        }
    }
    for(auto& feature:c.features)if(feature.dimension==1){
        std::set<std::size_t> ends;
        for(const auto& arc:feature.arcs)for(auto p:arc.endpoints)if(c.features[p].physical){w.record();ends.insert(p);}
        support_internal::require(ends.size()==2,"ORDERED_CURVE_ENDS_UNRESOLVED","complete strictly monotone boundary curve requires its two actual physical end occurrences");
        std::array<std::optional<std::size_t>,2> ordered;
        for(const auto& arc:feature.arcs)for(unsigned side=0;side<2;++side){auto point=arc.endpoints[arc.parameter_direction>0?side:1-side];if(!c.features[point].physical)continue;support_internal::require(!ordered[side]||*ordered[side]==point,"ORDERED_CURVE_END_ORDER","all original charts must agree on actual complete-curve lower/upper ends");ordered[side]=point;}
        support_internal::require(ordered[0]&&ordered[1],"ORDERED_CURVE_END_ORDER","actual canonical lower/upper endpoint occurrences required");
        w.record(2);feature.endpoints={*ordered[0],*ordered[1]};
    }
    const auto grid_faces=std::count_if(c.faces.begin(),c.faces.end(),[](const auto& f){return f.plane.has_value();});
    for(std::size_t fi=0;fi<std::size_t(grid_faces);++fi){auto& face=c.faces[fi];const auto pi=*face.plane;const auto& plane=c.planes[pi];
        std::vector<std::size_t> occurrences;
        struct Sink final:OriginalAreaImportSink {
            OrderedBuilder& b;std::size_t face,plane,ancestor_=0,walk_=0;std::vector<std::size_t>& occurrences;
            Sink(OrderedBuilder& builder,std::size_t f,std::size_t p,std::vector<std::size_t>& out):b(builder),face(f),plane(p),occurrences(out){}
            void ancestor(std::size_t a,std::size_t)override{ancestor_=a;}
            void walk(std::size_t w)override{walk_=w;}
            void use(std::size_t,std::size_t,int,bool)override{}
            void isolated(std::size_t,std::size_t,bool boundary)override{support_internal::require(!boundary,"ORDERED_ISOLATED_UNRESOLVED","first full-strip family has no isolated physical boundary");}
        }sink(b,fi,pi,occurrences);
        // Call the established owner verifier/source importer before walking
        // the same selected ancestors. No original area inventory is replaced.
        import_original_area_occurrences(plane.partition,*face.selection,face.area->component(),*face.area,sink,b.work);
        for(auto ancestor:face.selection->components()[face.area->component()].strata){
            const auto& support=plane.partition.supports()[ancestor];if(!support.face)continue;
            for(std::size_t wi=0;wi<support.face->walks.size();++wi)for(std::size_t ui=0;ui<support.face->walks[wi].size();++ui){
                const auto& use=support.face->walks[wi][ui];auto raw=std::find_if(face.area->boundary().begin(),face.area->boundary().end(),[&](const auto& r){return r.dimension()==1&&r.entity()==use.stratum;});
                if(raw==face.area->boundary().end())continue; // Actual interior backing, not a physical use.
                const auto& arc=*plane.partition.supports()[use.stratum].arc;
                auto a=point_map.at({pi,arc.endpoints[0]}),z=point_map.at({pi,arc.endpoints[1]});int direction=use.direction*orientation(plane.chart);if(direction<0)std::swap(a,z);
                w.record(8);auto oi=c.occurrences.size();const auto feature=arc_map.at({pi,use.stratum});
                const auto& arcs=c.features[feature].arcs;auto original_arc=std::find_if(arcs.begin(),arcs.end(),[&](const auto& a){return a.plane==pi&&a.stratum==use.stratum;});
                support_internal::require(original_arc!=arcs.end(),"ORDERED_NATIVE_ARC","use must resolve its actual complete feature chart");
                c.occurrences.push_back({fi,feature,pi,fi,ancestor,wi,ui,direction,direction*original_arc->parameter_direction,{*raw},{use.stratum},{a,z}});occurrences.push_back(oi);
            }
        }
        cycles(b,fi,occurrences);
    }
    // Each EB boundary reuses the actual same joint-side arc as its adjacent
    // negative-source material strip. The closed-fragment orientation reverses
    // the grid-side outward traversal; it does not use a normal dot product.
    for(std::size_t fi=grid_faces;fi<c.faces.size();++fi){auto& face=c.faces[fi];auto source=*face.source;auto negative=*face.layers[0];std::vector<std::size_t> occurrences;
        const auto before=c.occurrences.size();
        for(std::size_t oi=0;oi<before;++oi){const auto original=c.occurrences[oi];const auto& grid=c.faces[original.face];if(!grid.plane||((!grid.layers[0]||*grid.layers[0]!=negative)&&(!grid.layers[1]||*grid.layers[1]!=negative)))continue;
            const auto& plane=c.planes[original.plane];if(zero_source(plane,original.strata[0])!=source)continue;
            auto copy=original;copy.face=fi;const auto grid_sigma=grid.layers[0]?1:-1;const auto flip=-grid_sigma;copy.direction*=flip;copy.parameter_direction*=flip;if(flip<0)std::swap(copy.endpoint_features[0],copy.endpoint_features[1]);
            w.record(8);occurrences.push_back(c.occurrences.size());c.occurrences.push_back(std::move(copy));
        }
        support_internal::require(!occurrences.empty(),"ORDERED_ROOT_BOUNDARY","whole root graph requires actual side-plane boundary occurrences");cycles(b,fi,occurrences);
    }
    for(std::size_t fi=0;fi<c.faces.size();++fi){
        for(const auto& cy:c.faces[fi].cycles)for(std::size_t i=0;i<cy.size();++i){
            const auto& edge=c.occurrences[cy[i]];auto point=edge.endpoint_features[0];if(!c.features[point].physical)continue;
            const auto& previous=c.occurrences[cy[(i+cy.size()-1)%cy.size()]];
            support_internal::require(previous.endpoint_features[1]==point,"ORDERED_POINT_SECTOR","actual incoming/outgoing boundary occurrences must meet at this exact point");
            const auto& raw_arc=*c.planes[edge.plane].partition.supports()[edge.strata[0]].arc;
            auto raw_point=raw_arc.endpoints[edge.direction>0?0:1];
            const auto& area=*c.faces[edge.donor_face].area;
            auto raw=std::find_if(area.boundary().begin(),area.boundary().end(),[&](const auto& r){return r.dimension()==0&&r.entity()==raw_point;});
            support_internal::require(raw!=area.boundary().end(),"ORDERED_POINT_ORIGIN","actual selected area point provenance is required");
            w.record(8);auto occurrence=c.occurrences.size();c.occurrences.push_back({fi,point,edge.plane,edge.donor_face,edge.ancestor,edge.walk,edge.ordinal,0,0,{*raw},{raw_point},{point,point}});
            c.faces[fi].point_uses.push_back({occurrence,cy[(i+cy.size()-1)%cy.size()],cy[i]});
        }
    }
    // Every original finite-area boundary arc is represented exactly once in
    // its own physical face's cycles. Root copies retain that same owner.
    for(std::size_t fi=0;fi<std::size_t(grid_faces);++fi)for(const auto& raw:c.faces[fi].area->boundary())if(raw.dimension()==1){std::size_t count=0;for(const auto& cy:c.faces[fi].cycles)for(auto oi:cy)for(auto id:c.occurrences[oi].strata){w.node();count+=id==raw.entity();}support_internal::require(count==1,"ORDERED_ORIGINAL_COVERAGE","each actual original area arc must have one complete directed coverage");}
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
