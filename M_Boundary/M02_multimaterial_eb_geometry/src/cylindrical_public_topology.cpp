// SPDX-License-Identifier: GPL-3.0-only
#include "cylindrical_public_detail.hpp"
#include "cylindrical_skeleton_detail.hpp"
#include "cylindrical_aligned_detail.hpp"
#include "cylindrical_angular.hpp"
#include "cylindrical_channel_detail.hpp"
#include "cylindrical_height_detail.hpp"
#include "cylindrical_nodal.hpp"
#include "nodal_contract.hpp"
#include "cylindrical_ml_detail.hpp"
#include "cylindrical_ml_refinement_detail.hpp"
#include <limits>
#include <type_traits>
#include "implicit_topology_detail.hpp"
#include "implicit_feature_contacts.hpp"
#include <algoplasma/geometry/cylindrical_grid.hpp>
#include <boost/uuid/detail/sha1.hpp>
#include <algorithm>
#include <cmath>

namespace algoplasma::geometry::implicit::detail {
const CylindricalGrid& cylindrical_host_grid(const CylindricalSkeleton& graph) noexcept {
    return std::visit([](const auto& owner)->const CylindricalGrid&{
        if constexpr(std::is_same_v<std::decay_t<decltype(*owner)>,CylindricalPureTopology>){
            if(owner->angular)return owner->angular->host;
            if(owner->aligned)return owner->aligned->host;
            if(owner->channel)return owner->channel->host;
        }
        return owner->grid;
    },graph.geometry);
}

FragmentCellScope cylindrical_host_cell_scope(const CylindricalGrid& grid,const CylindricalCell& c) {
    const auto r=c.offset[0],a=c.offset[1],z=c.offset[2];
    const auto turn=[&](std::size_t index){
        const CylindricalTurn t(index,grid.shape[1]);
        return t.numerator()==0?std::string("0"):
            "2*pi*"+std::to_string(t.numerator())+"/"+std::to_string(t.denominator());
    };
    const auto& request=grid.request;
    const auto radial=[&](auto i){return request.radial_binary_edges.empty()?request.radial_edges[i]:text(grid.radial_edges[i]);};
    const auto axial=[&](auto i){return request.axial_binary_edges.empty()?request.axial_edges[i]:text(grid.axial_edges[i]);};
    return {Coordinates::RPhiZ,c.key,{radial(r),turn(a),axial(z)},
        {radial(r+1),turn(a+1),axial(z+1)}};
}

namespace {
constexpr const char* stage_grid="cylindrical external grid";
constexpr const char* stage_material="cylindrical material evidence";
constexpr const char* stage_publish="cylindrical snapshot publication";

void require(bool valid,const char* code,const char* message,const char* location=stage_publish) {
    if(!valid)fail(code,message,location);
}
template<class T>
T checked(Result<T> result) {
    if(!result){
        const auto& d=result.diagnostics.front();
        fail(d.code,d.message,d.location);
    }
    return std::move(*result.value);
}

class Encoding {
public:
    Encoding(std::size_t maximum,const char* code):maximum_(maximum),code_(code){}
    void add(std::string_view token) {
        const auto prefix=std::to_string(token.size());
        require(prefix.size()+1<=maximum_-value.size()&&token.size()<=maximum_-value.size()-prefix.size()-1,
            code_,"cylindrical graph encoding exceeds the character limit");
        charge_record(prefix.size()+1+token.size());
        value+=prefix;
        value+=':';
        value+=token;
    }
    template<class Number>void number(Number value){add(std::to_string(value));}
    std::string value;
private:
    std::size_t maximum_;
    const char* code_;
};

std::shared_ptr<const std::string> identity(const CylindricalGrid& grid,const MaterialTopologyOptions& options,
    const std::string& definition,bool joined_horizontal_intervals,const std::vector<bool>* active=nullptr) {
    Encoding name(options.limits.maximum_identity_characters,"TOPOLOGY_IDENTITY_BUDGET");
    name.add(joined_horizontal_intervals?"cylindrical-grid-topology-v2":"cylindrical-grid-topology-v1");
    name.add(definition);
    name.add(options.geometry_version);
    name.add(options.version);
    name.add(grid.request.id);
    name.add(grid.request.version);
    name.number(grid.request.layer.ml);
    name.number(grid.request.layer.mg);
    for(auto i:grid.request.first_cell)name.number(i);
    name.number(grid.request.sectors);
    for(const auto* axis:{&grid.radial_edges,&grid.axial_edges}){
        name.number(axis->size());
        for(const auto& q:*axis){charge_node();name.add(text(q));}
    }
    if(active){
        name.add("active host cell spans");
        std::size_t start=0;
        const auto span=[&](std::size_t end){
            if(start==end)return;
            name.number(start);
            name.number(end-start);
        };
        for(std::size_t row=0;row<active->size();++row){
            charge_node();
            if((*active)[row])continue;
            span(row);
            start=row+1;
        }
        span(active->size());
    }
    charge_record();
    return std::make_shared<const std::string>(std::move(name.value));
}

std::shared_ptr<const std::string> compact_key_prefix(std::string_view identity) {
    // Lookup and detached face scopes retain the full canonical identity.
    // Keep the display keys of individual supports bounded even on large grids.
    boost::uuids::detail::sha1 digest;
    digest.process_bytes(identity.data(),identity.size());
    boost::uuids::detail::sha1::digest_type words;
    digest.get_digest(words);
    std::string prefix="cylindrical";
    constexpr char hex[]="0123456789abcdef";
    for(auto word:words)for(int shift=28;shift>=0;shift-=4)prefix+=hex[(word>>shift)&15u];
    charge_record(prefix.size()+1);
    return std::make_shared<const std::string>(std::move(prefix));
}

void check_topology_options(const MaterialTopologyOptions& options) {
    require(!options.geometry_version.empty()&&!options.version.empty(),"TOPOLOGY_INPUT_VERSION",
        "nonempty geometry and topology versions are required",stage_grid);
    require(options.worker_count!=0,"TOPOLOGY_INPUT_WORKERS","worker count must be positive",stage_grid);
    require(options.worker_count==1,"CYLINDRICAL_WORKERS_UNSUPPORTED","the cylindrical constructor is serial",stage_grid);
    require(options.maximum_local_depth==MaterialTopologyOptions{}.maximum_local_depth||options.maximum_local_depth==0,
        "CYLINDRICAL_LOCAL_DEPTH_UNSUPPORTED","cylindrical construction uses fixed native support without adaptive local subdivision",stage_grid);
    require(!options.roi,"CYLINDRICAL_ROI_UNSUPPORTED","cylindrical construction requires the complete physical grid",stage_grid);
}

template<class GridView>
CylindricalGridRequest request_base(const GridView& view,const MaterialTopologyLimits& limits) {
    require(!view.halo,"CYLINDRICAL_HALO_UNSUPPORTED","cylindrical construction requires a physical domain without halo cells",stage_grid);
    const auto* uniform=std::get_if<FullTurnUniformSectors>(&view.angular);
    require(uniform,"CYLINDRICAL_ANGULAR_LAYOUT_UNSUPPORTED",
        "cylindrical construction requires an exact periodic full turn with equal sectors starting at zero",stage_grid);
    require(view.radial_edges.size()>=2&&view.axial_edges.size()>=2,"FACE_GRID_EDGES",
        "radial and axial coordinates each require at least two edges",stage_grid);
    require(uniform->sectors!=0,"CYLINDRICAL_SECTORS","a complete revolution requires at least one equal sector",stage_grid);
    auto remaining=limits.maximum_cells;
    for(const auto count:{view.radial_edges.size()-1,uniform->sectors,view.axial_edges.size()-1}){
        require(count<=remaining,"FACE_GRID_COUNT_BUDGET","physical cylindrical cells exceed request limits",stage_grid);
        remaining/=count;
    }
    charge_record(view.id.size());
    charge_record(view.version.size());
    return {view.id,view.version,view.layer,{},{},uniform->sectors,view.first_cell,
        limits.maximum_cells,limits.maximum_faces,limits.maximum_incidences,limits.maximum_features};
}
CylindricalGridRequest native_request(const CylindricalGridView& view,const MaterialTopologyLimits& limits) {
    auto request=request_base(view,limits);
    for(const auto* axis:{&view.radial_edges,&view.axial_edges}){
        for(const auto& token:*axis){charge_node();charge_record(token.size());charge_record();}
    }
    request.radial_edges=view.radial_edges;
    request.axial_edges=view.axial_edges;
    return request;
}
std::vector<double> binary_axis(BinaryGridEdgesView axis,const char* location) {
    require(axis.has_data(),"TOPOLOGY_INPUT_GRID","binary grid edge view requires non-null data",location);
    require(axis.size()<=std::vector<double>{}.max_size(),"FACE_GRID_SIZE","binary grid axis exceeds the container capacity",location);
    charge_record(axis.size());
    std::vector<double> edges;
    edges.reserve(axis.size());
    for(std::size_t i=0;i<axis.size();++i){
        charge_node();
        const auto edge=axis[i];
        if(!std::isfinite(edge))fail("FACE_GRID_NUMBER","binary grid edge must be finite",std::string(location)+"/"+std::to_string(i));
        edges.push_back(edge);
    }
    return edges;
}
CylindricalGridRequest native_request(const CylindricalBinaryGridView& view,const MaterialTopologyLimits& limits) {
    auto request=request_base(view,limits);
    request.radial_binary_edges=binary_axis(view.radial_edges,"grid/radial edges");
    request.axial_binary_edges=binary_axis(view.axial_edges,"grid/axial edges");
    return request;
}

bool starts_cut(const Diagnostic& d) {
    return d.code=="CYLINDRICAL_CUT_UNRESOLVED";
}
bool supports_another_cut(const Diagnostic& d){
    return d.code=="CYLINDRICAL_SECTION_SCOPE"||d.code=="CYLINDRICAL_SECTION_PLANE"||
        d.code=="CYLINDRICAL_SECTION_RULE";
}

ImplicitTopologyFailureKind classify(const std::vector<Diagnostic>& diagnostics) {
    auto kind=topology_failure_kind(diagnostics);
    if(kind==ImplicitTopologyFailureKind::BudgetExhausted)return kind;
    const auto& code=diagnostics.back().code;
    if(code.rfind("LEVEL_SET_",0)==0||code=="CYLINDRICAL_SECTORS"||code=="CYLINDRICAL_RADIUS"||code=="LINE_NUMBER"||code=="NUMBER_SYNTAX"||
        code=="RATIONAL_RANGE"||code.rfind("FACE_GRID_",0)==0)
        return ImplicitTopologyFailureKind::Input;
    if(code=="CYLINDRICAL_ANGULAR_REGION"||code=="CYLINDRICAL_SECTION_SCOPE"||code=="CYLINDRICAL_SECTION_PLANE"||
        code=="CYLINDRICAL_SECTION_RULE"||code=="CYLINDRICAL_SECTION_RAY"||
        code=="CYLINDRICAL_ALIGNED_RADIUS_EXACT"||code=="CYLINDRICAL_ALIGNED_RULE"||
        code=="CYLINDRICAL_RZ_EXPRESSION"||code=="CYLINDRICAL_RZ_MULTIPLE_SOURCES"||
        code=="CYLINDRICAL_RZ_REGULAR_FACET"||code=="CYLINDRICAL_RZ_OPENING"||
        code=="CYLINDRICAL_HEIGHT_EXPRESSION"||code=="CYLINDRICAL_HEIGHT_CAPS"||code=="CYLINDRICAL_HEIGHT_AXIS"||
        code.rfind("CYLINDRICAL_HEIGHT_ANGULAR_",0)==0||code.rfind("CYLINDRICAL_HEIGHT_PARABOLIC_",0)==0||
        code=="CYLINDRICAL_HEIGHT_CHORD_GRID"||
        code=="CYLINDRICAL_HEIGHT_CHORD_CAP"||code=="CYLINDRICAL_HEIGHT_CHORD_END"||code=="CYLINDRICAL_HEIGHT_CHORD_CORNER")
        return ImplicitTopologyFailureKind::Unsupported;
    if(code=="DIVISION_DOMAIN"||code.find("_DOMAIN")!=std::string::npos||code.rfind("RULE_",0)==0||
        code=="CYLINDRICAL_RZ_MATERIAL"||code=="CYLINDRICAL_RZ_INTERFACE"||code=="CYLINDRICAL_HEIGHT_RULE")
        return ImplicitTopologyFailureKind::MaterialEvidence;
    return kind;
}

class Publisher {
public:
    Publisher(const MaterialTopologyOptions& options,std::shared_ptr<CylindricalSkeleton> graph,ImplicitTopologyData& out,
        const std::vector<bool>* active)
        :options_(options),graph_(std::move(graph)),out_(out),
        grid_(cylindrical_host_grid(*graph_)),
        live_(out.input->identity),key_prefix_(compact_key_prefix(*live_)),active_(active) {}

