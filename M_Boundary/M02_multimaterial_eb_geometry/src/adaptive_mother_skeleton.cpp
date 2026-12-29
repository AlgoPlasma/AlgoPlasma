// SPDX-License-Identifier: GPL-3.0-only
#include "adaptive_mother_skeleton.hpp"
#include "quadratic_domain.hpp"
#include "adaptive_curve_restrictions_detail.hpp"
#include "boundary_preparation_detail.hpp"
#include "local_cell_analysis_detail.hpp"
#include <algorithm>
#include <map>
#include <set>

namespace algoplasma::geometry::implicit::detail {
namespace {
using namespace adaptive_curve_internal;
using Coordinates3=std::array<AlgebraicRootAddress,3>;
using Address=std::array<AlgebraicRootAddress,2>;

struct CoordinateOrder {
    AlgebraicJointWorkspace& kernel;
    JointMetrics& metrics;
    bool operator()(const Coordinates3& a,const Coordinates3& b) const{
        for(std::size_t i=0;i<3;++i){
            const auto order=order_roots(a[i],b[i],kernel,metrics);if(order)return order<0;
        }
        return false;
    }
};
struct Side {
    std::size_t curve,end;
};
struct Arc {
    std::size_t plane;
    AdaptiveMotherChart chart;
    std::vector<std::pair<std::size_t,int>> faces;
    std::optional<std::size_t> wall_line;
};

int orientation(int a,int b,int c){return (a+1)%3==b&&(b+1)%3==c?1:-1;}

GridEdgeKey physical_edge_key(const CellKey& cell,int axis,const std::array<int,3>& side){
    GridEdgeKey key{cell.grid,cell.version,cell.layer,axis,cell.index[axis],{}};
    for(int a=0,t=0;a<3;++a)if(a!=axis)key.fixed_index[t++]=cell.index[a]+side[a];
    return key;
}

LinePartition physical_edge_line(const CheckedDefinition& definition,LineRequest request){
    charge_line_analysis();
    auto result=partition_line(definition,std::move(request));
    rethrow_numeric_environment_failure(result.diagnostics);
    if(result&&result.value->completeness()==LineCompleteness::Complete)return std::move(*result.value);
    const auto& issues=result?result.value->diagnostics():result.diagnostics;
    if(!issues.empty()){const auto& cause=issues.front();fail(cause.code,cause.message,cause.location);}
    fail("ADAPTIVE_MOTHER_LINE_UNRESOLVED","original physical root edge did not resolve","adaptive mother skeleton");
}

LinePartition shared_physical_edge(const CheckedDefinition& definition,const GridEdgeKey& physical,
    LineRequest request,AdaptiveMotherEdgeInventory& inventory,AnalysisWork& work){
    const auto& policy=inventory.request;
    auto binding=scalar_address(request,policy.maximum_address_characters,policy.maximum_coordinate_bits);
    charge_comparison();
    const auto existing=inventory.lines.find(binding);
    if(existing!=inventory.lines.end()){
        require(edge_address(existing->second.key)==edge_address(physical),"ADAPTIVE_SHARED_PHYSICAL_EDGES",
            "one exact physical edge binding must resolve to its unique Cartesian edge key");
        record_cache_hit(work);return existing->second.line;
    }
    require(inventory.lines.size()<policy.maximum_analyses,"BOUNDARY_ANALYSIS_BUDGET",
        "unique original physical-grid scalar analyses exceed their record quota");
    auto line=physical_edge_line(definition,std::move(request));
    charge_record();local_cell_internal::account_text(binding);local_cell_internal::account_text(physical.grid);
    local_cell_internal::account_text(physical.version);
    inventory.lines.emplace(std::move(binding),AdaptiveMotherEdgeInventory::Edge{physical,line});
    return line;
}

class Skeleton {
public:
    Skeleton(const AdaptiveMotherFacesOutcome& faces,const AdaptiveCurveOutcome& curves,
             const MotherTopologyLimits& limits,AnalysisWork& work,AdaptiveMotherSkeletonOutcome& out,
             const BoundaryPreparationRequest* original,AdaptiveMotherEdgeInventory* shared_edges)
        :faces_(faces),curves_(curves),limits_(limits),work_(work),out_(out),kernel_(work,JointLimits{}),
         registry_(CoordinateOrder{kernel_,metrics_}),seam_ends_(CoordinateOrder{kernel_,metrics_}),
         original_(original),shared_edges_(shared_edges){}

    AdaptiveMotherSkeleton build(){
        require(faces_.complete&&faces_.regions.finite_inventory()==curves_.finite_inventory,
            "ADAPTIVE_MOTHER_COHORT","complete assembled faces and exact curves must share the same owner");
        validate_adaptive_curve_inventory_with_work(curves_,work_);
        initialize_root_bounds();
        collect_boundary_arcs();
        collect_physical_edges();
        for(const auto& [point_id,face]:crossings_){
            out_.failed_finite_face=face;charge_node();
            require(crossing_on_edge(data_.points[point_id]),"ADAPTIVE_MOTHER_CONTACT",
                    "physical edge contact needs a matching two-sided original scalar root");
        }
        out_.failed_finite_face.reset();
        make_curves();
        validate_bank_points();
        make_cycles();
        check_leaf_source_work(work_);
        return std::move(data_);
    }
private:
    const AdaptiveMotherFacesOutcome& faces_;
    const AdaptiveCurveOutcome& curves_;
    const MotherTopologyLimits& limits_;
    AnalysisWork& work_;
    AdaptiveMotherSkeletonOutcome& out_;
    AlgebraicJointWorkspace kernel_;
    JointMetrics metrics_;
    std::map<Coordinates3,std::size_t,CoordinateOrder> registry_;
    std::map<Coordinates3,std::vector<std::size_t>,CoordinateOrder> seam_ends_;
    bool indexed_seams_=false;
    AdaptiveMotherSkeleton data_;
    std::array<Address,3> root_bounds_;
    std::vector<Arc> arcs_;
    std::vector<const AdaptiveCurveContact*> deferred_;
    std::vector<std::vector<Side>> incidence_;
    std::map<CellKey,std::size_t> contact_leaves_;
    std::vector<std::pair<std::size_t,std::size_t>> crossings_;
    std::size_t relations_=0,proofs_=0;
    const BoundaryPreparationRequest* original_;
    AdaptiveMotherEdgeInventory* shared_edges_;
    std::size_t physical_analyses_=0;

    const AdaptiveLeafCoverRef& cover() const{return faces_.regions.cover();}
    const CartesianGrid3& grid() const{return cover().physical_grid().original;}

    void relation(std::size_t n=1){
        require(n<=limits_.relations-relations_,"MOTHER_RELATION_BUDGET","actual finite skeleton relations exceed quota");
        charge_record(n);relations_+=n;
    }
    void proof(){
        require(proofs_<limits_.proofs,"MOTHER_PROOF_BUDGET","actual finite skeleton proofs exceed quota");
        charge_node();++proofs_;
    }
    std::size_t room(){
        require(data_.points.size()+data_.curves.size()<limits_.features,"MOTHER_FEATURE_BUDGET","finite feature inventory exceeds quota");
        charge_record();return data_.points.size();
    }
    void initialize_root_bounds(){
        const auto& grid_data=cover().physical_grid();
        for(std::size_t i=0;i<3;++i){
            root_bounds_[i]={rational_root(grid_data.exact_edges[i].front()),rational_root(grid_data.exact_edges[i].back())};
        }
    }

    std::size_t point(Coordinates3 coordinates,AdaptiveMotherPointOrigin origin){
        auto found=registry_.find(coordinates);
        if(found==registry_.end()){
            const auto id=room();
            unsigned physical=0;
            for(std::size_t a=0;a<3;++a)for(std::size_t side=0;side<2;++side){
                charge_node();
                if(order_roots(coordinates[a],root_bounds_[a][side],kernel_,metrics_)==0)physical|=1u<<(2*a+side);
            }
            require(physical!=0,"ADAPTIVE_MOTHER_POINT_CARRIER","physical skeleton point needs actual root-wall containment");
            relation(3);found=registry_.emplace(coordinates,id).first;
            data_.points.push_back({std::move(coordinates),{},physical,false});incidence_.emplace_back();
        }
        auto& stored=data_.points[found->second];
        relation();stored.origins.push_back(std::move(origin));
        return found->second;
    }

    Coordinates3 coordinates(const AdaptiveCurvePoint& source){
        const auto& chart=source.plane->chart;
        Coordinates3 out;
        out[chart.normal_axis]=rational_root(original_coordinate(chart.fixed));
        for(int i=0;i<2;++i)out[chart.axes[i]]=require_joint(kernel_.coordinate_address(source.point,i),metrics_);
        return out;
    }

    std::size_t point(const AdaptiveCurvePoint& source){return point(coordinates(source),source);}

