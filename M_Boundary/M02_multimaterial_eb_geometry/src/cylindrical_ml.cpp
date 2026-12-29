// SPDX-License-Identifier: GPL-3.0-only
#include <algoplasma/geometry/cylindrical_ml.hpp>
#include "boundary_preparation_detail.hpp"
#include "cylindrical_channel_detail.hpp"
#include "cylindrical_height_detail.hpp"
#include "cylindrical_height_profile_detail.hpp"
#include "cylindrical_quadric.hpp"
#include "cylindrical_height_arithmetic.hpp"
#include "cylindrical_ml_detail.hpp"
#include "cylindrical_ml_refinement_detail.hpp"
#include "cylindrical_numeric_detail.hpp"
#include "cylindrical_public_detail.hpp"
#include "cylindrical_skeleton_detail.hpp"
#include "finite_direction_query_detail.hpp"
#include "implicit_topology_detail.hpp"
#include <algorithm>
#include <limits>
#include <map>

namespace algoplasma::geometry::implicit::detail {

struct CylindricalMLConnectionData {
    ImplicitTopologySnapshot coarse,fine;
    std::vector<CylindricalMLInterfacePiece> pieces;
    std::array<std::vector<std::vector<std::size_t>>,2> by_fragment;
    AnalysisConsumption used;
};

struct CylindricalMLWindowProofChain::Data {
    CylindricalMLConnection connection;
    std::vector<CylindricalMLConnection> adjacent;
    std::vector<std::vector<std::size_t>> predecessors; ///< Piece in adjacency i+1 to its owner in adjacency i.
    AnalysisConsumption used;
};

namespace {
using Offset=std::array<std::size_t,3>;
using Span=std::array<Rational,2>;
constexpr std::size_t radial=0,angular=1,axial=2;
constexpr std::size_t no_target=std::numeric_limits<std::size_t>::max();
constexpr const char* location="cylindrical ML interface";

void require(bool condition,const char* code,const char* message,const std::string& where=location){
    if(!condition)fail(code,message,where);
}
template<class T>T checked(Result<T> result){
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}
const CylindricalTopologyBackend& backend(const ImplicitTopologySnapshot& graph){
    const auto* result=std::get_if<CylindricalTopologyBackend>(&ImplicitTopologyAccess::get(graph).input->backend);
    require(result&&result->geometry,"CYLINDRICAL_ML_BACKEND","requires a published cylindrical source snapshot");
    return *result;
}
enum class HeightDonorShape {Axisymmetric,Diameter,Chord,CompleteEnd};
struct Level {
    const ImplicitTopologySnapshot& graph;
    const CylindricalTopologyBackend& topology;
    const CylindricalGrid& grid;
    explicit Level(const ImplicitTopologySnapshot& graph):
        graph(graph),topology(backend(graph)),grid(cylindrical_host_grid(*topology.geometry)){}
    const CylindricalPureTopology* material()const noexcept{
        const auto* data=std::get_if<std::shared_ptr<const CylindricalPureTopology>>(&topology.geometry->geometry);
        return data?data->get():nullptr;
    }
    bool has_height()const noexcept{
        const auto* data=material();
        return data&&data->height;
    }
    bool has_angular_height()const noexcept{
        const auto* data=material();
        return data&&data->height&&data->height->proof.angular;
    }
    bool has_chord_height()const noexcept{
        const auto* data=material();
        return data&&data->height&&data->height->proof.chord;
    }
    const CylindricalPureTopology& donors(const std::string& where,bool allow_height=false,
        HeightDonorShape shape=HeightDonorShape::Axisymmetric)const{
        const auto* data=material();
        require(data&&!data->angular&&!data->aligned&&(!data->height||allow_height),"CYLINDRICAL_ML_SUPPORT",
            "this interface requires native pure or orthogonal material-channel donors",where);
        const auto& input=ImplicitTopologyAccess::get(graph).input->definition;
        const auto& owner=SupportAccess::definition(input);
        require(&SupportAccess::definition(data->definition)==&owner&&
            (!data->channel||&SupportAccess::definition(data->channel->proof.definition)==&owner),
            "CYLINDRICAL_ML_DEFINITION","finite donors must belong to the original checked source of this snapshot",where);
        if(data->height){
            const auto& proof=data->height->proof;
            require(&SupportAccess::definition(proof.definition)==&owner,"CYLINDRICAL_ML_DEFINITION",
                "height donors must belong to the original checked source of this snapshot",where);
            if(shape==HeightDonorShape::Diameter)
                require(proof.angular&&!proof.chord&&!proof.radial,"CYLINDRICAL_ML_SUPPORT",
                    "angular height donors require the certified cap diameter",where);
            else if(shape==HeightDonorShape::Chord)
                require(proof.chord&&!proof.angular&&!proof.radial,"CYLINDRICAL_ML_SUPPORT",
                    "offset cap donors require certified finite chord components",where);
            else if(shape!=HeightDonorShape::CompleteEnd)require(cylindrical_height_is_axisymmetric(proof),"CYLINDRICAL_ML_SUPPORT",
                "cached height donors require a certified axisymmetric height law",where);
        }
        return *data;
    }
};
std::size_t row(const Offset& offset,const Offset& shape){
    return (offset[radial]*shape[angular]+offset[angular])*shape[axial]+offset[axial];
}
Offset parent(const Offset& fine,const Offset& ratio){
    return {fine[radial]/ratio[radial],fine[angular]/ratio[angular],fine[axial]/ratio[axial]};
}
Rational edge(const CylindricalGrid& grid,std::size_t axis,std::size_t i){
    if(axis==radial)return cylindrical_rational_value(grid.radial_edges.at(i));
    if(axis==axial)return cylindrical_rational_value(grid.axial_edges.at(i));
    return Rational(static_cast<unsigned long>(i))/Rational(static_cast<unsigned long>(grid.shape[angular]));
}
void check_source_quota(const Level& level,const MaterialTopologyLimits& limits){
    require(level.grid.cells.size()<=limits.maximum_cells&&level.graph.fragments().size()<=limits.maximum_fragments,
        "CYLINDRICAL_ML_BUDGET","source host cells or fragments exceed the connection limits",level.grid.request.id);
}
void check_cells(const Level& level,const MaterialTopologyLimits& limits){
    check_source_quota(level,limits);
    const auto& grid=level.grid;
    const auto& published=level.graph.cells();
    for(std::size_t i=0;i<grid.cells.size();++i){
        charge_node();
        if(i>=published.size()||!(published[i].cell==grid.cells[i].key))
            fail("CYLINDRICAL_ML_NEED_SOURCE_DATA","source snapshot is missing the actual host cell at this position",
                cell_address(grid.cells[i].key));
    }
    require(grid.cells.size()==published.size(),"CYLINDRICAL_ML_HOST_CELLS",
        "source snapshot includes cells outside its certified host layout",grid.request.id);
}
void validate_nesting(const CylindricalGrid& coarse,const CylindricalGrid& fine,const Offset& ratio,
    const MaterialTopologyLimits& limits,bool allow_equal_resolution=false){
    const auto a=coarse.request.layer,b=fine.request.layer;
    require(!a.mg&&!b.mg&&b.ml>a.ml&&b.ml-a.ml==1,"CYLINDRICAL_ML_LAYERS",
        "host grids must be adjacent physical ML layers at MG0",fine.request.id);
    require(coarse.cells.size()<=limits.maximum_cells&&fine.cells.size()<=limits.maximum_cells,
        "CYLINDRICAL_ML_BUDGET","host cell count exceeds the connection limits",fine.request.id);
    require(allow_equal_resolution||std::any_of(ratio.begin(),ratio.end(),[](auto n){return n>1;}),"CYLINDRICAL_ML_RATIO",
        "at least one direction must refine",fine.request.id);
    for(std::size_t axis=0;axis<ratio.size();++axis){
        charge_node();
        const auto count=ratio[axis];
        const auto children=fine.shape[axis];
        require(count&&children%count==0&&children/count==coarse.shape[axis],"CYLINDRICAL_ML_RATIO",
            "host axis size does not match the declared positive integer refinement ratio",
            fine.request.id+"/axis "+std::to_string(axis));
        if(axis==angular)continue; // Both owners already certified the same full turn and seam.
        for(std::size_t i=0;i<=coarse.shape[axis];++i){
            charge_comparison();
            require(edge(coarse,axis,i)==edge(fine,axis,i*count),"CYLINDRICAL_ML_ALIGNMENT",
                "fine knots do not coincide with the actual coarse host knots",
                fine.request.id+"/axis "+std::to_string(axis)+"/knot "+std::to_string(i*count));
        }
    }
}
void validate(const Level& coarse,const Level& fine,const Offset& ratio,const MaterialTopologyLimits& limits,bool allow_equal_resolution){
    validate_nesting(coarse.grid,fine.grid,ratio,limits,allow_equal_resolution);
    const auto& c=cylindrical_definition(*coarse.topology.geometry);
    const auto& f=cylindrical_definition(*fine.topology.geometry);
    require(&SupportAccess::definition(c)==&SupportAccess::definition(f),"CYLINDRICAL_ML_DEFINITION",
        "source snapshots must share one checked original definition",fine.grid.request.id);
    const auto& ca=coarse.topology.request;
    const auto& fb=fine.topology.request;
    require(ca.geometry_version==fb.geometry_version&&ca.version==fb.version,"CYLINDRICAL_ML_VERSION",
        "source snapshots must share geometry and topology versions",fine.grid.request.id);
    check_cells(coarse,limits);
    check_cells(fine,limits);
}
std::size_t inventory_row(const CylindricalGrid& grid,const FineCellPresence& entry){
    Offset offset;
    for(std::size_t a=0;a<offset.size();++a){
        charge_comparison();
        const auto first=grid.request.first_cell[a];
        // The frozen native layout has already validated this signed range.
        if(entry.index[a]<first||entry.index[a]>=first+static_cast<std::int64_t>(grid.shape[a]))
            fail("CYLINDRICAL_ML_CHILD_SCOPE","fine validity row is outside the host allocation",
                cell_address({grid.request.id,grid.request.version,grid.request.layer,entry.index}));
        offset[a]=static_cast<std::size_t>(entry.index[a]-first);
    }
    return row(offset,grid.shape);
}
std::vector<std::size_t> coverage(const CylindricalGrid& coarse,const CylindricalGrid& fine,const CylindricalMLCoverageView& view,
    const MaterialTopologyLimits& limits,CylindricalMLCoverageBands* bands=nullptr){
    require(view.fine_inventory.size()<=limits.maximum_cells,"CYLINDRICAL_ML_BUDGET",
        "fine validity inventory exceeds its quota",fine.request.id);
    charge_record(fine.cells.size());
    charge_record(coarse.cells.size());
    std::vector<bool> declared(fine.cells.size(),false);
    std::vector<std::size_t> counts(coarse.cells.size(),0);
    for(const auto& entry:view.fine_inventory){
        charge_node();
        const auto i=inventory_row(fine,entry);
        if(declared[i])fail("CYLINDRICAL_ML_CHILD_DUPLICATE","fine validity row is duplicated",cell_address(fine.cells[i].key));
        declared[i]=true;
        if(entry.effective)++counts[row(parent(fine.cells[i].offset,view.refinement_ratio),coarse.shape)];
    }
    const auto child_count=fine.cells.size()/coarse.cells.size();
    const auto radial_stride=counts.size()/coarse.shape[radial];
    struct Sections {
        bool uniform=true;
        CylindricalMLBand envelope{0,0};
        std::size_t cuts=0;
    };
    Sections radial_sections,axial_sections;
    const auto observe=[&](Sections& section,std::size_t row,std::size_t stride,std::size_t anchor,std::size_t k,bool full){
        section.uniform&=full==(counts[anchor]!=0);
        if(row!=anchor)return;
        if(k) section.cuts+=full!=(counts[anchor-stride]!=0);
        if(full){
            if(section.envelope.empty())section.envelope.lower=k;
            section.envelope.upper=k+1;
        }
    };
    if(bands){
        *bands={};
        bands->full=true;
    }
    for(std::size_t i=0;i<counts.size();++i){
        charge_node();
        if(counts[i]&&counts[i]!=child_count)
            fail("CYLINDRICAL_ML_PARTIAL_COVERAGE","a covered parent must have all of its actual fine children",
                cell_address(coarse.cells[i].key));
        if(bands){
            // Native host order is (r, phi, z). Use the first cell in each
            // section as its anchor while validating every actual parent.
            const auto& offset=coarse.cells[i].offset;
            const bool full=counts[i]!=0;
            bands->any|=full;
            bands->full&=full;
            observe(radial_sections,i,radial_stride,offset[radial]*radial_stride,offset[radial],full);
            observe(axial_sections,i,1,offset[axial],offset[axial],full);
        }
    }
    if(bands){
        // A changing inventory uniform in one kind of section cannot be
        // uniform in the other. Zero or one cut uses the original assembler.
        if(radial_sections.uniform&&radial_sections.cuts)
            *bands={radial,radial_sections.envelope,radial_sections.cuts,true,false};
        if(axial_sections.uniform&&axial_sections.cuts)
            *bands={axial,axial_sections.envelope,axial_sections.cuts,true,false};
    }
    return counts;
}

struct Rectangle {Span u,v;};

// Ranks are only comparison coordinates in the union of the finer host's
// native rays and the two original diameter rays. No angle or area is
// represented by the numerical distance between ranks.
struct AngularOpeningOrder {
    const CylindricalHeightAngularPartition& partition;
    std::vector<std::size_t> ranks;
    Span span(CylindricalHeightSpan knots)const{
        const auto rank=[&](std::size_t row){return static_cast<unsigned long>(ranks.empty()?row:ranks.at(row));};
        return {Rational(rank(knots.lower)),Rational(rank(knots.upper))};
    }
    Span sector(std::size_t row)const{
        const auto& bounds=partition.sectors.at(row);
        return span({bounds.first,bounds.last});
    }
};
std::array<std::size_t,2> diameter_rays(const CylindricalHeightAngularPartition& partition,const std::string& where){
    std::array<std::size_t,2> rays{no_target,no_target};
    for(const auto& sector:partition.sectors)for(std::size_t side=0;side<sector.bands.size();++side){
        charge_node();
        const auto start=sector.bands[side];
        if(!start||!partition.knots.at(*start).on_interface)continue;
        require(rays[side]==no_target,"CYLINDRICAL_ML_SUPPORT",
            "the angular height proof has more than one ray entering the same strict half of the cap",where);
        rays[side]=*start;
    }
    require(rays[0]!=no_target&&rays[1]!=no_target&&rays[0]!=rays[1],"CYLINDRICAL_ML_SUPPORT",
        "the angular height proof needs two distinct oriented diameter rays",where);
    return rays;
}
std::array<AngularOpeningOrder,2> axial_opening_orders(const Level& coarse,const Level& fine,std::size_t ratio,
    const std::string& where){
    require(coarse.has_angular_height()&&fine.has_angular_height(),"CYLINDRICAL_ML_SUPPORT",
        "both published hosts need the same certified cap diameter",where);
    const auto& c=coarse.donors(where,true,HeightDonorShape::Diameter).height->proof;
    const auto& f=fine.donors(where,true,HeightDonorShape::Diameter).height->proof;
    const auto& a=c.law;
    const auto& b=f.law;
    const auto linear=[](const CylindricalHeightLaw& law){
    return law.axial!=0&&law.axial_squared==0&&law.radial==0&&(law.x!=0||law.y!=0)&&
        law.radial_squared==0&&law.anisotropy==0&&law.xy==0;
    };
    charge_comparison();
    require(linear(a)&&linear(b)&&a.source==b.source&&a.axial==b.axial&&a.constant==b.constant&&a.x==b.x&&a.y==b.y&&
        coarse.grid.axial_edges.size()==3&&fine.grid.axial_edges.size()==3&&
        coarse.grid.axial_edges[1]==fine.grid.axial_edges[1]&&
        c.angular->sectors.size()==coarse.grid.shape[angular]&&f.angular->sectors.size()==fine.grid.shape[angular],
        "CYLINDRICAL_ML_SUPPORT","the actual coarse and fine angular proofs must share the same original physical diameter",where);
    const auto c_end=diameter_rays(*c.angular,where),f_end=diameter_rays(*f.angular,where);
    std::array<AngularOpeningOrder,2> orders{{{*c.angular,{}},{*f.angular,{}}}};
    auto& ranks=orders[0].ranks;
    charge_record(c.angular->knots.size()+1);
    ranks.reserve(c.angular->knots.size()+1);
    for(std::size_t i=0;i<c.angular->knots.size();++i){
        charge_node();
        const auto& knot=c.angular->knots[i];
        const auto native=knot.sector*ratio;
        const auto& first=f.angular->sectors.at(native);
        const auto& last=f.angular->sectors.at(native+ratio-1);
        auto rank=first.first; // Same physical native turn by exact grid nesting.
        if(knot.on_interface){
            // On one checked linear law each of the opposite rays enters a
            // different strict height half. This identifies the same actual
            // oriented ray whether a host inserts it or already has it.
            const auto side=c_end[0]==i?0u:1u;
            require(c_end[side]==i,"CYLINDRICAL_ML_SUPPORT","an original diameter ray has no strict outgoing side",where);
            if(knot.inserted_ray)rank=f_end[side];
            charge_comparison();
            require(rank==f_end[side]&&rank<last.last&&rank>=first.first&&(!knot.inserted_ray||rank>first.first),
                "CYLINDRICAL_ML_ALIGNMENT","the original diameter ray leaves its nested physical sector",where);
        }
        charge_comparison();
        require(ranks.empty()?rank==0:ranks.back()<rank,"CYLINDRICAL_ML_ALIGNMENT",
            "the nested angular proofs disagree on actual ray order",where);
        ranks.push_back(rank);
    }
    ranks.push_back(f.angular->knots.size()); // End of the turn, distinct from the start in interval order.
    return orders;
}

std::size_t tangential_axis(std::size_t axis,std::size_t tangent){
    if(tangent==0)return axis==radial?angular:radial;
    return axis==axial?angular:axial;
}
Rectangle rectangle(const CylindricalGrid& grid,const CylindricalFace& face,bool squared_radius=false,
    const AngularOpeningOrder* order=nullptr){
    charge_record(4);
    const auto axis=static_cast<std::size_t>(face.key.axis);
    const auto u=tangential_axis(axis,0),v=tangential_axis(axis,1);
    const auto i=face.tangential_cells[0],j=face.tangential_cells[1];
    Rectangle span{{edge(grid,u,i),edge(grid,u,i+1)},order?order->sector(j):Span{edge(grid,v,j),edge(grid,v,j+1)}};
    // The certified cap radii can be irrational; compare in the exact square coordinate.
    if(squared_radius&&u==radial)
        for(auto& r:span.u)r=r*r;
    return span;
}
bool contains(const Rectangle& outer,const Rectangle& inner){
    charge_comparison();
    return outer.u[0]<=inner.u[0]&&inner.u[1]<=outer.u[1]&&outer.v[0]<=inner.v[0]&&inner.v[1]<=outer.v[1];
}
bool overlaps(const Rectangle& a,const Rectangle& b){
    charge_comparison();
    return a.u[0]<b.u[1]&&b.u[0]<a.u[1]&&a.v[0]<b.v[1]&&b.v[0]<a.v[1];
}
void cover_once(const Rectangle& target,const std::vector<const Rectangle*>& tiles,const std::string& where){
    charge_record(2);
    std::vector<Rational> cuts{target.u[0],target.u[1]};
    for(const auto* t:tiles){
        charge_node();
        require(t->u[0]<t->u[1]&&t->v[0]<t->v[1]&&contains(target,*t),"CYLINDRICAL_ML_COVERAGE",
            "an actual donor extends beyond its finite target or is degenerate",where);
        charge_record(2);
        cuts.insert(cuts.end(),t->u.begin(),t->u.end());
    }
    std::sort(cuts.begin(),cuts.end(),[](const auto& a,const auto& b){charge_comparison();return a<b;});
    cuts.erase(std::unique(cuts.begin(),cuts.end(),[](const auto& a,const auto& b){charge_comparison();return a==b;}),cuts.end());
    for(std::size_t i=1;i<cuts.size();++i){
        charge_node();
        std::vector<const Span*> intervals;
        for(const auto* t:tiles){
            charge_comparison();
            if(t->u[0]<=cuts[i-1]&&cuts[i]<=t->u[1]){
                charge_record();intervals.push_back(&t->v);
            }
        }
        std::sort(intervals.begin(),intervals.end(),[](auto a,auto b){charge_comparison();return *a<*b;});
        auto next=target.v[0];
        for(const auto* span:intervals){
            charge_comparison();
            require((*span)[0]==next,"CYLINDRICAL_ML_COVERAGE","actual donor tiles leave a hole or overlap",where);
            next=(*span)[1];
        }
        require(next==target.v[1],"CYLINDRICAL_ML_COVERAGE","actual donor tiles do not reach the opposite finite edge",where);
    }
}

struct Endpoint {
    const ImplicitFragmentRecord* fragment;
    const ImplicitIncidenceRecord* incidence;
    int grid_sigma;
};
struct Patch {
    Rectangle span;
    const ImplicitFaceRecord* donor;
    std::size_t piece,native_face;
    const SourceId* source;
    int orientation,tau;
    std::array<Endpoint,2> ends; // physical low to high, independent of original source sign
};
struct Target {
    std::size_t host,active_coarse;
    std::vector<Patch> coarse,fine;
};
Endpoint endpoint(const Level& level,const CylindricalPureTopology& data,const ImplicitFaceRecord& face,
    const CylindricalOccurrence& raw,const CylindricalOccurrence& host,std::size_t slot,const std::string& where,bool masked=false){
    const auto& side=face.sides[slot];
    require(side.fragment&&side.sigma==(slot==0?1:-1),"CYLINDRICAL_ML_SIDE",
        "formal donor side lacks its actual fragment or oriented incidence",where);
    const auto* body=checked(level.graph.fragment(*side.fragment));
    const auto* native=std::get_if<CylindricalVolumeRef>(&ImplicitTopologyAccess::get(body->volume).support);
    const auto& physical=level.grid.cells[host.cell].key;
    require(native&&native->owner.get()==level.topology.geometry.get()&&native->fragment==body->id.ordinal()&&
        (masked?checked(level.graph.cell(body->cell))->cell==physical:body->cell.ordinal()==host.cell)&&body->volume.scope().cell==physical,
        "CYLINDRICAL_ML_SIDE","donor fragment has a different physical host owner",where);
    if(data.channel){
        const auto& local=data.channel->fragments.at(body->id.ordinal());
        require(std::binary_search(local.cells.begin(),local.cells.end(),raw.cell,
            [](auto a,auto b){charge_comparison();return a<b;}),
            "CYLINDRICAL_ML_SIDE","donor fragment does not own the original material on this finite patch",where);
    }else require(data.fragments.at(body->id.ordinal()).cell==raw.cell,"CYLINDRICAL_ML_SIDE",
        "pure donor fragment does not own the original host cell",where);
    const ImplicitIncidenceRecord* use=nullptr;
    for(const auto& id:body->incidences){
        charge_node();
        const auto* current=checked(level.graph.incidence(id));
        if(current->face==face.id&&current->side==slot){
            require(!use&&current->fragment==body->id&&current->sigma==side.sigma,"CYLINDRICAL_ML_SIDE",
                "formal donor incidence is duplicated or inconsistent",where);
            use=current;
        }
    }
    require(use&&raw.sigma==host.sigma,"CYLINDRICAL_ML_SIDE","finite donor has no actual oriented occurrence",where);
    return {body,use,raw.sigma};
}
void restrict_height(Rectangle& span,const CylindricalHeightSupport& height,const CylindricalHeightFace& face,
    const CylindricalGrid& grid,const CylindricalFace& host,const std::string& where,const AngularOpeningOrder* order=nullptr){
    const auto& proof=height.proof;
    const auto axis=host.key.axis;
    const auto& law=proof.law;
    const auto whole=face.trim==CylindricalHeightTrim::Whole;
    require((axis==static_cast<int>(axial)||axis==static_cast<int>(radial))&&face.trim!=CylindricalHeightTrim::Surface,
        "CYLINDRICAL_ML_SUPPORT","cached height donors need an axial or radial grid-face interval",where);
    if(order){
        require(axis==static_cast<int>(axial)&&host.knot==1&&face.span&&*face.span&&
            face.span->upper<=order->partition.knots.size(),"CYLINDRICAL_ML_SUPPORT",
            "an angular donor must be a certified opening on the actual diameter cap",where);
        span.v=order->span(*face.span);
        return;
    }
    if(axis==static_cast<int>(axial)){
        if(proof.radial){
            require(face.span&&*face.span,"CYLINDRICAL_ML_SUPPORT","height cap lacks its certified radial square interval",where);
            const auto& knots=proof.radial->knots;
            span.u={knots.at(face.span->lower).radius_squared,knots.at(face.span->upper).radius_squared};
        }else require(whole,"CYLINDRICAL_ML_SUPPORT","height cap lacks a complete axial donor",where);
    }else if(!whole){
        // A fixed-radius side meets this axisymmetric height at one exact z.
        const auto z=[&]{
            if(proof.radial)return proof.radial->knots.at(proof.radial->host_radial_knots.at(host.knot)).height;
            const auto r=edge(grid,radial,host.knot);
            return -(law.constant+r*(law.radial+law.radial_squared*r))/law.axial;
        }();
        const bool below=face.trim==CylindricalHeightTrim::Below;
        charge_comparison();
        if(below)span.v[1]=std::min(span.v[1],z);
        else span.v[0]=std::max(span.v[0],z);
    }
}
Patch patch(const Level& level,const CylindricalPureTopology& data,const ImplicitFaceRecord& face,
    std::size_t ordinal,std::size_t host_row,std::size_t raw_row,int orientation,int tau,const SourceId* source,bool squared_radius,
    const AngularOpeningOrder* order,bool chord){
    const auto& host=level.grid.faces.at(host_row);
    const auto& raw=data.grid.faces.at(raw_row);
    const auto where=face_address(host.key);
    require(face.geometry.grid_face()&&*face.geometry.grid_face()==host.key&&raw.key.axis==host.key.axis&&
        edge(data.grid,raw.key.axis,raw.knot)==edge(level.grid,host.key.axis,host.knot),
        "CYLINDRICAL_ML_SUPPORT","native patch does not bind to the claimed physical host plane",where);
    const auto expected=source?FaceRole::MaterialInterface:FaceRole::OrdinaryChannel;
    require(face.role==expected&&(orientation==1||orientation==-1)&&(tau==1||tau==-1)&&
        (source||(orientation==1&&tau==1&&face.direction.axis==host.key.axis)),
        "CYLINDRICAL_ML_ROLE","donor role or its original/grid direction is inconsistent",where);
    const auto finite=face.geometry.finite_support().piece(ordinal);
    if(source){
        require(finite.source_count()==1&&finite.source(0).source()==*source&&finite.source(0).effective(),
            "CYLINDRICAL_ML_ROLE","embedded donor must retain its actual finite original source",where);
    }else{
        for(std::size_t i=0;i<finite.source_count();++i){
            charge_node();
            require(!finite.source(i).effective(),"CYLINDRICAL_ML_ROLE",
                "ordinary grid donor has an effective embedded source",where);
        }
    }
    auto extent=rectangle(data.grid,raw,squared_radius,order);
    // A chord's carrier is its enclosing host face. Its actual connected
    // support is certified separately by the native phase and component.
    if(data.height&&!chord)restrict_height(extent,*data.height,data.height->faces.at(face.id.ordinal()),data.grid,raw,where,order);
    require(contains(rectangle(level.grid,host,squared_radius,order),extent),"CYLINDRICAL_ML_SUPPORT",
        "finite native patch leaves its own host face",where);
    Patch out{std::move(extent),&face,ordinal,raw_row,source,orientation,tau,{}};
    for(std::size_t side=0;side<out.ends.size();++side){
        require(raw.occurrences[side]&&host.occurrences[side],"CYLINDRICAL_ML_NEED_SOURCE_DATA",
            "an internal ML face requires real geometry on both donor sides",where);
        out.ends[side]=endpoint(level,data,face,*raw.occurrences[side],*host.occurrences[side],
            orientation>0?side:1-side,where);
    }
    require((out.ends[0].fragment->material==out.ends[1].fragment->material)==!source,
        "CYLINDRICAL_ML_ROLE","donor's two actual materials do not agree with its physical role",where);
    return out;
}

std::vector<Target> targets(const Level& coarse,const std::vector<std::size_t>& covered,
    const MaterialTopologyLimits& limits,std::vector<std::size_t>& host_target){
    charge_record(coarse.grid.faces.size());
    host_target.assign(coarse.grid.faces.size(),no_target);
    std::vector<Target> out;
    for(std::size_t i=0;i<coarse.grid.faces.size();++i){
        charge_node();
        const auto& face=coarse.grid.faces[i];
        const auto& use=face.occurrences;
        if(!use[0]||!use[1])continue;
        const bool low=covered[use[0]->cell]!=0,high=covered[use[1]->cell]!=0;
        if(low==high)continue;
        require(out.size()<limits.maximum_faces,"CYLINDRICAL_ML_BUDGET","coarse interface face quota exhausted",
            face_address(face.key));
        host_target[i]=out.size();
        charge_record(3);
        out.push_back({i,low?1u:0u,{},{}});
    }
    return out;
}
std::vector<std::size_t> fine_targets(const Level& coarse,const Level& fine,const Offset& ratio,
    const std::vector<std::size_t>& coarse_targets){
    charge_record(fine.grid.faces.size());
    std::vector<std::size_t> result(fine.grid.faces.size(),no_target);
    for(std::size_t i=0;i<fine.grid.faces.size();++i){
        charge_node();
        const auto& face=fine.grid.faces[i];
        const auto& use=face.occurrences;
        if(!use[0]||!use[1]||face.knot%ratio[face.key.axis]!=0)continue;
        const auto low=row(parent(fine.grid.cells[use[0]->cell].offset,ratio),coarse.grid.shape);
        const auto high=row(parent(fine.grid.cells[use[1]->cell].offset,ratio),coarse.grid.shape);
        if(low==high)continue;
        const auto coarse_face=coarse.grid.cells[low].faces[2*face.key.axis+1];
        if(!coarse_face||coarse_targets[*coarse_face]==no_target)continue;
        const auto& expected=coarse.grid.faces[*coarse_face].occurrences;
        require(expected[0]&&expected[1]&&expected[0]->cell==low&&expected[1]->cell==high,
            "CYLINDRICAL_ML_ALIGNMENT","actual fine neighbours do not match the selected coarse interface",face_address(face.key));
        result[i]=coarse_targets[*coarse_face];
    }
    return result;
}
void collect(const Level& level,const std::vector<std::size_t>& host_target,std::vector<Target>& targets,
    bool fine,const MaterialTopologyLimits& limits,const std::string& location,bool cached_height,
    const AngularOpeningOrder* order,bool chord=false){
    const auto shape=chord?HeightDonorShape::Chord:(order?HeightDonorShape::Diameter:HeightDonorShape::Axisymmetric);
    const auto& data=level.donors(location,cached_height,shape);
    const auto& formal=level.graph.faces();
    const auto count=data.channel?data.channel->faces.size():data.height?data.height->faces.size():data.faces.size();
    require(count==formal.size(),"CYLINDRICAL_ML_NEED_SOURCE_DATA","source snapshot has missing native face records",
        level.grid.request.id);
    std::size_t collected=0;
    auto save=[&](const ImplicitFaceRecord& face,std::size_t host,std::size_t ordinal,
        std::size_t raw,int orientation,int tau,const SourceId* source){
        const auto where=face_address(level.grid.faces[host].key);
        require(collected<limits.maximum_pieces,"CYLINDRICAL_ML_BUDGET","native donor piece quota exhausted",where);
        const auto* support=cylindrical_face(face.geometry);
        require(support&&support->owner.get()==level.topology.geometry.get()&&support->face==face.id.ordinal(),
            "CYLINDRICAL_ML_SUPPORT","native donor finite geometry has a different owner",where);
        auto& selected=targets[host_target[host]];
        auto& pieces=fine?selected.fine:selected.coarse;
        charge_record();
        pieces.push_back(patch(level,data,face,ordinal,host,raw,orientation,tau,source,cached_height,order,chord));
        ++collected;
    };
    for(std::size_t i=0;i<count;++i){
        charge_node();
        if(data.channel){
            const auto& face=data.channel->faces[i];
            if(!face.host||host_target.at(*face.host)==no_target)continue;
            require(face.pieces.size()==formal[i].geometry.finite_support().piece_count(),
                "CYLINDRICAL_ML_SUPPORT","formal face does not retain its complete native donor pieces",
                face_address(level.grid.faces[*face.host].key));
            for(std::size_t j=0;j<face.pieces.size();++j){
                charge_node();
                const auto& p=face.pieces[j];
                save(formal[i],*face.host,j,p.grid_face,p.orientation,p.source_to_face,p.source?&*p.source:nullptr);
            }
        }else if(data.height){
            const auto& face=data.height->faces[i];
            if(face.trim==CylindricalHeightTrim::Surface||host_target.at(face.carrier)==no_target)continue;
            save(formal[i],face.carrier,0,face.carrier,1,1,nullptr);
        }else{
            const auto host=data.faces[i].grid_face;
            if(host_target.at(host)!=no_target)save(formal[i],host,0,host,1,1,nullptr);
        }
    }
}
CylindricalMLInterfaceSide active_side(const Patch& owner,std::size_t physical){
    const auto& end=owner.ends[physical];
    auto original=owner.donor->geometry.finite_support().piece(owner.piece);
    return {end.fragment->id,end.fragment->volume,owner.donor->id,end.incidence->id,std::move(original),
        end.incidence->sigma*owner.tau,end.grid_sigma};
}
void verify_pair(const Level& coarse,const Level& fine,const Patch& c,const Patch& f,
    const Offset& ratio,const std::string& where){
    require(c.donor->role==f.donor->role&&c.donor->surface_tags==f.donor->surface_tags&&
        (c.source&&f.source?*c.source==*f.source:c.source==f.source)&&c.orientation*c.tau==f.orientation*f.tau,
        "CYLINDRICAL_ML_MATCH","coarse and fine donors disagree on role, original source, tags or physical direction",where);
    for(std::size_t side=0;side<c.ends.size();++side){
        charge_comparison();
        const auto& ca=*c.ends[side].fragment;
        const auto& fb=*f.ends[side].fragment;
        require(ca.material==fb.material&&parent(fine.grid.cells[fb.cell.ordinal()].offset,ratio)==
            coarse.grid.cells[ca.cell.ordinal()].offset,"CYLINDRICAL_ML_MATCH",
            "donor sides disagree on their actual physical parent or material",where);
    }
}
void store_piece(CylindricalMLConnectionData& out,CylindricalMLInterfaceSide a,CylindricalMLInterfaceSide b,
    FaceRole role,const GeometricFaceRef& geometry,FiniteFaceDirectionRef direction,
    const MaterialTopologyLimits& limits,const std::string& where){
    const auto next=out.pieces.size();
    require(next<limits.maximum_pieces&&next<limits.maximum_incidences/2&&next<limits.maximum_relations/2,
        "CYLINDRICAL_ML_BUDGET","common face or incidence quota exhausted",where);
    require(a.sigma==-b.sigma&&a.donor_grid_sigma==-b.donor_grid_sigma,"CYLINDRICAL_ML_SIDE",
        "actual active ends do not give opposite outward occurrences",where);
    require(direction.role()==role,"CYLINDRICAL_ML_ROLE","common face role and finite direction must agree",where);
    const auto coarse_row=a.fragment.ordinal(),fine_row=b.fragment.ordinal();
    charge_record(3);
    out.pieces.push_back({{std::move(a),std::move(b)},role,geometry,std::move(direction)});
    out.by_fragment[0][coarse_row].push_back(next);
    out.by_fragment[1][fine_row].push_back(next);
}
struct OrdinaryProofTiles {
    std::shared_ptr<const CylindricalSkeleton> geometry;
    std::shared_ptr<const std::string> key_prefix;
    std::map<std::size_t,std::size_t> rows;
};
OrdinaryProofTiles ordinary_proof_tiles(const Level& fine,const std::vector<Target>& targets,
    std::size_t axis,const MaterialTopologyLimits& limits,AnalysisWork& work){
    OrdinaryProofTiles out;
    std::vector<std::size_t> native_faces;
    for(const auto& target:targets)for(const auto& tile:target.fine){
        charge_node();
        if(tile.source||tile.donor->geometry.finite_support().piece_count()==1)continue;
        const auto* native=cylindrical_face(tile.donor->geometry);
        const auto& where=tile.donor->geometry.key();
        require(native&&tile.donor->role==FaceRole::OrdinaryChannel&&tile.tau==1&&tile.donor->direction.axis==static_cast<int>(axis),
            "CYLINDRICAL_ML_FINE_CLIP_REQUIRED","only a true ordinary proof face on the selected axis can expose separate native tiles",where);
        charge_record(2);
        require(out.rows.emplace(tile.native_face,native_faces.size()).second,"CYLINDRICAL_ML_COVERAGE",
            "the same native proof tile was claimed twice",where);
        native_faces.push_back(tile.native_face);
        if(!out.key_prefix){
            auto key=checked_key({*native->key_prefix,"ML ordinary proof tiles"},limits.maximum_identity_characters);
            charge_record(1+key.size());out.key_prefix=std::make_shared<const std::string>(std::move(key));
        }
    }
    if(!native_faces.empty()){
        const auto& source=std::get<std::shared_ptr<const CylindricalPureTopology>>(fine.topology.geometry->geometry);
        out.geometry=checked(build_cylindrical_ordinary_face_view_with_work(source,std::move(native_faces),static_cast<CylindricalAxis>(axis),work));
    }
    return out;
}
void publish(CylindricalMLConnectionData& out,const Level& fine,const Patch& c,const Patch& f,const OrdinaryProofTiles& tiles,
    std::size_t active_coarse,const MaterialTopologyLimits& limits,std::size_t& bindings,const std::string& where){
    if(const auto selected=tiles.rows.find(f.native_face);selected!=tiles.rows.end()){
        const auto i=selected->second;
        auto key=checked_key({*tiles.key_prefix,std::to_string(f.native_face)},limits.maximum_identity_characters);
        charge_record(1+key.size());
        const auto& original=BoundaryAccess::get(f.donor->geometry);
        auto geometry=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(nullptr,PreparationFaceId{i},
            std::move(key),CylindricalFaceRef{tiles.geometry,tiles.key_prefix,i},original.grid_face,std::nullopt,
            std::nullopt,original.definition_identity));
        const HierarchyFaceRecord common{f.donor->id,std::move(geometry),FaceRole::OrdinaryChannel,
            f.donor->direction,{},true,std::nullopt};
        store_piece(out,active_side(c,active_coarse),active_side(f,1-active_coarse),common.role,common.geometry,
            common.finite_direction(),limits,where);
        return;
    }
    const auto& support=f.donor->geometry.finite_support();
    require(support.piece_count()==1&&f.piece==0&&f.tau==1,"CYLINDRICAL_ML_FINE_CLIP_REQUIRED",
        "common geometry must equal the complete single-piece fine donor in this path",where);
    if(f.source){
        require(bindings<limits.maximum_source_bindings,"CYLINDRICAL_ML_BUDGET",
            "common original source binding quota exhausted",where);
        ++bindings;
    }
    store_piece(out,active_side(c,active_coarse),active_side(f,1-active_coarse),f.donor->role,f.donor->geometry,
        checked(fine.graph.finite_direction(f.donor->id)),limits,where);
}
void match(CylindricalMLConnectionData& out,const Level& coarse,const Level& fine,const std::vector<Target>& targets,
    const Offset& ratio,const MaterialTopologyLimits& limits,AnalysisWork& work,CylindricalMLDonors donors,bool squared_radius,
    const AngularOpeningOrder* order){
    const auto tiles=donors==CylindricalMLDonors::PublishedSnapshots?OrdinaryProofTiles{}:
        ordinary_proof_tiles(fine,targets,donors==CylindricalMLDonors::AxialProof?axial:radial,limits,work);
    std::size_t bindings=0;
    for(const auto& target:targets){
        charge_node();
        const auto& host=coarse.grid.faces[target.host];
        const auto where=face_address(host.key);
        require(!target.coarse.empty()&&!target.fine.empty(),"CYLINDRICAL_ML_NEED_SOURCE_DATA",
            "selected physical interface lacks its coarse or fine donor geometry",where);
        std::vector<const Rectangle*> extent;
        for(const auto& c:target.coarse){charge_record();extent.push_back(&c.span);}
        cover_once(rectangle(coarse.grid,host,squared_radius,order),extent,where);
        charge_record(target.coarse.size());
        std::vector<std::vector<const Rectangle*>> fine_by_coarse(target.coarse.size());
        for(const auto& f:target.fine){
            charge_node();
            auto parent_patch=no_target;
            for(std::size_t i=0;i<target.coarse.size();++i){
                const auto& c=target.coarse[i];
                if(!overlaps(c.span,f.span))continue;
                require(parent_patch==no_target&&contains(c.span,f.span),"CYLINDRICAL_ML_FINE_CLIP_REQUIRED",
                    "a native fine support would need a further finite restriction",where);
                verify_pair(coarse,fine,c,f,ratio,where);
                parent_patch=i;
            }
            require(parent_patch!=no_target,"CYLINDRICAL_ML_COVERAGE","fine support has no compatible physical coarse donor",where);
            charge_record();
            fine_by_coarse[parent_patch].push_back(&f.span);
            publish(out,fine,target.coarse[parent_patch],f,tiles,target.active_coarse,limits,bindings,where);
        }
        for(std::size_t i=0;i<target.coarse.size();++i)cover_once(target.coarse[i].span,fine_by_coarse[i],where);
    }
}

bool same_law(const CylindricalHeightLaw& x,const CylindricalHeightLaw& y){
        charge_comparison();
        if(bool(x.profile)!=bool(y.profile))return false;
        if(x.profile){
            const auto& u=*x.profile;
            const auto& v=*y.profile;
            if(u.coordinate!=v.coordinate||u.bias!=v.bias||u.amplitude!=v.amplitude||
               u.shift!=v.shift||u.rate!=v.rate||u.phase!=v.phase)return false;
        }
        return x.source==y.source&&x.axial==y.axial&&x.constant==y.constant&&x.x==y.x&&x.y==y.y&&
            x.radial_squared==y.radial_squared&&x.anisotropy==y.anisotropy&&x.xy==y.xy&&
            x.axial_squared==y.axial_squared&&x.radial==y.radial&&
            x.harmonic==y.harmonic&&x.frequency==y.frequency;
}
void verify_chord_law(const Level& coarse,const Level& fine,const std::string& where){
    require(coarse.has_chord_height()&&fine.has_chord_height(),"CYLINDRICAL_ML_SUPPORT",
        "both cached hosts need certified original chord openings",where);
    const auto& a=coarse.donors(where,true,HeightDonorShape::Chord).height->proof;
    const auto& b=fine.donors(where,true,HeightDonorShape::Chord).height->proof;
    require(a.chord->parabolic_coordinate==b.chord->parabolic_coordinate&&same_law(a.law,b.law)&&
        cylindrical_height_chord_has_radial_intervals(a)&&cylindrical_height_chord_has_radial_intervals(b),
        "CYLINDRICAL_ML_SUPPORT","cached chord openings need the same original radial-interval law on both physical hosts",where);
}
void verify_chord_cap(const Level& coarse,const Level& fine,std::size_t coarse_knot,std::size_t fine_knot,
    const std::string& where){
    const auto holds_cap=[](const CylindricalHeightChordPartition& c,std::size_t knot){
        if(c.caps.empty())return c.cap==knot;
        return std::any_of(c.caps.begin(),c.caps.end(),[&](const auto cap){charge_comparison();return cap==knot;});
    };
    const auto& a=*coarse.material()->height->proof.chord;
    const auto& b=*fine.material()->height->proof.chord;
    charge_comparison();
    require(holds_cap(a,coarse_knot)&&holds_cap(b,fine_knot)&&
        coarse.grid.axial_edges[coarse_knot]==fine.grid.axial_edges[fine_knot],"CYLINDRICAL_ML_SUPPORT",
        "both original chord proofs must certify the same selected physical cap",where);
}
void validate_chord_faces(const Level& coarse,const Level& fine,const std::vector<Target>& targets,const Offset& ratio,
    const std::vector<std::size_t>& covered,const std::string& where){
    verify_chord_law(coarse,fine,where);
    bool checked_block=false;
    for(const auto& target:targets){
        charge_node();
        const auto& face=coarse.grid.faces[target.host];
        const auto where=face_address(face.key);
        if(face.key.axis==static_cast<int>(radial)){
            if(!checked_block){
                require(cylindrical_ml_mixed_rz_block(coarse.grid,covered),"CYLINDRICAL_ML_SUPPORT",
                    "radial chord donors require a single full-turn block ending in both r and z",where);
                checked_block=true;
            }
            continue;
        }
        require(face.key.axis==static_cast<int>(axial),"CYLINDRICAL_ML_SUPPORT","cached chord contacts need horizontal carriers",where);
        verify_chord_cap(coarse,fine,face.knot,face.knot*ratio[axial],where);
    }
}

bool compatible_chord_trims(std::size_t axis,CylindricalHeightTrim a,CylindricalHeightTrim b){
    // A radial child may lie wholly on one side of a cut parent. Both
    // original proofs assign distinct materials to the two strict sides.
    using Trim=CylindricalHeightTrim;
    return a==b||(axis==radial&&(a==Trim::Whole||b==Trim::Whole));
}

using ChordRays=std::array<std::size_t,2>;
ChordRays chord_opening_rays(const CylindricalHeightSupport& height,const ImplicitFaceRecord& face,const CylindricalFace& host,
    AnalysisWork& work){
    const auto& support=height.faces.at(face.id.ordinal());
    const auto& proof=*height.proof.chord;
    const auto& where=face.geometry.key();
    const auto rays=[&]() -> ChordRays{
        if(host.key.axis==static_cast<int>(radial)){
            // A radial opening has vertical interval fibers. Its projection is
            // one connected arc, even when the height is not constant on it.
            const auto edge=[&](std::size_t row)->const CylindricalHeightChordEdge&{
                const auto& arc=proof.edges.at(row);
                require(cylindrical_chord_lateral_edge(arc,host),"CYLINDRICAL_ML_SUPPORT",
                    "the angular interval must lie on its own radial face",where);
                return arc;
            };
            if(support.chord_edge)return edge(*support.chord_edge).endpoints;
            if(proof.joined_regions()&&!support.chord_edges.empty())
                return {edge(support.chord_edges.front()).endpoints[0],edge(support.chord_edges.back()).endpoints[1]};
            fail("CYLINDRICAL_ML_FINE_CLIP_REQUIRED","the radial opening has no ordered native arc",where);
        }
        if(support.chord_component)return height.chord_components.at(*support.chord_component).angular_limits;
        if(support.chord_region){
            const auto& ij=host.tangential_cells;
            return proof.rings.at(ij[0]).at(ij[1]).at(*support.chord_region).angular_limits;
        }
        fail("CYLINDRICAL_ML_FINE_CLIP_REQUIRED","independent same-material openings need their actual original angular limits",where);
    }();
    require(cylindrical_compare_chord_rays_with_work(proof,rays[0],proof,rays[1],work)>0,
        "CYLINDRICAL_ML_SUPPORT","an original chord opening needs a positive angular interval",where);
    return rays;
}

template<class CoarseFace>
std::size_t select_chord_parent(const CylindricalHeightSupport& coarse,const CylindricalHeightSupport& fine,
    const CylindricalFace& coarse_host,const CylindricalFace& fine_host,const ImplicitFaceRecord& fine_face,
    const std::vector<std::size_t>& candidates,CoarseFace coarse_face,AnalysisWork& work){
    const auto& where=fine_face.geometry.key();
    require(!candidates.empty(),"CYLINDRICAL_ML_MATCH","the complete fine chord opening has no actual coarse material side",where);
    if(candidates.size()==1)return candidates.front();
    // At each angle a strict material side is an interval in radius on
    // a horizontal cap, or in z on a radial side. The angular projection
    // identifies the connected wing inside the actual parent sector.
    const auto inner=chord_opening_rays(fine,fine_face,fine_host,work);
    auto selected=no_target;
    for(const auto candidate:candidates){
        charge_node();
        const auto outer=chord_opening_rays(coarse,coarse_face(candidate),coarse_host,work);
        if(cylindrical_compare_chord_rays_with_work(*coarse.proof.chord,outer[0],*fine.proof.chord,inner[0],work)<0||
            cylindrical_compare_chord_rays_with_work(*fine.proof.chord,inner[1],*coarse.proof.chord,outer[1],work)<0)continue;
        require(selected==no_target,"CYLINDRICAL_ML_FINE_CLIP_REQUIRED","two coarse original wings claim one complete fine opening",where);
        selected=candidate;
    }
    require(selected!=no_target,"CYLINDRICAL_ML_FINE_CLIP_REQUIRED",
        "the original fine opening is not within one complete coarse wing",where);
    return selected;
}

void match_chord_faces(CylindricalMLConnectionData& out,const Level& coarse,const Level& fine,
    const std::vector<Target>& targets,const Offset& ratio,const MaterialTopologyLimits& limits,AnalysisWork& work){
    const auto& a=*coarse.material()->height;
    const auto& b=*fine.material()->height;
    const OrdinaryProofTiles tiles;
    std::size_t bindings=0;
    for(const auto& target:targets){
        charge_node();
        const auto& host=coarse.grid.faces[target.host];
        const auto where=face_address(host.key);
        require(!target.coarse.empty()&&!target.fine.empty(),"CYLINDRICAL_ML_NEED_SOURCE_DATA",
            "selected chord face lacks its coarse or fine originals",where);
        std::set<std::size_t> child_faces;
        charge_record(target.coarse.size());
        std::vector<bool> bound(target.coarse.size(),false);
        for(const auto& f:target.fine){
            charge_node();
            if(child_faces.insert(f.native_face).second)charge_record();
            const auto& face=fine.grid.faces.at(f.native_face);
            const auto& native=b.faces.at(f.donor->id.ordinal());
            std::vector<std::size_t> candidates;
            for(std::size_t i=0;i<target.coarse.size();++i){
                charge_node();
                const auto& c=target.coarse[i];
                if(c.ends[0].fragment->material!=f.ends[0].fragment->material||
                    !compatible_chord_trims(host.key.axis,a.faces.at(c.donor->id.ordinal()).trim,native.trim))continue;
                charge_record();
                candidates.push_back(i);
            }
            const auto selected=select_chord_parent(a,b,host,face,*f.donor,candidates,
                [&](std::size_t row)->const auto&{return *target.coarse[row].donor;},work);
            const auto& c=target.coarse[selected];
            verify_pair(coarse,fine,c,f,ratio,where);
            bound[selected]=true;
            publish(out,fine,c,f,tiles,target.active_coarse,limits,bindings,where);
        }
        // The integer nesting partitions the complete physical carrier.
        // The two original graphs partition each such carrier by the
        // same strict sides into its true connected regions. This checks
        // coverage of those regions without measuring a ray envelope.
        const auto axis=static_cast<std::size_t>(host.key.axis);
        const auto count=ratio[tangential_axis(axis,0)]*ratio[tangential_axis(axis,1)];
        require(child_faces.size()==count&&std::all_of(bound.begin(),bound.end(),[](bool seen){
            charge_node();return seen;
        }),"CYLINDRICAL_ML_COVERAGE","the certified child face partition does not cover every actual coarse opening",where);
    }
}

struct WindowEnd {
    const ImplicitFaceRecord* donor;
    const CylindricalFace* host;
    std::size_t piece;
    Endpoint end;
    Rectangle span;
};
struct WindowDonorSite {
    const CylindricalFace& host;
    const CylindricalFace& raw;
    const CylindricalHeightFace* height=nullptr;
};
std::optional<WindowDonorSite> window_donor_site(const Level& level,const CylindricalPureTopology& data,
    const CylindricalMLInterfaceSide& side){
    const auto row=side.original_face.ordinal();
    if(data.height){
        const auto& face=data.height->faces.at(row);
        if(face.trim==CylindricalHeightTrim::Surface)return {};
        return WindowDonorSite{level.grid.faces.at(face.carrier),data.grid.faces.at(face.carrier),&face};
    }
    if(data.channel){
        const auto& face=data.channel->faces.at(row);
        if(!face.host)return {};
        return WindowDonorSite{level.grid.faces.at(*face.host),data.grid.faces.at(face.pieces.at(side.donor.index()).grid_face)};
    }
    const auto native=data.faces.at(row).grid_face;
    return WindowDonorSite{level.grid.faces.at(native),data.grid.faces.at(native)};
}
Rectangle window_donor_extent(const CylindricalPureTopology& data,const WindowDonorSite& site,bool squared_radius,
    const std::string& where){
    auto extent=rectangle(data.grid,site.raw,squared_radius);
    if(site.height)restrict_height(extent,*data.height,*site.height,data.grid,site.raw,where);
    return extent;
}
std::vector<WindowEnd> window_ends(const Level& level,std::size_t physical,std::size_t axis=axial,
    const std::array<CylindricalMLBand,2>* tangent=nullptr,std::optional<std::size_t> masked_knot={},bool height_support=false,
    bool two_sided_witness=false,const AngularOpeningOrder* order=nullptr,bool chord=false,bool complete=false){
    const auto shape=complete?HeightDonorShape::CompleteEnd:chord?HeightDonorShape::Chord:
        (order?HeightDonorShape::Diameter:HeightDonorShape::Axisymmetric);
    const auto& data=level.donors(level.grid.request.id,height_support,shape);
    const auto* unsupported=axis==axial?"CYLINDRICAL_ML_AXIAL_SUPPORT":"CYLINDRICAL_ML_RADIAL_SUPPORT";
    const auto exterior=physical==0?level.grid.shape[axis]:0;
    const auto knot=masked_knot.value_or(exterior);
    const auto sparse=level.graph.cells().size()!=level.grid.cells.size();
    const auto masked_boundary=knot!=exterior;
    require(two_sided_witness?(height_support&&knot>0&&knot<level.grid.shape[axis]):(!masked_boundary||sparse),
        unsupported,"an interior contact must come from an active end or its two-sided physical height witness",level.grid.request.id);
    std::vector<WindowEnd> result;
    const auto save=[&](const ImplicitFaceRecord& item,const CylindricalFace& host,std::size_t ordinal,const CylindricalFace& raw){
        const auto where=face_address(host.key);
        const auto* finite=cylindrical_face(item.geometry);
        const auto opposite=1-physical;
        const auto opposite_certified=two_sided_witness?
            (item.role==FaceRole::OrdinaryChannel&&host.occurrences[opposite]&&raw.occurrences[opposite]&&item.sides[opposite].fragment):
            (item.role==FaceRole::PhysicalExterior&&!item.sides[opposite].fragment&&
                (masked_boundary||(!host.occurrences[opposite]&&!raw.occurrences[opposite])));
        require(finite&&finite->owner.get()==level.topology.geometry.get()&&item.geometry.grid_face()&&
            *item.geometry.grid_face()==host.key&&item.direction.axis==static_cast<int>(axis)&&
            raw.key.axis==static_cast<int>(axis)&&edge(data.grid,axis,raw.knot)==edge(level.grid,axis,host.knot)&&
            host.occurrences[physical]&&raw.occurrences[physical]&&opposite_certified,
            unsupported,"native window lacks the required actual physical occurrences",where);
        const auto support=item.geometry.finite_support().piece(ordinal);
        for(std::size_t i=0;i<support.source_count();++i){
            charge_node();
            require(!support.source(i).effective(),unsupported,"window end has an embedded source",where);
        }
        auto extent=rectangle(data.grid,raw,height_support,order);
        if(data.height&&!chord&&!complete)
            restrict_height(extent,*data.height,data.height->faces.at(item.id.ordinal()),data.grid,raw,where,order);
        require(contains(rectangle(level.grid,host,height_support,order),extent),
            unsupported,"native window end exceeds its real host",where);
        charge_record();
        result.push_back({&item,&host,ordinal,endpoint(level,data,item,*raw.occurrences[physical],
            *host.occurrences[physical],physical,where,sparse),std::move(extent)});
    };
    for(const auto& item:level.graph.faces()){
        charge_node();
        const auto selected=[&](const auto& f){
            if(f.key.axis!=static_cast<int>(axis)||f.knot!=knot)return false;
            if(!tangent)return true;
            for(std::size_t t=0;t<tangent->size();++t){
                charge_comparison();
                const auto k=f.tangential_cells[t];
                if(k<(*tangent)[t].lower||k>=(*tangent)[t].upper)return false;
            }
            return true;
        };
        if(data.channel){
            const auto& donor=data.channel->faces.at(item.id.ordinal());
            if(!donor.host)continue;
            const auto& host=level.grid.faces.at(*donor.host);
            if(!selected(host))continue;
            for(std::size_t j=0;j<donor.pieces.size();++j){
                charge_node();
                save(item,host,j,data.grid.faces.at(donor.pieces[j].grid_face));
            }
        }else if(data.height){
            const auto& face=data.height->faces.at(item.id.ordinal());
            if(face.trim==CylindricalHeightTrim::Surface)continue;
            const auto& host=level.grid.faces.at(face.carrier);
            if(selected(host))save(item,host,0,host);
        }else{
            const auto& host=level.grid.faces.at(data.faces.at(item.id.ordinal()).grid_face);
            if(selected(host))save(item,host,0,host);
        }
    }
    require(!result.empty(),"CYLINDRICAL_ML_NEED_SOURCE_DATA","window lacks the actual physical end",level.grid.request.id);
    return result;
}
CylindricalMLInterfaceSide window_side(const WindowEnd& end){
    return {end.end.fragment->id,end.end.fragment->volume,end.donor->id,end.end.incidence->id,
        end.donor->geometry.finite_support().piece(end.piece),end.end.incidence->sigma,end.end.grid_sigma};
}

using WindowGroup=std::array<std::size_t,2>;
using WindowGroups=std::map<WindowGroup,std::vector<std::size_t>>;
struct WindowClaims {
    std::vector<WindowEnd> ends;
    WindowGroups groups;
    std::vector<std::vector<const Rectangle*>> tiles;