    void run(AnalysisWork& work) {
        require(graph_->faces.size()<=options_.limits.maximum_faces,"TOPOLOGY_FACE_BUDGET","formal cylindrical face quota exhausted");
        require(graph_->points.size()<=options_.limits.maximum_features&&
            graph_->curves.size()<=options_.limits.maximum_features-graph_->points.size(),
            "TOPOLOGY_FEATURE_BUDGET","formal cylindrical feature quota exhausted");
        // The native graph already owns every occurrence. Plan the
        // formal tables from those rows, including repeated seam uses.
        // A tight request keeps the original checks in publication order.
        auto available=remaining_resource(work,AnalysisResource::Records);
        const auto reserve=[&](auto& table,std::size_t count){
            if(count<=available){table.reserve(count);available-=count;}
        };
        const auto& limits=options_.limits;
        if(!active_)reserve(out_.cells,grid_.cells.size());
        reserve(out_.faces,graph_->faces.size());
        reserve(out_.features,graph_->points.size()+graph_->curves.size());
        // Every use consumes at least three relations (itself, its
        // face and the feature). Never preallocate an inadmissible table.
        const auto maximum_uses=limits.maximum_relations/3;
        if(graph_->edge_uses.size()<=maximum_uses){
            reserve(out_.edge_uses,graph_->edge_uses.size());
            if(graph_->point_uses.size()<=maximum_uses-graph_->edge_uses.size())
                reserve(out_.point_uses,graph_->point_uses.size());
        }
        if(graph_->faces.size()<=limits.maximum_incidences/2)
            reserve(out_.incidences,2*graph_->faces.size());
        if(active_){charge_record(grid_.cells.size());published_cells_.resize(grid_.cells.size());}
        for(std::size_t row=0;row<grid_.cells.size();++row){
            charge_node();
            if(active_&&!(*active_)[row])continue;
            const auto& c=grid_.cells[row];
            if(active_)published_cells_[row]=out_.cells.size();
            auto key=checked_key({*key_prefix_,cell_address(c.key)},options_.limits.maximum_identity_characters);
            charge_record(key.size()+c.key.grid.size()+c.key.version.size()+1);
            out_.cells.push_back({id<ImplicitCellTag>(out_.cells.size()),std::move(key),c.key,{}});
        }
        std::visit([&](const auto& owner){
            auto count=owner->fragments.size();
            if constexpr(std::is_same_v<std::decay_t<decltype(*owner)>,CylindricalPureTopology>){
                if(owner->channel)count=owner->channel->fragments.size();
            }
            if(count<=limits.maximum_fragments)reserve(out_.fragments,count);
            publish_geometry(*owner);
        },graph_->geometry);
        publish_features(work);
        const auto* material=std::get_if<std::shared_ptr<const CylindricalPureTopology>>(&graph_->geometry);
        if(material&&(*material)->angular)publish_feature_contacts(out_,[&]{relation();});
        signature();
    }
private:
    const MaterialTopologyOptions& options_;
    // The builder alone has write access. Every detached handle takes
    // const ownership, and the draft is never exposed on failed publication.
    std::shared_ptr<CylindricalSkeleton> graph_;
    ImplicitTopologyData& out_;
    const CylindricalGrid& grid_;
    std::shared_ptr<const std::string> live_;
    std::shared_ptr<const std::string> key_prefix_;
    const std::vector<bool>* active_;
    std::vector<std::optional<std::size_t>> published_cells_;
    std::size_t relations_=0,source_bindings_=0,pieces_=0;

