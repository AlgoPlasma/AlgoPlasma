// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_feature_contacts.hpp"
#include "adaptive_shared_topology.hpp"
#include "adaptive_grid_proofs.hpp"
#include "regular_double_cap_mother.hpp"
#include "adaptive_mother_geometry.hpp"
#include "local_cell_analysis_detail.hpp"
#include "section_sweep_detail.hpp"
#include "single_source_material_quota.hpp"
#include <algorithm>
#include <limits>
#include <map>

namespace algoplasma::geometry::implicit::detail {
AdaptiveSharedFeatureOwners::AdaptiveSharedFeatureOwners(const std::vector<std::size_t>& counts,std::optional<std::size_t> paired_owner)
    :paired_owner_(paired_owner){
    mother_require(!paired_owner_||(counts.size()==2&&*paired_owner_<2),"ADAPTIVE_SHARED_FEATURE_OWNER",
        "a preferred original owner is available only for an actual pair of shells");
    charge_record(counts.size());entries_.reserve(counts.size());
    for(std::size_t cell=0;cell<counts.size();++cell){
        const auto count=counts[cell];
        charge_record(count);auto& row=entries_.emplace_back();row.reserve(count);
        for(std::size_t ordinal=0;ordinal<count;++ordinal){charge_node();row.push_back({{cell,ordinal},1});}
    }
}

AdaptiveSharedFeatureOwner AdaptiveSharedFeatureOwners::canonical(AdaptiveSharedFeatureSource source){
    int direction=1;
    while(true){
        charge_node();
        const auto& next=entries_[source.cell][source.ordinal];
        if(next.source==source)return {source,direction};
        direction*=next.direction;source=next.source;
    }
}

void AdaptiveSharedFeatureOwners::connect(AdaptiveSharedFeatureSource first,AdaptiveSharedFeatureSource second,int direction,
    AdaptiveSharedFeatureConflict* conflict){
    if(conflict)*conflict={first,second};
    charge_node();
    const auto valid=[&](auto s){return s.cell<entries_.size()&&s.ordinal<entries_[s.cell].size();};
    mother_require(valid(first)&&valid(second)&&first.cell!=second.cell,"ADAPTIVE_SHARED_FEATURE_BIJECTION",
        "each physical match must bind two actual local features of distinct source shells");
    mother_require(direction==1||direction==-1,"ADAPTIVE_SHARED_FEATURE_DIRECTION","a physical feature transport is signed");
    auto low=canonical(first);auto high=canonical(second);
    direction*=low.direction*high.direction;
    if(low.source==high.source){
        mother_require(direction==1,"ADAPTIVE_SHARED_FEATURE_DIRECTION","the physical feature transport cycle must have consistent orientation");
        if(conflict)*conflict={};
        return;
    }
    if(low.source.cell==high.source.cell){
        if(conflict)*conflict={low.source,high.source};
        fail("ADAPTIVE_SHARED_FEATURE_BIJECTION","two distinct features of the same source shell cannot claim one physical feature","adaptive shared topology");
    }
    if(paired_owner_?high.source.cell==*paired_owner_:low.source.cell>high.source.cell)std::swap(low,high);
    entries_[high.source.cell][high.source.ordinal]={low.source,direction};
    if(conflict)*conflict={};
}

std::vector<std::vector<AdaptiveSharedFeatureOwner>> AdaptiveSharedFeatureOwners::finish(AdaptiveSharedFeatureConflict* conflict) &&{
    auto less=[](const auto& a,const auto& b){charge_comparison();return a<b;};
    for(std::size_t cell=0;cell<entries_.size();++cell){
        auto& row=entries_[cell];
        std::map<std::pair<std::size_t,std::size_t>,std::size_t,decltype(less)> seen(less);
        for(std::size_t ordinal=0;ordinal<row.size();++ordinal){
            if(conflict)*conflict={AdaptiveSharedFeatureSource{cell,ordinal},std::nullopt};
            row[ordinal]=canonical({cell,ordinal});
            const auto source=row[ordinal].source;
            charge_record();
            const auto [before,unique]=seen.emplace(std::make_pair(source.cell,source.ordinal),ordinal);
            if(!unique){
                if(conflict)(*conflict)[1]=AdaptiveSharedFeatureSource{cell,before->second};
                fail("ADAPTIVE_SHARED_FEATURE_BIJECTION","two distinct local features cannot be related through the same physical component",
                    "adaptive shared topology");
            }
        }
    }
    if(conflict)*conflict={};
    return std::move(entries_);
}

namespace {
void cap(std::size_t asked,std::size_t maximum,const char* code){
    mother_require(asked<=maximum,code,"actual physical grid capacity exhausted before allocation");
}

std::size_t product(std::size_t a,std::size_t b){
    mother_require(!b||a<=std::numeric_limits<std::size_t>::max()/b,"FACE_GRID_SIZE","physical grid count overflows size_t");
    return a*b;
}

void append(std::string& out,const std::string& text,std::size_t maximum,const char* code,AnalysisWork& work){
    auto prefix=std::to_string(text.size());
    const auto addition=mother_sum(mother_sum(prefix.size(),1),text.size());
    cap(mother_sum(out.size(),addition),maximum,code);
    mother_record(work,addition);out+=prefix;out+=':';out+=text;
}

template<class T>T accept(Result<T> outcome,const char* fallback){
    if(outcome)return std::move(*outcome.value);
    if(!outcome.diagnostics.empty()){
        const auto& e=outcome.diagnostics.front();fail(e.code,e.message,e.location);
    }
    fail(fallback,"an original physical grid operation did not complete","adaptive shared topology");
}

void append_diagnostics(std::vector<Diagnostic>& target,const std::vector<Diagnostic>& source){
    rethrow_numeric_environment_failure(source);
    for(const auto& observed:source)if(std::none_of(target.begin(),target.end(),[&](const auto& previous){
        return previous.code==observed.code&&previous.location==observed.location&&previous.message==observed.message;
    }))target.push_back(observed);
}

void finish_execution(ImplicitTopologyOutcome& out,std::shared_ptr<FaceExecutionData> report,
    const AnalysisWork& work,const AnalysisConsumption& before){
    out.consumption=difference(work.used,before);report->total=out.consumption;
    report->serial=difference(difference(report->total,report->cells.consumption),report->faces.consumption);
    out.execution_report=FacesAccess::report(std::move(report));
}

bool can_retry_projection(const ImplicitTopologyFailure& failure,AnalysisWork& work,SingleSourceMaterialQuota* quota){
    if(failure.kind!=ImplicitTopologyFailureKind::Unsupported||geometry_internal::stopped(work)||(quota&&quota->failure())||
        failure.diagnostics.empty()||failure.diagnostics.front().code!="CELL_PROJECTION_UNSUPPORTED")return false;
    // The old leaf could not prove an original planar endpoint section. A
    // separate full-grid certificate can supply that result without reusing
    // an incomplete leaf or overriding a domain or work stop.
    const auto& detail=failure.diagnostics;
    return std::none_of(detail.begin(),detail.end(),[](const auto& d){return d.code.find("_DOMAIN")!=std::string::npos;})&&
        std::any_of(detail.begin(),detail.end(),[](const auto& d){return d.code=="PLANAR_NONMONOTONE_UNSUPPORTED";});
}

void retain_projection_attempt(FaceExecutionData& report,const ImplicitTopologyFailure& prior,AnalysisWork& work){
    mother_record(work,mother_sum(8,prior.diagnostics.size()));mother_string(work,prior.stage);
    if(prior.cell){mother_string(work,prior.cell->grid);mother_string(work,prior.cell->version);}
    for(const auto& issue:prior.diagnostics){
        mother_string(work,issue.code);mother_string(work,issue.message);mother_string(work,issue.location);
    }
    report.failures.push_back({prior.stage,prior.cell,{},prior.diagnostics,{},{}});
}

struct SharedJoin {
    std::array<std::size_t,2> cells;
    AdaptiveSharedFace face;
    std::vector<AdaptiveSharedFeatureMatch> features;
};

struct PublicationFailure {
    std::optional<GridFaceKey> face;
    std::optional<FaceChart> chart;
    std::array<std::optional<std::pair<CellKey,std::size_t>>,2> features;
};

class SharedPublisher {
public:
    SharedPublisher(const std::vector<ImplicitTopologySnapshot>& local,const std::vector<std::shared_ptr<MotherGeometryContext>>& owners,
        const std::vector<SharedJoin>& joins,
        const ImplicitTopologyRequest& policy,const MaterialTopologyRequest* material,bool strip,bool tensor,AnalysisWork& work,PublicationFailure& failure)
        :local_(local),owners_(owners),joins_(joins),policy_(policy),material_(material),strip_(strip),tensor_(tensor),work_(work),failure_(failure){}