    void index(){
        for(std::size_t i=0;i<ends.size();++i){
            charge_node();charge_record(2);
            groups[ends[i].host->tangential_cells].push_back(i);
        }
    }
    void start(){charge_record(ends.size());tiles.resize(ends.size());}
    std::size_t find(const WindowGroup& group,const Rectangle& extent,const std::string& where)const{
        const auto candidates=groups.find(group);
        require(candidates!=groups.end(),"CYLINDRICAL_ML_NEED_SOURCE_DATA","active window lacks the certified host end",where);
        auto selected=no_target;
        for(const auto i:candidates->second){
            charge_node();
            if(!overlaps(ends[i].span,extent))continue;
            require(selected==no_target&&contains(ends[i].span,extent),"CYLINDRICAL_ML_FINE_CLIP_REQUIRED",
                "active window end would require a further finite restriction",where);
            selected=i;
        }
        require(selected!=no_target,"CYLINDRICAL_ML_NEED_SOURCE_DATA","active window lacks the certified physical end",where);
        return selected;
    }
    void cover()const{
        for(std::size_t i=0;i<ends.size();++i)cover_once(ends[i].span,tiles[i],face_address(ends[i].host->key));
    }
};

void require_height_groups(const WindowClaims& claims,const CylindricalGrid& grid,const WindowGroup& tangents,
    const CylindricalMLWindowEnd* end){
    const auto count=[&](std::size_t t){
        if(!end)return grid.shape[tangents[t]];
        return end->tangential[t].upper-end->tangential[t].lower;
    };
    require(claims.groups.size()==count(0)*count(1),"CYLINDRICAL_ML_COVERAGE",
        "height window must cover every host face of the selected end",grid.request.id);
}
void cover_height_end(const WindowClaims& claims,const CylindricalGrid& grid,const WindowGroup& tangents,
    const CylindricalMLWindowEnd* end,const AngularOpeningOrder* order){
    require_height_groups(claims,grid,tangents,end);
    for(const auto& group:claims.groups){
        charge_node();
        const auto& rows=group.second;
        const auto& host=*claims.ends[rows.front()].host;
        charge_record(rows.size());
        std::vector<const Rectangle*> pieces;
        pieces.reserve(rows.size());
        for(const auto row:rows){charge_node();pieces.push_back(&claims.ends[row].span);}
        cover_once(rectangle(grid,host,true,order),pieces,face_address(host.key));
    }
}

void store_height_window_opening(CylindricalMLConnectionData& out,const WindowEnd& parent,const WindowEnd& tile,
    const MaterialTopologyLimits& limits,const std::string& where){
    require(parent.end.fragment->material==tile.end.fragment->material,"CYLINDRICAL_ML_MATCH",
        "height window ends must have the same original material on each finite opening",where);
    require(tile.piece==0&&tile.donor->geometry.finite_support().piece_count()==1,"CYLINDRICAL_ML_FINE_CLIP_REQUIRED",
        "each height opening must retain its complete single-piece fine donor",where);
    const HierarchyFaceRecord common{tile.donor->id,tile.donor->geometry,FaceRole::OrdinaryChannel,
        tile.donor->direction,{},true,std::nullopt};
    store_piece(out,window_side(parent),window_side(tile),common.role,common.geometry,common.finite_direction(),limits,where);
}

// Both hosts cut at the same meridional extrema and the projections of
// all their own rays. Under refinement the finer polar sub-boxes nest in
// the coarse ones. The common sign then selects one connected patch in
// each parent box without a second field evaluation.
bool polar_contains(const polar::Atlas& outer,std::size_t parent,const polar::Atlas& inner,std::size_t child,
                    AnalysisWork& work){
    const height_arithmetic::Exact exact(work.budget.line.maximum_coefficient_bits);
    const auto before=[&](const polar::Vector& a,const polar::Vector& b){
        charge_comparison();
        return exact.mul(a[0],b[1])>=exact.mul(a[1],b[0]);
    };
    for(const auto& tile:inner.faces.at(child)){
        const auto& q=inner.boxes.at(tile.box).lower;
        const auto covers=[&](const auto& patch){
            charge_node();
            const auto& p=outer.boxes.at(patch.box).lower;
            if(patch.axis!=2||tile.axis!=2||patch.sign!=tile.sign||
               outer.z[p[2]+patch.upper]!=inner.z[q[2]+tile.upper]||
               outer.radius_squared[p[0]]>inner.radius_squared[q[0]]||
               outer.radius_squared[p[0]+1]<inner.radius_squared[q[0]+1])return false;
            for(int i=0;i<=1;++i){
                const auto& ray=inner.rays[q[1]+i].direction;
                if(!before(outer.rays[p[1]].direction,ray)||!before(ray,outer.rays[p[1]+1].direction))return false;
            }
            return true;
        };
        const auto& charts=outer.faces.at(parent);
        if(std::none_of(charts.begin(),charts.end(),covers))return false;
    }
    return !inner.faces.at(child).empty();
}
// A quadrant sector has connected fibres at constant profile coordinate.
// On the common cap each connected sign component thus projects onto an
// interval. A nested connected child belongs to the unique parent with
// positive overlap in that coordinate, even if several waves cross the cap.
bool profile_overlap(const CylindricalHeightSupport& coarse,const WindowEnd& parent,
                     const CylindricalHeightSupport& fine,const WindowEnd& child,AnalysisWork& work){
    using Range=CylindricalHeightInterval;
    const auto axis=coarse.proof.law.profile->coordinate;
    const auto bounds=[&](const CylindricalHeightSupport& height,const WindowEnd& end){
        const auto& proof=*height.proof.chord;
        const auto& patch=height.faces.at(end.donor->id.ordinal());
        const auto& ij=end.host->tangential_cells;
        const auto& regions=proof.rings.at(ij[0]).at(ij[1]);
        std::optional<Range> span;
        const auto at=[&](std::size_t row)->Range{
            const auto& point=proof.points.at(row);
            if(point.contact)return point.contact->xy[axis];
            if(point.axis())return {};
            const auto& xyz=*point.squared_xy;
            const auto bits=std::min<std::size_t>(160,work.budget.line.maximum_coefficient_bits/4);
            const auto x=cylindrical_sqrt_enclosure(xyz.square[axis],bits,work);
            return xyz.sign[axis]<0?Range{-x[1],-x[0]}:x;
        };
        const auto include=[&](std::size_t row){
            charge_node();
            const auto& extent=regions.at(row).coordinate_limits.value();
            // Inward bounds witness an open overlap, including when a
            // coarse endpoint and a fine endpoint are the same radical.
            const Range part{at(extent[0])[1],at(extent[1])[0]};
            require(part[0]<part[1],"CYLINDRICAL_ML_SUPPORT","profile limits cannot be separated",end.donor->geometry.key());
            if(!span)span=part;
            else{(*span)[0]=std::min((*span)[0],part[0]);(*span)[1]=std::max((*span)[1],part[1]);}
        };
        if(patch.chord_component)
            for(auto row:height.chord_components.at(*patch.chord_component).regions)include(row);
        else if(patch.chord_region)include(*patch.chord_region);
        else if(patch.trim==CylindricalHeightTrim::Whole)
            for(std::size_t row=0;row<regions.size();++row)include(row);
        require(bool(span),"CYLINDRICAL_ML_SUPPORT","missing profile extent",end.donor->geometry.key());
        return *span;
    };
    const auto a=bounds(coarse,parent),b=bounds(fine,child);
    charge_comparison();charge_comparison();
    return a[0]<b[1]&&b[0]<a[1];
}
void match_chord_tiles(CylindricalMLConnectionData& out,const Level& coarse,const Level& fine,
    const WindowClaims& c,const WindowClaims& f,const Offset& ratio,const MaterialTopologyLimits& limits,
    AnalysisWork& work,std::vector<bool>& bound){
    const auto& a=*coarse.material()->height;
    const auto& b=*fine.material()->height;
    for(const auto& tile:f.ends){
        charge_node();
        const auto& ij=tile.host->tangential_cells;
        const auto& donor=*tile.donor;
        const auto& native=b.faces.at(donor.id.ordinal());
        const auto where=face_address(tile.host->key);
        const auto axis=static_cast<std::size_t>(tile.host->key.axis);
        const auto group=c.groups.find({ij[0]/ratio[tangential_axis(axis,0)],ij[1]/ratio[tangential_axis(axis,1)]});
        require(group!=c.groups.end(),"CYLINDRICAL_ML_NEED_SOURCE_DATA","chord window has no actual parent face",where);
        std::vector<std::size_t> candidates;
        for(const auto row:group->second){
            charge_node();
            const auto& parent=c.ends[row];
            if(parent.end.fragment->material!=tile.end.fragment->material||
                !compatible_chord_trims(axis,a.faces.at(parent.donor->id.ordinal()).trim,native.trim))continue;
            charge_record();
            candidates.push_back(row);
        }
        const auto& coarse_host=*c.ends[group->second.front()].host;
        const auto row=select_chord_parent(a,b,coarse_host,*tile.host,donor,candidates,
            [&](std::size_t i)->const auto&{return *c.ends[i].donor;},work);
        bound[row]=true;
        store_height_window_opening(out,c.ends[row],tile,limits,where);
    }
}
void require_chord_coverage(const Level& coarse,const std::vector<bool>& bound){
    require(std::all_of(bound.begin(),bound.end(),[](bool seen){charge_node();return seen;}),
        "CYLINDRICAL_ML_COVERAGE","the complete child face partition does not cover every actual coarse opening",coarse.grid.request.id);
}

WindowGroup physical_window_group(const CylindricalGrid& grid,std::size_t axis,const Rectangle& extent,bool squared_radius=false){
    const auto locate=[&](std::size_t tangent,const Rational& lower){
        const auto d=tangential_axis(axis,tangent);
        std::size_t lo=0,hi=grid.shape[d];
        // The matching native piece must contain the entire tile. This only
        // selects the cell containing its lower edge, including an exact knot.
        while(hi-lo>1){
            charge_comparison();
            const auto mid=lo+(hi-lo)/2;
            auto knot=edge(grid,d,mid);
            if(squared_radius&&d==radial)knot*=knot;
            if(lower<knot)hi=mid;
            else lo=mid;
        }
        return lo;
    };
    return {locate(0,extent.u[0]),locate(1,extent.v[0])};
}

void verify_contact_snapshot(const Level& reference,const Level& actual){
    const auto& a=reference.topology.request;
    const auto& b=actual.topology.request;
    const auto& location=actual.grid.request.id;
    require(&SupportAccess::definition(cylindrical_definition(*reference.topology.geometry))==
        &SupportAccess::definition(cylindrical_definition(*actual.topology.geometry)),"CYLINDRICAL_ML_DEFINITION",
        "the proof and actual contact windows must share one checked original definition",location);
    require(a.geometry_version==b.geometry_version&&a.version==b.version,"CYLINDRICAL_ML_VERSION",
        "the proof and actual contact windows must share geometry and topology versions",location);
}
std::shared_ptr<CylindricalMLConnectionData> connection_data(
    const ImplicitTopologySnapshot& coarse,const ImplicitTopologySnapshot& fine,bool indices){
    charge_record();
    auto out=std::make_shared<CylindricalMLConnectionData>(CylindricalMLConnectionData{coarse,fine,{},{},{}});
    if(indices){
        charge_record(coarse.fragments().size());
        charge_record(fine.fragments().size());
        out->by_fragment[0].resize(coarse.fragments().size());
        out->by_fragment[1].resize(fine.fragments().size());
    }
    return out;
}
} // namespace