    template<class Tag>
    ImplicitId<Tag> id(std::size_t i) const {return ImplicitTopologyAccess::id<Tag>(live_,i);}
    void relation() {
        require(relations_<options_.limits.maximum_relations,"TOPOLOGY_RELATION_BUDGET","cylindrical relation quota exhausted");
        ++relations_;
        charge_record();
    }
    void fragment(std::size_t cell,const MaterialId& material,const std::vector<RegionTag>& regions){
        const auto row=active_?published_cells_.at(cell):std::optional<std::size_t>{cell};
        require(row.has_value(),"CYLINDRICAL_ML_CHILD_SCOPE","a native material fragment needs a published active host cell");
        auto& record=out_.cells.at(*row);
        auto scope=cylindrical_host_cell_scope(grid_,grid_.cells.at(cell));
        const auto ordinal=out_.fragments.size();
        auto key=checked_key({record.key,"fragment",std::to_string(record.fragments.size())},options_.limits.maximum_identity_characters);
        charge_record(key.size()+material.value.size()+2);
        for(const auto& region:regions){charge_node();charge_record(region.value.size()+1);}
        for(std::size_t a=0;a<3;++a){charge_record(scope.lower[a].size());charge_record(scope.upper[a].size());}
        auto volume=std::make_shared<const FragmentVolumeData>(FragmentVolumeData{key,std::move(scope),CylindricalVolumeRef{graph_,ordinal}});
        const auto fragment_id=id<ImplicitFragmentTag>(ordinal);
        relation();
        record.fragments.push_back(fragment_id);
        out_.fragments.push_back({fragment_id,std::move(key),record.id,material,regions,
            ImplicitTopologyAccess::volume(std::move(volume)),std::nullopt,{}});
    }