    ImplicitTopologySnapshot publish(SingleSourceMaterialQuota* quota,const AnalysisConsumption& start){
        mother_record(work_,mother_sum(2,local_.size()));out_=std::make_shared<ImplicitTopologyData>();
        index_.resize(local_.size());
        identity();
        cells();
        features();
        bind_wall_banks();
        faces();
        feature_relations();
        publish_feature_contacts(*out_,[&]{relation();});
        if(quota)mother_require(quota->pieces()==quota->pieces_materialized()&&quota->pieces()==quota->piece_factory_entries()&&
            quota->bindings()==quota->bindings_materialized()&&quota->bindings()==quota->binding_factory_entries(),
            "TOPOLOGY_QUOTA_COVERAGE","original owning pieces and bindings must agree with their factory reservations");
        signature();
        const auto& grid=policy_.boundary.preparation.faces.grid;
        local_cell_internal::account_grid(grid);mother_string(work_,policy_.version);
        mother_string(work_,policy_.boundary.preparation.faces.geometry_version);
        mother_string(work_,policy_.boundary.preparation.faces.source.value);
        mother_record(work_,48);
        using Request=std::variant<ImplicitTopologyRequest,MaterialTopologyRequest>;
        auto public_request=material_?std::make_shared<const Request>(*material_):std::make_shared<const Request>(policy_);
        const auto& definition=ImplicitTopologyAccess::get(local_[0]).input->definition;
        MotherTopologyRequest backend;backend.purpose=MotherPurpose::CompleteSourceRoot;
        backend.version=paired()?"paired original Cartesian roots":strip_?"original Cartesian strip":"original Cartesian grid";
        out_->input=std::make_shared<const ImplicitTopologyInput>(definition,
            MotherTopologyBackend{std::move(backend),nullptr,std::move(public_request)},identity_);
        check_leaf_source_work(work_);
        out_->used=difference(work_.used,start);
        return ImplicitTopologyAccess::snapshot(out_);
    }

private:
    using Original=AdaptiveSharedFeatureSource;
    struct OpeningAddress {std::size_t join,opening;};
    struct Index {
        std::size_t first_fragment=0;
        std::vector<std::optional<std::size_t>> feature,edge;
        std::vector<std::optional<OpeningAddress>> opening;
        std::vector<AdaptiveSharedFeatureOwner> feature_owner;
    };
    const std::vector<ImplicitTopologySnapshot>& local_;
    const std::vector<std::shared_ptr<MotherGeometryContext>>& owners_;
    const std::vector<SharedJoin>& joins_;
    const ImplicitTopologyRequest& policy_;
    const MaterialTopologyRequest* material_;
    const bool strip_,tensor_;
    AnalysisWork& work_;
    PublicationFailure& failure_;
    std::shared_ptr<const std::string> identity_;
    std::shared_ptr<ImplicitTopologyData> out_;
    std::vector<Index> index_;
    std::vector<Original> source_features_;
    std::size_t relations_=0;
    bool pending_banks_=false;

    bool has_isolated_=false;
    bool paired()const noexcept{return local_.size()==2;}

    template<class Tag>ImplicitId<Tag> id(std::size_t ordinal) const{return ImplicitTopologyAccess::id<Tag>(identity_,ordinal);}

    void relation(std::size_t count=1){
        const auto next=mother_sum(relations_,count);
        cap(next,policy_.maximum_relations,"TOPOLOGY_RELATION_BUDGET");
        mother_record(work_,count);relations_=next;
    }

    template<class T>void unique(std::vector<T>& entries,const T& value){
        for(const auto& old:entries){charge_comparison();if(old==value)return;}
        relation();entries.push_back(value);
    }

    template<class Append>void tensor_identity(const MotherGeometryContext& owner,const Append& add){
        const auto number=[&](std::size_t value){add(std::to_string(value));};
        add(cell_address(owner.root.cell));
        for(const auto& axis:owner.grid.exact_edges){
            number(axis.size());for(const auto& edge:axis){charge_node();add(edge);}
        }
        for(const auto& leaf:owner.leaves){
            charge_node();number(static_cast<std::size_t>(leaf.partition.route()));
            add(std::to_string(leaf.partition.monotonicity()?leaf.partition.monotonicity()->axis:-1));
            number(leaf.region_volume.size());for(auto body:leaf.region_volume)number(body);
        }
        for(const auto& face:owner.source->preparation().assembly().faces()){
            charge_node();number(static_cast<std::size_t>(face.analysis.backend()));number(face.patches.size());number(face.whole_zero.has_value());
        }
        number(owner.faces.size());
        for(const auto& face:owner.faces){
            charge_node();add(face.root_plane?std::to_string(*face.root_plane):"interior");
            number(face.children.size());for(auto piece:face.children)number(piece);
            number(face.finite.cycles.size());
            for(const auto& cycle:face.finite.cycles){number(cycle.size());for(auto use:cycle)number(use);}
        }
        number(owner.source->curves().size());
        for(const auto& curve:owner.source->curves()){
            charge_node();add(carrier_key(curve.carrier()));number(curve.charts().size());
            for(const auto& chart:curve.charts()){
                charge_node();const auto& raw=ComplexAccess::get(chart);
                number(static_cast<std::size_t>(raw.query.kind));number(chart.parameter_axis());add(std::to_string(raw.direction));
                for(const auto& endpoint:chart.domain())add(coordinate_key(endpoint));
            }
        }
        number(owner.features.size());
        for(const auto& feature:owner.features){
            charge_node();number(feature.finite.dimension);number(feature.published);number(feature.closed);
            number(feature.point.has_value());
            if(feature.point)for(const auto& coordinate:feature.point->coordinates())add(coordinate_key(coordinate));
            number(feature.spans.size());
            for(const auto& span:feature.spans){number(span.source_curve);add(std::to_string(span.direction));}
            number(feature.source_ends.size());for(auto end:feature.source_ends)number(end);
        }
        number(owner.occurrences.size());
        for(const auto& use:owner.occurrences){
            charge_node();number(use.face);number(use.feature);add(std::to_string(use.parameter_direction));
            number(use.source_uses.size());for(const auto source:use.source_uses)number(source.value);
        }
    }

    void identity(){
        std::string name;
        const auto add=[&](const std::string& text){append(name,text,policy_.maximum_identity_characters,
            tensor_?"TOPOLOGY_IDENTITY_BUDGET":"MOTHER_IDENTITY_BUDGET",work_);};
        if(tensor_)add(material_?"shared-tensor-material-v1":"shared-tensor-implicit-v1");
        else if(paired())add(material_?"adaptive-two-cell-material-v1":"adaptive-two-cell-implicit-v1");
        else if(strip_)add(material_?"adaptive-strip-material-v1":"adaptive-strip-implicit-v1");
        else add(material_?"adaptive-grid-material-v1":"adaptive-grid-implicit-v1");
        add(policy_.version);
        if(tensor_){
            add(*owners_.front()->definition_identity);
            const auto& faces=policy_.boundary.preparation.faces;
            add(faces.geometry_version);add(faces.source.value);add(std::to_string(owners_.size()));
        }
        if(paired())add(face_address(joins_.front().face.key));
        for(std::size_t side=0;side<local_.size();++side){
            charge_node();
            if(owners_[side]->source){add("tensor");tensor_identity(*owners_[side],add);}
            else {if(tensor_)add("adaptive");add(local_[side].signature());}
        }
        for(const auto& join:joins_){
            if(!paired())add(face_address(join.face.key));
            if(tensor_){
                add(std::to_string(join.face.publication_side));add(std::to_string(join.face.openings.size()));
                add(std::to_string(join.features.size()));
            }
            for(const auto& opening:join.face.openings){
                charge_node();for(const auto& side:opening.sides)add(std::to_string(side.face.ordinal()));
            }
            for(const auto& match:join.features){
                charge_node();for(auto feature:match.features)add(std::to_string(feature));add(std::to_string(match.orientation));
            }
        }
        mother_record(work_,1);identity_=std::make_shared<const std::string>(std::move(name));
    }