    int derivative_sign(const AdaptiveCurvePiece& curve,const RootSurfaceSupport& surface,int axis){
        const auto& context=*CellAccess::owned(surface);
        if(const auto& evidence=context.range;evidence&&evidence->derivative){
            const auto& q=(*evidence->derivative)[axis];
            if(q.lower>0||q.upper<0)return q.lower>0?1:-1;
        }
        const auto& original=curve.plane->chart;
        if(const auto* p=curve.plane->original.ordinary_partition();p&&p->monotonicity()&&p->monotonicity()->source_axis==axis){
            const auto& q=p->monotonicity()->derivative;
            if(q.lower>0||q.upper<0)return q.lower>0?1:-1;
        }
        // For a separated or exact Algebraic plane with multiple fibers, use
        // the actual arc rather than the derivative interval on the whole box.
        const auto coordinate=[&](const AdaptiveCurvePoint& point){
            const auto local=original.axes[0]==curve.parameter_axis?0:1;
            return require_joint(kernel_.coordinate_address(point.point,local),metrics_);
        };
        auto lower=coordinate(curve.endpoints[0]),upper=coordinate(curve.endpoints[1]);
        if(Rational(lower.upper)>=Rational(upper.lower)){
            const auto lo=require_joint(locate_adaptive_curve_end_with_work(curve,false,"1e-24",work_),metrics_);
            const auto hi=require_joint(locate_adaptive_curve_end_with_work(curve,true,"1e-24",work_),metrics_);
            lower.upper=lo.upper[curve.parameter_axis];upper.lower=hi.lower[curve.parameter_axis];
        }
        require(Rational(lower.upper)<Rational(upper.lower),"ADAPTIVE_MOTHER_CURVE_WITNESS","actual finite arc needs an exact interior parameter");
        const Rational sample=(Rational(lower.upper)+Rational(upper.lower))/2;
        const auto located=require_joint(locate_adaptive_curve_with_work(curve,text(sample),"1e-24",work_),metrics_);
        Box box;
        for(int a=0;a<3;++a)box[a]=outward(Rational(located.lower[a]),Rational(located.upper[a]));
        proof();charge_evaluation();auto evaluator=context.prepared->make_workspace();
        auto evaluated=evaluator.evaluate(context.request.source,box);
        if(!evaluated){
            if(!evaluated.diagnostics.empty()){
                const auto& cause=evaluated.diagnostics.front();fail(cause.code,cause.message,cause.location);
            }
            fail("ADAPTIVE_MOTHER_CURVE_DIRECTION","original derivative evaluation has no accepted value","adaptive mother skeleton");
        }
        const auto& ran=*evaluated.value;
        require(ran.domain==Domain::Valid&&ran.smoothness==Smoothness::Smooth&&ran.derivative,
            "ADAPTIVE_MOTHER_CURVE_DIRECTION","original curve witness must have smooth source derivative");
        const auto& g=(*ran.derivative)[axis];
        require(g.lower>0||g.upper<0,"ADAPTIVE_MOTHER_CURVE_DIRECTION","original curve co-normal direction remains unproved");
        return g.lower>0?1:-1;
    }

    void tangent_arc(std::size_t i,const AdaptiveCurvePiece& piece){
        const auto& banks=*piece.wall_banks;
        const auto& exterior=faces_.exterior_source.at(piece.face);
        const auto plane=*faces_.patches.at(exterior.front()).physical_plane;
        require(shared_edges_&&plane/2==std::size_t(piece.plane->chart.normal_axis),
            "ADAPTIVE_MOTHER_PHYSICAL_ARC","a wall-bank pair needs the full shared grid");
        const auto& full=shared_edges_->request.faces.grid;
        const auto& key=cover().request().root;
        const auto normal=plane/2;
        require(key.index[normal]>=full.first_cell[normal],
            "ADAPTIVE_MOTHER_PHYSICAL_ARC","wall contact outside its actual host grid");
        const auto n=std::size_t(key.index[normal]-full.first_cell[normal])+(plane%2);
        require(n&&n<full.edges[normal].size()-1&&same_coordinate(piece.plane->chart.fixed,full.edges[normal][n]),
            "ADAPTIVE_MOTHER_PHYSICAL_ARC","a tangent bank requires an opposite host cell");
        const bool cut=bool(banks.roots[0]);
        require(piece.areas.size()==2&&!piece.roots[0]&&!piece.roots[1]&&!piece.cap_seam&&
                banks.slot==(plane%2?0u:1u)&&banks.roots[1].has_value()==cut,
            "ADAPTIVE_MOTHER_BANK_ARC","tangent wall certificate needs exactly two matched banks");
        std::array<std::size_t,2> points{point(piece.endpoints[0]),point(piece.endpoints[1])};
        require(points[0]!=points[1],"ADAPTIVE_MOTHER_ARC_LENGTH","finite wall line requires distinct endpoints");
        AdaptiveMotherChart chart{piece.parameter_axis,1,points,i,{}};
        std::vector<std::pair<std::size_t,int>> directions;
        for(std::size_t j=0;j<2;++j){
            charge_node();
            const auto& area=piece.areas[j];
            const auto patch=exterior.at(area.patch);
            const auto parent=faces_.parent.at(patch);
            const int direction=banks.directions[j];
            relate_face(directions,parent,direction);
            relation();chart.original.push_back({parent,patch,area.boundary,area.direction,
                restriction_domain(piece,area.parameter_axis,area.direction)});
            if(cut){
                const auto& r=*banks.roots[j];
                const auto eb=faces_.eb_source.at(r.leaf).at(r.surface);
                const auto owner=faces_.parent.at(eb);
                relate_face(directions,owner,banks.normal*direction);
                relation();chart.original.push_back({owner,eb,r.boundary,r.direction,
                    restriction_domain(piece,r.parameter_axis,r.direction)});
            }
        }
        store_arc({plane,std::move(chart),std::move(directions),{}},cut?4:2);
    }


    void boundary_arc(std::size_t i,const AdaptiveCurvePiece& piece){
        const auto& exterior=faces_.exterior_source.at(piece.face);
        if(exterior.empty())return;
        if(piece.wall_banks)return tangent_arc(i,piece);
        require(bool(piece.roots[0])!=bool(piece.roots[1]),
            "ADAPTIVE_MOTHER_PHYSICAL_ARC","retained external arc must be one regular EB/exterior intersection");
        require(!piece.areas.empty(),"ADAPTIVE_MOTHER_PHYSICAL_ARC","original EB wall arc lacks its actual planar area uses");
        const auto& root=piece.roots[piece.roots[0]?0:1].value();
        const auto eb=faces_.eb_source.at(root.leaf).at(root.surface);
        const auto plane=*faces_.patches.at(exterior.front()).physical_plane;
        const auto o=piece.plane->chart.normal_axis;
        const int p=piece.parameter_axis,other=3-o-p;
        const int base=orientation(o,p,other)*derivative_sign(piece,root.surface_support,other);
        std::array<std::size_t,2> points{point(piece.endpoints[0]),point(piece.endpoints[1])};
        require(points[0]!=points[1],"ADAPTIVE_MOTHER_ARC_LENGTH","an actual finite chart must have two distinct original ends");
        const auto root_domain=restriction_domain(piece,root.parameter_axis,root.direction);
        AdaptiveMotherChart chart{p,1,points,i,{}};
        relation();chart.original.push_back({faces_.parent[eb],eb,root.boundary,root.direction,root_domain});
        std::vector<std::pair<std::size_t,int>> directions;
        relate_face(directions,faces_.parent[eb],(plane%2?1:-1)*base);
        for(const auto& area:piece.areas){
            charge_node();
            const auto patch=exterior.at(area.patch);
            const auto parent=faces_.parent.at(patch);
            const auto sign=area.patch_support.sign();
            require(sign==Sign::Negative||sign==Sign::Positive,"ADAPTIVE_MOTHER_PHYSICAL_ARC","wall attachment needs its actual strict source side");
            relate_face(directions,parent,(sign==Sign::Positive?1:-1)*base);
            relation();chart.original.push_back({parent,patch,area.boundary,area.direction,
                restriction_domain(piece,area.parameter_axis,area.direction)});
        }
        store_arc({plane,std::move(chart),std::move(directions),{}});
    }

    void store_arc(Arc arc,std::size_t count=3){
        auto& directions=arc.faces;
        require(directions.size()==count,"ADAPTIVE_MOTHER_PHYSICAL_ARC","regular EB boundary must own its two strict physical area sides");
        std::sort(directions.begin(),directions.end());
        const auto& points=arc.chart.points;
        const auto raw=arcs_.size();
        for(std::size_t end=0;end<2;++end){relation();incidence_[points[end]].push_back({raw,end});}
        relation();arcs_.push_back(std::move(arc));
    }

    AdaptiveCurvePoint wall_line_end(const AdaptiveCurvePiece& raw,const AdaptiveMotherEdgeAddress& edge,std::size_t end){
        const auto& original=raw.plane->chart;
        const auto local=original.axes[0]==edge.axis?0:1;
        const auto current=require_joint(kernel_.coordinate_address(raw.endpoints[end].point,local),metrics_);
        if(order_roots(current,edge.limits[end],kernel_,metrics_)==0)return raw.endpoints[end];
        std::array<AlgebraicRootAddress,2> coordinates;
        coordinates[local]=edge.limits[end];coordinates[1-local]=rational_root(edge.fixed[original.axes[1-local]]);
        auto aligned=coordinates;
        if(raw.swapped)std::swap(aligned[0],aligned[1]);
        const auto witness=encode_point(std::move(aligned),work_);
        require(require_joint(kernel_.classify_point(raw.arc,witness),metrics_)!=JointContainment::Outside,
            "ADAPTIVE_MOTHER_EDGE_STAR_WALL","clipped wall endpoint must lie on the actual finite backing arc");
        return {raw.plane,encode_point(std::move(coordinates),work_)};
    }

    Address wall_restriction(const AdaptiveMotherWallLine& line,int axis,int direction){
        require(line.edge.axis==axis&&(direction==1||direction==-1),"ADAPTIVE_MOTHER_SOURCE_DIRECTION",
            "wall-line occurrence must retain the actual finite parameter and orientation");
        return direction>0?line.edge.limits:Address{line.edge.limits[1],line.edge.limits[0]};
    }

    void wall_line_arc(std::size_t index){
        const auto& line=faces_.wall_lines[index];
        out_.failed_curve=line.root_ray;charge_node();
        const auto& piece=curves_.pieces[line.root_ray];
        const auto& root=piece.roots[piece.roots[0]?0:1].value();
        const auto patch=faces_.eb_source[root.leaf][root.surface];
        const int w=line.plane/2,p=line.edge.axis,transverse=3-w-p;
        const int base=orientation(w,p,transverse)*(line.wall_derivative.lower>0?1:-1);
        std::array<std::size_t,2> points{point(wall_line_end(piece,line.edge,0)),point(wall_line_end(piece,line.edge,1))};
        require(points[0]!=points[1],"ADAPTIVE_MOTHER_ARC_LENGTH","certified wall line needs two distinct finite ends");
        AdaptiveMotherChart chart{p,1,points,line.root_ray,{}};
        relation();chart.original.push_back({faces_.parent[patch],patch,root.boundary,root.direction,
            wall_restriction(line,root.parameter_axis,root.direction)});
        std::vector<std::pair<std::size_t,int>> directions;
        relate_face(directions,faces_.parent[patch],(line.plane%2?1:-1)*base);
        for(auto ray:line.wall_rays){
            charge_node();
            const auto& wall=curves_.pieces[ray];
            const auto& area=wall.areas.front();
            const auto shell=faces_.exterior_source[wall.face][area.patch];
            const auto parent=faces_.parent[shell];
            const auto sign=area.patch_support.sign();
            relate_face(directions,parent,(sign==Sign::Positive?1:-1)*base);
            relation();chart.original.push_back({parent,shell,area.boundary,area.direction,
                wall_restriction(line,area.parameter_axis,area.direction)});
        }
        store_arc({line.plane,std::move(chart),std::move(directions),index});
    }