void validate_cylindrical_ml_nesting(const CylindricalGrid& coarse,const CylindricalGrid& fine,
    const CylindricalMLOffset& ratio,const MaterialTopologyLimits& limits){
    validate_nesting(coarse,fine,ratio,limits);
}
std::vector<std::size_t> cylindrical_ml_coverage(const CylindricalGrid& coarse,const CylindricalGrid& fine,
    const CylindricalMLCoverageView& supplied,const MaterialTopologyLimits& limits,CylindricalMLCoverageBands* bands){
    return coverage(coarse,fine,supplied,limits,bands);
}
void append_cylindrical_ml_end_splits(std::vector<Rational>& knots,const ImplicitTopologySnapshot& snapshot,
    unsigned normal_axis,std::size_t physical_side,const CylindricalMLWindowEnd* selection){
    const Level level(snapshot);
    // The published native partitions determine the extra knots needed on
    // this part of the common face.
    if(!level.donors(level.grid.request.id).channel)return;
    const auto donors=selection?window_ends(level,physical_side,normal_axis,&selection->tangential,selection->knot):
        window_ends(level,physical_side,normal_axis);
    for(const auto& donor:donors){
        charge_node();
        const auto domain=rectangle(level.grid,*donor.host);
        const auto& whole=normal_axis==axial?domain.u:domain.v;
        const auto& part=normal_axis==axial?donor.span.u:donor.span.v;
        for(const auto& endpoint:part){
            charge_comparison();
            if(whole[0]<endpoint&&endpoint<whole[1]){charge_record();knots.push_back(endpoint);}
        }
    }
}
void sort_cylindrical_ml_end_splits(std::vector<Rational>& knots){
    std::sort(knots.begin(),knots.end(),[](const auto& x,const auto& y){charge_comparison();return x<y;});
    knots.erase(std::unique(knots.begin(),knots.end(),[](const auto& x,const auto& y){charge_comparison();return x==y;}),knots.end());
}
std::vector<Rational> cylindrical_ml_ordinary_end_splits(const ImplicitTopologySnapshot& coarse,const ImplicitTopologySnapshot& fine,
    bool fine_high,unsigned normal_axis){
    const std::size_t near=fine_high?0:1;
    std::vector<Rational> knots;
    append_cylindrical_ml_end_splits(knots,coarse,normal_axis,near);
    append_cylindrical_ml_end_splits(knots,fine,normal_axis,1-near);
    sort_cylindrical_ml_end_splits(knots);
    return knots;
}
CylindricalMLConnection connect_pure_cylindrical_windows(const ImplicitTopologySnapshot& coarse,
    const ImplicitTopologySnapshot& fine,const CylindricalMLOffset& ratio,std::size_t axis,bool fine_high,
    const MaterialTopologyLimits& limits,AnalysisWork& work){
    const auto before=work.used;
    const Level a(coarse),b(fine);
    const std::size_t near=fine_high?0:1;
    const auto cs=window_ends(a,near,axis),fs=window_ends(b,1-near,axis);
    auto out=connection_data(coarse,fine,true);
    using Group=std::array<std::size_t,2>;
    std::map<Group,std::size_t> coarse_by_host;
    charge_record(cs.size());
    std::vector<std::vector<const Rectangle*>> claims(cs.size());
    for(std::size_t i=0;i<cs.size();++i){
        charge_node();charge_record();
        require(coarse_by_host.emplace(cs[i].host->tangential_cells,i).second,"CYLINDRICAL_ML_COVERAGE",
            "coarse window publishes a duplicate finite window end",face_address(cs[i].host->key));
    }
    for(const auto& tile:fs){
        charge_node();
        const auto& ij=tile.host->tangential_cells;
        const auto where=face_address(tile.host->key);
        const auto row=coarse_by_host.find({ij[0]/ratio[tangential_axis(axis,0)],ij[1]/ratio[tangential_axis(axis,1)]});
        require(row!=coarse_by_host.end(),"CYLINDRICAL_ML_COVERAGE","fine window end has no exact coarse carrier",where);
        const auto& parent=cs[row->second];
        require(edge(a.grid,axis,parent.host->knot)==edge(b.grid,axis,tile.host->knot)&&
            parent.end.fragment->material==tile.end.fragment->material,"CYLINDRICAL_ML_MATCH",
            "pure neighbours disagree on their physical support or active material",where);
        charge_record();
        claims[row->second].push_back(&tile.span);
        const HierarchyFaceRecord common{tile.donor->id,tile.donor->geometry,FaceRole::OrdinaryChannel,
            tile.donor->direction,{},true,std::nullopt};
        store_piece(*out,window_side(parent),window_side(tile),common.role,common.geometry,common.finite_direction(),limits,where);
    }
    for(std::size_t i=0;i<cs.size();++i)cover_once(cs[i].span,claims[i],face_address(cs[i].host->key));
    out->used=difference(work.used,before);
    return CylindricalMLAccess::connection(std::move(out));
}
namespace {
// CompleteNativeRows uses whole finite apertures on every host face of a
// checked radial interval, which may be the full cap. No curved tile is cut.
enum class ChainCoverage {Rectangles,CompleteNativeRows};
struct HeightWindowScope {
    WindowGroup tangents;
    std::size_t near,ck,fk;
};
HeightWindowScope check_height_scope(const Level& a,const Level& b,const Offset& ratio,
    std::size_t axis,bool fine_high,const MaterialTopologyLimits& limits,const CylindricalMLWindowEnd* coarse_end,
    const CylindricalMLWindowEnd* fine_end,CylindricalMLHeightWitnessSide witness){
    verify_contact_snapshot(a,b);
    const auto cl=a.grid.request.layer,fl=b.grid.request.layer;
    const auto& where=b.grid.request.id;
    require(axis==radial||axis==axial,"CYLINDRICAL_ML_SUPPORT",
        "height windows need a radial or axial end",where);
    require(cl.mg==0&&fl.mg==0&&fl.ml>cl.ml&&fl.ml-cl.ml==1,"CYLINDRICAL_ML_LAYERS",
        "height windows require adjacent physical layers at MG0",where);
    require(bool(coarse_end)==bool(fine_end),"CYLINDRICAL_ML_COVERAGE",
        "both height windows need an actual contact range",where);
    require(coarse_end||witness==CylindricalMLHeightWitnessSide::None,"CYLINDRICAL_ML_COVERAGE",
        "a height witness requires two actual interior contact ranges",where);
    if(coarse_end){check_source_quota(a,limits);check_source_quota(b,limits);}
    else{check_cells(a,limits);check_cells(b,limits);}
    const WindowGroup tangents{tangential_axis(axis,0),tangential_axis(axis,1)};
    for(std::size_t t=0;t<tangents.size();++t){
        charge_node();
        const auto direction=tangents[t];
        const auto n=ratio[direction];
        require(n&&b.grid.shape[direction]%n==0&&b.grid.shape[direction]/n==a.grid.shape[direction],
            "CYLINDRICAL_ML_RATIO","height window tangential hosts need the declared refinement ratio",where);
        const auto slab=coarse_end?coarse_end->tangential[t]:CylindricalMLBand{0,a.grid.shape[direction]};
        if(coarse_end){
            const auto child=fine_end->tangential[t];
            require(slab.lower<slab.upper&&slab.upper<=a.grid.shape[direction]&&
                child.lower==slab.lower*n&&child.upper==slab.upper*n,"CYLINDRICAL_ML_ALIGNMENT",
                "height contact ranges must be aligned with the actual parent and child",where);
        }
        if(direction==angular)continue; // Both owners already certify the same full turn.
        for(std::size_t knot=slab.lower;knot<=slab.upper;++knot){
            charge_comparison();
            require(edge(a.grid,direction,knot)==edge(b.grid,direction,knot*n),"CYLINDRICAL_ML_ALIGNMENT",
                "height window tangential knots must align with the actual coarse grid",where);
        }
    }
    const std::size_t near=fine_high?0:1;
    const auto ck=coarse_end?coarse_end->knot:(fine_high?a.grid.shape[axis]:0);
    const auto fk=fine_end?fine_end->knot:(fine_high?0:b.grid.shape[axis]);
    require(ck<=a.grid.shape[axis]&&fk<=b.grid.shape[axis]&&edge(a.grid,axis,ck)==edge(b.grid,axis,fk),
        "CYLINDRICAL_ML_ALIGNMENT","height window ends must share the same actual physical grid boundary",where);
    return {tangents,near,ck,fk};
}
CylindricalMLConnection height_windows(const ImplicitTopologySnapshot& coarse,
    const ImplicitTopologySnapshot& fine,const CylindricalMLOffset& ratio,std::size_t axis,bool fine_high,
    const MaterialTopologyLimits& limits,AnalysisWork& work,
    const CylindricalMLWindowEnd* coarse_end,const CylindricalMLWindowEnd* fine_end,CylindricalMLHeightWitnessSide witness,
    ChainCoverage coverage){
    const auto before=work.used;
    const Level a(coarse),b(fine);
    const auto [tangents,near,ck,fk]=check_height_scope(a,b,ratio,axis,fine_high,limits,coarse_end,fine_end,witness);
    const auto& where=b.grid.request.id;
    // A connected fine opening of the same original material on a nested
    // tile belongs to exactly one coarse opening if that material has a
    // single component there. No polygonal replacement or new point query
    // is needed. The native rows are exhaustive on both *physical* ends.
    if(!coarse_end&&axis==axial&&a.has_height()&&b.has_height()){
        const auto& p=a.material()->height->proof;
        const auto& q=b.material()->height->proof;
        if((!cylindrical_height_is_axisymmetric(p)||!cylindrical_height_is_axisymmetric(q))&&
           !(p.chord&&q.chord&&cylindrical_height_chord_has_radial_intervals(p)&&
             cylindrical_height_chord_has_radial_intervals(q))){
            require(same_law(p.law,q.law)&&p.materials[0].material==q.materials[0].material&&
                    p.materials[1].material==q.materials[1].material&&p.materials[0].material!=p.materials[1].material,
                    "CYLINDRICAL_ML_MATCH","physical ends need the same two distinct original sign materials",where);
            WindowClaims c{window_ends(a,near,axis,nullptr,ck,true,false,nullptr,false,true),{},{}};
            WindowClaims f{window_ends(b,1-near,axis,nullptr,fk,true,false,nullptr,false,true),{},{}};
            c.index();f.index();
            require_height_groups(c,a.grid,tangents,nullptr);
            require_height_groups(f,b.grid,tangents,nullptr);
            auto out=connection_data(coarse,fine,true);
            charge_record(c.ends.size());
            std::vector<bool> bound(c.ends.size());
            for(const auto& child:f.ends){
                const auto& ij=child.host->tangential_cells;
                const auto group=c.groups.find({ij[0]/ratio[tangents[0]],ij[1]/ratio[tangents[1]]});
                require(group!=c.groups.end(),"CYLINDRICAL_ML_COVERAGE","missing parent of an axial end",where);
                std::optional<std::size_t> selected;
                for(const auto row:group->second){
                    charge_node();
                    if(c.ends[row].end.fragment->material!=child.end.fragment->material)continue;
                    const auto& outer=a.material()->height->polar;
                    const auto& inner=b.material()->height->polar;
                    if(outer&&inner&&!polar_contains(*outer,c.ends[row].donor->id.ordinal(),
                            *inner,child.donor->id.ordinal(),work))continue;
                    if(p.law.profile&&p.chord&&q.chord&&!profile_overlap(*a.material()->height,c.ends[row],
                            *b.material()->height,child,work))continue;
                    require(!selected,"CYLINDRICAL_ML_SUPPORT",
                            "disconnected coarse material needs a component containment proof",where);
                    selected=row;
                }
                require(bool(selected),"CYLINDRICAL_ML_COVERAGE","fine opening lacks a coarse sign component",where);
                bound[*selected]=true;
                store_height_window_opening(*out,c.ends[*selected],child,limits,face_address(child.host->key));
            }
            require_chord_coverage(a,bound);
            out->used=difference(work.used,before);
            return CylindricalMLAccess::connection(std::move(out));
        }
    }
    std::optional<std::array<AngularOpeningOrder,2>> angular_order;
    const auto chord=a.has_chord_height()||b.has_chord_height();
    if(chord){
        // A genuine exterior end of an active z window also has a finite
        // chord trace. Both physical cap knots must still pass the same
        // orientation, original-law and complete-coverage checks.
        const bool end_cap=!coarse_end&&!fine_end&&axis==axial&&witness==CylindricalMLHeightWitnessSide::None;
        require(end_cap||(coarse_end&&(witness==CylindricalMLHeightWitnessSide::None||
                (axis==axial&&coverage==ChainCoverage::CompleteNativeRows))),
            "CYLINDRICAL_ML_SUPPORT","chord windows require active radial or axial sides",where);
        verify_chord_law(a,b,where);
        if(axis==axial)verify_chord_cap(a,b,ck,fk,where);
    }else if(a.has_angular_height()||b.has_angular_height()){
        require(coarse_end&&axis==axial&&ck==1&&fk==1&&
            (witness==CylindricalMLHeightWitnessSide::None||coverage==ChainCoverage::CompleteNativeRows),
            "CYLINDRICAL_ML_SUPPORT","angular height windows need active sides on the certified horizontal diameter cap",where);
        angular_order.emplace(axial_opening_orders(a,b,ratio[angular],where));
    }
    const auto* coarse_order=angular_order?&(*angular_order)[0]:nullptr;
    const auto* fine_order=angular_order?&(*angular_order)[1]:nullptr;
    WindowClaims c{window_ends(a,near,axis,coarse_end?&coarse_end->tangential:nullptr,ck,true,
        witness==CylindricalMLHeightWitnessSide::Coarse,coarse_order,chord),{},{}};
    WindowClaims f{window_ends(b,1-near,axis,fine_end?&fine_end->tangential:nullptr,fk,true,
        witness==CylindricalMLHeightWitnessSide::Fine,fine_order,chord),{},{}};
    c.index();f.index();
    if(chord){
        require_height_groups(c,a.grid,tangents,coarse_end);
        require_height_groups(f,b.grid,tangents,fine_end);
        auto out=connection_data(coarse,fine,true);
        charge_record(c.ends.size());
        std::vector<bool> bound(c.ends.size(),false);
        match_chord_tiles(*out,a,b,c,f,ratio,limits,work,bound);
        require_chord_coverage(a,bound);
        out->used=difference(work.used,before);
        return CylindricalMLAccess::connection(std::move(out));
    }
    cover_height_end(c,a.grid,tangents,coarse_end,coarse_order);
    cover_height_end(f,b.grid,tangents,fine_end,fine_order);
    c.start();
    auto out=connection_data(coarse,fine,true);
    for(const auto& tile:f.ends){
        charge_node();
        const auto& ij=tile.host->tangential_cells;
        const auto location=face_address(tile.host->key);
        const auto row=c.find({ij[0]/ratio[tangents[0]],ij[1]/ratio[tangents[1]]},tile.span,location);
        const auto& parent=c.ends[row];
        charge_record();
        c.tiles[row].push_back(&tile.span);
        store_height_window_opening(*out,parent,tile,limits,location);
    }
    c.cover();
    out->used=difference(work.used,before);
    return CylindricalMLAccess::connection(std::move(out));
}
}
CylindricalMLConnection connect_cylindrical_height_windows(const ImplicitTopologySnapshot& coarse,
    const ImplicitTopologySnapshot& fine,const CylindricalMLOffset& ratio,std::size_t axis,bool fine_high,
    const MaterialTopologyLimits& limits,AnalysisWork& work,
    const CylindricalMLWindowEnd* coarse_end,const CylindricalMLWindowEnd* fine_end,CylindricalMLHeightWitnessSide witness){
    return height_windows(coarse,fine,ratio,axis,fine_high,limits,work,coarse_end,fine_end,witness,ChainCoverage::Rectangles);
}
CylindricalMLConnection connect_cylindrical_ml_with_work(const ImplicitTopologySnapshot& coarse,
    const ImplicitTopologySnapshot& fine,const CylindricalMLCoverageView& layout,const MaterialTopologyLimits& limits,
    AnalysisWork& work,CylindricalMLDonors donors){
    const auto before=work.used;
    const Level a(coarse),b(fine);
    validate(a,b,layout.refinement_ratio,limits,donors!=CylindricalMLDonors::PublishedSnapshots);
    const auto covered=coverage(a.grid,b.grid,layout,limits);
    std::vector<std::size_t> coarse_hosts;
    auto selected=targets(a,covered,limits,coarse_hosts);
    auto out=connection_data(coarse,fine,!selected.empty());
    if(!selected.empty()){
        const auto fine_hosts=fine_targets(a,b,layout.refinement_ratio,coarse_hosts);
        const auto where=face_address(a.grid.faces[selected.front().host].key);
        const auto cached_height=donors==CylindricalMLDonors::PublishedSnapshots&&(a.has_height()||b.has_height());
        const auto chord=cached_height&&(a.has_chord_height()||b.has_chord_height());
        std::optional<std::array<AngularOpeningOrder,2>> order;
        if(chord)validate_chord_faces(a,b,selected,layout.refinement_ratio,covered,where);
        else if(cached_height&&(a.has_angular_height()||b.has_angular_height())){
            for(const auto& target:selected){
                charge_node();
                const auto& face=a.grid.faces[target.host];
                require(face.key.axis==static_cast<int>(axial)&&face.knot==1,"CYLINDRICAL_ML_SUPPORT",
                    "angular height donors require contacts on the actual horizontal diameter cap",face_address(face.key));
            }
            order.emplace(axial_opening_orders(a,b,layout.refinement_ratio[angular],where));
        }
        collect(a,coarse_hosts,selected,false,limits,where,cached_height,order?&(*order)[0]:nullptr,chord);
        collect(b,fine_hosts,selected,true,limits,where,cached_height,order?&(*order)[1]:nullptr,chord);
        if(chord)match_chord_faces(*out,a,b,selected,layout.refinement_ratio,limits,work);
        else match(*out,a,b,selected,layout.refinement_ratio,limits,work,donors,cached_height,order?&(*order)[0]:nullptr);
    }
    out->used=difference(work.used,before);
    return CylindricalMLAccess::connection(std::move(out));
}