    std::string key(const char* type,std::size_t side,const std::string& original){
        std::string name;
        for(const auto& text:{std::string(type),std::to_string(side),original})
            append(name,text,policy_.maximum_identity_characters,"MOTHER_IDENTITY_BUDGET",work_);
        return name;
    }

    void cells(){
        for(std::size_t side=0;side<local_.size();++side){
            const auto& graph=local_[side];const auto& cell=graph.cells().front();
            mother_record(work_,6);local_cell_internal::account_text(cell.cell.grid);local_cell_internal::account_text(cell.cell.version);
            const auto current=id<ImplicitCellTag>(side);
            out_->cells.push_back({current,key("cell",side,cell.key),cell.cell,{}});
            index_[side].first_fragment=out_->fragments.size();
            for(const auto& fragment:graph.fragments()){
                charge_node();cap(mother_sum(out_->fragments.size(),1),policy_.maximum_fragments,"TOPOLOGY_FRAGMENT_BUDGET");
                const auto& old=ImplicitTopologyAccess::get(fragment.volume);
                auto name=key("fragment",side,fragment.key);
                mother_record(work_,8+fragment.region_tags.size());mother_string(work_,name);mother_string(work_,fragment.material.value);
                for(const auto& tag:fragment.region_tags)mother_string(work_,tag.value);
                auto volume=ImplicitTopologyAccess::volume(std::make_shared<const FragmentVolumeData>(FragmentVolumeData{
                    name,old.scope,old.support}));
                const auto assigned=id<ImplicitFragmentTag>(out_->fragments.size());
                out_->fragments.push_back({assigned,std::move(name),current,fragment.material,fragment.region_tags,std::move(volume),{}, {}});
                relation();out_->cells.back().fragments.push_back(assigned);
            }
        }
    }

    void resolve_feature_owners(){
        mother_record(work_,local_.size());
        std::vector<std::size_t> counts;counts.reserve(local_.size());
        for(std::size_t cell=0;cell<local_.size();++cell){
            if(const auto& g=owners_[cell]->adaptive)
                pending_banks_|=!g->skeleton.bank_points.empty()||!g->skeleton.bank_curves.empty();
            const auto count=local_[cell].features().size();
            mother_record(work_,count);index_[cell].feature.resize(count);counts.push_back(count);
        }
        AdaptiveSharedFeatureOwners owners(counts,paired()?std::optional(joins_.front().face.publication_side):std::nullopt);
        AdaptiveSharedFeatureConflict conflict;
        const SharedJoin* active=nullptr;
        try{
            for(const auto& join:joins_){
                active=&join;
                for(const auto& match:join.features)
                    owners.connect({join.cells[0],match.features[0]},{join.cells[1],match.features[1]},match.orientation,&conflict);
            }
            active=nullptr;
            auto rows=std::move(owners).finish(&conflict);
            for(std::size_t cell=0;cell<local_.size();++cell)index_[cell].feature_owner=std::move(rows[cell]);
        }catch(const Failure&){
            if(active){failure_.face=active->face.key;failure_.chart=active->face.chart;}
            locate_features(conflict);
            throw;
        }
        validate_feature_owners();
    }

    void locate_features(const AdaptiveSharedFeatureConflict& conflict){
        for(std::size_t i=0;i<conflict.size();++i)if(conflict[i]){
            const auto slot=conflict[i]->cell;
            if(slot>=local_.size()||conflict[i]->ordinal>=local_[slot].features().size())continue;
            const auto& cell=local_[slot].cells().front().cell;
            failure_.features[i].emplace(cell,conflict[i]->ordinal);
        }
    }

    void validate_feature_owners(){
        for(std::size_t cell=0;cell<local_.size();++cell){
            for(const auto& local:local_[cell].features()){
                const auto& owner=index_[cell].feature_owner[local.id.ordinal()];
                const auto target=owner.source;
                try{
                    charge_node();
                    const auto& original=local_[target.cell].features()[target.ordinal];
                    const auto ends=local.boundary_features.size();
                    mother_require(local.dimension==original.dimension&&(local.dimension!=0||owner.direction==1)&&
                            ends==original.boundary_features.size()&&(ends==0||ends==2),
                        "ADAPTIVE_SHARED_FEATURE_DIRECTION","identified features must retain their actual dimension and endpoint inventory");
                    for(std::size_t side=0;side<ends;++side){
                        charge_node();
                        const auto root=index_[cell].feature_owner[local.boundary_features[side].ordinal()].source;
                        const auto c=owner.direction>0?side:1-side;
                        const auto equivalent=index_[target.cell].feature_owner[original.boundary_features[c].ordinal()].source;
                        mother_require(root==equivalent,"ADAPTIVE_SHARED_FEATURE_DIRECTION",
                            "original endpoints must agree under the full signed physical feature transport");
                    }
                }catch(const Failure&){
                    const Original source{cell,local.id.ordinal()};
                    locate_features({source,source==target?std::nullopt:std::optional(target)});
                    throw;
                }
            }
        }
    }

    void features(){
        resolve_feature_owners();
        std::size_t vertices=0,curves=0,charts=0;
        for(std::size_t side=0;side<local_.size();++side)for(const auto& f:local_[side].features()){
            charge_node();const auto prior=f.id.ordinal();
            if(!(index_[side].feature_owner[prior].source==Original{side,prior}))continue;
            cap(mother_sum(out_->features.size(),1),policy_.maximum_features,"TOPOLOGY_FEATURE_BUDGET");
            const auto& old=ImplicitTopologyAccess::get(f.geometry);
            if(f.dimension==0){cap(++vertices,policy_.boundary.maximum_vertices,"COMPLEX_VERTEX_BUDGET");}
            else {
                cap(++curves,policy_.boundary.maximum_curves,"COMPLEX_CURVE_BUDGET");
                const auto& ordered=std::get<OrderedFeatureRef>(old.support);
                charts=mother_sum(charts,mother_chart_count(*ordered.mother()));
                cap(charts,policy_.boundary.maximum_charts,"COMPLEX_CHART_BUDGET");
            }
            mother_record(work_,10);
            auto name=key("feature",side,f.key);mother_string(work_,name);
            const auto at=out_->features.size();index_[side].feature[prior]=at;
            source_features_.push_back({side,prior});
            const auto& address=original_feature(side,prior);
            mother_string(work_,name);owners_[side]->features[address.feature].finite.key=name;
            auto geometry=ImplicitTopologyAccess::feature(std::make_shared<const FeatureGeometryData>(FeatureGeometryData{name,old.support}));
            out_->features.push_back({id<ImplicitFeatureTag>(at),std::move(name),f.dimension,std::move(geometry),{},{},{},{},{},{}});
        }
        for(std::size_t cell=0;cell<local_.size();++cell)for(const auto& f:local_[cell].features()){
            charge_node();const auto ordinal=f.id.ordinal();
            const auto selected=index_[cell].feature_owner[ordinal];
            if(selected.source==Original{cell,ordinal})continue;
            const auto& [owner,prior]=selected.source;
            mother_require(owner!=cell&&(paired()||owner<cell),"ADAPTIVE_SHARED_FEATURE_OWNER",
                "every noncanonical shell directly references its distinct canonical owning shell");
            mother_record(work_,2);
            index_[cell].feature[ordinal]=index_[owner].feature[prior];
            const auto& old=original_feature(cell,ordinal);
            const auto& target=original_feature(owner,prior);
            auto& transport=owners_[cell]->shared_features;
            if(transport.empty()){
                mother_record(work_,owners_[cell]->features.size());transport.resize(owners_[cell]->features.size());
            }
            transport[old.feature]=MotherFeatureTransport{target,selected.direction};
        }
        for(std::size_t at=0;at<source_features_.size();++at){
            const auto source=source_features_[at];const auto& original=local_[source.cell].features()[source.ordinal];
            for(const auto& point:original.boundary_features){
                charge_node();relation();out_->features[at].boundary_features.push_back(feature(source.cell,point));
            }
        }
    }