    Address restriction_domain(const AdaptiveCurvePiece& piece,int axis,int direction){
        const int local=piece.plane->chart.axes[0]==axis?0:1;
        require(piece.plane->chart.axes[local]==axis,"ADAPTIVE_MOTHER_SOURCE_DIRECTION","retained original parameter must be tangent");
        const auto a=direction>0?0u:1u;
        return {require_joint(kernel_.coordinate_address(piece.endpoints[a].point,local),metrics_),
                require_joint(kernel_.coordinate_address(piece.endpoints[1-a].point,local),metrics_)};
    }

    void relate_face(std::vector<std::pair<std::size_t,int>>& directions,std::size_t face,int direction){
        for(const auto& existing:directions)if(existing.first==face){
            require(existing.second==direction,"ADAPTIVE_MOTHER_FACE_DIRECTION","one original finite arc cannot carry opposing uses in this face");return;
        }
        relation();directions.emplace_back(face,direction);
    }

    struct BankPoint {
        std::vector<const AdaptiveCurveContact*> contacts;
        std::vector<Side> grid_ports;
    };

    void validate_bank_points(){
        if(deferred_.empty()&&data_.bank_curves.empty())return;
        std::map<std::size_t,BankPoint> pending;
        const auto need=[&](std::size_t id)->BankPoint&{
            charge_node();
            if(!pending.count(id))relation();
            return pending[id];
        };
        for(auto row:data_.bank_curves)for(auto id:data_.curves.at(row).ends)(void)need(id);
        for(const auto* raw:deferred_){
            out_.failed_finite_face=raw->face;
            auto hit=registry_.find(coordinates(*raw->point));
            require(hit!=registry_.end(),"ADAPTIVE_MOTHER_CONTACT","unrepresented wall point");
            relation();
            need(hit->second).contacts.push_back(raw);
        }
        // Index each true grid half-edge once, even if several adjacent
        // tiles have an isolated zero restriction at the same endpoint.
        for(std::size_t i=0;i<data_.curves.size();++i){
            charge_node();
            const auto& edge=data_.curves[i];
            if(edge.charts.size()!=1||!std::holds_alternative<AdaptiveMotherLineChart>(edge.charts[0].source))continue;
            for(std::size_t j=0;j<edge.ends.size();++j){
                auto hit=pending.find(edge.ends[j]);
                if(hit==pending.end())continue;
                relation();hit->second.grid_ports.push_back({i,j});
            }
        }
        for(const auto& [id,entry]:pending){
            out_.failed_finite_face.reset();
            if(!entry.contacts.empty())out_.failed_finite_face=entry.contacts.front()->face;
            require(real_endpoint(id,entry),"ADAPTIVE_MOTHER_CONTACT","the physical endpoint needs a closed local face and volume link");
            relation();data_.bank_points.push_back(id);
        }
        out_.failed_finite_face.reset();
    }

    bool real_endpoint(std::size_t id,const BankPoint& entry){
        auto& point=data_.points.at(id);
        if(!shared_edges_||!point.physical)return false;
        const auto mask=point.physical_planes;
        int count=0;
        for(int axis=0;axis<3;++axis)count+=bool(mask&(3u<<(2*axis)));
        if(count<2)return false;

        // At a real edge the two grid ports meet at one scalar zero. At a
        // box corner the three grid ports end at exact endpoint zeros.
        std::size_t lines=0;
        for(const auto& origin:point.origins){
            charge_node();
            const auto* line=std::get_if<AdaptiveMotherLinePoint>(&origin);
            if(!line)continue;
            ++lines;
            if(count==2){
                if(line->endpoint.kind!=EndpointKind::Root)return false;
                const auto& root=line->analysis.roots().at(line->endpoint.root);
                if(root.request_lower||root.request_upper||root.sources.size()!=1)return false;
            }else{
                auto kind=line->endpoint.kind;
                if(kind==EndpointKind::Root){
                    const auto& root=line->analysis.roots().at(line->endpoint.root);
                    if(root.request_lower==root.request_upper||root.sources.size()!=1)return false;
                    kind=root.request_lower?EndpointKind::RequestLower:EndpointKind::RequestUpper;
                }
                bool zero=false;
                for(const auto& event:line->analysis.endpoint_events()){
                    charge_node();
                    if(event.endpoint.kind==kind&&event.signs.size()==1&&
                       event.signs.front().sign==Sign::Zero)zero=true;
                }
                if(!zero)return false;
            }
        }
        if(lines!=std::size_t(count))return false;
        // The point belongs to the physical face cycle, not to a new
        // isolated edge. Each actual face must enter and leave exactly
        // once. Within every participating volume the link must be one
        // closed oriented ring, with no detached sector.
        std::map<std::size_t,std::array<int,2>> ends;
        std::map<std::size_t,std::map<std::size_t,std::size_t>> links;
        auto port=[&](const auto& dirs,std::size_t end){
            std::map<std::size_t,std::array<std::optional<std::size_t>,2>> local;
            for(const auto& [face,d]:dirs){
                charge_node();
                if(d!=1&&d!=-1)return false;
                const auto forward=(d==1)==(end==0);
                relation();
                if(++ends[face][forward]>1)return false;
                const auto& f=faces_.faces.at(face);
                for(std::size_t s=0;s<2;++s)if(auto v=f.volumes[s]){
                    relation();
                    auto& use=local[*v][forward==(f.sigma[s]==1)];
                    if(use)return false;
                    use=face;
                }
            }
            for(const auto& [v,turn]:local){
                charge_node();
                if(!links.count(v))relation();
                relation();
                if(!turn[0]||!turn[1]||*turn[0]==*turn[1]||
                   !links[v].emplace(*turn[0],*turn[1]).second)return false;
            }
            return true;
        };
        bool bank=false;
        for(const auto& side:incidence_[id]){
            const auto& arc=arcs_[side.curve];
            if(arc.wall_line)return false;
            const auto& piece=curves_.pieces.at(std::get<std::size_t>(arc.chart.source));
            bank|=bool(piece.wall_banks);
            if(!port(arc.faces,side.end))return false;
        }
        if(count==2&&!bank)return false;
        if(entry.grid_ports.size()!=lines)return false;
        for(auto port_id:entry.grid_ports){
            const auto& edge=data_.curves.at(port_id.curve);
            if(!port(edge.face_directions,port_id.end))return false;
        }
        for(const auto& [f,n]:ends)if(n[0]!=1||n[1]!=1)return false;
        for(const auto& [v,ring]:links){
            const auto start=ring.begin()->first;
            auto current=start;
            for(std::size_t n=0;n<ring.size();++n){
                charge_node();
                auto next=ring.find(current);
                if(next==ring.end())return false;
                current=next->second;
                if((current==start)!=(n+1==ring.size()))return false;
            }
        }
        for(const auto* raw_contact:entry.contacts){
            const auto& contact=*raw_contact;
            if(!shared_edges_||contact.area_occurrences.size()!=1)return false;
            const auto& use=contact.area_occurrences.front();
            const auto& shells=faces_.exterior_source.at(contact.face);
            if(use.patch>=shells.size())return false;
            const auto raw=shells[use.patch];
            const auto& shell=faces_.patches.at(raw);
            if(!shell.physical_plane||shell.original!=use.patch||shell.finite_face!=contact.face||
               !std::holds_alternative<FacePatchSupport>(shell.support))return false;
            const auto plane=*shell.physical_plane;
            const auto slot=plane%2?0u:1u;
            const auto* owner=contact_region(use.patch_support.sides()[slot]);
            if(!owner||shell.volumes[slot]!=owner->component||use.patch_support.sign()!=owner->support.sign()||
               use.patch_support.sides()[1-slot].kind!=FaceSideKind::Exterior)return false;
            const auto& partition=cover().leaves().at(owner->leaf).donor.partition;
            const auto& mono=partition.monotonicity();
            if(!mono||!(mono->derivative.lower>0||mono->derivative.upper<0))return false;
            if(!(mask&(1u<<plane))||!ends.count(faces_.parent.at(raw))||!links.count(owner->component))return false;
            const auto vertex=projected_vertex(use.patch_support.area(),point.coordinates);
            if(!vertex||*vertex!=use.boundary)return false;
            relation();point.origins.push_back(*contact.point);
        }
        proof();
        return true;
    }


    void collect_boundary_arcs(){
        for(std::size_t i=0;i<curves_.pieces.size();++i){
            out_.failed_curve=i;charge_node();
            if(!curves_.pieces[i].whole_zero_line)boundary_arc(i,curves_.pieces[i]);
        }
        for(std::size_t i=0;i<faces_.wall_lines.size();++i)wall_line_arc(i);
        out_.failed_curve.reset();
        for(const auto& contact:curves_.contacts){
            out_.failed_finite_face=contact.face;charge_node();
            if(contact.kind==AdaptiveCurveContactKind::IsolatedPoint&&contact.point){
                if(admit_point_contact(contact))continue;
                // A genuine edge or corner can be decided only after all
                // incident wall arcs and signed line runs have been seen.
                if(shared_edges_&&!faces_.exterior_source.at(contact.face).empty()){
                    const auto q=coordinates(*contact.point);
                    int walls=0;
                    for(int a=0;a<3;++a)for(int h=0;h<2;++h)
                        walls+=order_roots(q[a],root_bounds_[a][h],kernel_,metrics_)==0;
                    if(walls>=2){
                        relation();deferred_.push_back(&contact);
                        continue;
                    }
                }
            }
            require(false,"ADAPTIVE_MOTHER_CONTACT","physical mother requires additional point-sector or whole-zero incidence proof");
        }
        out_.failed_finite_face.reset();
    }