CylindricalMLConnection restrict_cylindrical_ml_window_proof(const CylindricalMLConnection& proof,std::size_t tangent,
    CylindricalMLBand selected,const MaterialTopologyLimits& limits,AnalysisWork& work){
    const auto before=work.used;
    const Level fine(proof.fine());
    const auto& where=fine.grid.request.id;
    require((tangent==radial||tangent==axial)&&selected.lower<selected.upper&&selected.upper<=fine.grid.shape[tangent],
        "CYLINDRICAL_ML_CHILD_SCOPE","proof contact must use increasing physical tangential knots",where);
    const auto& native=fine.donors(where,fine.has_height());
    auto out=connection_data(proof.coarse(),proof.fine(),true);
    for(const auto& piece:proof.interface_pieces()){
        charge_node();
        const auto& side=piece.sides[1];
        const auto site=window_donor_site(fine,native,side);
        require(site.has_value(),"CYLINDRICAL_ML_ALIGNMENT","a proof contact tile must have a physical host face",piece.geometry.key());
        const auto& face=site->host;
        const auto normal=face.key.axis;
        require((normal==radial||normal==axial)&&static_cast<std::size_t>(normal)!=tangent,
            "CYLINDRICAL_ML_ALIGNMENT","a proof contact tile must face the selected physical axis",piece.geometry.key());
        const auto k=face.tangential_cells[tangent==radial?0:1];
        // The original connector certified that each raw tile is contained in
        // its finest host face. Selecting host cells cannot clip that tile.
        if(selected.lower<=k&&k<selected.upper)
            store_piece(*out,piece.sides[0],side,piece.role,piece.geometry,piece.direction,limits,piece.geometry.key());
    }
    require(!out->pieces.empty(),"CYLINDRICAL_ML_NEED_SOURCE_DATA","the physical contact has no actual certified proof tiles",where);
    out->used=difference(work.used,before);
    return CylindricalMLAccess::connection(std::move(out));
}