    // These are local geometry rows, never persistent IDs. A chart on one
    // donor is provisional until its *entire* arc, openings and real ends
    // have been matched in the original host grid.
    using BankKey=std::pair<std::size_t,std::size_t>;
    struct BankArc {
        const AdaptiveMotherCurve* curve;
        int normal;
        std::size_t slot,axis;
        bool cut,paired=false;
        std::optional<std::size_t> local{};
    };
    struct BankVertex {
        std::optional<std::size_t> published,local;
        std::vector<std::size_t> walls;
        bool on_arc=false;
    };
    struct BankFan {std::size_t expected=0,found=0;bool on_arc=false;};

    template<class Map,class Key>auto& bank_row(Map& map,const Key& key){
        charge_node();
        if(!map.count(key))relation();
        return map[key];
    }

    BankArc provisional_arc(const AdaptiveMotherGeometry& g,std::size_t row){
        const auto& curve=g.skeleton.curves.at(row);
        std::optional<BankArc> result;
        for(const auto& chart:curve.charts){
            charge_node();
            auto piece=std::get_if<std::size_t>(&chart.source);
            mother_require(piece!=nullptr,"ADAPTIVE_BANK_GEOMETRY","a bank arc needs actual planar charts");
            const auto& original=g.restrictions.pieces.at(*piece);
            const auto& banks=original.wall_banks;
            mother_require(banks&&banks->slot<2&&bool(banks->roots[0])==bool(banks->roots[1]),
                "ADAPTIVE_BANK_GEOMETRY","a tangent chart lacks its own wall proof");
            const auto n=std::size_t(original.plane->chart.normal_axis);
            const bool cut=bool(banks->roots[0]);
            mother_require(!result||(result->axis==n&&result->normal==banks->normal&&
                            result->slot==banks->slot&&result->cut==cut),
                "ADAPTIVE_BANK_GEOMETRY","physical role must be constant along a maximal arc");
            result=BankArc{&curve,banks->normal,banks->slot,n,cut};
        }
        mother_require(result&&curve.face_directions.size()==(result->cut?4u:2u),
            "ADAPTIVE_BANK_GEOMETRY","incomplete wall and opening incidences");
        return *result;
    }

    std::size_t expected_point_cells(std::size_t cell,std::size_t point){
        const auto& g=*owners_[cell]->adaptive;
        const auto& grid=policy_.boundary.preparation.faces.grid;
        const auto& root=g.faces.regions.cover().request().root;
        const auto mask=g.skeleton.points.at(point).physical_planes;
        std::size_t count=1;
        for(std::size_t axis=0;axis<3;++axis){
            charge_node();
            const auto planes=(mask>>(2*axis))&3u;
            if(!planes)continue;
            mother_require(planes!=3&&root.index[axis]>=grid.first_cell[axis],
                "ADAPTIVE_BANK_VERTEX","invalid physical point address");
            const auto i=std::size_t(root.index[axis]-grid.first_cell[axis])+(planes==2);
            mother_require(i<grid.edges[axis].size(),"ADAPTIVE_BANK_VERTEX","point outside its host grid");
            if(i&&i+1<grid.edges[axis].size())count*=2;
        }
        return count;
    }

    // CommonBoundary already proved exact finite arc coverage and a
    // bijection of the area components. Check the two occurrences of
    // each particular opening; a common material label is insufficient.
    void check_bank_join(const SharedJoin& join,const AdaptiveSharedFeatureMatch& match,
            BankArc& low,BankArc& high){
        mother_require(!low.paired&&!high.paired&&low.cut!=high.cut&&low.slot==0&&high.slot==1&&
                low.axis==high.axis&&int(low.axis)==join.face.chart.normal_axis&&low.normal==high.normal&&
                (match.orientation==1||match.orientation==-1),
            "ADAPTIVE_BANK_PAIR","need complementary donors on one internal plane with the same strict normal");
        std::array<std::optional<std::size_t>,2> first;
        std::size_t matched=0;
        for(const auto& opening:join.face.openings){
            charge_node();
            std::array<int,2> direction{};
            for(std::size_t side=0;side<2;++side){
                const auto& arc=side?high:low;
                const auto f=opening.sides[side].face.ordinal();
                for(const auto& [face,d]:arc.curve->face_directions){
                    charge_node();
                    if(face==f)direction[side]=d;
                }
            }
            if(!direction[0]&&!direction[1])continue;
            mother_require(direction[0]&&direction[0]==direction[1]*match.orientation,
                "ADAPTIVE_BANK_DIRECTIONS","the same finite openings must traverse opposite donors consistently");
            for(std::size_t side=0;side<2;++side){
                const auto v=opening.sides[side].fragment.ordinal();
                if(!matched)first[side]=v;
                else mother_require((first[side]!=v)==(side?high:low).cut,
                    "ADAPTIVE_BANK_OWNERS","two distinct volumes must face one actual common volume");
            }
            ++matched;
        }
        mother_require(matched==2,"ADAPTIVE_BANK_OPENINGS","two actual opening pairs must meet the common arc");
        low.paired=high.paired=true;
    }

    void bind_wall_banks(){
        // Most snapshots do not have a tangent zero arc. Leave all of
        // their point/face query budgets and storage unchanged.
        if(!pending_banks_)return;
        const SharedJoin* active=nullptr;
        AdaptiveSharedFeatureConflict conflict;
        try{
            match_wall_banks(active,conflict);
        }catch(const Failure&){
            if(active){failure_.face=active->face.key;failure_.chart=active->face.chart;}
            locate_features(conflict);
            throw;
        }
    }

    void match_wall_banks(const SharedJoin*& active,AdaptiveSharedFeatureConflict& conflict){
        std::map<BankKey,BankArc> arcs;
        std::map<BankKey,BankVertex> points;
        std::map<std::size_t,BankFan> fans;
        std::map<std::size_t,std::shared_ptr<AdaptiveBankIndex>> indices;
        const auto bind=[&](std::size_t cell,std::size_t feature,bool point,const auto& walls){
            for(std::size_t j=0;j<walls.size();++j){
                auto& row=bank_row(indices,cell);
                if(!row){relation();row=std::make_shared<AdaptiveBankIndex>();}
                auto& uses=bank_row(row->faces,walls[j]);
                const auto other=walls.size()==2?std::optional<std::size_t>(walls[1-j]):std::nullopt;
                relation();
                uses.push_back({feature,point,other});
            }
        };
        for(std::size_t cell=0;cell<owners_.size();++cell){
            charge_node();
            const auto& g=owners_[cell]->adaptive;
            if(!g)continue;
            const auto& s=g->skeleton;
            if(s.bank_points.empty()&&s.bank_curves.empty())continue;
            for(auto id:s.bank_points){
                relation();
                mother_require(points.try_emplace(BankKey{cell,id}).second,
                    "ADAPTIVE_BANK_VERTEX","repeated physical vertex proof");
            }
            for(auto row:s.bank_curves){
                const auto id=mother_sum(s.points.size(),row);
                const auto proof=provisional_arc(*g,row);
                relation();
                mother_require(arcs.emplace(BankKey{cell,id},proof).second,
                    "ADAPTIVE_BANK_PAIR","repeated original bank arc");
                for(auto p:proof.curve->ends)points.at({cell,p}).on_arc=true;
            }
            for(const auto& curve:s.curves){
                charge_node();
                for(auto p:curve.ends){
                    const auto found=points.find({cell,p});
                    if(found==points.end())continue;
                    for(const auto& [face,d]:curve.face_directions){
                        charge_node();
                        if(!g->faces.faces.at(face).physical_plane)unique(found->second.walls,face);
                    }
                }
            }
            for(const auto& f:local_[cell].features()){
                charge_node();
                const auto native=original_feature(cell,f.id.ordinal()).feature;
                if(f.dimension){
                    const auto arc=arcs.find({cell,native});
                    if(arc!=arcs.end()){
                        conflict[0]=Original{cell,f.id.ordinal()};
                        mother_require(!arc->second.local,"ADAPTIVE_BANK_PAIR","repeated original tangent arc");
                        arc->second.local=f.id.ordinal();
                        conflict={};
                    }
                    continue;
                }
                const auto found=points.find({cell,native});
                if(found==points.end())continue;
                conflict[0]=Original{cell,f.id.ordinal()};
                auto& vertex=found->second;
                vertex.local=f.id.ordinal();
                const auto formal=index_[cell].feature.at(f.id.ordinal());
                mother_require(formal&&!vertex.published,"ADAPTIVE_BANK_VERTEX","ambiguous vertex publication");
                vertex.published=formal;
                auto& fan=bank_row(fans,*formal);
                const auto expected=expected_point_cells(cell,native);
                mother_require(expected>=2&&(!fan.expected||fan.expected==expected),
                    "ADAPTIVE_BANK_VERTEX","point has incompatible incident host planes");
                fan.expected=expected;
                fan.on_arc|=vertex.on_arc;
                ++fan.found;
                conflict={};
            }
        }
        for(const auto& join:joins_)for(const auto& match:join.features){
            active=&join;
            for(std::size_t k=0;k<2;++k)conflict[k]=Original{join.cells[k],match.features[k]};
            charge_node();
            const auto a=arcs.find({join.cells[0],original_feature(join.cells[0],match.features[0]).feature});
            const auto b=arcs.find({join.cells[1],original_feature(join.cells[1],match.features[1]).feature});
            if(a!=arcs.end()||b!=arcs.end()){
                mother_require(a!=arcs.end()&&b!=arcs.end(),"ADAPTIVE_BANK_PAIR","unmatched tangent occurrence");
                check_bank_join(join,match,a->second,b->second);
            }
            active=nullptr;conflict={};
        }
        for(const auto& [key,arc]:arcs){
            conflict={};
            if(arc.local)conflict[0]=Original{key.first,*arc.local};
            charge_node();
            mother_require(arc.local&&arc.paired,"ADAPTIVE_BANK_PAIR","unpublished opposite tangent occurrence");
            if(!arc.cut){conflict={};continue;}
            const auto& g=*owners_[key.first]->adaptive;
            std::vector<std::size_t> walls;
            for(const auto& [row,d]:arc.curve->face_directions)
                if(!g.faces.faces.at(row).physical_plane)unique(walls,row);
            mother_require(walls.size()==2,"ADAPTIVE_BANK_PAIR","two genuine EB owners are required");
            for(auto p:arc.curve->ends){
                const auto& at=points.at({key.first,p}).walls;
                mother_require(at.size()==2&&std::is_permutation(at.begin(),at.end(),walls.begin()),
                    "ADAPTIVE_BANK_VERTEX","unexpected incident EB sector at bank endpoint");
            }
            bind(key.first,key.second,false,walls);
            conflict={};
        }
        for(const auto& [key,vertex]:points){
            if(vertex.local)conflict[0]=Original{key.first,*vertex.local};
            charge_node();
            mother_require(vertex.published.has_value(),"ADAPTIVE_BANK_VERTEX","missing formal vertex");
            const auto& fan=fans.at(*vertex.published);
            mother_require(fan.on_arc&&fan.expected==fan.found&&vertex.walls.size()<=(vertex.on_arc?2u:1u),
                "ADAPTIVE_BANK_VERTEX","every physical endpoint needs a complete matched host-cell fan");
            bind(key.first,key.second,true,vertex.walls);
            conflict={};
        }
        for(const auto& [cell,index]:indices)owners_[cell]->bank_index=index;
    }