    bool pure_port(const AdaptiveMotherEdgeStar& star,const FaceRegionSide& side) const{
        if(side.kind!=FaceSideKind::Region||!side.cell||!side.region||!side.volume)return false;
        for(std::size_t i=0;i<star.leaves.size();++i)if(!star.halves[i]){
            charge_node();
            const auto& donor=cover().leaves()[star.leaves[i]].donor;
            if(donor.key==*side.cell&&*side.region==0&&CellAccess::owned(*side.volume)==CellAccess::get(donor.partition).context)return true;
        }
        return false;
    }

    bool wall_star_contact(const AdaptiveCurveContact& contact,const AdaptiveMotherEdgeStar& star,const Coordinates3& location){
        const auto found=registry_.find(location);
        if(found==registry_.end())return false;
        const auto point_id=found->second;
        const auto& ports=incidence_[point_id];
        if(ports.size()!=2)return false;
        std::array<std::size_t,2> halves;
        for(std::size_t i=0;i<ports.size();++i){
            charge_node();
            const auto& arc=arcs_[ports[i].curve];
            const auto& curve=curves_.pieces[std::get<std::size_t>(arc.chart.source)];
            if(curve.wall_banks)return false;
            const auto& root=curve.roots[curve.roots[0]?0:1].value();
            const auto eb=faces_.eb_source[root.leaf][root.surface];halves[i]=eb;
            if(std::find(star.halves.begin(),star.halves.end(),std::optional<std::size_t>(eb))==star.halves.end())return false;
            for(const auto& use:contact.area_occurrences){
                charge_node();
                const auto source=faces_.exterior_source[contact.face].at(use.patch);
                const auto parent=faces_.parent[source];
                if(std::none_of(arc.faces.begin(),arc.faces.end(),[&](const auto& f){return f.first==parent;}))return false;
            }
        }
        if(halves[0]==halves[1])return false;
        relation();data_.points[point_id].origins.push_back(*contact.point);
        return true;
    }

    bool edge_star_contact(const AdaptiveCurveContact& contact,const Coordinates3& location){
        const auto normal=contact.point->plane->chart.normal_axis;
        const bool exterior=!faces_.exterior_source[contact.face].empty();
        std::array<const AdaptiveMotherEdgeStar*,2> sides{};
        for(const auto& star:faces_.edge_stars){
            charge_node();const auto& edge=star.edge;
            if(edge.axis!=normal)continue;
            bool same=true;
            for(int axis=0;axis<3;++axis)if(axis!=normal)
                same&=order_roots(location[axis],rational_root(edge.fixed[axis]),kernel_,metrics_)==0;
            if(!same)continue;
            for(std::size_t endpoint=0;endpoint<2;++endpoint){
                if(order_roots(location[normal],edge.limits[endpoint],kernel_,metrics_)!=0)continue;
                const auto side=1-endpoint; // upper end of a segment occupies the low sector
                if(sides[side])return false;
                sides[side]=&star;
            }
        }
        if(exterior){
            if(bool(sides[0])==bool(sides[1]))return false;
        }else if(!sides[0]||!sides[1])return false;
        for(const auto& use:contact.area_occurrences)for(std::size_t side=0;side<2;++side){
            charge_node();
            const auto& owner=use.patch_support.sides()[side];
            if(sides[side]){
                if(!pure_port(*sides[side],owner))return false;
            }else if(owner.kind!=FaceSideKind::Exterior)return false;
        }
        if(exterior){
            const auto* star=sides[0]?sides[0]:sides[1];
            return star&&wall_star_contact(contact,*star,location);
        }
        return sides[0]&&sides[1];
    }

    const AdaptiveRegion* contact_region(const FaceRegionSide& side){
        if(side.kind!=FaceSideKind::Region||!side.cell||!side.region||!side.volume)return nullptr;
        if(contact_leaves_.empty()){
            const auto& leaves=cover().leaves();
            for(std::size_t i=0;i<leaves.size();++i){
                charge_node();relation();contact_leaves_.emplace(leaves[i].donor.key,i);
            }
        }
        const auto found=contact_leaves_.find(*side.cell);
        if(found==contact_leaves_.end()||*side.region>=cover().leaves()[found->second].materials.size())return nullptr;
        const auto id=faces_.regions.region_at(found->second,*side.region);
        const auto& owner=faces_.regions.regions()[id];
        if(owner.support.id()!=side.volume->id()||CellAccess::owned(owner.support)!=CellAccess::owned(*side.volume))return nullptr;
        return &owner;
    }

    // This proof is deliberately local. A strict derivative on the original
    // smooth function applies to every incident restriction at the same point.
    bool transverse_point(const AdaptiveCurvePoint& point,const RootSurfaceSupport& surface,int axis){
        auto located=require_joint(kernel_.locate_point(point.point,"1e-24"),metrics_);
        const auto& chart=point.plane->chart;
        Box box;
        const auto fixed=Rational(original_coordinate(chart.fixed));
        box[chart.normal_axis]=outward(fixed,fixed);
        for(int j=0;j<2;++j)box[chart.axes[j]]=outward(Rational(located.lower[j]),Rational(located.upper[j]));
        const auto& owner=*CellAccess::owned(surface);
        if(!owner.prepared)return false;
        proof();charge_evaluation();
        auto evaluator=owner.prepared->make_workspace();
        auto range=evaluator.evaluate(owner.request.source,box);
        if(!range){
            rethrow_numeric_environment_failure(range.diagnostics);
            if(!range.diagnostics.empty()){
                const auto& d=range.diagnostics.front();fail(d.code,d.message,d.location);
            }
            return false;
        }
        const auto& v=*range.value;
        if(v.domain!=Domain::Valid||v.smoothness!=Smoothness::Smooth||!v.derivative)return false;
        for(int a=0;a<3;++a)if(axis<0||axis==a){
            const auto& g=(*v.derivative)[a];
            if(!(g.lower>0||g.upper<0))return false;
        }
        return true;
    }

    // Most cells have no interior point contact. Build this exact index
    // only on demand, retaining repeated occurrences at a shared endpoint.
    void index_seam_ends(){
        if(indexed_seams_)return;
        for(std::size_t i=0;i<faces_.seams.size();++i){
            charge_node();
            const auto* id=std::get_if<std::size_t>(&faces_.seams[i].support);
            if(!id)continue;
            for(const auto& endpoint:curves_.pieces.at(*id).endpoints){
                auto at=coordinates(endpoint);
                auto found=seam_ends_.find(at);
                if(found==seam_ends_.end()){
                    relation(3);found=seam_ends_.try_emplace(std::move(at)).first;
                }
                relation();found->second.push_back(i);
            }
        }
        indexed_seams_=true;
    }

    // An isolated zero strictly inside an artificial tile can be an
    // interior point of a smooth EB. A common strict normal derivative
    // and the punctured tile sign force all nearby roots onto ONE side.
    // The uncut neighbor adds no surface, hole or zero-area opening.
    bool internal_tangency(const AdaptiveCurveContact& contact,const Coordinates3& at){
        if(!faces_.exterior_source[contact.face].empty()||contact.area_occurrences.size()!=1)return false;
        const auto& chart=contact.point->plane->chart;
        for(int i=0;i<2;++i){
            const auto& x=at[chart.axes[i]];
            if(order_roots(x,rational_root(original_coordinate(chart.lower[i])),kernel_,metrics_)<=0||
               order_roots(x,rational_root(original_coordinate(chart.upper[i])),kernel_,metrics_)>=0)return false;
        }
        const auto& area=contact.area_occurrences.front().patch_support;
        const auto sign=area.sign();
        if(sign!=Sign::Positive&&sign!=Sign::Negative)return false;
        std::array<const AdaptiveRegion*,2> adjacent{};
        std::optional<bool> increasing;
        for(unsigned slot=0;slot<2;++slot){
            charge_node();
            const auto* owner=contact_region(area.sides()[slot]);
            if(!owner||owner->support.sign()!=sign)return false;
            adjacent[slot]=owner;
            const auto& cell=cover().leaves()[owner->leaf].donor.partition;
            const auto& fiber=cell.monotonicity();
            if(!fiber||fiber->axis!=chart.normal_axis||
               !(fiber->derivative.lower>0||fiber->derivative.upper<0))return false;
            const bool positive=fiber->derivative.lower>0;
            if(increasing&&*increasing!=positive)return false;
            increasing=positive;
        }
        if(adjacent[0]->component!=adjacent[1]->component)return false;
        const unsigned cut=(*increasing==(sign==Sign::Positive))?0:1;
        const auto& owner=*adjacent[cut];
        const auto& leaf=cover().leaves()[owner.leaf].donor.partition;
        if(leaf.root_surfaces().size()!=1||
           !cover().leaves()[adjacent[1-cut]->leaf].donor.partition.root_surfaces().empty())return false;
        const auto& root=leaf.root_surfaces().front();
        const auto side=sign==Sign::Positive;
        if(owner.region!=(side?root.positive_region:root.negative_region))return false;
        const auto patch=faces_.eb_source.at(owner.leaf).at(root.id);
        const auto& face=faces_.faces.at(faces_.parent.at(patch));
        if(face.physical_plane||face.volumes[side]!=owner.component)return false;
        return transverse_point(*contact.point,root.support,chart.normal_axis);
    }


