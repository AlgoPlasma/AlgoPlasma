// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_clip_detail.hpp"
#include <algorithm>
#include <numeric>
#include <set>
namespace algoplasma::geometry::implicit::detail {
    namespace {
        using geometry_internal::Q;
        struct Arc {
            OrderedArcOrigin origin;
            std::vector<OrderedArcOrigin> backing;
            std::vector<std::size_t> faces;
        };
        int orientation(const FaceChart& chart){
            std::array<int,3> order{
                chart.axes[0],chart.axes[1],chart.normal_axis
            };
            int sign=1;
            for(unsigned a=0;a<3;++a)for(unsigned z=a+1;z<3;++z)if(order[a]>order[z])sign=-sign;
            return sign;
        }
        int local_axis(const FaceChart& chart,int physical){
            return chart.axes[0]==physical?0:chart.axes[1]==physical?1:-1;
        }
        AlgebraicRootAddress rational(const std::string& text,geometry_internal::Work& w){
            auto q=geometry_internal::decimal_number(text,w);
            w.record(4);
            auto token=w.text(q);
            return {
                {
                    w.text(-Q(q.numerator())),w.text(Q(q.denominator()))
                },token,token
            };
        }
        int compare_points(const OrderedClipContext& c,const OrderedPointOrigin& a,const OrderedPointOrigin& z,AnalysisWork& work,geometry_internal::Work& w){
            const auto& p=c.planes[a.plane];
            const auto& q=c.planes[z.plane];
            const auto& first=*p.partition.supports()[a.stratum].point;
            const auto& second=*q.partition.supports()[z.stratum].point;
            AlgebraicJointWorkspace kernel(work,p.partition.request());
            for(int axis=0;axis<3;++axis){
                w.comparison();
                auto la=local_axis(p.chart,axis),lz=local_axis(q.chart,axis);
                int order;
                if(la<0&&lz<0)order=compare_parameters(p.chart.fixed,q.chart.fixed);
                else if(la<0)order=-clip_accept(kernel.compare_coordinate_to_root(second,lz,rational(p.chart.fixed,w)));
                else if(lz<0)order=clip_accept(kernel.compare_coordinate_to_root(first,la,rational(q.chart.fixed,w)));
                else order=clip_accept(kernel.compare_coordinates(first,la,second,lz));
                if(order)return order;
            }
            return 0;
        }
        JointArcSupport native_arc(const AlgebraicPartition& partition,std::size_t id,geometry_internal::Work& w){
            const auto& a=*partition.supports()[id].arc;
            const auto& first=*partition.supports()[a.endpoints[0]].point;
            const auto& second=*partition.supports()[a.endpoints[1]].point;
            w.record(w.sum(16,w.sum(a.carrier.terms.size(),w.sum(first.carrier.terms.size(),second.carrier.terms.size()))));
            return {
                a.carrier,{
                    first,second
                },a.vertical,a.interior_branch,a.endpoint_branches
            };
        }
        JointArcSupport native_arc(const OrderedPlane& plane,std::size_t id,geometry_internal::Work& w){
            return native_arc(plane.partition,id,w);
        }
        bool overlap(const OrderedPlane& a,std::size_t ai,const OrderedPlane& z,std::size_t zi,AnalysisWork& work,geometry_internal::Work& w){
            AlgebraicJointWorkspace kernel(work,a.partition.request());
            auto result=clip_accept(kernel.intersect(native_arc(a,ai,w),native_arc(z,zi,w)));
            for(const auto& hit:result)if(std::holds_alternative<JointArcSupport>(hit))return true;
            return false;
        }
        std::optional<std::size_t> zero_source(const OrderedClipContext& c,const OrderedPlane& plane,std::size_t id){
            std::optional<std::size_t> source;
            for(std::size_t s=0;s<plane.partition.planes().size();++s)for(const auto& fact:plane.partition.strata()[id].signs)if(fact.trace==plane.partition.planes()[s].spec.key&&fact.sign==Sign::Zero){
                const auto& original=plane.partition.planes()[s].spec.source;
                for(unsigned actual=0;actual<2;++actual)if(c.proof->sources[actual].id==original){
                    support_internal::require(!source||*source==actual,"ORDERED_CLIP_ROOT_CROSSING","strict roots cannot meet on an actual boundary arc");
                    source=actual;
                }
            }
            return source;
        }
        std::array<std::string,2> transverse_witness(const OrderedClipContext& c,const OrderedArcOrigin& origin,AnalysisWork& work,geometry_internal::Work& w){
            const auto& plane=c.planes[origin.plane];
            int physical=-1;
            for(auto axis:c.proof->axes)if(axis!=plane.chart.normal_axis)physical=axis;
            support_internal::require(physical>=0,"ORDERED_CLIP_SIDE_PARAMETER","actual free transverse physical coordinate required");
            auto local=local_axis(plane.chart,physical);
            const auto& raw=*plane.partition.supports()[origin.stratum].arc;
            AlgebraicJointWorkspace kernel(work,plane.partition.request());
            auto a=clip_accept(kernel.coordinate_address(*plane.partition.supports()[raw.endpoints[0]].point,local));
            auto z=clip_accept(kernel.coordinate_address(*plane.partition.supports()[raw.endpoints[1]].point,local));
            std::optional<std::string> parameter;
            std::string width="0.01";
            for(unsigned attempt=0;attempt<64&&!parameter;++attempt){
                auto al=w.derived(a.lower),ah=w.derived(a.upper),zl=w.derived(z.lower),zh=w.derived(z.upper);
                if(ah<zl)parameter=finite_internal::exact_decimal(w.div(w.add(ah,zl),Q(2)),w);
                else if(zh<al)parameter=finite_internal::exact_decimal(w.div(w.add(zh,al),Q(2)),w);
                if(parameter)break;
                auto ap=clip_accept(kernel.locate_point(*plane.partition.supports()[raw.endpoints[0]].point,width));
                auto zp=clip_accept(kernel.locate_point(*plane.partition.supports()[raw.endpoints[1]].point,width));
                support_internal::require(!ap.lower[0].empty()&&!zp.lower[0].empty(),"ORDERED_CLIP_SIDE_PARAMETER","reliable exact endpoint bounds required");
                a.lower=ap.lower[local];
                a.upper=ap.upper[local];
                z.lower=zp.lower[local];
                z.upper=zp.upper[local];
                // Refine only the actual endpoint brackets, within this bounded loop.
                width="1e-"+std::to_string(4+attempt*2);
            }
            support_internal::require(parameter.has_value(),"ORDERED_CLIP_SIDE_PARAMETER","bounded exact transverse witness required");
            std::array<std::string,2> point;
            for(unsigned axis=0;axis<2;++axis)point[axis]=c.proof->axes[axis]==physical?*parameter:plane.chart.fixed;
            return point;
        }
        bool belongs_to_patch(const OrderedClipContext& c,const ClipFace& patch,const OrderedArcOrigin& origin,AnalysisWork& work,geometry_internal::Work& w){
            const auto& plane=c.planes[origin.plane];
            if(plane.chart.normal_axis==c.proof->axis){
                const auto& atlas=*c.cells[*patch.cell].atlas;
                OrderedPlane projected{
                    {
                        c.proof->axis,c.proof->axes,plane.chart.fixed,atlas.request().lower,atlas.request().upper
                    },{
                    },atlas
                };
                for(const auto& boundary:patch.projection->area.boundary())if(boundary.dimension()==1&&overlap(plane,origin.stratum,projected,boundary.entity(),work,w))return true;
                return false;
            }
            auto point=transverse_witness(c,origin,work,w);
            auto query=clip_accept(area_query_with_work(patch.projection->area,point,work));
            support_internal::require(query.state!=AreaPointState::Unresolved,"ORDERED_CLIP_PATCH_BOUNDARY","actual projection boundary association required");
            return query.state==AreaPointState::Boundary;
        }
        std::size_t sector_successor(const OrderedClipContext& c,std::size_t face_id,std::size_t incoming,const std::vector<std::size_t>& candidates,AnalysisWork& work,geometry_internal::Work& w){
            const auto& face=c.faces[face_id];
            const auto& use=c.occurrences[incoming];
            const auto target=use.endpoint_features[1];
            const auto& point_origin=c.features[target].finite.points.front();
            const auto& point_plane=c.planes[point_origin.plane];
            const auto& point=*point_plane.partition.supports()[point_origin.stratum].point;
            const auto& atlas=face.projection?*c.cells[*face.cell].atlas:c.planes[*face.finite.plane].partition;
            const auto& selection=face.projection?face.projection->selection:*face.finite.selection;
            const auto& area=face.projection?face.projection->area:*face.finite.area;
            const auto axes=atlas.request().axes;
            const auto& selected=selection.components().at(area.component()).strata;
            AlgebraicJointWorkspace kernel(work,atlas.request());
            // Compare only projection coordinates to associate a local event;
            // this is not a new cross-height physical point identity.
            const AlgebraicEvent* event=nullptr;
            for(const auto& candidate:atlas.events()){
                const auto& raw=*atlas.supports()[candidate.point].point;
                bool equal=true;
                for(unsigned a=0;a<2&&equal;++a){
                    auto local=local_axis(point_plane.chart,axes[a]);
                    int order=local<0?clip_accept(kernel.compare_coordinate_to_root(raw,a,rational(point_plane.chart.fixed,w))):clip_accept(kernel.compare_coordinates(point,local,raw,a));
                    equal=order==0;
                }
                if(equal){event=&candidate;break;}
            }
            support_internal::require(event&&!event->branches.empty()&&event->sectors.size()==event->branches.size(),"ORDERED_CLIP_WALK_EVENT","actual selected endpoint sectors required for boundary continuation");
            auto matches=[&](const OrderedOccurrence& occurrence,const AlgebraicBranch& branch,bool at_start){
                const auto& plane=c.planes[occurrence.plane];
                const auto& raw=*plane.partition.supports()[occurrence.strata.front()].arc;
                const int away=at_start?occurrence.direction:-occurrence.direction;
                if(!face.projection)return occurrence.strata.front()==branch.arc&&away==branch.direction;
                const auto& candidate=*atlas.supports()[branch.arc].arc;
                if(plane.chart.normal_axis==c.proof->axis){
                    if(away!=branch.direction)return false;
                    support_internal::require(plane.chart.axes==axes,"ORDERED_CLIP_WALK_PROJECTION","horizontal donor and projection must use the same physical axes");
                    auto intersections=clip_accept(kernel.intersect(native_arc(plane,occurrence.strata.front(),w),native_arc(atlas,branch.arc,w)));
                    return std::any_of(intersections.begin(),intersections.end(),[](const auto& hit){return std::holds_alternative<JointArcSupport>(hit);});
                }
                // A transverse root boundary projects to its real rectangle
                // edge. Distinguish its outgoing germ by exact free-coordinate
                // order, rather than its tangent or the point's identity.
                if(atlas.supports()[branch.arc].request_edges.empty())return false;
                int free=-1;
                for(auto axis:axes)if(axis!=plane.chart.normal_axis)free=axis;
                support_internal::require(free>=0,"ORDERED_CLIP_WALK_PROJECTION","actual transverse free coordinate required");
                const int local=local_axis(plane.chart,free);
                const auto endpoint=at_start?(occurrence.direction>0?0u:1u):(occurrence.direction>0?1u:0u);
                auto order=clip_accept(kernel.compare_coordinates(*plane.partition.supports()[raw.endpoints[1-endpoint]].point,local,*plane.partition.supports()[raw.endpoints[endpoint]].point,local));
                if(order==0)return false;
                if(axes[candidate.vertical?1:0]!=free||branch.direction!=(order>0?1:-1))return false;
                auto fixed_axis=axes[0]==plane.chart.normal_axis?0u:1u;
                for(auto end:candidate.endpoints)if(clip_accept(kernel.compare_coordinate_to_root(*atlas.supports()[end].point,fixed_axis,rational(plane.chart.fixed,w)))!=0)return false;
                return true;
            };
            std::optional<std::size_t> enter;
            for(std::size_t i=0;i<event->branches.size();++i)if(matches(use,event->branches[i],false)){
                support_internal::require(!enter,"ORDERED_CLIP_WALK_GERM","incoming occurrence must have exactly one native germ");
                enter=i;
            }
            support_internal::require(enter.has_value(),"ORDERED_CLIP_WALK_GERM","actual incoming native germ required");
            auto selected_sector=[&](std::size_t i){
                w.comparison();
                const auto stratum=event->sectors[i].face;
                return stratum&&std::find(selected.begin(),selected.end(),*stratum)!=selected.end();
            };
            std::array<int,3> order{axes[0],axes[1],c.proof->axis};
            int parity=1;
            for(unsigned a=0;a<3;++a)for(unsigned z=a+1;z<3;++z)if(order[a]>order[z])parity=-parity;
            const bool left=face.projection?parity*c.proof->sources[*face.finite.source].increasing>0:orientation(c.planes[*face.finite.plane].chart)>0;
            const auto count=event->branches.size();
            auto branch=*enter;
            bool found=false;
            for(std::size_t step=0;step<count;++step){
                w.node();
                const auto sector=left?(branch+count-1)%count:branch;
                support_internal::require(selected_sector(sector),"ORDERED_CLIP_WALK_SECTOR","incoming boundary must border its actual selected sector");
                branch=left?(branch+count-1)%count:(branch+1)%count;
                const auto next=left?(branch+count-1)%count:branch;
                if(!selected_sector(next)){found=true;break;}
            }
            support_internal::require(found,"ORDERED_CLIP_WALK_SECTOR","selected local germ must have a genuine outgoing boundary");
            std::optional<std::size_t> result;
            for(auto oi:candidates)if(matches(c.occurrences[oi],event->branches[branch],true)){
                support_internal::require(!result,"ORDERED_CLIP_WALK_SECTOR","one actual outgoing occurrence per selected local sector required");
                result=oi;
            }
            support_internal::require(result.has_value(),"ORDERED_CLIP_WALK_SECTOR","outgoing occurrence must retain the selected native sector");
            return *result;
        }
        void walk_cycles(OrderedClipContext& c,std::size_t face,const std::vector<std::size_t>& occurrences,AnalysisWork& work,geometry_internal::Work& w){
            std::set<std::size_t> left;
            w.record(occurrences.size());
            left.insert(occurrences.begin(),occurrences.end());
            while(!left.empty()){
                std::vector<std::size_t> cycle;
                auto start=*left.begin(),current=start;
                for(;;){
                    w.node();
                    support_internal::require(left.erase(current)==1,"ORDERED_CLIP_WALK_COVERAGE","one actual directed occurrence consumed once");
                    w.record();
                    cycle.push_back(current);
                    auto target=c.occurrences[current].endpoint_features[1];
                    std::vector<std::size_t> next;
                    for(auto oi:left){
                        w.comparison();
                        if(c.occurrences[oi].endpoint_features[0]==target){w.record();next.push_back(oi);}
                    }
                    if(c.occurrences[start].endpoint_features[0]==target){w.record();next.push_back(start);}
                    support_internal::require(!next.empty(),"ORDERED_CLIP_WALK_OPEN","finite boundary must close through exact endpoint occurrences");
                    auto following=next.size()==1?next.front():sector_successor(c,face,current,next,work,w);
                    if(following==start)break;
                    current=following;
                }
                w.record(2);
                c.faces[face].finite.cycles.push_back(std::move(cycle));
                c.faces[face].finite.inner.push_back(false);
            }
        }
    }
    void clipped_skeleton(ClipBuilder& b){
        auto& c=*b.context;
        auto& w=b.w();
        std::map<std::pair<std::size_t,std::size_t>,std::size_t> points;
        std::vector<Arc> arcs;
        std::map<std::pair<std::size_t,std::size_t>,std::size_t> raw_arcs;
        auto point=[&](std::size_t pi,std::size_t si){
            auto key=std::make_pair(pi,si);
            auto found=points.find(key);
            if(found!=points.end())return found->second;
            OrderedPointOrigin origin{
                pi,si
            };
            std::optional<std::size_t> equal;
            for(std::size_t i=0;i<c.features.size();++i)if(c.features[i].finite.dimension==0&&compare_points(c,origin,c.features[i].finite.points[0],b.work,w)==0){
                equal=i;
                break;
            }
            if(!equal){
                b.limit(c.features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
                ClipFeature f;
                f.finite.dimension=0;
                f.finite.physical=false;
                f.finite.key=b.key("point/"+std::to_string(pi)+"/"+std::to_string(si));
                w.record();
                equal=c.features.size();
                c.features.push_back(std::move(f));
            }
            auto& f=c.features[*equal].finite;
            f.physical|=!c.planes[pi].partition.supports()[si].request_edges.empty();
            w.record(2);
            f.points.push_back(origin);
            points.emplace(key,*equal);
            return *equal;
        };
        for(std::size_t fi=0;fi<c.faces.size();++fi){
            auto& face=c.faces[fi];
            if(!face.finite.plane)continue;
            auto pi=*face.finite.plane;
            const auto& plane=c.planes[pi];
            std::vector<std::size_t> uses;
            for(const auto& boundary:face.finite.area->boundary())if(boundary.dimension()==1){
                const auto& raw=*plane.partition.supports()[boundary.entity()].arc;
                point(pi,raw.endpoints[0]);
                point(pi,raw.endpoints[1]);
            }
            for(auto ancestor:face.finite.selection->components()[face.finite.area->component()].strata){
                const auto& support=plane.partition.supports()[ancestor];
                if(!support.face)continue;
                for(std::size_t wi=0;wi<support.face->walks.size();++wi)for(std::size_t ui=0;ui<support.face->walks[wi].size();++ui){
                    const auto& use=support.face->walks[wi][ui];
                    auto raw=std::find_if(face.finite.area->boundary().begin(),face.finite.area->boundary().end(),[&](const auto& r){
                        return r.dimension()==1&&r.entity()==use.stratum;
                    });
                    if(raw==face.finite.area->boundary().end())continue;
                    const auto& support_arc=*plane.partition.supports()[use.stratum].arc;
                    auto a=points.at({
                        pi,support_arc.endpoints[0]
                    }),z=points.at({
                        pi,support_arc.endpoints[1]
                    });
                    auto key=std::make_pair(pi,use.stratum);
                    auto found=raw_arcs.find(key);
                    std::size_t ai=0;
                    if(found!=raw_arcs.end())ai=found->second;
                    else{
                        std::optional<std::size_t> equal;
                        for(std::size_t old=0;old<arcs.size();++old){
                            const auto& previous=arcs[old].origin;
                            if(std::minmax(a,z)!=std::minmax(previous.endpoints[0],previous.endpoints[1]))continue;
                            const auto& other=c.planes[previous.plane];
                            bool same=plane.chart.normal_axis==other.chart.normal_axis&&compare_parameters(plane.chart.fixed,other.chart.fixed)==0;
                            if(same)same=overlap(plane,use.stratum,other,previous.stratum,b.work,w);
                            else same=!plane.partition.supports()[use.stratum].request_edges.empty()&&!other.partition.supports()[previous.stratum].request_edges.empty();
                            if(same){
                                equal=old;
                                break;
                            }
                        }
                        OrderedArcOrigin origin{
                            pi,use.stratum,{
                                a,z
                            },1
                        };
                        if(!equal){
                            w.record(16);
                            equal=arcs.size();
                            arcs.push_back({
                                origin,{
                                },{
                                }
                            });
                        }
                        ai=*equal;
                        w.record(2);
                        arcs[ai].backing.push_back(origin);
                        raw_arcs.emplace(key,ai);
                    }
                    int direction=use.direction*orientation(plane.chart);
                    if(direction<0)std::swap(a,z);
                    w.record(16);
                    auto oi=c.occurrences.size();
                    c.occurrences.push_back({
                        fi,ai,pi,fi,ancestor,wi,ui,direction,1,{
                            *raw
                        },{
                            use.stratum
                        },{
                            a,z
                        }
                    });
                    uses.push_back(oi);
                    face.finite.original_occurrences.push_back(oi);
                }
            }
            walk_cycles(c,fi,uses,b.work,w);
        }
        // Lift only actual physical-side uses belonging to this finite root patch.
        const auto original_count=c.occurrences.size();
        for(std::size_t fi=0;fi<c.faces.size();++fi){
            auto& patch=c.faces[fi];
            if(!patch.projection)continue;
            std::vector<std::size_t> uses;
            // Either original source side can be the only real physical donor.
            // Prefer negative-side evidence when both exist, while lifting each
            // geometric native arc only once into this root patch boundary.
            w.record(arcs.size());
            std::vector<bool> lifted(arcs.size(),false);
            for(unsigned root_side=0;root_side<2;++root_side){
                if(!patch.components[root_side])continue;
                for(std::size_t oi=0;oi<original_count;++oi){
                    const auto original=c.occurrences[oi];
                    const auto& donor=c.faces[original.face];
                    if(!donor.finite.plane||donor.role==FaceRole::MaterialInterface||lifted[original.feature])continue;
                    std::optional<unsigned> side;
                    for(unsigned s=0;s<2;++s)if(donor.components[s]==patch.components[root_side])side=s;
                    if(!side)continue;
                    auto source=zero_source(c,c.planes[original.plane],original.strata[0]);
                    if(source!=patch.finite.source)continue;
                    auto origin=arcs[original.feature].origin;
                    origin.plane=original.plane;
                    origin.stratum=original.strata[0];
                    if(!belongs_to_patch(c,patch,origin,b.work,w))continue;
                    auto copy=original;
                    copy.face=fi;
                    // Cancellation around the common fragment gives
                    // d_root = -sigma_grid*sigma_root*d_grid.
                    int flip=(*side==0?-1:1)*(root_side==0?1:-1);
                    copy.direction*=flip;
                    if(flip<0)std::swap(copy.endpoint_features[0],copy.endpoint_features[1]);
                    w.record(16);
                    auto ni=c.occurrences.size();
                    c.occurrences.push_back(std::move(copy));
                    uses.push_back(ni);
                    patch.finite.original_occurrences.push_back(ni);
                    lifted[original.feature]=true;
                }
            }
            support_internal::require(!uses.empty(),"ORDERED_CLIP_ROOT_BOUNDARY","finite root patch requires its actual complete physical-side boundary");
            walk_cycles(c,fi,uses,b.work,w);
        }
        // At an interior cycle's lexicographic minimum, the two right germs
        // distinguish clockwise hole traversal from the outer boundary. Use the
        // same higher-v/right-germ ordering as maximal-boundary canonicalization.
        // Native endpoints are used here without promoting them to formal points.
        for(auto& face:c.faces)for(std::size_t cy=0;cy<face.finite.cycles.size();++cy){
            const auto& cycle=face.finite.cycles[cy];
            if(cycle.empty())continue;
            auto plane_id=c.occurrences[cycle[0]].plane;
            bool same_plane=true;
            for(auto oi:cycle)same_plane&=c.occurrences[oi].plane==plane_id;
            if(!same_plane)continue;
            std::size_t minimum=c.occurrences[cycle[0]].endpoint_features[0],at=0;
            for(std::size_t i=0;i<cycle.size();++i){
                auto candidate=c.occurrences[cycle[i]].endpoint_features[0];
                if(compare_points(c,c.features[candidate].finite.points[0],c.features[minimum].finite.points[0],b.work,w)<0){
                    minimum=candidate;
                    at=i;
                }
            }
            const auto& outgoing=c.occurrences[cycle[at]];
            const auto& incoming=c.occurrences[cycle[(at+cycle.size()-1)%cycle.size()]];
            const auto& plane=c.planes[plane_id];
            const auto& a=*plane.partition.supports()[outgoing.strata[0]].arc;
            const auto& z=*plane.partition.supports()[incoming.strata[0]].arc;
            if(a.vertical||z.vertical)continue;
            // Rectangle corners are outer stops.
            auto common=std::find_if(c.features[minimum].finite.points.begin(),c.features[minimum].finite.points.end(),[&](const auto& point){
                return point.plane==plane_id;
            });
            support_internal::require(common!=c.features[minimum].finite.points.end(),"ORDERED_CLIP_CYCLE_OWNER","actual cycle endpoint owner required");
            auto lower_point=[&](const AlgebraicArcSupport& arc){
                return compare_points(c,{
                    plane_id,arc.endpoints[0]
                },{
                    plane_id,common->stratum
                },b.work,w)==0;
            };
            if(!lower_point(a)||!lower_point(z))continue;
            AlgebraicJointWorkspace kernel(b.work,plane.partition.request());
            auto order=clip_accept(kernel.compare_same_side_germs(native_arc(plane,outgoing.strata[0],w),JointArcEnd::Lower,native_arc(plane,incoming.strata[0],w),JointArcEnd::Lower,*plane.partition.supports()[common->stratum].point,JointGermSide::Right));
            support_internal::require(order!=0,"ORDERED_CLIP_CYCLE_GERMS","distinct actual boundary germs required for hole orientation");
            auto normal=face.finite.source?c.proof->sources[*face.finite.source].increasing:1;
            face.finite.inner[cy]=order*orientation(plane.chart)*normal>0;
        }
        for(std::size_t oi=0;oi<c.occurrences.size();++oi){
            auto& arc=arcs[c.occurrences[oi].feature];
            auto face=c.occurrences[oi].face;
            if(std::find(arc.faces.begin(),arc.faces.end(),face)==arc.faces.end()){
                w.record();
                arc.faces.push_back(face);
            }
        }
        w.record(w.product(c.features.size(),4));
        std::vector<std::vector<std::size_t>> incident(c.features.size());
        for(std::size_t ai=0;ai<arcs.size();++ai)for(auto endpoint:arcs[ai].origin.endpoints){
            w.record();
            incident[endpoint].push_back(ai);
        }
        for(auto& arc:arcs)std::sort(arc.faces.begin(),arc.faces.end());
        for(std::size_t pi=0;pi<incident.size();++pi){
            auto& feature=c.features[pi].finite;
            if(incident[pi].size()!=2){
                feature.physical=true;
                continue;
            }
            if(feature.physical)continue;
            const auto& a=arcs[incident[pi][0]],&z=arcs[incident[pi][1]];
            if(a.faces!=z.faces||a.origin.plane!=z.origin.plane){
                feature.physical=true;
                continue;
            }
            const auto& plane=c.planes[a.origin.plane];
            AlgebraicJointWorkspace kernel(b.work,plane.partition.request());
            auto raw=std::find_if(feature.points.begin(),feature.points.end(),[&](const auto& p){
                return p.plane==a.origin.plane;
            });
            support_internal::require(raw!=feature.points.end(),"ORDERED_CLIP_NATIVE_POINT","actual common chart endpoint owner required");
            auto proof=clip_accept(kernel.certify_common_regular_carrier(native_arc(plane,a.origin.stratum,w),a.origin.endpoints[0]==pi?JointArcEnd::Lower:JointArcEnd::Upper,native_arc(plane,z.origin.stratum,w),z.origin.endpoints[0]==pi?JointArcEnd::Lower:JointArcEnd::Upper,*plane.partition.supports()[raw->stratum].point));
            if(proof.state!=JointRegularityState::ProvenRegular)feature.physical=true;
        }
        w.record(w.product(arcs.size(),3));
        std::vector<bool> consumed(arcs.size(),false);
        std::vector<std::size_t> complete(arcs.size());
        std::vector<int> traversal(arcs.size());
        for(std::size_t seed=0;seed<arcs.size();++seed){
            if(consumed[seed])continue;
            std::set<std::size_t> group;
            std::vector<std::size_t> queue{
                seed
            };
            while(!queue.empty()){
                auto ai=queue.back();
                queue.pop_back();
                if(!group.insert(ai).second)continue;
                w.record();
                for(auto endpoint:arcs[ai].origin.endpoints)if(!c.features[endpoint].finite.physical)for(auto neighbor:incident[endpoint])queue.push_back(neighbor);
            }
            std::vector<std::size_t> ends;
            for(auto ai:group)for(auto endpoint:arcs[ai].origin.endpoints)if(c.features[endpoint].finite.physical){
                w.record();
                ends.push_back(endpoint);
            }
            support_internal::require(ends.empty()||ends.size()==2,"ORDERED_CLIP_CURVE_ENDS","complete connected feature must have zero or two formal endpoint occurrences");
            bool closed=ends.empty();
            std::size_t start=closed?arcs[*group.begin()].origin.endpoints[0]:ends[0];
            auto less=[&](std::size_t a,std::size_t z){
                return compare_points(c,c.features[a].finite.points[0],c.features[z].finite.points[0],b.work,w)<0;
            };
            if(closed){
                for(auto ai:group)for(auto endpoint:arcs[ai].origin.endpoints)if(less(endpoint,start))start=endpoint;
            }
            else if(less(ends[1],start))start=ends[1];
            std::vector<std::size_t> first;
            for(auto ai:incident[start])if(group.count(ai))first.push_back(ai);
            support_internal::require(!first.empty(),"ORDERED_CLIP_CURVE_ANCHOR","actual canonical start occurrence required");
            std::size_t next=first[0];
            if(closed||ends[0]==ends[1]){
                support_internal::require(first.size()==2,"ORDERED_CLIP_CLOSED_ANCHOR","two actual germs at the closed anchor required");
                const auto& a=arcs[first[0]].origin;
                const auto& z=arcs[first[1]].origin;
                support_internal::require(a.plane==z.plane,"ORDERED_CLIP_CLOSED_ANCHOR","same-point canonical germs must have an actual common native plane");
                if(closed)support_internal::require(a.endpoints[0]==start&&z.endpoints[0]==start,"ORDERED_CLIP_CLOSED_ANCHOR","closed canonical minimum must provide two increasing-parameter right germs");
                const auto& plane=c.planes[a.plane];
                AlgebraicJointWorkspace kernel(b.work,plane.partition.request());
                auto point_origin=std::find_if(c.features[start].finite.points.begin(),c.features[start].finite.points.end(),[&](const auto& p){
                    return p.plane==a.plane;
                });
                const auto ae=a.endpoints[0]==start?JointArcEnd::Lower:JointArcEnd::Upper;
                const auto ze=z.endpoints[0]==start?JointArcEnd::Lower:JointArcEnd::Upper;
                // Match maximal-boundary canonicalization: Right before Left,
                // then the higher exact same-side germ for equal end sides.
                int order=ae!=ze?(ae==JointArcEnd::Lower?1:-1):clip_accept(kernel.compare_same_side_germs(native_arc(plane,a.stratum,w),ae,native_arc(plane,z.stratum,w),ze,*plane.partition.supports()[point_origin->stratum].point,ae==JointArcEnd::Lower?JointGermSide::Right:JointGermSide::Left));
                support_internal::require(order!=0,"ORDERED_CLIP_CLOSED_GERMS","strict actual anchor germ order required");
                next=order>0?first[0]:first[1];
            }
            ClipFeature feature;
            feature.closed=closed;
            feature.finite.dimension=1;
            feature.finite.key=b.key("curve/"+std::to_string(c.features.size()));
            if(!closed)feature.finite.endpoints={
                start,ends[0]==start?ends[1]:ends[0]
            };
            auto current=start;
            auto id=c.features.size();
            for(;;){
                support_internal::require(!consumed[next],"ORDERED_CLIP_CURVE_COVERAGE","one canonical chart coverage per native geometric arc required");
                consumed[next]=true;
                complete[next]=id;
                int direction=arcs[next].origin.endpoints[0]==current?1:-1;
                traversal[next]=direction;
                auto chart=arcs[next].origin;
                chart.parameter_direction=direction;
                w.record(16);
                feature.ordered_charts.push_back(chart);
                feature.chart_directions.push_back(direction);
                for(auto origin:arcs[next].backing){
                    origin.parameter_direction=direction*(origin.endpoints==arcs[next].origin.endpoints?1:-1);
                    feature.finite.arcs.push_back(origin);
                }
                auto target=arcs[next].origin.endpoints[direction>0?1:0];
                if((closed&&target==start)||(!closed&&c.features[target].finite.physical))break;
                current=target;
                std::optional<std::size_t> following;
                for(auto ai:incident[current])if(group.count(ai)&&!consumed[ai])following=ai;
                support_internal::require(following.has_value(),"ORDERED_CLIP_CURVE_CHAIN","complete actual native chart continuation required");
                next=*following;
            }
            for(auto ai:group)support_internal::require(consumed[ai],"ORDERED_CLIP_CURVE_COVERAGE","every actual chart must occur exactly once in the canonical chain");
            b.limit(c.features.size(),b.request.limits.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
            w.record();
            c.features.push_back(std::move(feature));
        }
        for(auto& occurrence:c.occurrences){
            auto ai=occurrence.feature;
            const auto& original=arcs[ai].origin;
            int native_direction=occurrence.endpoint_features==original.endpoints?1:-1;
            occurrence.parameter_direction=native_direction*traversal[ai];
            occurrence.feature=complete[ai];
        }
        for(std::size_t fi=0;fi<c.faces.size();++fi){
            auto& face=c.faces[fi].finite;
            for(auto& cycle:face.cycles){
                std::vector<std::size_t> merged;
                // A same-point Open curve still stops at its formal point.
                // Only artificial native seams may disappear when full-curve
                // occurrences are assembled, including the cycle's wrap seam.
                for(auto oi:cycle){
                    const auto& use=c.occurrences[oi];
                    if(!merged.empty()&&c.occurrences[merged.back()].feature==use.feature&&!c.features[use.endpoint_features[0]].finite.physical){
                        auto& previous=c.occurrences[merged.back()];
                        support_internal::require(previous.parameter_direction==use.parameter_direction,"ORDERED_CLIP_USE_DIRECTION","whole-feature traversal must be consistent across native seams");
                        w.record(use.original.size()+use.strata.size());
                        previous.original.insert(previous.original.end(),use.original.begin(),use.original.end());
                        previous.strata.insert(previous.strata.end(),use.strata.begin(),use.strata.end());
                        previous.endpoint_features[1]=use.endpoint_features[1];
                    }
                    else{
                        w.record(16+use.original.size());
                        merged.push_back(c.occurrences.size());
                        c.occurrences.push_back(use);
                    }
                }
                if(merged.size()>1&&c.occurrences[merged.front()].feature==c.occurrences[merged.back()].feature&&!c.features[c.occurrences[merged.front()].endpoint_features[0]].finite.physical){
                    auto& first=c.occurrences[merged.front()];
                    const auto last=c.occurrences[merged.back()];
                    first.endpoint_features[0]=last.endpoint_features[0];
                    w.record(last.original.size()+last.strata.size());
                    first.original.insert(first.original.begin(),last.original.begin(),last.original.end());
                    first.strata.insert(first.strata.begin(),last.strata.begin(),last.strata.end());
                    merged.pop_back();
                }
                cycle=std::move(merged);
            }
            for(const auto& cycle:face.cycles)for(std::size_t i=0;i<cycle.size();++i){
                const auto edge=c.occurrences[cycle[i]];
                auto point=edge.endpoint_features[0];
                if(!c.features[point].finite.physical)continue;
                const auto previous=c.occurrences[cycle[(i+cycle.size()-1)%cycle.size()]];
                support_internal::require(previous.endpoint_features[1]==point,"ORDERED_CLIP_POINT_SECTOR","actual incoming and outgoing occurrences must meet");
                OrderedOccurrence occurrence=edge;
                occurrence.feature=point;
                occurrence.direction=0;
                occurrence.parameter_direction=0;
                occurrence.endpoint_features={
                    point,point
                };
                occurrence.original.clear();
                occurrence.strata.clear();
                const auto& origin=c.features[point].finite.points[0];
                occurrence.plane=origin.plane;
                occurrence.strata={
                    origin.stratum
                };
                for(const auto& candidate:face.original_occurrences){
                    const auto& donor=c.occurrences[candidate];
                    for(const auto& original:donor.original)if(original.algebraic_partition()){
                        for(const auto& point_boundary:c.faces[donor.donor_face].finite.area->boundary())if(point_boundary.dimension()==0){
                            auto raw_origin=OrderedPointOrigin{
                                donor.plane,point_boundary.entity()
                            };
                            if(compare_points(c,origin,raw_origin,b.work,w)==0){
                                occurrence.original.push_back(point_boundary);
                                break;
                            }
                        }
                    }
                    if(!occurrence.original.empty())break;
                }
                support_internal::require(!occurrence.original.empty(),"ORDERED_CLIP_POINT_PROVENANCE","real owning selected-area point provenance required");
                w.record(16+occurrence.original.size());
                auto oi=c.occurrences.size();
                c.occurrences.push_back(std::move(occurrence));
                face.point_uses.push_back({
                    oi,cycle[(i+cycle.size()-1)%cycle.size()],cycle[i]
                });
            }
        }
        // Retain every actual donor's atomic boundary inventory. Geometric
        // coalescing above only chooses complete curve visits; it must not erase
        // native endpoint occurrences or the second physical donor's sources.
        for(std::size_t fi=0;fi<c.faces.size();++fi){
            auto& face=c.faces[fi];
            std::vector<std::size_t> originals=face.finite.original_occurrences;
            w.record(originals.size());
            std::set<std::tuple<std::size_t,std::size_t,std::size_t>> retained_points;
            auto retain_point=[&](std::size_t donor_face,std::size_t plane_id,const AreaBoundaryRef& raw){
                if(!retained_points.emplace(donor_face,plane_id,raw.entity()).second)return;
                w.record(24);
                auto id=point(plane_id,raw.entity());
                OrderedOccurrence occurrence;
                occurrence.face=fi;
                occurrence.feature=id;
                occurrence.plane=plane_id;
                occurrence.donor_face=donor_face;
                occurrence.direction=0;
                occurrence.parameter_direction=0;
                occurrence.original={
                    raw
                };
                occurrence.strata={
                    raw.entity()
                };
                occurrence.endpoint_features={
                    id,id
                };
                auto oi=c.occurrences.size();
                c.occurrences.push_back(std::move(occurrence));
                face.finite.original_occurrences.push_back(oi);
                return;
            };
            if(face.finite.plane){
                const auto pi=*face.finite.plane;
                for(const auto& raw:face.finite.area->boundary())if(raw.dimension()==0){
                    retain_point(fi,pi,raw);
                    bool on_curve=false;
                    for(const auto& arc:face.finite.area->boundary())if(arc.dimension()==1){
                        const auto& support=*c.planes[pi].partition.supports()[arc.entity()].arc;
                        on_curve|=support.endpoints[0]==raw.entity()||support.endpoints[1]==raw.entity();
                    }
                    if(!on_curve){
                        auto id=points.at({
                            pi,raw.entity()
                        });
                        c.features[id].finite.physical=true;
                        auto oi=face.finite.original_occurrences.back();
                        w.record();
                        face.finite.isolated.push_back(oi);
                    }
                }
            }
            else{
                for(auto oi:originals){
                    const auto source=c.occurrences[oi];
                    const auto& plane=c.planes[source.plane];
                    const auto& arc=*plane.partition.supports()[source.strata[0]].arc;
                    for(auto endpoint:arc.endpoints)for(const auto& raw:c.faces[source.donor_face].finite.area->boundary())                         if(raw.dimension()==0&&raw.entity()==endpoint)retain_point(source.donor_face,source.plane,raw);
                }
            }
            // The separate address records the actual cell-scoped germ owner;
            // its area is an owning view of this physical plane's real atlas.
            const auto primary=face.finite.original_occurrences;
            w.record(primary.size());
            for(auto oi:primary){
                auto& occurrence=c.occurrences[oi];
                std::size_t donor_face=face.finite.plane?fi:occurrence.donor_face;
                const auto& donor=c.faces[donor_face];
                std::size_t actual=0;
                if(face.cell){
                    bool found=false;
                    for(std::size_t di=0;di<donor.donors.size();++di)                     if(donor.donors[di].cell==*face.cell){
                        actual=di;
                        found=true;
                        break;
                    }
                    support_internal::require(found,"ORDERED_CLIP_DONOR_GERM","root boundary must retain its own actual cell donor");
                }
                support_internal::require(actual<donor.donors.size(),"ORDERED_CLIP_DONOR_OWNER","actual owning finite donor required");
                w.record(4);
                c.original_donors.emplace(oi,ClipDonorAddress{
                    donor_face,actual
                });
                const auto& raw=occurrence.original.at(0);
                auto original=std::find_if(donor.donors[actual].area.boundary().begin(),donor.donors[actual].area.boundary().end(),[&](const auto& candidate){
                    return candidate.dimension()==raw.dimension()&&candidate.entity()==raw.entity();
                });
                support_internal::require(original!=donor.donors[actual].area.boundary().end(),"ORDERED_CLIP_DONOR_COVERAGE","each original occurrence must resolve its true finite donor boundary");
                occurrence.original[0]=*original;
            }
            if(face.finite.plane)for(std::size_t di=1;di<face.donors.size();++di)for(auto oi:primary){
                auto copy=c.occurrences[oi];
                const auto& raw=copy.original.at(0);
                const auto& donor=face.donors[di];
                auto original=std::find_if(donor.area.boundary().begin(),donor.area.boundary().end(),[&](const auto& candidate){
                    return candidate.dimension()==raw.dimension()&&candidate.entity()==raw.entity();
                });
                support_internal::require(original!=donor.area.boundary().end(),"ORDERED_CLIP_DONOR_COVERAGE","paired donor must retain its own complete atomic boundary");
                w.record(24);
                copy.original[0]=*original;
                auto target=c.occurrences.size();
                c.occurrences.push_back(std::move(copy));
                face.finite.original_occurrences.push_back(target);
                c.original_donors.emplace(target,ClipDonorAddress{
                    fi,di
                });
            }
        }
        // An isolated endpoint trace can puncture a finite root patch without
        // creating an open zero-width fragment. Retain its actual physical-point
        // donor and closure; no curve or artificial branch is fabricated.
        for(std::size_t fi=0;fi<c.faces.size();++fi){
            auto& patch=c.faces[fi];
            if(!patch.projection)continue;
            for(std::size_t donor_face=0;donor_face<c.faces.size();++donor_face){
                const auto& donor=c.faces[donor_face];
                if(!donor.finite.plane||donor.finite.isolated.empty())continue;
                bool incident=false;
                for(auto component:donor.components)if(component)for(auto root_component:patch.components)incident|=root_component&&component==root_component;
                if(!incident)continue;
                const auto& plane=c.planes[*donor.finite.plane];
                if(plane.chart.normal_axis!=c.proof->axis)continue;
                for(auto oi:donor.finite.isolated){
                    const auto original=c.occurrences[oi];
                    if(zero_source(c,plane,original.strata[0])!=patch.finite.source)continue;
                    bool belongs=false;
                    AlgebraicJointWorkspace kernel(b.work,plane.partition.request());
                    const auto& atlas=*c.cells[*patch.cell].atlas;
                    for(const auto& boundary:patch.projection->area.boundary())if(boundary.dimension()==0)                         belongs|=clip_accept(kernel.compare_points(*plane.partition.supports()[original.strata[0]].point,*atlas.supports()[boundary.entity()].point))==0;
                    if(!belongs)continue;
                    bool lifted=false;
                    for(auto existing:patch.finite.isolated)lifted|=c.occurrences[existing].feature==original.feature;
                    if(lifted)continue;
                    auto copy=original;
                    copy.face=fi;
                    w.record(24);
                    auto target=c.occurrences.size();
                    c.occurrences.push_back(std::move(copy));
                    patch.finite.isolated.push_back(target);
                    patch.finite.original_occurrences.push_back(target);
                    std::size_t actual=0;
                    while(actual<donor.donors.size()&&donor.donors[actual].cell!=*patch.cell)++actual;
                    support_internal::require(actual<donor.donors.size(),"ORDERED_CLIP_DONOR_GERM","isolated root endpoint requires its actual cell germ");
                    c.original_donors.emplace(target,ClipDonorAddress{
                        donor_face,actual
                    });
                }
            }
        }
        // Complete closure inventory and low-dimensional contacts. Only channels
        // enter component connectivity; closure contact pairs never create unions.
        for(std::size_t fi=0;fi<c.faces.size();++fi){
            const auto& face=c.faces[fi];
            auto add=[&](std::size_t feature){
                auto& f=c.features[feature];
                if(std::find(f.faces.begin(),f.faces.end(),fi)==f.faces.end()){
                    w.record();
                    f.faces.push_back(fi);
                }
                for(auto component:face.components)if(component&&std::find(f.components.begin(),f.components.end(),*component)==f.components.end()){
                    w.record();
                    f.components.push_back(*component);
                }
            };
            for(const auto& cycle:face.finite.cycles)for(auto oi:cycle){
                auto feature=c.occurrences[oi].feature;
                add(feature);
                for(auto end:c.features[feature].finite.endpoints)add(end);
            }
            for(const auto& point:face.finite.point_uses)add(c.occurrences[point.occurrence].feature);
            for(auto isolated:face.finite.isolated)add(c.occurrences[isolated].feature);
        }
        for(auto& feature:c.features)if(feature.finite.physical){
            for(std::size_t a=0;a<feature.components.size();++a)for(std::size_t z=a+1;z<feature.components.size();++z){
                auto x=feature.components[a],y=feature.components[z];
                // Multiple disconnected components of one layer may touch in
                // one physical cell. Every closure pair lacking a real face is
                // retained, as on the existing generic multicell star path.
                bool joined=false;
                for(auto face:feature.faces){
                    const auto& physical=c.faces[face];
                    joined|=physical.components[0]&&physical.components[1]&&((*physical.components[0]==x&&*physical.components[1]==y)||(*physical.components[0]==y&&*physical.components[1]==x));
                }
                if(!joined){
                    w.record();
                    feature.contacts.emplace_back(std::min(x,y),std::max(x,y));
                }
            }
        }
    }
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