    const MotherFeatureAddress& original_feature(std::size_t side,std::size_t ordinal) const{
        const auto& support=ImplicitTopologyAccess::get(local_[side].features()[ordinal].geometry).support;
        const auto& feature=std::get<OrderedFeatureRef>(support);
        mother_require(feature.mother()&&feature.mother()->owner.get()==owners_[side].get(),
            "ADAPTIVE_SHARED_FEATURE_OWNER","the finite occurrence must belong to this actual source shell");
        return *feature.mother();
    }

    ImplicitFeatureId feature(std::size_t side,ImplicitFeatureId from) const{
        return id<ImplicitFeatureTag>(index_[side].feature.at(from.ordinal()).value());
    }

    ImplicitFaceSide side(std::size_t owner,const ImplicitFaceSide& original) const{
        if(!original.fragment)return original;
        return {original.kind,id<ImplicitFragmentTag>(index_[owner].first_fragment+original.fragment->ordinal()),original.sigma};
    }

    FiniteBoundaryOccurrenceRef occurrence(const FiniteBoundaryOccurrenceRef& original,const ImplicitFaceRecord& face) const{
        return FiniteAccess::occurrence(face.geometry.finite_support(),FiniteAccess::kind(original),FiniteAccess::cycle(original),FiniteAccess::use(original));
    }

    void face_uses(std::size_t from,const ImplicitFaceRecord& old,ImplicitFaceRecord& formal){
        auto& edges=index_[from].edge;const auto& native=local_[from];
        for(const auto& use_id:old.edge_uses){
            charge_node();cap(mother_sum(out_->edge_uses.size(),1),policy_.boundary.maximum_uses,"COMPLEX_USE_BUDGET");
            const auto& use=native.edge_uses()[use_id.ordinal()];
            mother_require(use.finite_occurrence.has_value(),"ADAPTIVE_SHARED_EDGE_OCCURRENCE","every formal edge use must preserve its original finite occurrence");
            const auto& raw=mother_occurrence(*use.finite_occurrence);
            total_restrictions_=mother_sum(total_restrictions_,mother_sum(raw.restrictions.size(),raw.original.size()));
            cap(total_restrictions_,policy_.boundary.maximum_restrictions,"COMPLEX_RESTRICTION_BUDGET");
            const auto edge=id<ImplicitEdgeUseTag>(out_->edge_uses.size());
            const auto target=feature(from,use.feature);
            mother_record(work_,4);relation(2);
            out_->edge_uses.push_back({edge,formal.id,target,{}, {},{},occurrence(*use.finite_occurrence,formal)});
            edges[use_id.ordinal()]=edge.ordinal();
            formal.edge_uses.push_back(edge);out_->features[target.ordinal()].edge_uses.push_back(edge);
        }
        for(const auto& use_id:old.point_uses){
            charge_node();cap(mother_sum(out_->point_uses.size(),1),policy_.boundary.maximum_point_uses,"COMPLEX_POINT_USE_BUDGET");
            const auto& native_use=native.point_uses()[use_id.ordinal()];
            has_isolated_|=native_use.isolated;
            mother_require(native_use.finite_occurrence.has_value(),"ADAPTIVE_SHARED_POINT_OCCURRENCE","every actual point sector retains its original occurrence");
            const auto use=id<ImplicitPointUseTag>(out_->point_uses.size());
            const auto target=feature(from,native_use.feature);
            mother_record(work_,5+native_use.branches.size());relation(2);
            ImplicitPointUseRecord point{use,formal.id,target,{},native_use.isolated,{}, {},{},occurrence(*native_use.finite_occurrence,formal)};
            for(const auto& branch:native_use.branches){
                charge_node();relation();
                const auto edge=edges.at(branch.use.ordinal()).value();
                const auto curve=native.edge_uses()[branch.use.ordinal()].feature.ordinal();
                const auto end=index_[from].feature_owner[curve].direction>0?branch.end_occurrence:1-branch.end_occurrence;
                const auto& ends=out_->features[out_->edge_uses[edge].feature.ordinal()].boundary_features;
                mother_require(end<ends.size()&&ends[end]==target,"ADAPTIVE_SHARED_POINT_SECTOR","the physical sector must retain the correct canonical curve endpoint");
                point.branches.push_back({id<ImplicitEdgeUseTag>(edge),end});
            }
            out_->point_uses.push_back(std::move(point));formal.point_uses.push_back(use);
            out_->features[target.ordinal()].point_uses.push_back(use);
        }
        for(const auto& internal:old.internal_features){charge_node();relation();formal.internal_features.push_back(feature(from,internal));}
    }

    void tags(ImplicitFaceRecord& face){
        if(face.role!=FaceRole::MaterialInterface||!face.direction.source)return;
        const auto make=[&](std::size_t side){return SurfaceSideEvidence{SurfaceSideKind::KnownMaterial,
            out_->fragments[face.sides[side].fragment->ordinal()].material};};
        auto interpreted=accept(surfaces_with_work(ImplicitTopologyAccess::get(local_[0]).input->definition,
            *face.direction.source,make(0),make(1),work_),"ADAPTIVE_SHARED_TAGS");
        mother_require(interpreted.complete,"ADAPTIVE_SHARED_TAGS","surface selectors need both actual signed materials");
        face.surface_tags=std::move(interpreted.tags);
    }