    // On the uncut side of a cap seam a perpendicular work tile
    // may see just an isolated endpoint. Its two volume owners must
    // be exactly the two uncut neighbors of the certified seam ends.
    bool cap_contact(const AdaptiveCurveContact& contact,const AdaptiveMotherFace& face,
                     const std::array<const AdaptiveCurvePiece*,2>& caps){
        if(contact.area_occurrences.size()!=1)return false;
        const auto& area=contact.area_occurrences.front().patch_support;
        const auto sign=area.sign();
        const int axis=caps[0]->plane->chart.normal_axis;
        if((sign!=Sign::Negative&&sign!=Sign::Positive)||axis==contact.point->plane->chart.normal_axis||
           axis!=caps[1]->plane->chart.normal_axis)return false;
        std::array<const AdaptiveRegion*,2> expected{};
        for(std::size_t i=0;i<2;++i){
            const auto& cap=*caps[i];
            for(const auto& use:cap.areas){
                charge_node();
                if(use.patch_support.sign()!=sign)return false;
                const auto* owner=contact_region(use.patch_support.sides()[1-cap.cap_seam->cut_slot]);
                if(!owner||owner->support.sign()!=sign||owner->component!=face.volumes[sign==Sign::Positive]||
                   (expected[i]&&expected[i]!=owner))return false;
                expected[i]=owner;
            }
        }
        if(!expected[0]||!expected[1]||expected[0]==expected[1])return false;
        auto* a=contact_region(area.sides()[0]);
        auto* b=contact_region(area.sides()[1]);
        if(!((a==expected[0]&&b==expected[1])||(a==expected[1]&&b==expected[0])))return false;
        return transverse_point(*contact.point,caps[0]->cap_seam->banks[0].surface_support,axis);
    }

    // A point clipped off a tile inside the physical cell creates neither
    // area nor adjacency. Verify a closed link made of *existing* seams.
    bool internal_contact(const AdaptiveCurveContact& contact,const Coordinates3& location){
        if(contact.area_occurrences.empty()||!faces_.exterior_source[contact.face].empty())return false;
        for(int a=0;a<3;++a)if(order_roots(location[a],root_bounds_[a][0],kernel_,metrics_)<=0||
            order_roots(location[a],root_bounds_[a][1],kernel_,metrics_)>=0)return false;
        std::map<std::size_t,std::vector<std::size_t>> link;
        std::optional<std::size_t> parent;
        index_seam_ends();
        const auto incident_seams=seam_ends_.find(location);
        if(incident_seams==seam_ends_.end())return false;
        std::array<const AdaptiveCurvePiece*,2> caps{};
        std::size_t count=0;
        for(const auto index:incident_seams->second){
            charge_node();
            const auto& seam=faces_.seams[index];
            const auto [a,b]=seam.patches;
            const auto& piece=curves_.pieces.at(std::get<std::size_t>(seam.support));
            if(piece.cap_seam){
                if(count>=caps.size())return false;
                caps[count++]=&piece;
            }
            if(a==b||faces_.parent[a]!=faces_.parent[b]||(parent&&*parent!=faces_.parent[a]))return false;
            parent=faces_.parent[a];
            for(auto patch:{a,b}){
                if(!link.count(patch))relation();
                auto& next=link[patch];
                const auto neighbor=patch==a?b:a;
                if(next.size()==2||(!next.empty()&&next.front()==neighbor))return false;
                relation();next.push_back(neighbor);
            }
        }
        if(!parent||link.size()<3)return false;
        const auto start=link.begin()->first;
        auto previous=start,current=start;
        for(std::size_t k=0;k<link.size();++k){
            charge_node();
            const auto& adjacent=link.at(current);
            if(adjacent.size()!=2)return false;
            const auto next=adjacent.front()==previous?adjacent.back():adjacent.front();
            previous=current;current=next;
            if((current==start)!=(k+1==link.size()))return false;
        }
        const auto& face=faces_.faces[*parent];
        if(count)return count==2&&link.size()==4&&cap_contact(contact,face,caps);
        for(const auto& use:contact.area_occurrences){
            const auto sign=use.patch_support.sign();
            if(sign!=Sign::Negative&&sign!=Sign::Positive)return false;
            bool incident=false;
            for(const auto& side:use.patch_support.sides()){
                charge_node();
                const auto* owner=contact_region(side);
                if(!owner||owner->support.sign()!=sign||owner->component!=face.volumes[sign==Sign::Positive])return false;
                for(const auto& row:link){
                    charge_node();
                    const auto& patch=faces_.patches[row.first];
                    if(patch.leaf!=owner->leaf)continue;
                    const auto& cell=cover().leaves()[patch.leaf].donor.partition;
                    const auto& root=cell.root_surfaces().at(patch.original);
                    if(owner->region!=(sign==Sign::Positive?root.positive_region:root.negative_region))return false;
                    incident=true;
                }
            }
            if(!incident)return false;
        }
        return transverse_point(*contact.point,std::get<RootSurfaceSupport>(faces_.patches[start].support),-1);
    }

    // The original scalar analysis of the physical edge must name this
    // exact endpoint, with strict opposite signs on its two open intervals.
    bool crossing_on_edge(const AdaptiveMotherPoint& point){
        if(!point.physical)return false;
        for(const auto& origin:point.origins){
            charge_node();
            const auto* line=std::get_if<AdaptiveMotherLinePoint>(&origin);
            if(!line||line->endpoint.kind!=EndpointKind::Root)continue;
            const auto root=line->endpoint.root;
            std::optional<Sign> low,high;
            for(const auto& interval:line->analysis.open_intervals()){
                charge_node();
                if(interval.upper.kind==EndpointKind::Root&&interval.upper.root==root)low=interval.signs.front().sign;
                if(interval.lower.kind==EndpointKind::Root&&interval.lower.root==root)high=interval.signs.front().sign;
            }
            if(low&&high&&*low!=*high)return true;
        }
        return false;
    }

    bool regular_wall_contact(const AdaptiveCurveContact& contact,const Coordinates3& location){
        const auto hit=registry_.find(location);
        if(hit==registry_.end())return false;
        const auto index=hit->second;
        const auto& ports=incidence_[index];
        if(ports.size()!=2)return false;
        const auto& first=arcs_[ports[0].curve];const auto& second=arcs_[ports[1].curve];
        const auto mask=(1u<<first.plane)|(1u<<second.plane);
        const auto one_wall=first.plane==second.plane;
        if(data_.points[index].physical_planes!=mask)return false;
        const bool crossing=!one_wall&&!first.wall_line&&!second.wall_line;
        std::optional<std::size_t> contact_wall;
        for(auto plane:{first.plane,second.plane})
            if(contact.point->plane->chart.normal_axis==int(plane/2))contact_wall=plane;
        std::array<const AdaptiveMotherPatch*,2> halves;
        std::array<const AdaptiveCurveRootUse*,2> root_uses;
        for(std::size_t i=0;i<ports.size();++i){
            const auto& arc=arcs_[ports[i].curve];
            const auto& piece=curves_.pieces[std::get<std::size_t>(arc.chart.source)];
            if(piece.wall_banks)return false;
            const auto& root=piece.roots[piece.roots[0]?0:1].value();
            root_uses[i]=&root;
            halves[i]=&faces_.patches[faces_.eb_source[root.leaf][root.surface]];
        }
        if(halves[0]->volumes!=halves[1]->volumes)return false;
        const auto& volumes=halves[0]->volumes;
        for(const auto& use:contact.area_occurrences){
            charge_node();
            const auto sign=use.patch_support.sign();
            if(sign!=Sign::Positive&&sign!=Sign::Negative)return false;
            if(contact_wall){
                const auto& patches=faces_.exterior_source[contact.face];
                if(use.patch>=patches.size())return false;
                const auto parent=faces_.parent[patches[use.patch]];
                const auto matches=[&](const Arc& arc){
                    return arc.plane==*contact_wall&&std::any_of(arc.faces.begin(),arc.faces.end(),[&](const auto& face){return face.first==parent;});
                };
                if(!matches(first)&&!matches(second))return false;
            }
            bool touches_arc=false;
            for(std::size_t side=0;side<2;++side){
                const auto& region=use.patch_support.sides()[side];
                if(contact_wall&&side==*contact_wall%2){
                    if(region.kind!=FaceSideKind::Exterior)return false;
                    continue;
                }
                const auto* owner=contact_region(region);
                const auto sign_index=sign==Sign::Positive?1u:0u;
                if(!owner||owner->support.sign()!=sign||owner->component!=volumes[sign_index])return false;
                bool touch_leaf=false,touch_region=false;
                for(const auto* root:root_uses)if(root->leaf==owner->leaf){
                    touch_leaf=true;
                    touch_region|=root->regions[sign_index]==owner->region;
                }
                if(touch_leaf&&!touch_region)return false;
                touches_arc|=touch_region;
                for(const auto* arc:{&first,&second})if(arc->wall_line){
                    const auto& leaves=faces_.wall_lines[*arc->wall_line].leaves;
                    touches_arc|=owner->leaf==leaves[0]||owner->leaf==leaves[1];
                }
            }
            if(!contact_wall&&!touches_arc)return false;
        }
        if(crossing){
            if(contact.area_occurrences.empty())return false;
            const auto root_face=[&](const AdaptiveCurveRootUse& r){return faces_.parent[faces_.eb_source[r.leaf][r.surface]];};
            if(root_face(*root_uses[0])!=root_face(*root_uses[1]))return false;
            const int axis=3-int(first.plane/2)-int(second.plane/2);
            if(!transverse_point(*contact.point,root_uses[0]->surface_support,axis))return false;
            relation();crossings_.emplace_back(index,contact.face);
        }
        if(one_wall&&!certify_continuation(index))return false;
        relation();data_.points[index].origins.push_back(*contact.point);
        return true;
    }

    // Keep only a zero-dimensional occurrence of the actual clipped
    // root projection. A point on the infinite carrier is insufficient.
    std::optional<std::size_t> projected_vertex(const PlanarAreaSupport& area,const Coordinates3& at){
        std::optional<std::size_t> found;
        const auto& axes=area.axes();
        for(std::size_t i=0;i<area.boundary().size();++i){
            charge_node();
            const auto& raw=area.boundary()[i];
            if(raw.dimension()!=0)continue;
            const auto q=embedded_coordinates(raw,raw.entity(),kernel_,work_,metrics_);
            if(order_roots(q[0],at[axes[0]],kernel_,metrics_)||order_roots(q[1],at[axes[1]],kernel_,metrics_))continue;
            if(found)return {};
            found=i;
        }
        return found;
    }