namespace {
CylindricalMLComposedProof join_window_proofs(const CylindricalMLConnection& first,
    const CylindricalMLConnection& second,const MaterialTopologyLimits& limits,AnalysisWork& work,ChainCoverage coverage){
    const auto before=work.used;
    const Level middle(first.fine()),fine(second.fine());
    const auto& a=first.interface_pieces();
    const auto& b=second.interface_pieces();
    require(&ImplicitTopologyAccess::get(first.fine())==&ImplicitTopologyAccess::get(second.coarse())&&!a.empty()&&!b.empty(),
        "CYLINDRICAL_ML_PROOF_CHAIN","coincident proofs must share the same checked intermediate snapshot and actual finite occurrences",
        middle.grid.request.id);
    const auto extent=[](const Level& level,const CylindricalMLInterfaceSide& side){
        const auto geometry=side.donor.face().original_geometry();
        const auto& where=geometry.key();
        const auto height=level.has_height();
        const auto& data=level.donors(where,height);
        const auto site=window_donor_site(level,data,side);
        require(site.has_value(),"CYLINDRICAL_ML_ALIGNMENT","a composed proof needs the actual grid carrier",where);
        return window_donor_extent(data,*site,height,where);
    };
    const auto key=[](const CylindricalMLInterfaceSide& side){return std::array{side.original_face.ordinal(),side.donor.index()};};
    std::map<std::array<std::size_t,2>,std::size_t> index;
    for(std::size_t i=0;i<a.size();++i){
        charge_node();charge_record(3);
        require(index.emplace(key(a[i].sides[1]),i).second,"CYLINDRICAL_ML_PROOF_CHAIN",
            "the first proof does not have a unique finite intermediate donor",a[i].geometry.key());
    }
    charge_record(a.size());charge_record(2*b.size());
    const bool rectangular=coverage==ChainCoverage::Rectangles;
    std::vector<std::vector<const Rectangle*>> claims(rectangular?a.size():0);
    std::vector<bool> reached(rectangular?0:a.size());
    std::vector<Rectangle> spans;
    std::vector<std::size_t> lineage;
    if(rectangular)spans.reserve(b.size());
    lineage.reserve(b.size());
    auto out=connection_data(first.coarse(),second.fine(),true);
    for(const auto& tile:b){
        charge_node();
        const auto& from=tile.sides[0];
        const auto row=index.find(key(from));
        const auto& where=tile.geometry.key();
        require(row!=index.end(),"CYLINDRICAL_ML_PROOF_CHAIN","the finer support has no actual intermediate proof donor",where);
        const auto& prior=a[row->second];
        const auto& to=prior.sides[1];
        const auto* low=checked(middle.graph.incidence(from.occurrence));
        const auto* high=checked(middle.graph.incidence(to.occurrence));
        require(from.donor.same_object(to.donor)&&from.original_face==to.original_face&&low->face==from.original_face&&
            high->face==to.original_face&&low->fragment==from.fragment&&high->fragment==to.fragment&&low->side!=high->side&&
            from.sigma==-to.sigma&&from.donor_grid_sigma==-to.donor_grid_sigma&&prior.role==tile.role,
            "CYLINDRICAL_ML_PROOF_CHAIN","the common intermediate donor does not carry the two opposite physical occurrences and same role",where);
        if(rectangular){
            spans.push_back(extent(fine,tile.sides[1]));
            charge_record();claims[row->second].push_back(&spans.back());
        }else reached[row->second]=true;
        lineage.push_back(row->second);
        store_piece(*out,prior.sides[0],tile.sides[1],tile.role,tile.geometry,tile.direction,limits,where);
    }
    for(std::size_t i=0;i<a.size();++i){
        if(rectangular)cover_once(extent(middle,a[i].sides[1]),claims[i],a[i].geometry.key());
        else{
            // Both complete native partitions have already been matched to their parents.
            // Their identical middle face is the common finite support, even for curved ends.
            charge_node();
            require(reached[i],"CYLINDRICAL_ML_PROOF_CHAIN",
                "a complete middle opening has no actual fine donor",a[i].geometry.key());
        }
    }
    out->used=difference(work.used,before);
    return {CylindricalMLAccess::connection(std::move(out)),std::move(lineage)};
}
}
CylindricalMLComposedProof compose_cylindrical_ml_window_proofs(const CylindricalMLConnection& first,
    const CylindricalMLConnection& second,const MaterialTopologyLimits& limits,AnalysisWork& work){
    return join_window_proofs(first,second,limits,work,ChainCoverage::Rectangles);
}