    void faces(){
        std::size_t openings=0,raw_pieces=0,walks=0,walk_uses=0;
        for(std::size_t s=0;s<local_.size();++s){
            mother_record(work_,mother_sum(local_[s].faces().size(),local_[s].edge_uses().size()));
            index_[s].opening.resize(local_[s].faces().size());index_[s].edge.resize(local_[s].edge_uses().size());
        }
        for(std::size_t j=0;j<joins_.size();++j){
            const auto& join=joins_[j];
            for(std::size_t i=0;i<join.face.openings.size();++i)for(std::size_t s=0;s<2;++s){
                charge_node();
                auto& entry=index_[join.cells[s]].opening.at(join.face.openings[i].sides[s].face.ordinal());
                mother_require(!entry,"ADAPTIVE_SHARED_BIJECTION","one original mouth cannot belong to two physical common faces");
                entry=OpeningAddress{j,i};
            }
        }
        for(std::size_t s=0;s<local_.size();++s)for(const auto& old:local_[s].faces()){
            charge_node();const auto shared=index_[s].opening[old.id.ordinal()];
            const auto* join=shared?&joins_[shared->join]:nullptr;
            if(join&&s!=join->cells[join->face.publication_side])continue;
            if(old.geometry.grid_face())
                cap(++openings,policy_.boundary.preparation.faces.maximum_patches,"FACE_PATCH_BUDGET");
            const auto finite=old.geometry.finite_support();
            raw_pieces=mother_sum(raw_pieces,finite.piece_count());
            cap(raw_pieces,policy_.boundary.preparation.maximum_faces,"BOUNDARY_FACE_BUDGET");
            if(tensor_){
                walks=mother_sum(walks,finite.cycle_count());
                cap(walks,policy_.boundary.preparation.maximum_walks,"BOUNDARY_WALK_BUDGET");
                walk_uses=mother_sum(walk_uses,old.edge_uses.size());
                cap(walk_uses,policy_.boundary.preparation.maximum_walk_uses,"BOUNDARY_WALK_USE_BUDGET");
            }
            cap(mother_sum(out_->faces.size(),1),policy_.maximum_faces,"TOPOLOGY_FACE_BUDGET");
            const auto& g=BoundaryAccess::get(old.geometry);
            const auto* ordered=ordered_face(old.geometry);
            mother_require(ordered&&ordered->mother(),"ADAPTIVE_SHARED_FACE_OWNER","actual source graph face needs its owning finite support");
            const auto id_face=id<ImplicitFaceTag>(out_->faces.size());
            auto name=key(shared?"opening":"face",s,old.key);mother_string(work_,name);mother_record(work_,10);
            auto support=BoundaryAccess::face(std::make_shared<const PreparationFaceData>(PreparationFaceData{
                nullptr,{id_face.ordinal()},name,*ordered,g.grid_face,shared?std::nullopt:g.cell,std::nullopt,g.definition_identity}));
            auto sides=std::array{side(s,old.sides[0]),side(s,old.sides[1])};
            if(join){
                const auto& pair=join->face.openings[shared->opening];
                for(std::size_t slot=0;slot<2;++slot)sides[slot]={ImplicitSideKind::Fragment,
                    id<ImplicitFragmentTag>(index_[join->cells[slot]].first_fragment+pair.sides[slot].fragment.ordinal()),slot?-1:1};
            }
            ImplicitFaceRecord face{id_face,std::move(name),std::move(support),shared?FaceRole::OrdinaryChannel:old.role,
                old.direction,sides,{}, {},{}, {}};
            for(std::size_t slot=0;slot<2;++slot)if(const auto f=face.sides[slot].fragment){
                cap(mother_sum(out_->incidences.size(),1),policy_.maximum_incidences,"TOPOLOGY_INCIDENCE_BUDGET");
                mother_record(work_,2);relation();
                const auto intake=id<ImplicitIncidenceTag>(out_->incidences.size());
                out_->incidences.push_back({intake,*f,id_face,slot,face.sides[slot].sigma});
                out_->fragments[f->ordinal()].incidences.push_back(intake);
            }
            tags(face);face_uses(s,old,face);out_->faces.push_back(std::move(face));
        }
    }
    std::size_t total_restrictions_=0;

    void feature_relations(){
        for(auto& f:out_->features){
            charge_node();for(auto use:f.edge_uses)unique(f.faces,out_->edge_uses[use.ordinal()].face);
            for(auto use:f.point_uses)unique(f.faces,out_->point_uses[use.ordinal()].face);
        }
        for(const auto& f:out_->features)for(auto point:f.boundary_features)for(auto face:f.faces)
            unique(out_->features[point.ordinal()].faces,face);
        for(auto& f:out_->features)for(auto face:f.faces)for(const auto& side:out_->faces[face.ordinal()].sides)
            if(side.fragment)unique(f.fragments,*side.fragment);
    }