    // On a punctured face of sign s, a strict normal derivative d puts
    // the local surface on side -s*d. Demand the corresponding ownership
    // independently in each cell. The shared pass checks the two roles.
    bool shared_tangency(const AdaptiveCurveContact& contact,const Coordinates3& at){
        if(!shared_edges_||contact.area_occurrences.size()!=1||registry_.find(at)!=registry_.end())return false;
        const auto& exterior=faces_.exterior_source.at(contact.face);
        const auto& use=contact.area_occurrences.front();
        if(use.patch>=exterior.size())return false;
        const auto shell_id=exterior[use.patch];
        const auto& shell=faces_.patches.at(shell_id);
        if(!shell.physical_plane||shell.original!=use.patch||shell.finite_face!=contact.face)return false;
        const auto& chart=contact.point->plane->chart;
        const auto axis=chart.normal_axis;
        const unsigned slot=(*shell.physical_plane%2==1)?0:1;
        const auto& full=shared_edges_->request.faces.grid;
        const auto& key=cover().request().root;
        if(int(*shell.physical_plane/2)!=axis||key.index[axis]<full.first_cell[axis])return false;
        const auto cell=static_cast<std::size_t>(key.index[axis]-full.first_cell[axis]);
        const auto plane=cell+(slot==0?1:0);
        if(!plane||plane>=full.edges[axis].size()-1||
           order_roots(at[axis],rational_root(original_coordinate(full.edges[axis][plane])),kernel_,metrics_))return false;
        for(int i=0;i<2;++i){
            const auto& x=at[chart.axes[i]];
            if(order_roots(x,rational_root(original_coordinate(chart.lower[i])),kernel_,metrics_)<=0||
               order_roots(x,rational_root(original_coordinate(chart.upper[i])),kernel_,metrics_)>=0)return false;
        }
        const auto& area=std::get<FacePatchSupport>(shell.support);
        const auto sign=area.sign();
        if((sign!=Sign::Positive&&sign!=Sign::Negative)||sign!=use.patch_support.sign()||
           area.sides()[1-slot].kind!=FaceSideKind::Exterior||projected_vertex(area.area(),at)!=use.boundary)return false;
        const auto* owner=contact_region(area.sides()[slot]);
        if(!owner||owner->leaf!=shell.leaf||owner->support.sign()!=sign||shell.volumes[slot]!=owner->component)return false;
        const auto& leaf=cover().leaves()[owner->leaf].donor.partition;
        const auto& fiber=leaf.monotonicity();
        if(!fiber||fiber->axis!=axis||!(fiber->derivative.lower>0||fiber->derivative.upper<0))return false;
        const auto side=sign==Sign::Positive;
        const bool cut=slot==((fiber->derivative.lower>0)==side?0u:1u);
        std::optional<std::size_t> surface_id,vertex;
        if(cut){
            if(leaf.root_surfaces().size()!=1)return false;
            const auto& root=leaf.root_surfaces().front();
            if(owner->region!=(side?root.positive_region:root.negative_region))return false;
            surface_id=faces_.eb_source.at(owner->leaf).at(root.id);
            const auto& face=faces_.faces.at(faces_.parent.at(*surface_id));
            if(face.physical_plane||face.volumes[side]!=owner->component||!face.volumes[!side])return false;
            vertex=projected_vertex(root.support.projection(),at);
            if(!vertex||!transverse_point(*contact.point,root.support,axis))return false;
        }else if(!leaf.root_surfaces().empty())return false;

        proof();
        const auto index=point(*contact.point);
        auto& saved=data_.points.at(index);
        require(saved.physical_planes==(1u<<*shell.physical_plane)&&incidence_[index].empty(),
                "ADAPTIVE_MOTHER_CONTACT","an isolated physical point must lie strictly within one grid face");
        saved.physical=true;
        saved.role=cut?AdaptivePointRole::WallAndSurface:AdaptivePointRole::WallOnly;
        relation(3);data_.isolated.push_back({index,shell_id,use.boundary});
        if(cut){relation(3);data_.isolated.push_back({index,*surface_id,*vertex});}
        return true;
    }

    bool admit_point_contact(const AdaptiveCurveContact& contact){
        const auto location=coordinates(*contact.point);
        return edge_star_contact(contact,location)||regular_wall_contact(contact,location)||
            internal_tangency(contact,location)||internal_contact(contact,location)||
            shared_tangency(contact,location);
    }

    AlgebraicRootAddress edge_parameter(const LinePartition& line,EndpointRef endpoint){
        if(endpoint.kind==EndpointKind::Root)return line_root(line,endpoint.root,work_,metrics_);
        const auto& box=line.request().binding;
        return rational_root(original_coordinate(endpoint.kind==EndpointKind::RequestLower?box.lower:box.upper));
    }

    std::size_t point(const LinePartition& line,EndpointRef endpoint){
        const auto& b=line.request().binding;
        Coordinates3 coordinates;
        for(int a=0;a<3;++a)coordinates[a]=a==b.axis?edge_parameter(line,endpoint):rational_root(original_coordinate(b.fixed[a]));
        return point(std::move(coordinates),AdaptiveMotherLinePoint{line,endpoint});
    }

    bool ordered(const Address& previous,const Address& following){
        return order_roots(previous[0],following[0],kernel_,metrics_)<0;
    }

    void line_uses(AdaptiveMotherChart& chart,std::size_t plane,int cut,const std::string& fixed,
                   const Address& range,Sign sign,std::vector<std::pair<std::size_t,int>>& directions,int side){
        std::vector<Address> intervals;
        std::optional<std::size_t> face;
        for(const auto& list:faces_.shell_boundaries)for(const auto& source:list){
            charge_node();
            if(source.normal!=cut||source.fixed!=fixed||source.parameter_axis!=chart.axis)continue;
            const auto& patch=faces_.patches[source.patch];
            if(patch.physical_plane!=plane||std::get<FacePatchSupport>(patch.support).sign()!=sign)continue;
            const auto& left=order_roots(range[0],source.limits[0],kernel_,metrics_)<0?source.limits[0]:range[0];
            const auto& right=order_roots(range[1],source.limits[1],kernel_,metrics_)>0?source.limits[1]:range[1];
            if(order_roots(left,right,kernel_,metrics_)>=0)continue;
            const auto parent=faces_.parent[source.patch];
            require(!face||*face==parent,"ADAPTIVE_MOTHER_LINE_COMPONENT","strict physical interval must stay within one actual outer component");
            face=parent;
            relation(2);
            intervals.push_back({left,right});
            chart.original.push_back({parent,source.patch,source.occurrence,1,{left,right}});
        }
        require(face.has_value(),"ADAPTIVE_MOTHER_LINE_COVERAGE","physical edge interval requires its true strict outer face attachment");
        std::sort(intervals.begin(),intervals.end(),[&](const auto& a,const auto& b){return ordered(a,b);});
        const auto* current=&range[0];
        for(const auto& interval:intervals){
            require(order_roots(*current,interval[0],kernel_,metrics_)==0,
                "ADAPTIVE_MOTHER_LINE_COVERAGE","original edge occurrences may not leave a gap or overlap");
            current=&interval[1];
        }
        require(order_roots(*current,range[1],kernel_,metrics_)==0,
            "ADAPTIVE_MOTHER_LINE_COVERAGE","actual side occurrences must cover the full strict physical edge interval");
        relate_face(directions,*face,orientation(static_cast<int>(plane/2),chart.axis,cut)*(side? -1:1));
    }

    LinePartition analyze_edge(LineRequest request,const CellKey& cell,int b,int c,int b_high,int c_high){
        if(shared_edges_){
            std::array<int,3> side{};side[b]=b_high;side[c]=c_high;
            const auto key=physical_edge_key(cell,request.binding.axis,side);
            return shared_physical_edge(cover().definition(),key,std::move(request),*shared_edges_,work_);
        }
        if(original_){
            require(physical_analyses_<original_->maximum_analyses,"BOUNDARY_ANALYSIS_BUDGET",
                "original physical scalar edge analyses exceed their record quota");
            (void)scalar_address(request,original_->maximum_address_characters,original_->maximum_coordinate_bits);
            ++physical_analyses_;
        }
        return physical_edge_line(cover().definition(),std::move(request));
    }

    void physical_edge(int axis,int b,int c,int b_high,int c_high){
        LineBinding binding;
        binding.axis=axis;binding.lower=grid().edges[axis].front();binding.upper=grid().edges[axis].back();
        binding.fixed[b]=grid().edges[b][b_high];binding.fixed[c]=grid().edges[c][c_high];
        out_.failed_edge=binding;
        charge_node();
        const auto& source=cover().request().faces.source;
        auto line=analyze_edge({{source},binding,remaining_line_budget(work_)},cover().request().root,b,c,b_high,c_high);
        require(line.zero_spans().empty(),"ADAPTIVE_MOTHER_LINE_ZERO","a whole-zero physical edge needs additional incidence evidence");
        for(const auto& interval:line.open_intervals()){
            charge_node();
            require(interval.signs.size()==1&&interval.signs.front().source==source&&
                    (interval.signs.front().sign==Sign::Positive||interval.signs.front().sign==Sign::Negative),
                "ADAPTIVE_MOTHER_LINE_SIGN","real root edge needs strict original sign on every retained open interval");
            const auto sign=interval.signs.front().sign;
            const std::array<std::size_t,2> points{point(line,interval.lower),point(line,interval.upper)};
            require(points[0]!=points[1],"ADAPTIVE_MOTHER_LINE_LENGTH","physical edge interval must have positive exact length");
            const Address range{data_.points[points[0]].coordinates[axis],data_.points[points[1]].coordinates[axis]};
            AdaptiveMotherChart chart{axis,1,points,AdaptiveMotherLineChart{line,interval.lower,interval.upper},{}};
            std::vector<std::pair<std::size_t,int>> directions;
            line_uses(chart,2*b+b_high,c,original_coordinate(binding.fixed[c]),range,sign,directions,c_high);
            line_uses(chart,2*c+c_high,b,original_coordinate(binding.fixed[b]),range,sign,directions,b_high);
            require(directions.size()==2,"ADAPTIVE_MOTHER_LINE_COVERAGE","box edge interval needs distinct adjacent physical faces");
            std::sort(directions.begin(),directions.end());
            room();relation(3);
            data_.curves.push_back({{std::move(chart)},{points[0],points[1]},std::move(directions)});
            data_.points[points[0]].physical=true;data_.points[points[1]].physical=true;
        }
    }