CylindricalMLOuterJoin connect_cylindrical_ml_coincident_caps(const ImplicitTopologySnapshot& coarse,
    const ImplicitTopologySnapshot& middle,const ImplicitTopologySnapshot& fine,
    const std::array<CylindricalMLOffset,2>& ratios,const std::array<std::size_t,3>& knots,bool fine_high,
    const MaterialTopologyLimits& limits,AnalysisWork& work){
    // No clipped ranges or caller-supplied proof lists enter this path. Each
    // connector binds every native fine opening exactly once on the whole cap.
    // The shared two-sided graph gives those two exhaustive partitions one
    // physical middle face per component, including disjoint same-material wings.
    const auto complete=[](const ImplicitTopologySnapshot& graph,std::size_t knot){
        const Level owner(graph);
        const auto& shape=owner.grid.shape;
        return CylindricalMLWindowEnd{knot,{CylindricalMLBand{0,shape[radial]},CylindricalMLBand{0,shape[angular]}}};
    };
    const auto c=complete(coarse,knots[0]),m=complete(middle,knots[1]),f=complete(fine,knots[2]);
    auto first=height_windows(coarse,middle,ratios[0],axial,fine_high,
        limits,work,&c,&m,CylindricalMLHeightWitnessSide::Fine,ChainCoverage::CompleteNativeRows);
    auto second=height_windows(middle,fine,ratios[1],axial,fine_high,
        limits,work,&m,&f,CylindricalMLHeightWitnessSide::Coarse,ChainCoverage::CompleteNativeRows);
    auto combined=join_window_proofs(first,second,limits,work,ChainCoverage::CompleteNativeRows);
    return {std::move(combined.connection),std::move(first),std::move(second),std::move(combined.middle_pieces)};
}