    void signature(){
        const auto add=[&](const std::string& text){append(out_->signature,text,policy_.maximum_signature_characters,
            tensor_?"TOPOLOGY_SIGNATURE_BUDGET":"MOTHER_SIGNATURE_BUDGET",work_);};
        add(*identity_);
        for(const auto& f:out_->fragments){charge_node();add(f.key);add(f.material.value);}
        for(const auto& f:out_->faces){
            charge_node();add(f.key);
            for(const auto& side:f.sides){add(side.fragment?std::to_string(side.fragment->ordinal()):"exterior");add(std::to_string(side.sigma));}
        }
        for(const auto& f:out_->features){
            charge_node();add(f.key);for(auto point:f.boundary_features)add(std::to_string(point.ordinal()));
        }
        for(const auto& use:out_->edge_uses){charge_node();add(std::to_string(use.face.ordinal()));add(std::to_string(use.feature.ordinal()));}
        if(has_isolated_)append_isolated_contacts(*out_,add);
        append_feature_contacts(*out_,add);
    }
};

AdaptiveMotherRequest donor_request(const FaceAssemblyRequest& all,const CellKey& cell,std::size_t depth,AnalysisWork& work){
    mother_string(work,all.geometry_version);mother_string(work,all.source.value);
    AdaptiveMotherRequest request;
    request.cover.root=cell;
    auto& faces=request.cover.faces;
    faces.source=all.source;faces.geometry_version=all.geometry_version;
    faces.preferred_cell_axis=all.preferred_cell_axis;faces.budget=all.budget;
    faces.maximum_cells=all.maximum_cells;faces.maximum_faces=all.maximum_faces;faces.maximum_patches=all.maximum_patches;
    faces.worker_count=all.worker_count;
    auto& grid=faces.grid;
    grid.id=all.grid.id;grid.version=all.grid.version;grid.layer=all.grid.layer;grid.first_cell=cell.index;
    grid.periodic=all.grid.periodic;grid.halo=all.grid.halo;
    for(int d=0;d<3;++d){
        const auto start=static_cast<std::size_t>(cell.index[d]-all.grid.first_cell[d]);
        grid.edges[d]={all.grid.edges[d][start],all.grid.edges[d][start+1]};
    }
    local_cell_internal::account_grid(grid);
    request.cover.maximum_depth=depth;
    request.topology.purpose=MotherPurpose::CompleteSourceRoot;
    request.topology.version="one real root for shared face";
    return request;
}

std::string chart_address(const FaceChart& c){
    return " axis "+std::to_string(c.normal_axis)+"="+c.fixed+" ["+c.lower[0]+","+c.upper[0]+"] x ["+c.lower[1]+","+c.upper[1]+"]";
}

void append_path(std::string& text,const std::vector<std::size_t>& path){
    text+=" [";
    for(std::size_t i=0;i<path.size();++i){if(i)text+=',';text+=std::to_string(path[i]);}
    text+=']';
}

std::string finite_address(const AdaptiveMotherOutcome& stopped){
    std::string text;
    if(stopped.leaf_failure){
        const auto& a=*stopped.leaf_failure;text="original leaf";
        append_path(text,a.path);
        for(int d=0;d<3;++d)text+=" "+a.lower[d]+".."+a.upper[d];
    }
    if(stopped.finite_chart){
        if(!text.empty())text+=' ';
        text+="finite subface";
        if(stopped.finite_face)text+=" "+std::to_string(*stopped.finite_face);
        text+=chart_address(*stopped.finite_chart);
        for(const auto& path:stopped.leaf_paths)if(path){text+=" leaf";append_path(text,*path);}
    }else if(stopped.edge){
        if(!text.empty())text+=' ';
        const auto& e=*stopped.edge;
        text+="physical edge axis "+std::to_string(e.axis)+" ["+e.lower+","+e.upper+"]";
        for(int d=0;d<3;++d)if(d!=e.axis)text+=" "+std::to_string(d)+"="+e.fixed[d];
    }
    if(stopped.curve_path){
        if(!text.empty())text+=' ';
        text+="original curve leaf";append_path(text,*stopped.curve_path);
    }
    return text;
}
}

std::optional<Result<ImplicitTopologyOutcome>> try_adaptive_physical_grid_with_work(const CheckedDefinition& definition,
    const ImplicitTopologyRequest& policy,const MaterialTopologyRequest* material,BoundaryComplexOutcome& initial,
    AnalysisWork& work,const AnalysisConsumption& before,SingleSourceMaterialQuota* quota){
    const auto& request=policy.boundary.preparation.faces;
    if(!policy.maximum_local_depth||geometry_internal::stopped(work)||!initial.execution_report)return std::nullopt;
    const auto& paid=FacesAccess::get(*initial.execution_report);
    const auto count=paid.cells.total_tasks;
    if(count<2||paid.faces.started_tasks||!paid.cells.failed_tasks||
       paid.cells.failed_tasks!=initial.face_failures.size())return std::nullopt;
    ImplicitTopologyOutcome out;ImplicitTopologyFailure location;
    location.stage="adaptive physical grid";location.source=request.source;
    const FaceAssemblyFailure* domain_cell=nullptr;
    const Diagnostic* original_domain=nullptr;
    bool unrecoverable=false;
    for(const auto& f:initial.face_failures){
        if(f.stage!="cell"||!f.cell||f.diagnostics.empty())return std::nullopt;
        if(f.diagnostics.size()==2&&f.diagnostics[0].code=="CELL_MONOTONICITY"&&f.diagnostics[1].code=="FACE_CELL_PARTIAL")continue;
        if(f.diagnostics.front().code=="CELL_PROJECTION_UNSUPPORTED"&&!paid.joined_roots.empty())continue;
        unrecoverable=true;
        if(!original_domain)for(const auto& diagnostic:f.diagnostics)if(diagnostic.code=="CELL_ORIGINAL_DOMAIN"){
            domain_cell=&f;original_domain=&diagnostic;break;
        }
    }
    if(unrecoverable){
        // Other original failures retain the established boundary-wrapper diagnostics.
        if(!original_domain)return std::nullopt;
        location.stage=domain_cell->stage;location.cell=domain_cell->cell;location.diagnostics.push_back(*original_domain);
        for(const auto& previous:initial.failures)append_diagnostics(location.diagnostics,previous.diagnostics);
        location.kind=topology_failure_kind(location.diagnostics);
        out.failures.push_back(std::move(location));
        finish_execution(out,std::make_shared<FaceExecutionData>(paid),work,before);
        out.boundary_failure=std::move(initial);
        return success(std::move(out));
    }
    if(paid.joined_roots.size()!=count)return std::nullopt;
    std::shared_ptr<FaceExecutionData> report;
    std::optional<GridFaceKey> shared_key;
    std::optional<FaceChart> shared_chart;
    std::optional<ImplicitFaceId> shared_opening;
    std::optional<std::vector<std::size_t>> shared_path;
    std::array<std::optional<CellKey>,2> shared_cells;
    AdaptiveSharedFeatureLocation feature_location;
    PublicationFailure publication;
    std::vector<FaceAssemblyFailure> supplemental_failures;
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        auto descriptor=validate_grid(definition,request);
        mother_require(descriptor.cell_count==count,"ADAPTIVE_SHARED_ROOT_OWNER","the original task inventory must match the validated physical grid");
        local_cell_internal::account_grid(request.grid);mother_record(work,12);
        const FacesInput original{definition,request,std::move(descriptor),{}};
        const auto& shape=original.descriptor.cell_shape;
        const bool strip=std::count_if(shape.begin(),shape.end(),[](auto n){return n>1;})==1;
        mother_record(work,mother_sum(count,count));
        supplemental_failures.reserve(count);
        std::vector<FaceAssemblyCell> roots;roots.reserve(count);
        for(std::size_t slot=0;slot<count;++slot){
            const auto key=grid_cell_key(original,slot);
            location.stage="adaptive original cell analysis";location.cell=key;
            charge_node();
            auto cell=paid.joined_roots[slot];
            if(!cell){
                FaceAssemblyFailure failure;
                try{cell=grid_cell(original,slot,work,failure,quota,&cell);}
                catch(const Failure& e){
                    const auto& observed=e.diagnostic;
                    if(std::none_of(failure.diagnostics.begin(),failure.diagnostics.end(),[&](const auto& diagnostic){
                        return diagnostic.code==observed.code&&diagnostic.location==observed.location&&diagnostic.message==observed.message;
                    }))failure.diagnostics.push_back(observed);
                    supplemental_failures.push_back(std::move(failure));
                    if(!cell||e.diagnostic.code!="FACE_CELL_PARTIAL"){
                        const auto& stopped=supplemental_failures.back();
                        location.diagnostics=stopped.diagnostics;
                        for(const auto& attempt:stopped.cell_attempts)
                            append_diagnostics(location.diagnostics,attempt.diagnostics);
                        for(const auto& previous:initial.failures)append_diagnostics(location.diagnostics,previous.diagnostics);
                        const auto& cause=location.diagnostics.front();fail(cause.code,cause.message,cause.location);
                    }
                }
            }
            mother_require(cell->key==key&&cell->id==slot,"ADAPTIVE_SHARED_ROOT_OWNER","paid evidence belongs to this actual physical slot");
            cell->id=0; // The verified local one-cell cover is indexed from zero.
            roots.push_back(std::move(*cell));
        }
        // Finish every missing physical cell with the same rules as the first
        // workers. Enabling adaptive proofs sooner makes the route, graph ID
        // and work depend on which tasks were claimed before a partial cell.
        AdaptiveGridProofs proofs(work,!strip);
        location.stage="adaptive original boundary preparation";location.cell.reset();
        const auto& preparation=policy.boundary.preparation;
        const auto definition_key=source_identity(definition,preparation.maximum_identity_characters);
        std::size_t physical_edges=0,interior_faces=0;
        for(int axis=0;axis<3;++axis){
            const auto b=shape[(axis+1)%3],c=shape[(axis+2)%3];
            physical_edges=mother_sum(physical_edges,product(shape[axis],product(mother_sum(b,1),mother_sum(c,1))));
            interior_faces=mother_sum(interior_faces,product(shape[axis]-1,product(b,c)));
        }
        cap(physical_edges,preparation.maximum_edges,"BOUNDARY_EDGE_BUDGET");
        const bool has_tensor=std::any_of(roots.begin(),roots.end(),[](const auto& cell){return regular_double_cap_axis(cell.partition).has_value();});
        if(has_tensor)cap(physical_edges,preparation.maximum_analyses,"BOUNDARY_ANALYSIS_BUDGET");
        AdaptiveMotherEdgeInventory edges{preparation,{}};
        TensorJoinCapacity capacity{policy.boundary.maximum_proofs,policy.boundary.maximum_candidates};
        mother_record(work,mother_sum(count,count));
        std::vector<ImplicitTopologySnapshot> local;local.reserve(count);
        std::vector<std::shared_ptr<MotherGeometryContext>> owners;owners.reserve(count);
        for(std::size_t slot=0;slot<count;++slot){
            const auto& cell=roots[slot];const auto& key=cell.key;
            location.stage="adaptive original cell analysis";location.cell=key;
            charge_node();
            auto donor=donor_request(request,key,policy.maximum_local_depth,work);
            if(has_tensor&&(cell.partition.completeness()==LineCompleteness::Complete||regular_double_cap_axis(cell.partition))){
                std::shared_ptr<MotherGeometryContext> owner;
                auto built=build_regular_double_cap_join_donor_with_work(definition,policy,donor.cover.faces,cell,work,quota,owner,edges,capacity);
                if(!built){
                    location.diagnostics=cell.partition.diagnostics();
                    const auto& cause=location.diagnostics.front();fail(cause.code,cause.message,cause.location);
                }
                auto made=accept(std::move(*built),"ADAPTIVE_SHARED_DONOR");
                if(!made.snapshot){
                    if(!made.failures.empty())location=std::move(made.failures.front());
                    mother_require(!location.diagnostics.empty(),"ADAPTIVE_SHARED_DONOR","an actual double-cap donor was not completed");
                    const auto& cause=location.diagnostics.front();fail(cause.code,cause.message,cause.location);
                }
                mother_require(owner!=nullptr,"ADAPTIVE_SHARED_DONOR_OWNER","the original tensor donor needs its actual geometry context");
                owners.push_back(std::move(owner));local.push_back(std::move(*made.snapshot));
                continue;
            }
            auto made=accept(build_adaptive_join_donor_with_work(definition,donor,cell,quota,definition_key,edges,work),"ADAPTIVE_SHARED_DONOR");
            if(!made.topology.snapshot){
                if(!made.topology.failures.empty())location=std::move(made.topology.failures.front());
                location.cell=key;location.source=request.source;location.face.reset();
                const auto text=finite_address(made);
                if(!text.empty())location.diagnostics.push_back({"ADAPTIVE_LOCAL_ADDRESS",text,location.stage});
                if(!location.diagnostics.empty()){
                    const auto& e=location.diagnostics.front();fail(e.code,e.message,e.location);
                }
                fail("ADAPTIVE_SHARED_DONOR","an actual source cell was not completed","adaptive shared topology");
            }
            mother_require(made.join_context!=nullptr,"ADAPTIVE_SHARED_DONOR_OWNER","complete donor must hold its original unpublished geometry context");
            owners.push_back(std::move(made.join_context));
            local.push_back(std::move(*made.topology.snapshot));
        }
        mother_require(edges.lines.size()==physical_edges,"ADAPTIVE_SHARED_PHYSICAL_EDGES","original physical scalar edge inventory is complete");
        location.stage="adaptive original grid face inventory";location.cell.reset();
        auto seeds=grid_faces(original);
        mother_record(work,interior_faces);
        std::vector<SharedJoin> joins;joins.reserve(interior_faces);
        for(const auto& seed:seeds){
            if(!seed.cells[0]||!seed.cells[1])continue;
            shared_key=seed.key;shared_chart=seed.chart;
            shared_opening.reset();shared_path.reset();feature_location={};
            const std::array pair{*seed.cells[0],*seed.cells[1]};
            location.stage="adaptive shared positive-area openings";
            charge_node();
            mother_require(pair[0]<pair[1]&&pair[1]<count,"ADAPTIVE_SHARED_KEY",
                "an interior physical face must refer to two ordered original grid cells");
            for(std::size_t side=0;side<2;++side)shared_cells[side]=local[pair[side]].cells().front().cell;
            auto matching=accept(match_adaptive_shared_face_with_work(local[pair[0]],local[pair[1]],seed.key,work),"ADAPTIVE_SHARED_MATCH");
            if(!matching.face){
                location.cell=matching.failed_cell;
                if(matching.failed_chart)shared_chart=std::move(matching.failed_chart);
                shared_opening=matching.failed_opening;shared_path=std::move(matching.failed_path);
                location.diagnostics=std::move(matching.diagnostics);
                if(!location.diagnostics.empty()){const auto& e=location.diagnostics.front();fail(e.code,e.message,e.location);}
                fail("ADAPTIVE_SHARED_MATCH","no complete common physical face matching","adaptive shared topology");
            }
            shared_chart=matching.face->chart;
            location.stage="adaptive shared positive-length boundary curves";
            mother_record(work,2);
            auto features=match_adaptive_shared_features({local[pair[0]],local[pair[1]]},*matching.face,feature_location,work);
            if(count>2)matching.face->publication_side=0;
            joins.push_back({pair,std::move(*matching.face),std::move(features)});
        }
        mother_require(joins.size()==interior_faces,"ADAPTIVE_SHARED_KEY","every actual interior physical face must have been visited exactly once");
        shared_key.reset();feature_location={};
        location.stage="adaptive shared formal publication";
        // A stop can leave any suffix or interleaving of physical cells unclaimed.
        // Reserve one state slot per physical task before copying the observed
        // runs. Count all original failures, including those observed on retry.
        const auto states=strip?paid.cells.states.size():count;
        const auto failures=strip?paid.failures.size():mother_sum(paid.failures.size(),supplemental_failures.size());
        const auto slots=mother_sum(mother_sum(states,failures),paid.joined_roots.size());
        mother_record(work,mother_sum(slots,24+paid.faces.states.size()+paid.cells.worker_tasks.size()+paid.faces.worker_tasks.size()));
        report=std::make_shared<FaceExecutionData>();
        report->cells.states.reserve(states);
        report->failures.reserve(failures);
        *report=paid;
        check_leaf_source_work(work);
        out.snapshot=SharedPublisher(local,owners,joins,policy,material,strip,has_tensor,work,publication).publish(quota,before);
    }catch(const support_internal::InputError& e){return Result<ImplicitTopologyOutcome>{std::nullopt,{e.diagnostic}};}
    catch(const Failure& e){
        if(is_numeric_environment_failure(e.diagnostic))return failure<ImplicitTopologyOutcome>(e);
        const auto first=subblock_diagnostic(work,e.diagnostic);
        if(location.diagnostics.empty()||location.diagnostics.front().code!=first.code||location.diagnostics.front().location!=first.location)
            location.diagnostics.insert(location.diagnostics.begin(),first);
        if(feature_location.side)location.cell=shared_cells[*feature_location.side];
        if(publication.face){
            shared_key=std::move(publication.face);shared_chart=std::move(publication.chart);
            shared_opening.reset();shared_path.reset();
        }
        if(publication.features[0]&&(!publication.features[1]||publication.features[0]->first==publication.features[1]->first))
            location.cell=publication.features[0]->first;
        std::string address;
        if(shared_key){
            const auto& face=*shared_key;
            address="physical shared face axis "+std::to_string(face.axis)+" grid index "+std::to_string(face.fixed_index)+
                " tangents ["+std::to_string(face.tangent_index[0])+","+std::to_string(face.tangent_index[1])+"]";
            if(shared_chart)address+=chart_address(*shared_chart);
            if(shared_opening)address+=" local opening "+std::to_string(shared_opening->ordinal());
            if(shared_path){
                address+=" leaf";append_path(address,*shared_path);
            }
            for(std::size_t side=0;side<2;++side)if(feature_location.features[side]){
                address+=(side?" high feature ":" low feature ")+std::to_string(*feature_location.features[side]);
                if(feature_location.charts[side])address+=" chart "+std::to_string(*feature_location.charts[side]);
            }
        }
        for(const auto& feature:publication.features)if(feature){
            if(!address.empty())address+=' ';
            const auto& [cell,ordinal]=*feature;
            address+="original feature "+std::to_string(ordinal)+" in cell ["+std::to_string(cell.index[0])+","+
                std::to_string(cell.index[1])+","+std::to_string(cell.index[2])+"]";
        }
        if(!address.empty())location.diagnostics.push_back({"ADAPTIVE_LOCAL_ADDRESS",std::move(address),location.stage});
        location.kind=first.code=="CELL_MONOTONICITY"||first.code=="REGULAR_DOUBLE_CAP_DEPTH"?
            ImplicitTopologyFailureKind::Unsupported:topology_failure_kind(location.diagnostics);
        out.failures.push_back(std::move(location));
    }
    if(!report)report=std::make_shared<FaceExecutionData>(paid);
    for(auto& failure:supplemental_failures)report->failures.push_back(std::move(failure));
    if(!out.snapshot){
        const auto& prior=out.failures.front();
        if(can_retry_projection(prior,work,quota)){
            try{
                retain_projection_attempt(*report,prior,work);
                const auto execution=FacesAccess::report(report);
                if(auto sweep=try_section_sweep_with_work(definition,policy,material,initial,work,before,quota,&execution))
                    return sweep;
            }catch(const Failure& e){
                if(is_numeric_environment_failure(e.diagnostic))return failure<ImplicitTopologyOutcome>(e);
                const auto first=subblock_diagnostic(work,e.diagnostic);
                out.failures.insert(out.failures.begin(),{topology_failure_kind({first}),
                    "adaptive projection retry report",prior.cell,{},{},request.source,{first}});
            }
        }
        out.boundary_failure=std::move(initial);
    }
    finish_execution(out,std::move(report),work,before);
    return success(std::move(out));
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 20:08 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:44 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:45 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-01 23:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:10 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 14:01 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:42 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 16:44 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-16 16:40 +0800 | Kunpeng Zhong | edit (Codex-assisted)