    void collect_physical_edges(){
        if(original_)require(original_->maximum_edges>=12,"BOUNDARY_EDGE_BUDGET",
            "twelve original physical box edges are required before starting their analyses");
        for(int axis=0;axis<3;++axis)for(int b=0;b<2;++b)for(int c=0;c<2;++c){
            physical_edge(axis,(axis+1)%3,(axis+2)%3,b,c);
        }
        out_.failed_edge.reset();
    }

    bool parameter_changes(const Arc& arc,int axis){
        if(arc.chart.axis==axis)return true;
        const auto& source=curves_.pieces[std::get<std::size_t>(arc.chart.source)];
        auto changed=require_joint(kernel_.swap_arc(source.arc),metrics_);
        const auto* swapped=std::get_if<JointArcTransport>(&changed);
        if(!swapped)return false;
        auto axes=source.plane->chart.axes;
        if(source.swapped)std::swap(axes[0],axes[1]);
        return axes[swapped->swapped.vertical?0:1]==axis;
    }

    bool regular_at_end(const Arc& arc,std::size_t end,int axis){
        if(arc.wall_line&&axis==3-int(arc.plane/2)-arc.chart.axis)return true;
        const auto& piece=curves_.pieces[std::get<std::size_t>(arc.chart.source)];
        if(piece.wall_banks)return false;
        const auto& root=piece.roots[piece.roots[0]?0:1].value();
        const auto& owner=*CellAccess::owned(root.surface_support);
        auto strict=[&](const FunctionRange& range){
            return range.domain==Domain::Valid&&range.smoothness==Smoothness::Smooth&&range.derivative&&
                ((*range.derivative)[axis].lower>0||(*range.derivative)[axis].upper<0);
        };
        if(strict(*owner.range))return true;
        auto p=require_joint(locate_adaptive_curve_end_with_work(piece,end==1,"1e-24",work_),metrics_);
        Box enclosure;
        for(int a=0;a<3;++a)enclosure[a]=outward(Rational(p.lower[a]),Rational(p.upper[a]));
        proof();charge_evaluation();auto evaluator=owner.prepared->make_workspace();
        auto range=evaluator.evaluate(owner.request.source,enclosure);
        if(!range){
            if(!range.diagnostics.empty()){
                const auto& cause=range.diagnostics.front();fail(cause.code,cause.message,cause.location);
            }
            return false;
        }
        return strict(*range.value);
    }

    bool regular_same_side(Side first,Side second){
        const auto& a=curves_.pieces[std::get<std::size_t>(arcs_[first.curve].chart.source)];
        const auto& b=curves_.pieces[std::get<std::size_t>(arcs_[second.curve].chart.source)];
        if(a.whole_zero_line||b.whole_zero_line||first.end!=second.end||a.plane->chart.axes!=b.plane->chart.axes||a.swapped!=b.swapped||
           a.arc.vertical||b.arc.vertical)return false;
        const auto endpoint=first.end?JointArcEnd::Upper:JointArcEnd::Lower;
        const auto side=first.end?JointGermSide::Left:JointGermSide::Right;
        const auto& point=a.arc.endpoints[first.end];
        if(require_joint(kernel_.compare_same_side_germs(a.arc,endpoint,b.arc,endpoint,point,side),metrics_)==0)
            return false;
        const auto shared=require_joint(kernel_.certify_common_regular_carrier(a.arc,endpoint,b.arc,endpoint,point),metrics_);
        if(shared.state!=JointRegularityState::ProvenRegular)return false;
        const auto local=*shared.nonzero_partial_axis;
        const auto derivative=a.plane->chart.axes[a.swapped?1-local:local];
        return regular_at_end(arcs_[first.curve],first.end,derivative)&&
               regular_at_end(arcs_[second.curve],second.end,derivative);
    }

    bool certify_continuation(std::size_t point_id){
        const auto& point=data_.points[point_id];
        const auto& sides=incidence_[point_id];
        if(point.physical)return false;
        require(point.physical_planes&&(point.physical_planes&(point.physical_planes-1))==0&&sides.size()==2,
            "ADAPTIVE_MOTHER_POINT_STAR","unretained shell cut needs exactly two original arc occurrences on one physical plane");
        const auto first=sides[0],second=sides[1];
        const auto& a=arcs_[first.curve];const auto& b=arcs_[second.curve];
        require(a.plane==b.plane&&a.faces.size()==b.faces.size(),"ADAPTIVE_MOTHER_POINT_STAR","artificial curve cut must preserve physical carrier and face star");
        const int entering=first.end?1:-1,leaving=second.end?-1:1;
        for(std::size_t i=0;i<a.faces.size();++i){
            charge_node();
            require(a.faces[i].first==b.faces[i].first&&a.faces[i].second*entering==b.faces[i].second*leaving,
                "ADAPTIVE_MOTHER_POINT_STAR","same original face and its co-normal must continue at an artificial cut");
        }
        const auto& u=curves_.pieces[std::get<std::size_t>(a.chart.source)];
        const auto& v=curves_.pieces[std::get<std::size_t>(b.chart.source)];
        if(u.wall_banks||v.wall_banks){
            require(u.wall_banks&&v.wall_banks&&u.wall_banks->normal==v.wall_banks->normal&&
                    u.plane->chart.axes==v.plane->chart.axes&&u.swapped==v.swapped,
                    "ADAPTIVE_BANK_CONTINUATION","need two like oriented wall-bank charts");
            auto endpoint=[](auto side){return side.end?JointArcEnd::Upper:JointArcEnd::Lower;};
            const auto regular=require_joint(kernel_.certify_common_regular_carrier(u.arc,endpoint(first),
                v.arc,endpoint(second),u.arc.endpoints[first.end]),metrics_);
            require(regular.state==JointRegularityState::ProvenRegular&&regular.nonzero_partial_axis,
                    "ADAPTIVE_BANK_CARRIER","bank germs need the same regular reduced carrier");
            const int k=*regular.nonzero_partial_axis;
            const int axis=u.plane->chart.axes[u.swapped?k:1-k];
            const auto left=a.chart.points[1-first.end],right=b.chart.points[1-second.end];
            const int p=order_roots(data_.points[left].coordinates[axis],point.coordinates[axis],kernel_,metrics_);
            const int q=order_roots(data_.points[right].coordinates[axis],point.coordinates[axis],kernel_,metrics_);
            require(p*q==-1&&parameter_changes(a,axis)&&parameter_changes(b,axis),
                    "ADAPTIVE_BANK_HALVES","the two tangent charts need opposite regular half-germs");
            proof();return true;
        }
        for(int axis=0;axis<3;++axis)if(axis!=int(a.plane/2)){
            const auto left=a.chart.points[1-first.end],right=b.chart.points[1-second.end];
            const int p=order_roots(data_.points[left].coordinates[axis],point.coordinates[axis],kernel_,metrics_);
            const int q=order_roots(data_.points[right].coordinates[axis],point.coordinates[axis],kernel_,metrics_);
            const auto transverse=3-axis-static_cast<int>(a.plane/2);
            if(p*q==-1&&parameter_changes(a,axis)&&parameter_changes(b,axis)&&regular_at_end(a,first.end,transverse)){
                proof();return true;
            }
        }
        if(regular_same_side(first,second)){proof();return true;}
        fail("ADAPTIVE_MOTHER_HALF_GERMS","two actual curve occurrences need distinct halves of one smooth original wall curve","adaptive mother skeleton");
    }

    void make_curves(){
        std::vector<bool> continuation;
        charge_record(data_.points.size());continuation.reserve(data_.points.size());
        for(std::size_t i=0;i<data_.points.size();++i){
            const auto& ports=incidence_[i];
            if(ports.empty())out_.failed_curve.reset();
            else out_.failed_curve=std::get<std::size_t>(arcs_[ports.front().curve].chart.source);
            charge_node();continuation.push_back(certify_continuation(i));
        }
        out_.failed_curve.reset();
        charge_record(arcs_.size());
        std::vector<bool> consumed(arcs_.size());
        for(std::size_t i=0;i<arcs_.size();++i){
            out_.failed_curve=std::get<std::size_t>(arcs_[i].chart.source);
            charge_node();if(consumed[i])continue;
            // Walk backward to the actual physical endpoint, or return to the
            // seed for a genuinely closed component. No endpoint is invented.
            Side start{i,0};
            for(std::size_t step=0;step<=arcs_.size();++step){
                out_.failed_curve=std::get<std::size_t>(arcs_[start.curve].chart.source);
                charge_node();const auto p=arcs_[start.curve].chart.points[start.end];
                if(!continuation[p])break;
                const auto& pair=incidence_[p];
                const auto back=pair[0].curve==start.curve?pair[1]:pair[0];
                if(back.curve==i){start={i,0};break;}
                start={back.curve,1-back.end};
                require(step<arcs_.size(),"ADAPTIVE_MOTHER_ARC_CHAIN","curve cannot traverse a non-closing source chain");
            }
            publish_curve(start,continuation,consumed);
        }
        out_.failed_curve.reset();
    }