    void face(std::optional<std::size_t> background,std::array<std::optional<std::size_t>,2> slots,
        const SourceId* source,const CylindricalChannelFace* channel=nullptr){
        charge_node();
        const auto ordinal=out_.faces.size();
        const auto face_id=id<ImplicitFaceTag>(ordinal);
        const auto* carrier=background?&grid_.faces.at(*background):nullptr;
        const auto cell=carrier?std::nullopt:std::optional<CellKey>(out_.cells[out_.fragments.at(*slots[0]).cell.ordinal()].cell);
        auto address=carrier?face_address(carrier->key):cell_address(*cell);
        const bool embedded=channel?channel->embedded():source!=nullptr;
        auto key=checked_key({*key_prefix_,address,embedded?"original interface":"cylindrical face",std::to_string(ordinal)},options_.limits.maximum_identity_characters);
        CylindricalFaceRef support{graph_,key_prefix_,ordinal};
        ImplicitFaceDirection direction;
        std::vector<SurfaceTag> tags;
        if(embedded){
            direction.kind=source?ImplicitDirectionKind::SourceGradient:ImplicitDirectionKind::Piecewise;
            if(source){
                if(cylindrical_nodal(*graph_))charge_record(source->value.size()+1);
                direction.source=*source;
            }
            if(channel){
                for(const auto& tag:channel->tags){charge_node();charge_record(tag.value.size()+1);}
                tags=channel->tags;
            }else{
                auto& negative=out_.fragments.at(*slots[0]);
                auto& positive=out_.fragments.at(*slots[1]);
                for(const auto& spec:cylindrical_definition(*graph_).input().surfaces){
                    charge_node();
                    if(spec.source==*source&&(!spec.negative_material||*spec.negative_material==negative.material)&&
                        (!spec.positive_material||*spec.positive_material==positive.material)){
                        charge_record(spec.tag.value.size()+1);
                        tags.push_back(spec.tag);
                    }
                }
            }
        }else direction.axis=carrier->key.axis;
        const auto pieces=channel?channel->pieces.size():std::size_t(1);
        require(pieces<=options_.limits.maximum_pieces-pieces_,"TOPOLOGY_PIECE_BUDGET","formal cylindrical piece quota exhausted");
        pieces_+=pieces;
        const auto count=channel?(embedded?pieces:0):cylindrical_face_source_count(support,0);
        require(count<=options_.limits.maximum_source_bindings-source_bindings_,"TOPOLOGY_SOURCE_BINDING_BUDGET",
            "cylindrical source binding quota exhausted");
        source_bindings_+=count;
        const auto role=embedded?FaceRole::MaterialInterface:
            slots[0]&&slots[1]?FaceRole::OrdinaryChannel:FaceRole::PhysicalExterior;
        charge_record(key.size()+address.size()+2);
        auto geometry=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{
            nullptr,{ordinal},key,support,carrier?std::optional<GridFaceKey>(carrier->key):std::nullopt,cell,std::nullopt,live_}));
        std::array<ImplicitFaceSide,2> sides;
        for(std::size_t side=0;side<sides.size();++side){
            const int sigma=side==0?1:-1;
            if(!slots[side]){
                sides[side]={ImplicitSideKind::Exterior,std::nullopt,sigma};
                continue;
            }
            auto& fragment=out_.fragments.at(*slots[side]);
            sides[side]={ImplicitSideKind::Fragment,fragment.id,sigma};
            require(out_.incidences.size()<options_.limits.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET",
                "formal cylindrical incidence quota exhausted");
            const auto use=id<ImplicitIncidenceTag>(out_.incidences.size());
            relation();
            out_.incidences.push_back({use,fragment.id,face_id,side,sigma});
            relation();
            fragment.incidences.push_back(use);
        }
        out_.faces.push_back({face_id,std::move(key),std::move(geometry),role,std::move(direction),std::move(sides),std::move(tags),{},{},{}});
    }