std::array<CylindricalMLOuterJoin,2> connect_cylindrical_ml_split_caps(
    const ImplicitTopologySnapshot& coarse,const ImplicitTopologySnapshot& direct,
    const ImplicitTopologySnapshot& witness,const ImplicitTopologySnapshot& fine,
    const std::array<CylindricalMLOffset,2>& ratios,const std::array<std::size_t,3>& knots,
    CylindricalMLBand covered,bool fine_high,const MaterialTopologyLimits& limits,AnalysisWork& work){
    using Side=CylindricalMLHeightWitnessSide;
    const Level a(coarse),m(direct),w(witness),b(fine);
    const auto& where=m.grid.request.id;
    const auto width=m.grid.shape[radial];
    require(covered.lower<covered.upper&&covered.upper<=width&&((covered.lower==0)!=(covered.upper==width)),
        "CYLINDRICAL_ML_CHILD_SCOPE","the leaf must occupy one nonempty end of the middle cap",where);
    const CylindricalMLBand remaining=covered.lower?CylindricalMLBand{0,covered.lower}:CylindricalMLBand{covered.upper,width};
    const auto end=[&](const Level& owner,std::size_t knot,CylindricalMLBand rows){
        return CylindricalMLWindowEnd{knot,{rows,CylindricalMLBand{0,owner.grid.shape[angular]}}};
    };
    const auto parent=end(a,knots[0],{0,a.grid.shape[radial]});
    const auto full=end(m,knots[1],{0,width});
    const auto before=work.used;
    // Alignment concerns the entire parent cap. A change of resolution at a
    // middle knot can lie inside one coarse opening, even on a curved trim.
    const auto scope=check_height_scope(a,m,ratios[0],axial,fine_high,limits,&parent,&full,Side::None);
    check_height_scope(a,w,ratios[0],axial,fine_high,limits,&parent,&full,Side::Fine);
    require(m.grid.shape==w.grid.shape&&m.grid.request.first_cell==w.grid.request.first_cell&&
        m.grid.request.id==w.grid.request.id&&m.grid.request.version==w.grid.request.version,
        "CYLINDRICAL_ML_PROOF_CHAIN","the witness and active rows need the same middle host",where);
    // The split can be internal to a coarse face. Check the intermediate
    // knots too, including the radial transition between the two masks.
    for(std::size_t i=0;i<=width;++i){
        charge_comparison();
        require(edge(m.grid,radial,i)==edge(w.grid,radial,i),
            "CYLINDRICAL_ML_ALIGNMENT","the two middle masks disagree on a radial knot",where);
    }
    for(const auto* owner:{&m,&w}){
        verify_chord_law(a,*owner,where);
        verify_chord_cap(a,*owner,knots[0],knots[1],where);
    }
    WindowClaims c{window_ends(a,scope.near,axial,&parent.tangential,parent.knot,true,false,nullptr,true),{},{}};
    c.index();
    require_height_groups(c,a.grid,scope.tangents,&parent);
    charge_record(c.ends.size());
    std::vector<bool> bound(c.ends.size(),false);
    const auto match=[&](const Level& owner,const CylindricalMLWindowEnd& range,bool two_sided,
                         const AnalysisConsumption& start){
        WindowClaims tiles{window_ends(owner,1-scope.near,axial,&range.tangential,range.knot,true,two_sided,nullptr,true),{},{}};
        tiles.index();
        require_height_groups(tiles,owner.grid,scope.tangents,&range);
        auto out=connection_data(coarse,owner.graph,true);
        match_chord_tiles(*out,a,owner,c,tiles,ratios[0],limits,work,bound);
        out->used=difference(work.used,start);
        return CylindricalMLAccess::connection(std::move(out));
    };
    const auto selected=end(w,knots[1],covered);
    auto adjacent=match(m,end(m,knots[1],remaining),false,before);
    const auto next=work.used;
    auto first=match(w,selected,true,next);
    require_chord_coverage(a,bound);

    // Each middle opening in the selected rows has both actual occurrences.
    // Only the second join consumes those rows. Keep the direct rows active.
    const auto r=ratios[1][radial];
    require(r&&b.grid.shape[radial]%r==0&&b.grid.shape[radial]/r==width,
        "CYLINDRICAL_ML_RATIO","the leaf cap needs the declared radial refinement",where);
    const auto leaf=end(b,knots[2],{covered.lower*r,covered.upper*r});
    auto second=height_windows(witness,fine,ratios[1],axial,fine_high,limits,work,&selected,&leaf,
        Side::Coarse,ChainCoverage::CompleteNativeRows);
    const auto maximum=std::min({limits.maximum_pieces,limits.maximum_incidences/2,limits.maximum_relations/2});
    const auto count=adjacent.interface_pieces().size();
    require(count<=maximum&&second.interface_pieces().size()<=maximum-count,
        "CYLINDRICAL_ML_BUDGET","combined contacts exceed the finite interface quota",where);
    auto combined=join_window_proofs(first,second,limits,work,ChainCoverage::CompleteNativeRows);
    return {CylindricalMLOuterJoin{adjacent,adjacent,{},{}},
        CylindricalMLOuterJoin{std::move(combined.connection),std::move(first),std::move(second),std::move(combined.middle_pieces)}};
}

const CylindricalMLConnection& CylindricalMLWindowProofChain::connection()const noexcept{return data_->connection;}
const AnalysisConsumption& CylindricalMLWindowProofChain::consumption()const noexcept{return data_->used;}

std::size_t CylindricalMLWindowProofChain::intermediate_count()const noexcept{return data_->adjacent.size()-1;}

CylindricalMLProofStep CylindricalMLWindowProofChain::predecessor(std::size_t intermediate,std::size_t& row)const{
    charge_node();
    const auto& adjacent=data_->adjacent;
    if(intermediate>=intermediate_count()||row>=adjacent[intermediate+1].interface_pieces().size())
        fail("CYLINDRICAL_ML_PROOF_CHAIN","the intermediate witness cannot trace from the requested finite row","piece/"+std::to_string(row));
    const auto prior=data_->predecessors[intermediate][row];
    const auto& finer=adjacent[intermediate+1].interface_pieces()[row].sides[0];
    const auto& coarser=adjacent[intermediate].interface_pieces()[prior].sides[1];
    row=prior;
    return {adjacent[intermediate].fine(),coarser.donor,{coarser.occurrence,finer.occurrence}};
}

Result<std::vector<CylindricalMLProofStep>> CylindricalMLWindowProofChain::evidence(std::size_t row,AnalysisWork& work)const{
    try{
        AnalysisScope scope(work);
        if(work.failure){const auto& d=*work.failure;fail(d.code,d.message,d.location);}
        if(row>=connection().interface_pieces().size())
            fail("HIERARCHY_INTERFACE_ADDRESS","piece row is outside the composed finite proof","piece/"+std::to_string(row));
        const auto count=intermediate_count();
        charge_record(count);
        std::vector<CylindricalMLProofStep> out;
        out.reserve(count);
        for(auto remaining=count;remaining>0;--remaining)out.push_back(predecessor(remaining-1,row));
        std::reverse(out.begin(),out.end());
        return success(std::move(out));
    }catch(const Failure& error){return failure<std::vector<CylindricalMLProofStep>>(error);}
}