    void publish_curve(Side start,const std::vector<bool>& continuation,std::vector<bool>& consumed){
        auto side=start;
        AdaptiveMotherCurve result;
        const auto& initial=arcs_[start.curve];
        out_.failed_curve=std::get<std::size_t>(initial.chart.source);
        const auto first=initial.chart.points[start.end];
        if(!continuation[first]){relation();result.ends.push_back(first);}
        for(const auto& [face,sign]:initial.faces){relation();result.face_directions.emplace_back(face,start.end?-sign:sign);}
        for(std::size_t step=0;step<=arcs_.size();++step){
            out_.failed_curve=std::get<std::size_t>(arcs_[side.curve].chart.source);
            charge_node();
            require(!consumed[side.curve],"ADAPTIVE_MOTHER_ARC_CHAIN","true native chart may appear in only one physical curve");
            consumed[side.curve]=true;
            const auto& a=arcs_[side.curve];
            const auto finish=a.chart.points[1-side.end];
            relation(1+a.chart.original.size());
            auto chart=a.chart;chart.direction=side.end?-1:1;
            result.charts.push_back(std::move(chart));
            for(std::size_t i=0;i<a.faces.size();++i){
                charge_node();
                require(a.faces[i].first==result.face_directions[i].first&&
                        a.faces[i].second*result.charts.back().direction==result.face_directions[i].second,
                    "ADAPTIVE_MOTHER_ARC_CHAIN","actual oriented boundary use changed under certified transport");
            }
            if(!continuation[finish]){relation();result.ends.push_back(finish);break;}
            const auto& pair=incidence_[finish];
            side=pair[0].curve==side.curve?pair[1]:pair[0];
            if(side.curve==start.curve){
                require(result.ends.empty()&&finish==first&&side.end==start.end,
                    "ADAPTIVE_MOTHER_ARC_CHAIN","only the same true source occurrence closes this curve");
                break;
            }
            require(step<arcs_.size(),"ADAPTIVE_MOTHER_ARC_CHAIN","finite physical curve failed to terminate");
        }
        require(result.ends.empty()||result.ends.size()==2,"ADAPTIVE_MOTHER_ARC_CHAIN","finite curve needs two true ends or proven closure");
        const auto& first_chart=result.charts.front();
        const auto first_piece=std::get<std::size_t>(first_chart.source);
        if(curves_.pieces[first_piece].wall_banks){
            relation();
            data_.bank_curves.push_back(data_.curves.size());
        }
        room();data_.curves.push_back(std::move(result));
    }

    std::pair<std::size_t,std::size_t> end_pair(std::size_t index,int direction){
        const auto& ends=data_.curves[index].ends;
        return direction>0?std::make_pair(ends[0],ends[1]):std::make_pair(ends[1],ends[0]);
    }

    void make_cycles(){
        charge_record(faces_.faces.size());
        data_.cycles.resize(faces_.faces.size());
        std::vector<std::vector<std::pair<std::size_t,int>>> attachments(faces_.faces.size());
        charge_record(faces_.faces.size());
        for(std::size_t i=0;i<data_.curves.size();++i)for(const auto& entry:data_.curves[i].face_directions){
            charge_node();relation();attachments[entry.first].emplace_back(i,entry.second);
        }
        for(std::size_t face=0;face<attachments.size();++face){
            out_.failed_face=face;
            charge_node();cycles(face,attachments[face]);
        }
        out_.failed_face.reset();
    }

    // A strict fiber on the complete original cell makes this connected EB
    // a graph. Its projection is a bounded planar region. A cycle reaching
    // the projection box belongs to its exterior boundary. Any other cycle
    // must be a separate closed trim on the interior of one end cap.
    bool projected_holes(std::vector<AdaptiveMotherCycle>& cycles){
        const auto& cell=cover().nodes().front().attempt.partition;
        if(!cell||cell->completeness()!=LineCompleteness::Complete||!cell->monotonicity())return false;
        const auto& fiber=*cell->monotonicity();
        if(!(fiber.derivative.lower>0||fiber.derivative.upper<0))return false;
        const unsigned caps=3u<<(2*fiber.axis);
        std::optional<std::size_t> outer;
        for(std::size_t i=0;i<cycles.size();++i){
            charge_node();
            unsigned planes=0;
            for(const auto& edge:cycles[i].edges){
                for(const auto& chart:data_.curves[edge.first].charts)for(auto id:chart.points){
                    charge_node();
                    planes|=data_.points[id].physical_planes;
                }
            }
            if(planes&~caps){
                if(outer)return false;
                outer=i;
            }else{
                if(!planes||(planes&(planes-1))||cycles[i].edges.size()!=1||
                   !data_.curves[cycles[i].edges.front().first].ends.empty())return false;
            }
        }
        if(!outer)return false;
        proof();
        for(std::size_t i=0;i<cycles.size();++i)cycles[i].inner=i!=*outer;
        return true;
    }

    // A definite quadratic with a nonempty regular surface is an affine
    // image of a sphere. A connected piece with disjoint simple boundary
    // cycles therefore has genus zero. Projecting from the complementary
    // disk at any one cycle makes it the outer boundary. Prefer the one
    // meeting box edges, preserving the actual oriented curve uses.
    bool ellipsoid_cycles(std::vector<AdaptiveMotherCycle>& cycles){
        if(!data_.isolated.empty())return false;
        auto domain=certify_quadratic_domain(cover().definition(),cover().request().faces.source,work_);
        if(!domain||!definite_quadratic(*domain))return false;
        std::size_t outer=0;
        std::set<std::size_t> seen;
        for(std::size_t i=0;i<cycles.size();++i){
            for(const auto& edge:cycles[i].edges){
                charge_node();
                const auto& curve=data_.curves[edge.first];
                if(curve.ends.empty()){
                    if(cycles[i].edges.size()!=1)return false;
                    continue;
                }
                // A vertex may have only one outgoing use over all loops.
                charge_record();
                if(!seen.insert(end_pair(edge.first,edge.second).first).second)return false;
            }
            if(cycles[i].edges.size()>cycles[outer].edges.size())outer=i;
        }
        proof();
        for(std::size_t i=0;i<cycles.size();++i)cycles[i].inner=i!=outer;
        return true;
    }

    void cycles(std::size_t face,const std::vector<std::pair<std::size_t,int>>& arcs){
        std::map<std::size_t,std::size_t> outgoing;
        for(std::size_t i=0;i<arcs.size();++i){
            charge_node();const auto [curve,direction]=arcs[i];
            if(data_.curves[curve].ends.empty())continue;
            relation();
            require(outgoing.emplace(end_pair(curve,direction).first,i).second,
                "ADAPTIVE_MOTHER_FACE_SECTOR","this actual physical face needs a unique oriented outgoing sector at each vertex");
        }
        charge_record(arcs.size());
        std::vector<bool> used(arcs.size());
        auto& result=data_.cycles[face];
        for(std::size_t i=0;i<arcs.size();++i){
            charge_node();if(used[i])continue;
            AdaptiveMotherCycle cycle;
            std::size_t at=i;
            for(std::size_t step=0;step<=arcs.size();++step){
                charge_node();require(!used[at],"ADAPTIVE_MOTHER_FACE_CYCLE","each actual oriented use must appear in one cycle");
                used[at]=true;relation();cycle.edges.push_back(arcs[at]);
                const auto [curve,direction]=arcs[at];
                if(data_.curves[curve].ends.empty())break;
                const auto end=end_pair(curve,direction).second;
                auto found=outgoing.find(end);
                require(found!=outgoing.end(),"ADAPTIVE_MOTHER_FACE_SECTOR","oriented physical face cycle has a missing outgoing branch");
                at=found->second;
                if(at==i)break;
                require(step<arcs.size(),"ADAPTIVE_MOTHER_FACE_CYCLE","finite physical face cycle failed to close");
            }
            relation();result.push_back(std::move(cycle));
        }
        if(result.size()<=1)return;
        if(!faces_.faces[face].physical_plane&&(projected_holes(result)||ellipsoid_cycles(result)))return;
        std::optional<std::size_t> outer;
        for(std::size_t i=0;i<result.size();++i){
            bool box_edge=false;
            for(const auto& [c,dir]:result[i].edges){
                (void)dir;charge_node();
                box_edge|=std::holds_alternative<AdaptiveMotherLineChart>(data_.curves[c].charts.front().source);
            }
            if(box_edge){require(!outer,"ADAPTIVE_MOTHER_CYCLE_HOLE","need one certified exterior cycle");outer=i;}
        }
        const auto wall=faces_.faces[face].physical_plane;
        require(outer&&wall,"ADAPTIVE_MOTHER_CYCLE_HOLE","multiple cycles need a connected physical wall and one outer cycle reaching the box boundary");
        for(std::size_t i=0;i<result.size();++i)if(i!=*outer){
            const auto& ring=result[i].edges;
            require(ring.size()==1,"ADAPTIVE_MOTHER_CYCLE_HOLE","a hole inside the box wall needs one exact closed boundary");
            const auto& curve=data_.curves[ring.front().first];
            require(curve.ends.empty(),"ADAPTIVE_MOTHER_CYCLE_HOLE","the box boundary cannot touch an inner loop");
            for(const auto& chart:curve.charts)for(auto point:chart.points){
                charge_node();
                require(data_.points[point].physical_planes==(1u<<*wall),"ADAPTIVE_MOTHER_CYCLE_HOLE",
                    "each inner loop chart must stay on the same wall off the physical box edges");
            }
            result[i].inner=true;
        }
    }
};
}

void register_shared_tensor_edges(const CheckedDefinition& definition,const FaceAssemblyCell& cell,
    AdaptiveMotherEdgeInventory& inventory,AnalysisWork& work){
    const auto& request=cell.partition.request();
    for(int axis=0;axis<3;++axis)for(int b=0;b<2;++b)for(int c=0;c<2;++c){
        const auto first=(axis+1)%3,second=(axis+2)%3;
        std::array<int,3> side{};side[first]=b;side[second]=c;
        const auto key=physical_edge_key(cell.key,axis,side);
        LineBinding binding{axis,{},request.lower[axis],request.upper[axis]};
        binding.fixed[first]=b?request.upper[first]:request.lower[first];
        binding.fixed[second]=c?request.upper[second]:request.lower[second];
        charge_node();
        shared_physical_edge(definition,key,{{request.source},std::move(binding),remaining_line_budget(work)},inventory,work);
    }
}

Result<AdaptiveMotherSkeletonOutcome> build_adaptive_mother_skeleton_with_work(
    const AdaptiveMotherFacesOutcome& faces,const AdaptiveCurveOutcome& curves,const MotherTopologyRequest& request,AnalysisWork& work,
    const BoundaryPreparationRequest* original,AdaptiveMotherEdgeInventory* shared_edges){
    const auto before=work.used;
    AdaptiveMotherSkeletonOutcome out;
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        out.skeleton=Skeleton(faces,curves,request.limits,work,out,original,shared_edges).build();
    }catch(const Failure& e){out.diagnostics.push_back(subblock_diagnostic(work,e.diagnostic));}
    out.consumption=difference(work.used,before);
    return success(std::move(out));
}
}

// 2026-12-26 18:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)