    void publish_geometry(const CylindricalPureTopology& owner) {
        if(owner.channel){
            const auto& channel=*owner.channel;
            require(channel.fragments.size()<=options_.limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET","formal cylindrical fragment quota exhausted");
            for(const auto& f:channel.fragments){charge_node();fragment(f.host,f.material,f.regions);}
            for(const auto& f:channel.faces)face(f.host,f.fragments,f.source?&*f.source:nullptr,&f);
            return;
        }
        require(owner.fragments.size()<=options_.limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET","formal cylindrical fragment quota exhausted");
        for(const auto& f:owner.fragments){
            charge_node();
            auto cell=f.cell;
            if(owner.aligned)cell=owner.aligned->host_cells.at(f.cell);
            if(owner.angular)cell=owner.angular->host_cells.at(f.cell);
            fragment(cell,f.material,{f.region});
        }
        if(owner.height){
            for(const auto& f:owner.height->faces){
                const bool embedded=f.trim==CylindricalHeightTrim::Surface;
                const bool aligned=embedded&&owner.fragments[*f.fragments[0]].cell!=owner.fragments[*f.fragments[1]].cell;
                face(embedded&&!aligned?std::nullopt:std::optional<std::size_t>{f.carrier},f.fragments,embedded?&owner.height->proof.law.source:nullptr);
            }
            return;
        }
        for(const auto& f:owner.faces){
            std::array<std::optional<std::size_t>,2> slots;
            for(std::size_t side=0;side<slots.size();++side)if(f.incidences[side])slots[side]=f.incidences[side]->cell;
            if(owner.angular){
                const auto& binding=owner.angular->faces.at(f.grid_face);
                if(binding.orientation<0)std::swap(slots[0],slots[1]);
                const auto* source=binding.source?&owner.angular->planes.at(*binding.source).source:nullptr;
                face(binding.host_face,slots,source);
                continue;
            }
            if(!owner.aligned){
                face(f.grid_face,slots,nullptr);
                continue;
            }
            const auto& binding=*owner.aligned;
            const auto embedded=binding.interfaces.at(f.grid_face);
            if(embedded&&binding.law.slope<0)std::swap(slots[0],slots[1]);
            face(binding.host_faces.at(f.grid_face),slots,embedded?&binding.law.source:nullptr);
        }
    }
    void publish_geometry(const CylindricalCutTopology& owner) {
        require(owner.fragments.size()<=options_.limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET","formal cylindrical fragment quota exhausted");
        for(const auto& f:owner.fragments){
            charge_node();
            const auto sector=grid_.cells.at(f.cell).offset[1];
            const auto& material=*owner.footprints.at(sector).areas.at(f.area);
            fragment(f.cell,material.material,{material.region});
        }
        for(const auto& f:owner.faces){
            std::array<std::optional<std::size_t>,2> slots;
            for(std::size_t side=0;side<slots.size();++side)if(f.incidences[side])slots[side]=owner.incidences.at(*f.incidences[side]).fragment;
            face(f.grid_face,slots,f.grid_face?nullptr:&owner.plane.source);
        }
    }

    ImplicitFeatureId point_id(std::size_t i)const{return id<ImplicitFeatureTag>(i);}
    ImplicitFeatureId curve_id(std::size_t i)const{return id<ImplicitFeatureTag>(graph_->points.size()+i);}
    void feature(std::size_t i,int dimension,std::vector<ImplicitFeatureId> endpoints) {
        auto key=cylindrical_feature_key(*key_prefix_,i,dimension);
        charge_record(2*key.size()+2);
        auto backend=std::make_shared<const CylindricalFeatureRef>(CylindricalFeatureRef{graph_,i,dimension,key});
        auto support=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(
            FeatureGeometryData{key,std::move(backend)}));
        out_.features.push_back({id<ImplicitFeatureTag>(out_.features.size()),std::move(key),dimension,std::move(support),
            std::move(endpoints),{},{},{},{},{}});
    }
    template<class Id>
    void unique(std::vector<Id>& entries,Id entry){
        for(const auto& existing:entries){charge_comparison();if(existing==entry)return;}
        relation();
        entries.push_back(std::move(entry));
    }
    void associate_fragment(const ImplicitFaceRecord& face,std::size_t side,ImplicitFeatureRecord& feature){
        const auto& id=*face.sides[side].fragment;
        const auto& uses=out_.fragments[id.ordinal()].incidences;
        // At the axis many sectors share one feature, but each fragment
        // usually touches only a few faces. Estimate one face comparison
        // plus a binary search in the previous rows for each incidence.
        std::size_t cost=2;
        for(auto n=feature.faces.size()-1;n;n/=2)++cost;
        if(uses.size()>=feature.fragments.size()/cost){
            unique(feature.fragments,id);
            return;
        }

        // Both lists use this snapshot's face order. The current face is
        // last in the feature list. Its first incidence also handles both
        // sides of a periodic face belonging to the same fragment.
        const auto stop=feature.faces.end()-1;
        for(const auto& use:uses){
            const auto& earlier=out_.incidences[use.ordinal()];
            charge_comparison();
            if(earlier.face==face.id){
                if(earlier.side!=side)return;
                break;
            }
            if(std::binary_search(feature.faces.begin(),stop,earlier.face,[](const auto& a,const auto& b){
                charge_comparison();
                return a.ordinal()<b.ordinal();
            }))return;
        }
        relation();
        feature.fragments.push_back(id);
    }
    void associate(ImplicitFaceRecord& face,ImplicitFeatureRecord& feature,CylindricalFeatureRelation relation_kind){
        // Each face is published in one pass. Only its first occurrence
        // adds to the closure. Every occurrence still owns its use record.
        if(!feature.faces.empty())charge_comparison();
        if(feature.faces.empty()||feature.faces.back()!=face.id){
            relation();
            feature.faces.push_back(face.id);
            for(std::size_t i=0;i<face.sides.size();++i)
                if(face.sides[i].fragment)associate_fragment(face,i,feature);
        }
        if(relation_kind==CylindricalFeatureRelation::Interior)unique(face.internal_features,feature.id);
    }
    void publish_features(AnalysisWork& work){
        // A vertex on the axis can have many incidences. Limit speculative
        // storage even when construction will later stop at relation().
        auto allowance=std::min(options_.limits.maximum_relations-relations_,
                                remaining_resource(work,AnalysisResource::Records));
        const auto reserve=[&](auto& rows,std::size_t count){
            if(!count||count>allowance||count>options_.limits.maximum_relations-relations_)return;
            if(count>remaining_resource(work,AnalysisResource::Records))return;
            rows.reserve(count);
            allowance-=count;
        };
        for(std::size_t i=0;i<graph_->points.size();++i){
            charge_node();feature(i,0,{});
            auto& reverse=graph_->points[i].uses;
            reserve(out_.features.back().point_uses,reverse.size());
            reserve(out_.features.back().faces,reverse.size());
            // Publication rebuilds the reverse list with owning use IDs.
            // Finite point queries keep the lift address and face-to-use map.
            std::vector<std::size_t>().swap(reverse);
        }
        for(std::size_t i=0;i<graph_->curves.size();++i){
            charge_node();
            std::vector<ImplicitFeatureId> endpoints;
            for(const auto p:graph_->curves[i].endpoints)if(p){relation();endpoints.push_back(point_id(*p));}
            feature(i,1,std::move(endpoints));
            reserve(out_.features.back().edge_uses,graph_->curves[i].uses.size());
            reserve(out_.features.back().faces,graph_->curves[i].uses.size());
        }
        for(std::size_t i=0;i<graph_->faces.size();++i){
            charge_node();
            auto& face=out_.faces[i];
            const auto& native=graph_->faces[i];
            reserve(face.edge_uses,native.edges.size());
            reserve(face.point_uses,native.points.size());
            const auto geometry=face.geometry.finite_support();
            for(std::size_t local=0;local<native.edges.size();++local){
                const auto index=native.edges[local];
                const auto& use=graph_->edge_uses[index];
                const auto use_id=id<ImplicitEdgeUseTag>(index);
                auto& f=out_.features[curve_id(use.curve).ordinal()];
                relation();
                out_.edge_uses.push_back({use_id,face.id,f.id,std::nullopt,std::nullopt,std::nullopt,cylindrical_native_use(geometry,local)});
                relation();
                face.edge_uses.push_back(use_id);
                relation();
                f.edge_uses.push_back(use_id);
                associate(face,f,use.relation);
            }
            for(std::size_t local=0;local<native.points.size();++local){
                const auto index=native.points[local];
                auto& use=graph_->point_uses[index];
                const auto use_id=id<ImplicitPointUseTag>(index);
                auto& f=out_.features[use.point];
                std::vector<ImplicitPointBranch> ends;
                const auto endpoints=std::count_if(use.branches.begin(),use.branches.end(),
                    [](const auto& branch){return branch.end.has_value();});
                reserve(ends,endpoints);
                for(const auto& branch:use.branches)if(branch.end){
                    relation();
                    ends.push_back({id<ImplicitEdgeUseTag>(branch.edge_use),*branch.end});
                }
                relation();
                out_.point_uses.push_back({use_id,face.id,f.id,std::nullopt,use.branches.empty(),std::move(ends),
                    std::nullopt,std::nullopt,cylindrical_native_use(geometry,native.edges.size()+local)});
                relation();
                face.point_uses.push_back(use_id);
                relation();
                f.point_uses.push_back(use_id);
                // Endpoint occurrences are now fixed by the public edge
                // uses and end slots. For an interior contact both parameter
                // directions follow from the native curve's contact list
                // and the ordered face edges, also on a full-turn seam.
                std::vector<CylindricalSkeletonBranch>().swap(use.branches);
                associate(face,f,use.relation);
            }
        }
        // The raw uses are identities of occurrence, regardless of traversal order.
        const auto ordered=[](const auto& a,const auto& b){return a.id.ordinal()<b.id.ordinal();};
        if(!std::is_sorted(out_.edge_uses.begin(),out_.edge_uses.end(),ordered))
            std::sort(out_.edge_uses.begin(),out_.edge_uses.end(),ordered);
        if(!std::is_sorted(out_.point_uses.begin(),out_.point_uses.end(),ordered))
            std::sort(out_.point_uses.begin(),out_.point_uses.end(),ordered);
    }

    void signature() {
        Encoding s(options_.limits.maximum_signature_characters,"TOPOLOGY_SIGNATURE_BUDGET");
        s.add(*live_);
        s.number(out_.cells.size());
        s.number(out_.fragments.size());
        for(const auto& f:out_.fragments){s.number(f.cell.ordinal());s.add(f.material.value);s.add(f.region_tags.front().value);}
        s.number(out_.faces.size());
        for(const auto& f:out_.faces){
            s.add(f.key);
            s.number(static_cast<unsigned>(f.role));
            for(const auto& side:f.sides){s.number(side.sigma);s.add(side.fragment?std::to_string(side.fragment->ordinal()):"exterior");}
        }
        s.number(out_.features.size());
        s.number(out_.edge_uses.size());
        s.number(out_.point_uses.size());
        append_feature_contacts(out_,[&](const std::string& t){s.add(t);});
        out_.signature=std::move(s.value);
    }
};
}

CylindricalGridRequest read_cylindrical_grid(const CylindricalGridView& view,const MaterialTopologyLimits& limits){
    return native_request(view,limits);
}
CylindricalGridRequest read_cylindrical_grid(const CylindricalBinaryGridView& view,const MaterialTopologyLimits& limits){
    return native_request(view,limits);
}

ImplicitTopologySnapshot publish_snapshot(const CheckedDefinition& definition,const MaterialTopologyOptions& options,
    CylindricalSkeletonOwner native,AnalysisWork& work,const AnalysisConsumption& before,const std::vector<bool>* active=nullptr){
    auto graph=std::make_shared<CylindricalSkeleton>(
        checked(assemble_cylindrical_skeleton_with_work(std::move(native),work)));
    const auto source=source_identity(definition,options.limits.maximum_identity_characters);
    auto name=identity(cylindrical_host_grid(*graph),options,*source,graph->joined_horizontal_intervals,active);
    charge_record(2);
    auto data=std::make_shared<ImplicitTopologyData>();
    data->input=std::make_shared<const ImplicitTopologyInput>(definition,CylindricalTopologyBackend{options,graph},std::move(name));
    Publisher(options,std::move(graph),*data,active).run(work);
    data->used=difference(work.used,before);
    return ImplicitTopologyAccess::snapshot(std::move(data));
}

template<class Field,class GridView>
Result<ImplicitTopologyOutcome> cylindrical_topology(const Field& definition,const GridView& view,
    const MaterialTopologyOptions& options) {
    AnalysisWork work{options.budget,{}};
    ImplicitTopologyOutcome result;
    ImplicitTopologyFailure failure_record;
    failure_record.stage=stage_grid;
    try {
        NumericExecutionScope numeric;
        AnalysisScope scope(work);
        (void)remaining_resource(work,AnalysisResource::Nodes);
        check_topology_options(options);
        const auto request=read_cylindrical_grid(view,options.limits);
        failure_record.stage=stage_material;
        if constexpr(std::is_same_v<Field,NodalLevelSet>){
            auto grid=checked(build_cylindrical_grid_with_work(request,work));
            const auto nr=grid.radial_edges.size(),nz=grid.axial_edges.size();
            require(nr<=std::numeric_limits<std::size_t>::max()/nz,"FACE_GRID_COUNT_BUDGET",
                "cylindrical node count overflow",stage_grid);
            validate_nodal(definition,view.id,view.version,view.layer,options.geometry_version,nr*nz,work);
            check_lattice(definition,view.first_cell,request.sectors,{&view.radial_edges,nullptr,&view.axial_edges});
            require(grid.cells.size()<=options.limits.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET",
                "each physical cell needs at least one chamber",stage_material);
            auto native=nodal_meridian(definition,std::move(grid),options.limits.maximum_identity_characters,work);
            failure_record.stage=stage_publish;
            result.snapshot=publish_snapshot(native->definition,options,native,work,{});
        }else{
            auto p=build_cylindrical_partition_with_work(definition,request,options.limits.maximum_fragments,work);
            CylindricalSkeletonOwner native;
            if(p)native=std::move(*p.value);
            else if(!work.failure&&starts_cut(p.diagnostics.front())){
                auto aligned=build_cylindrical_aligned_with_work(definition,request,options.limits.maximum_fragments,work);
                if(!aligned&&(work.failure||aligned.diagnostics.front().code!="CYLINDRICAL_ALIGNED_RULE")){
                    failure_record.diagnostics=p.diagnostics;
                    (void)checked(std::move(aligned));
                }
                auto candidate=aligned?std::move(*aligned.value):std::nullopt;
                if(candidate)native=std::move(*candidate);
                else{
                    auto c=build_cylindrical_cut_with_work(definition,request,work);
                    if(!c)failure_record.diagnostics=std::move(p.diagnostics);
                    if(!c&&!work.failure&&supports_another_cut(c.diagnostics.front())){
                        auto channel=build_cylindrical_channel_with_work(definition,request,work);
                        if(!channel){
                            if(!aligned)failure_record.diagnostics.push_back(aligned.diagnostics.front());
                            failure_record.diagnostics.push_back(c.diagnostics.front());
                        }
                        if(!channel&&!work.failure&&channel.diagnostics.front().code=="CYLINDRICAL_RZ_EXPRESSION"){
                            const auto original=channel.diagnostics.front();
                            auto height=build_cylindrical_height_with_work(definition,request,work);
                            if(!height)failure_record.diagnostics.push_back(original);
                            native=checked(std::move(height));
                        }else native=checked(std::move(channel));
                    }else native=checked(std::move(c));
                }
            }else native=checked(std::move(p));

            failure_record.stage=stage_publish;
            result.snapshot=publish_snapshot(definition,options,std::move(native),work,{});
        }
    }catch(const Failure& e){
        const auto& code=e.diagnostic.code;
        const bool publication_budget=failure_record.stage==stage_publish&&code.rfind("TOPOLOGY_",0)==0&&
            code.size()>=7&&code.compare(code.size()-7,7,"_BUDGET")==0;
        const auto* resource=work.failure?&*work.failure:publication_budget?&e.diagnostic:nullptr;
        if(resource)failure_record.diagnostics.insert(failure_record.diagnostics.begin(),*resource);
        if(!resource||resource->code!=code||resource->location!=e.diagnostic.location)
            failure_record.diagnostics.push_back(e.diagnostic);
        failure_record.kind=classify(failure_record.diagnostics);
        result.failures.push_back(std::move(failure_record));
    }
    result.consumption=work.used;
    return success(std::move(result));
}

namespace {
std::shared_ptr<const CylindricalPureTopology> certified_channel_window(const CheckedDefinition& definition,
    const CylindricalGridRequest& layout,AnalysisWork& work,const std::vector<Rational>& splits={},unsigned support_axis=0,
    std::optional<std::size_t> height_axis={},bool* expression_unsupported=nullptr,CylindricalCapProbe* cap_probe=nullptr){
    auto channel=build_cylindrical_channel_with_work(definition,layout,work,splits,support_axis,
        CylindricalChannelAdmission::HostRadialSquare,cap_probe);
    if(!channel&&!work.failure){
        rethrow_numeric_environment_failure(channel.diagnostics);
        const auto& d=channel.diagnostics.front();
        if(d.code=="CYLINDRICAL_RZ_RADIUS_EXACT"||
            topology_failure_kind(channel.diagnostics)==ImplicitTopologyFailureKind::BudgetExhausted)
            fail(d.code,d.message,d.location);
        if(height_axis&&d.code=="CYLINDRICAL_RZ_EXPRESSION"){
            const auto normal=*height_axis==static_cast<std::size_t>(CylindricalAxis::Radial)?"radial":"axial";
            auto height=build_cylindrical_height_with_work(definition,layout,work);
            if(!height){
                if(work.failure){
                    const auto& stopped=*work.failure;
                    fail(stopped.code,stopped.message,stopped.location);
                }
                rethrow_numeric_environment_failure(height.diagnostics);
                const auto& why=height.diagnostics.front();
                if(topology_failure_kind(height.diagnostics)==ImplicitTopologyFailureKind::BudgetExhausted)
                    fail(why.code,why.message,why.location);
                fail("CYLINDRICAL_ML_AXIAL_SUPPORT","cannot certify the actual "+std::string(normal)+" height window: "+why.message,d.location);
            }
            auto owner=checked(std::move(height));
            const bool axial=*height_axis==static_cast<std::size_t>(CylindricalAxis::Axial);
            if(!owner->height||(!axial&&!cylindrical_height_is_axisymmetric(owner->height->proof)))
                fail("CYLINDRICAL_ML_AXIAL_SUPPORT","the "+std::string(normal)+" activity window needs a certified revolved or clipped opening",d.location);
            return owner;
        }
        // The public diagnostic also covers unproved materials and geometry.
        // Only an unsupported expression is a reason to try the full host.
        if(expression_unsupported)*expression_unsupported=d.code=="CYLINDRICAL_RZ_EXPRESSION";
        if(cap_probe&&d.code!="CYLINDRICAL_RZ_EXPRESSION")cap_probe->possible=false;
        fail("CYLINDRICAL_ML_AXIAL_SUPPORT","axial window needs certified pure or orthogonal RZ support: "+d.message,d.location);
    }
    auto owner=checked(std::move(channel));
    const auto& data=*owner;
    if(data.grid.radial_edges.front()==0)for(const auto& axis:data.grid.axis_segments){
        charge_node();
        const auto j=axis.axial_cell;
        const auto z=(data.grid.axial_edges[j]+data.grid.axial_edges[j+1])/Rational(2);
        const auto point=checked(cylindrical_rz_point_with_work(data.channel->proof,{Rational(0),z},work));
        if(point.material.state!=MaterialState::Interior)
            fail("CYLINDRICAL_ML_AXIAL_SUPPORT","open axial segments require a unique physical material at the axis",
                layout.id+"/axis/"+text(z));
    }
    return owner;
}
ImplicitTopologySnapshot ml_window(const CheckedDefinition& definition,const CylindricalGridRequest& layout,
    const MaterialTopologyOptions& options,AnalysisWork& work,std::optional<std::size_t> height_axis,bool* expression_unsupported=nullptr,
    CylindricalCapProbe* cap_probe=nullptr){
    const auto before=work.used;
    check_topology_options(options);
    auto native=build_cylindrical_pure_with_work(definition,layout,work);
    if(!native&&!work.failure&&starts_cut(native.diagnostics.front()))
        return publish_snapshot(definition,options,certified_channel_window(definition,layout,work,{},0,height_axis,expression_unsupported,cap_probe),work,before);
    return publish_snapshot(definition,options,checked(std::move(native)),work,before);
}
}
ImplicitTopologySnapshot publish_cylindrical_ml_window(const CheckedDefinition& definition,const CylindricalGridRequest& layout,
    const MaterialTopologyOptions& options,AnalysisWork& work,bool* expression_unsupported,CylindricalCapProbe* cap_probe){
    if(cap_probe)cap_probe->possible=false;
    if(expression_unsupported)*expression_unsupported=false;
    return ml_window(definition,layout,options,work,{},expression_unsupported,cap_probe);
}
ImplicitTopologySnapshot publish_cylindrical_ml_end_window(const CheckedDefinition& definition,const CylindricalGridRequest& layout,
    std::size_t axis,const MaterialTopologyOptions& options,AnalysisWork& work){
    return ml_window(definition,layout,options,work,axis);
}
ImplicitTopologySnapshot publish_cylindrical_ml_active_window(const CheckedDefinition& definition,
    const CylindricalGridRequest& layout,const std::vector<bool>& active,const MaterialTopologyOptions& options,AnalysisWork& work){
    const auto before=work.used;
    check_topology_options(options);
    auto native=checked(build_cylindrical_active_channel_with_work(definition,layout,active,work));
    return publish_snapshot(definition,options,std::move(native),work,before,&active);
}
ImplicitTopologySnapshot publish_cylindrical_ml_active_height_window(const CheckedDefinition& definition,const CylindricalGridRequest& layout,
    const std::vector<bool>& active,const MaterialTopologyOptions& options,AnalysisWork& work,HeightContact mode){
    const auto before=work.used;
    check_topology_options(options);
    auto native=build_cylindrical_active_height_with_work(definition,layout,active,work,mode);
    if(!native&&!work.failure)rethrow_numeric_environment_failure(native.diagnostics);
    if(!native&&!work.failure&&classify(native.diagnostics)==ImplicitTopologyFailureKind::Unsupported){
        const auto& d=native.diagnostics.front();
        fail("CYLINDRICAL_HEIGHT_ACTIVE_SUPPORT",d.code+": "+d.message,d.location);
    }
    return publish_snapshot(definition,options,checked(std::move(native)),work,before,&active);
}
ImplicitTopologySnapshot publish_cylindrical_ml_refined_window(const CheckedDefinition& definition,
    const CylindricalGridRequest& layout,const std::vector<Rational>& splits,const MaterialTopologyOptions& options,AnalysisWork& work,
    unsigned support_axis){
    const auto before=work.used;
    check_topology_options(options);
    return publish_snapshot(definition,options,certified_channel_window(definition,layout,work,splits,support_axis),work,before);
}
}

namespace algoplasma::geometry::implicit {
Result<ImplicitTopologyOutcome> build_material_topology(const CheckedDefinition& definition,const CartesianGrid3& grid,
    const MaterialTopologyOptions& options) {
    return build_material_topology(definition,MaterialTopologyRequest{grid,options.roi,options.geometry_version,options.version,
        options.budget,options.worker_count,options.limits,options.maximum_local_depth});
}
Result<ImplicitTopologyOutcome> build_material_topology(const NodalLevelSet& field,const CylindricalGridView& grid,
    const MaterialTopologyOptions& options) {
    return detail::cylindrical_topology(field,grid,options);
}
Result<ImplicitTopologyOutcome> build_material_topology(const CheckedDefinition& definition,const CylindricalGridView& grid,
    const MaterialTopologyOptions& options) {
    return detail::cylindrical_topology(definition,grid,options);
}
Result<ImplicitTopologyOutcome> build_material_topology(const CheckedDefinition& definition,const CylindricalBinaryGridView& grid,
    const MaterialTopologyOptions& options) {
    return detail::cylindrical_topology(definition,grid,options);
}
}

// 2026-12-27 14:19 +0800 | Kunpeng Zhong | edit (Codex-assisted)