Result<CylindricalMLWindowProofChain> fold_cylindrical_ml_window_proofs_with_work(
    const std::vector<CylindricalMLConnection>& adjacent,const MaterialTopologyLimits& limits,AnalysisWork& work){
    try{
        AnalysisScope scope(work);
        if(work.failure){const auto& d=*work.failure;fail(d.code,d.message,d.location);}
        const auto before=work.used;
        require(!adjacent.empty(),"CYLINDRICAL_ML_PROOF_CHAIN","the composition needs a real adjacent finite interface","cylindrical ML");
        const auto maximum=std::min({limits.maximum_pieces,limits.maximum_incidences/2,limits.maximum_relations/2});
        for(const auto& step:adjacent){
            charge_node();
            const Level coarse(step.coarse()),fine(step.fine());
            const auto a=coarse.grid.request.layer,b=fine.grid.request.layer;
            require(!a.mg&&!b.mg&&b.ml>a.ml&&b.ml-a.ml==1,"CYLINDRICAL_ML_LAYERS",
                "each input proof must belong to two adjacent physical MG0 hosts",fine.grid.request.id);
            require(!step.interface_pieces().empty(),"CYLINDRICAL_ML_PROOF_CHAIN",
                "each input proof must have actual finite common pieces",fine.grid.request.id);
            require(step.interface_pieces().size()<=maximum,"CYLINDRICAL_ML_BUDGET",
                "an adjacent proof exceeds the common piece or incidence quota",fine.grid.request.id);
        }
        charge_record();
        charge_record(adjacent.size());
        charge_record(adjacent.size()-1);
        std::vector<std::vector<std::size_t>> predecessors;
        predecessors.reserve(adjacent.size()-1);
        auto composite=adjacent.front();
        std::size_t relations=0;
        for(std::size_t i=1;i<adjacent.size();++i){
            charge_node();
            const auto count=adjacent[i].interface_pieces().size();
            if(count>limits.maximum_relations-relations)
                fail("CYLINDRICAL_ML_BUDGET","finite proof ancestry exceeds its cumulative relation quota",
                    adjacent[i].interface_pieces().front().geometry.key());
            auto step=compose_cylindrical_ml_window_proofs(composite,adjacent[i],limits,work);
            composite=std::move(step.connection);
            predecessors.push_back(std::move(step.middle_pieces));
            relations+=count;
        }
        auto packed=std::make_shared<const CylindricalMLWindowProofChain::Data>(
            CylindricalMLWindowProofChain::Data{std::move(composite),adjacent,std::move(predecessors),difference(work.used,before)});
        return success(CylindricalMLWindowProofChain(std::move(packed)));
    }catch(const Failure& error){return failure<CylindricalMLWindowProofChain>(error);}
}
namespace {
template<class Select>
void bind_window_tiles(const Level& a,const Level& b,const Level& w,const CylindricalPureTopology& support,
    const CylindricalMLConnection& proof,WindowClaims& coarse,WindowClaims& fine,std::vector<Rectangle>& witness_spans,
    std::size_t axis,CylindricalMLConnectionData& out,const MaterialTopologyLimits& limits,Select select,bool height=false){
    for(const auto& piece:proof.interface_pieces()){
        charge_node();
        const auto site=window_donor_site(w,support,piece.sides[1]);
        require(site.has_value(),axis==axial?"CYLINDRICAL_ML_AXIAL_SUPPORT":"CYLINDRICAL_ML_RADIAL_SUPPORT",
            "proof piece lacks the original grid carrier",piece.geometry.key());
        const auto& host_face=site->host;
        const auto& raw_face=site->raw;
        const auto where=face_address(host_face.key);
        require(host_face.key.axis==static_cast<int>(axis)&&raw_face.key.axis==static_cast<int>(axis),
            "CYLINDRICAL_ML_ALIGNMENT","proof piece does not lie on the physical window boundary",where);
        witness_spans.push_back(window_donor_extent(support,*site,height,where));
        const auto& extent=witness_spans.back();
        const auto groups=select(host_face,extent);
        const auto ci=coarse.find(groups[0],extent,where);
        const auto fi=fine.find(groups[1],extent,where);
        const auto& c=coarse.ends[ci];
        const auto& f=fine.ends[fi];
        const auto carrier=edge(w.grid,axis,host_face.knot);
        require(edge(a.grid,axis,c.host->knot)==carrier&&edge(b.grid,axis,f.host->knot)==carrier,
            "CYLINDRICAL_ML_ALIGNMENT","proof is not a physical end of both active windows",where);
        // Each proof tile has one actual donor piece on each side. A donor can
        // extend past this tile. Verify its complete coverage below using all
        // the true common supports that claim it.
        auto lhs=window_side(c),rhs=window_side(f);
        const auto& former=piece.sides[0];
        const auto& latter=piece.sides[1];
        require(lhs.donor_grid_sigma==former.donor_grid_sigma&&rhs.donor_grid_sigma==latter.donor_grid_sigma&&
            c.end.fragment->material==checked(proof.coarse().fragment(former.fragment))->material&&
            f.end.fragment->material==checked(proof.fine().fragment(latter.fragment))->material,
            "CYLINDRICAL_ML_MATCH","active original donor does not agree with the finite proof's side or material",where);
        lhs.sigma=former.sigma;rhs.sigma=latter.sigma;
        charge_record(2);
        coarse.tiles[ci].push_back(&extent);fine.tiles[fi].push_back(&extent);
        if(height){
            charge_comparison();charge_comparison();charge_comparison();charge_comparison();
            require(piece.role==FaceRole::OrdinaryChannel&&f.piece==0&&f.donor->geometry.finite_support().piece_count()==1&&
                f.span.u==extent.u&&f.span.v==extent.v,"CYLINDRICAL_ML_FINE_CLIP_REQUIRED",
                "height contact must preserve the complete actual fine opening",where);
            const HierarchyFaceRecord common{f.donor->id,f.donor->geometry,FaceRole::OrdinaryChannel,
                f.donor->direction,{},true,std::nullopt};
            store_piece(out,std::move(lhs),std::move(rhs),common.role,common.geometry,common.finite_direction(),limits,where);
        }else store_piece(out,std::move(lhs),std::move(rhs),piece.role,piece.geometry,piece.direction,limits,where);
    }
}
} // namespace

CylindricalMLConnection bind_cylindrical_ml_window_proof(const ImplicitTopologySnapshot& coarse,
    const ImplicitTopologySnapshot& fine,const CylindricalMLConnection& proof,const CylindricalMLOffset& ratio,
    std::size_t axis,bool fine_high,const MaterialTopologyLimits& limits,AnalysisWork& work,const AnalysisConsumption& before_proof){
    const Level a(coarse),b(fine),w(proof.fine());
    const auto& support=w.donors(b.grid.request.id);
    const std::size_t near=fine_high?0:1;
    WindowClaims c{window_ends(a,near,axis),{},{}},f{window_ends(b,1-near,axis),{},{}};
    c.index();f.index();
    c.start();f.start();charge_record(proof.interface_pieces().size());
    std::vector<Rectangle> spans;
    spans.reserve(proof.interface_pieces().size());
    auto out=connection_data(coarse,fine,true);
    bind_window_tiles(a,b,w,support,proof,c,f,spans,axis,*out,limits,[&](const auto& host,const Rectangle&){
        const auto& ij=host.tangential_cells;
        return std::array{WindowGroup{ij[0]/ratio[tangential_axis(axis,0)],ij[1]/ratio[tangential_axis(axis,1)]},ij};
    });
    c.cover();f.cover();
    out->used=difference(work.used,before_proof);
    return CylindricalMLAccess::connection(std::move(out));
}

CylindricalMLConnection bind_cylindrical_ml_active_end(const ImplicitTopologySnapshot& coarse,const ImplicitTopologySnapshot& fine,
    const CylindricalMLConnection& proof,std::size_t axis,bool fine_high,std::size_t coarse_knot,
    const std::array<CylindricalMLBand,2>& tangential,const MaterialTopologyLimits& limits,AnalysisWork& work){
    const auto before=work.used;
    const Level a(coarse),b(fine),w(proof.fine());
    verify_contact_snapshot(a,b);
    verify_contact_snapshot(a,Level(proof.coarse()));
    verify_contact_snapshot(a,w);
    const std::size_t near=fine_high?0:1;
    WindowClaims c{window_ends(a,near,axis,&tangential,coarse_knot),{},{}},f{window_ends(b,1-near,axis),{},{}};
    c.index();f.index();
    c.start();f.start();
    charge_record(proof.interface_pieces().size());
    std::vector<Rectangle> spans;
    spans.reserve(proof.interface_pieces().size());
    auto bound=connection_data(coarse,fine,true);
    bind_window_tiles(a,b,w,w.donors(b.grid.request.id),proof,c,f,spans,axis,*bound,limits,
        [&](const auto&,const Rectangle& extent){
            return std::array{physical_window_group(a.grid,axis,extent),physical_window_group(b.grid,axis,extent)};
        });
    c.cover();f.cover();
    bound->used=difference(work.used,before);
    return CylindricalMLAccess::connection(std::move(bound));
}

Result<std::vector<CylindricalMLOuterJoin>> bind_cylindrical_ml_window_contacts_with_work(const ImplicitTopologySnapshot& coarse,
    const std::vector<CylindricalMLWindowContact>& contacts,std::size_t axis,bool fine_high,
    const MaterialTopologyLimits& limits,AnalysisWork& work,const CylindricalMLWindowEnd* coarse_end){
    try{
        NumericExecutionScope numeric;
        AnalysisScope scope(work);
        if(work.failure){const auto& d=*work.failure;fail(d.code,d.message,d.location);}
        const Level a(coarse);
        const auto height=a.has_height();
        const auto& location=a.grid.request.id;
        require(axis==radial||axis==axial,"CYLINDRICAL_ML_BAND_AXIS","a contact end must be radial or axial",location);
        require(!contacts.empty(),"CYLINDRICAL_ML_NEED_SOURCE_DATA","the coarse end has no actual contact windows",location);
        require(!height||coarse_end,"CYLINDRICAL_ML_SUPPORT","a height contact needs an actual coarse end",location);
        const auto maximum=std::min({limits.maximum_pieces,limits.maximum_incidences/2,limits.maximum_relations/2});
        std::size_t total=0;
        for(const auto& contact:contacts){
            charge_node();
            const auto& proof=contact.second_proof?*contact.second_proof:contact.first_proof;
            const auto count=proof.interface_pieces().size();
            require(count<=maximum-total,"CYLINDRICAL_ML_BUDGET","combined contacts exceed the finite interface quota",location);
            total+=count;
        }
        charge_record(total);charge_record(contacts.size());
        std::vector<Rectangle> spans;
        spans.reserve(total); // Coarse claims keep stable addresses across all contacts.
        std::vector<CylindricalMLOuterJoin> out;
        out.reserve(contacts.size());
        const std::size_t near=fine_high?0:1;
        if(coarse_end){
            require(coarse_end->knot>0&&coarse_end->knot<a.grid.shape[axis],"CYLINDRICAL_ML_CHILD_SCOPE",
                "a masked coarse contact requires an interior host knot",location);
            for(std::size_t t=0;t<coarse_end->tangential.size();++t){
                charge_node();
                const auto bounds=coarse_end->tangential[t];
                require(bounds.lower<bounds.upper&&bounds.upper<=a.grid.shape[tangential_axis(axis,t)],
                    "CYLINDRICAL_ML_CHILD_SCOPE","a masked contact needs actual increasing coarse tangential knots",location);
            }
        }
        WindowClaims c{coarse_end?window_ends(a,near,axis,&coarse_end->tangential,coarse_end->knot,height):
            window_ends(a,near,axis),{},{}};
        c.index();c.start();
        for(const auto& contact:contacts){
            charge_node();
            const Level b(contact.fine),first(contact.first_proof.coarse());
            const auto& last=contact.second_proof?*contact.second_proof:contact.first_proof;
            const Level w(last.fine());
            require(!height||(b.has_height()&&first.has_height()&&w.has_height()),"CYLINDRICAL_ML_SUPPORT",
                "height contacts need the actual axisymmetric geometry at each endpoint",b.grid.request.id);
            verify_contact_snapshot(a,b);
            verify_contact_snapshot(a,first);
            verify_contact_snapshot(a,w);
            const auto cl=a.grid.request.layer,fl=b.grid.request.layer;
            const auto source=first.grid.request.layer,finest=w.grid.request.layer;
            require(cl.mg==0&&fl.mg==0&&source.ml==cl.ml&&source.mg==cl.mg&&finest.ml==fl.ml&&finest.mg==fl.mg&&
                fl.ml>cl.ml&&fl.ml-cl.ml==(contact.second_proof?2u:1u),"CYLINDRICAL_ML_LAYERS",
                "the actual contact windows and proofs require their matching physical layers",b.grid.request.id);
            if(contact.second_proof){
                const Level middle(contact.first_proof.fine());
                verify_contact_snapshot(a,middle);
                const auto layer=middle.grid.request.layer;
                require(layer.ml==cl.ml+1&&layer.mg==cl.mg,"CYLINDRICAL_ML_LAYERS",
                    "the shared intermediate proof must belong to the immediately finer layer",middle.grid.request.id);
            }
            for(std::size_t t=0;t<contact.tangential.size();++t){
                charge_node();
                const auto bounds=contact.tangential[t];
                require(bounds.lower<bounds.upper&&bounds.upper<=b.grid.shape[tangential_axis(axis,t)],"CYLINDRICAL_ML_CHILD_SCOPE",
                    "a contact range must use actual increasing tangential knots of its fine window",b.grid.request.id);
            }
            if(contact.fine_knot)
                require(*contact.fine_knot<=b.grid.shape[axis],"CYLINDRICAL_ML_CHILD_SCOPE",
                    "a fine contact requires an actual normal host knot",b.grid.request.id);
            const auto before=work.used;
            std::optional<CylindricalMLComposedProof> composed;
            if(contact.second_proof)composed=compose_cylindrical_ml_window_proofs(contact.first_proof,*contact.second_proof,limits,work);
            const auto& proof=composed?composed->connection:last;
            WindowClaims f{window_ends(b,1-near,axis,&contact.tangential,contact.fine_knot,height),{},{}};
            f.index();f.start();
            auto bound=connection_data(coarse,contact.fine,true);
            bind_window_tiles(a,b,w,w.donors(b.grid.request.id,height),proof,c,f,spans,axis,*bound,limits,
                [&](const auto&,const Rectangle& extent){
                    return std::array{physical_window_group(a.grid,axis,extent,height),physical_window_group(b.grid,axis,extent,height)};
                },height);
            f.cover();
            bound->used=difference(work.used,before);
            out.push_back({CylindricalMLAccess::connection(std::move(bound)),contact.first_proof,
                contact.second_proof?std::optional<CylindricalMLConnection>{*contact.second_proof}:std::nullopt,
                composed?std::move(composed->middle_pieces):std::vector<std::size_t>{}});
        }
        c.cover();
        return success(std::move(out));
    }catch(const Failure& error){return failure<std::vector<CylindricalMLOuterJoin>>(error);}
}
} // namespace algoplasma::geometry::implicit::detail

namespace algoplasma::geometry::implicit {
using detail::failure;
using detail::success;

Result<CylindricalMLConnection> connect_cylindrical_ml_faces(
    const ImplicitTopologySnapshot& coarse,const ImplicitTopologySnapshot& fine,const CylindricalMLCoverageView& coverage,
    const AnalysisBudget& budget,const MaterialTopologyLimits& limits){
    detail::AnalysisWork work{budget,{}};
    try{
        detail::NumericExecutionScope execution;
        detail::AnalysisScope scope(work);
        return success(detail::connect_cylindrical_ml_with_work(coarse,fine,coverage,limits,work));
    }catch(const detail::Failure& e){return failure<CylindricalMLConnection>(e);}
}
const ImplicitTopologySnapshot& CylindricalMLConnection::coarse()const noexcept{return data_->coarse;}
const ImplicitTopologySnapshot& CylindricalMLConnection::fine()const noexcept{return data_->fine;}
const std::vector<CylindricalMLInterfacePiece>& CylindricalMLConnection::interface_pieces()const noexcept{return data_->pieces;}
const AnalysisConsumption& CylindricalMLConnection::consumption()const noexcept{return data_->used;}
Result<std::vector<std::size_t>> CylindricalMLConnection::interface_pieces(const ImplicitFragmentId& id)const{
    if(coarse().fragment(id))return success(data_->by_fragment[0].empty()?std::vector<std::size_t>{}:data_->by_fragment[0][id.ordinal()]);
    if(fine().fragment(id))return success(data_->by_fragment[1].empty()?std::vector<std::size_t>{}:data_->by_fragment[1][id.ordinal()]);
    return {std::nullopt,{{"CYLINDRICAL_ML_FRAGMENT","fragment ID does not belong to either source snapshot",detail::location}}};
}
Result<ImplicitFragmentId> CylindricalMLConnection::opposite(std::size_t piece,const ImplicitFragmentId& id)const{
    if(piece>=data_->pieces.size())
        return {std::nullopt,{{"CYLINDRICAL_ML_PIECE","common piece ordinal is outside this connection",detail::location}}};
    const auto& sides=data_->pieces[piece].sides;
    for(std::size_t s=0;s<sides.size();++s)if(id==sides[s].fragment)return success(sides[1-s].fragment);
    return {std::nullopt,{{"CYLINDRICAL_ML_FRAGMENT","fragment ID is not an active side of this common piece",detail::location}}};
}
Result<OutwardNormalQuery> CylindricalMLInterfacePiece::outward_normals(std::size_t side,const ExactPhysicalPoint& point,
    NormalQueryRequest request)const{
    if(side>=sides.size())return {std::nullopt,{{"FINITE_INCIDENCE_SIDE","common face side must be coarse or fine",detail::location}}};
    return detail::finite_outward_normals(direction,sides[side].sigma,point,std::move(request));
}

}

// 2026-12-26 18:43 +0800 | Kunpeng Zhong | edit (Codex-assisted)
