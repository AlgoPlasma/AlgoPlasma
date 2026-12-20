// SPDX-License-Identifier: GPL-3.0-only
#include "oblique_affine_support.hpp"
#include "subblock_aggregation_detail.hpp"
#include "boundary_planned_detail.hpp"
#include <algorithm>
#include <limits>
#include <tuple>

namespace algoplasma::geometry::implicit::detail {
void subblock_check_work(const AnalysisWork& work){
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    if(work.shared)(void)remaining_resource(work,AnalysisResource::Nodes);
}
Diagnostic subblock_diagnostic(AnalysisWork& work,const Diagnostic& error){
    if(work.failure)return *work.failure;
    if(error.code.find("BUDGET")!=std::string::npos)work.failure=error;
    return work.failure?*work.failure:error;
}
const BoundaryComplex& subblock_source_complex(const ImplicitTopologySnapshot& source){
    const auto& backend=ImplicitTopologyAccess::get(source).input->backend;
    if(const auto* legacy=std::get_if<LegacyTopologyBackend>(&backend))return legacy->complex;
    if(const auto* material=std::get_if<SingleSourceMaterialBackend>(&backend))return material->complex;
    fail("SUBBLOCK_SOURCE_UNSUPPORTED","this adapter requires its complete current Cartesian source backend","subblock aggregation");
}
namespace {
void require(bool value,const char* code,const char* message){if(!value)fail(code,message,"subblock aggregation");}
template<class T>T value(Result<T> result){
    rethrow_numeric_environment_failure(result.diagnostics);
    if(!result){if(result.diagnostics.empty())fail("SUBBLOCK_SOURCE_UNRESOLVED","source operation returned no value","subblock");const auto& d=result.diagnostics.front();fail(d.code,d.message,d.location);}
    return std::move(*result.value);
}
struct StringLess {bool operator()(const std::string& a,const std::string& b)const{charge_node();return a<b;}};
using Address=std::tuple<std::size_t,std::size_t,std::size_t,std::size_t,bool>;
struct AddressLess {bool operator()(const Address& a,const Address& b)const{charge_node();return a<b;}};
struct Builder {
    const ImplicitTopologySnapshot& source;const SubblockRequest& request;AnalysisWork& work;
    std::shared_ptr<SubblockInput> input;std::shared_ptr<SubblockData> out;
    void count(std::size_t& used,std::size_t maximum,std::size_t n,const char* code){
        subblock_check_work(work);
        if(used>maximum||n>maximum-used)fail(code,"subblock capacity exhausted before allocation","subblock capacity");
        charge_record(n);used+=n;
    }
    void occurrence(){count(out->capacity.occurrences,request.limits.occurrences,1,"SUBBLOCK_OCCURRENCE_BUDGET");}
    void add(std::string& key,const std::string& token){
        auto n=token.size();std::size_t digits=1;for(auto t=n;t>=10;t/=10)++digits;
        const auto cap=request.limits.identity_bytes;
        if(out->capacity.identity_bytes>cap||digits+1>cap-out->capacity.identity_bytes||n>cap-out->capacity.identity_bytes-digits-1)
            fail("SUBBLOCK_IDENTITY_BUDGET","identity growth exceeds its explicit byte quota","subblock identity");
        charge_record(2);out->capacity.identity_bytes+=digits+1+n;
        key+=std::to_string(n);key+=':';key+=token;
    }
    void number(std::string& key,std::size_t n){charge_record();add(key,std::to_string(n));}
    std::size_t append(SubblockOccurrence row){
        occurrence();auto id=out->occurrences.size();out->occurrences.push_back(std::move(row));
        const auto& actual=out->occurrences.back();
        if(actual.feature){
            auto& mapping=out->features.at(*actual.feature);
            auto& list=actual.disposition==SubblockFaceDisposition::Retained?mapping.retained:
                actual.disposition==SubblockFaceDisposition::Internal?mapping.internal:mapping.outside;
            charge_record();list.push_back(id);
        }
        return id;
    }
};
std::size_t dense_index(const CellKey& key,const ExactGridDescriptor& grid){
    require(key.grid==grid.original.id&&key.version==grid.original.version&&key.layer.ml==grid.original.layer.ml&&key.layer.mg==grid.original.layer.mg,
        "SUBBLOCK_CELL_OWNER","cell belongs to another actual source grid/version/layer");
    std::array<std::size_t,3> offset{};
    for(int axis=0;axis<3;++axis){
        charge_node();const auto first=grid.original.first_cell[axis];const auto n=grid.cell_shape[axis];
        require(n<=std::size_t(std::numeric_limits<std::int64_t>::max())&&first<=std::numeric_limits<std::int64_t>::max()-std::int64_t(n),"SUBBLOCK_GRID_RANGE","source index range overflows");
        require(key.index[axis]>=first&&key.index[axis]<first+std::int64_t(n),"SUBBLOCK_CELL_RANGE","source cell is outside its tensor descriptor");
        offset[axis]=std::size_t(key.index[axis]-first);
    }
    return (offset[0]*grid.cell_shape[1]+offset[1])*grid.cell_shape[2]+offset[2];
}
bool selected(const CellKey& key,const GridCellRange& range){
    for(int axis=0;axis<3;++axis)if(key.index[axis]<range.lower[axis]||key.index[axis]>=range.upper[axis])return false;
    return true;
}
void adapt_source(Builder& b){
    const auto& source=b.source;const auto& r=b.request;
    require(r.purpose==SubblockPurpose::MotherCellAnalysis,"SUBBLOCK_PURPOSE","explicit mother-cell analysis purpose is required");
    charge_node();require(r.source_identity==source.identity_key()&&r.source_signature==source.signature(),"SUBBLOCK_SOURCE_IDENTITY","request must bind the complete actual source identity and representation");
    const auto& complex=subblock_source_complex(source);
    const auto& assembly=complex.preparation().assembly();const auto& grid=assembly.descriptor();
    require(r.root.coordinates==Coordinates::XYZ&&!r.root.cell.grid.empty()&&!r.root.cell.version.empty()&&r.root.cell.grid.size()<=256&&r.root.cell.version.size()<=256,
        "SUBBLOCK_ROOT_CONTEXT","bounded explicit XYZ root-cell context is required");
    require(r.root.cell.layer.ml==grid.original.layer.ml&&r.root.cell.layer.mg==grid.original.layer.mg,"SUBBLOCK_ROOT_LAYER","analysis paths cannot introduce a different ML/MG layer");
    std::array<std::string,3> lower,upper;
    std::size_t selected_count=1;
    charge_record(6); // Temporary exact edge strings, before copying them.
    for(int axis=0;axis<3;++axis){
        charge_node();const auto first=grid.original.first_cell[axis];const auto n=grid.cell_shape[axis];
        require(n<=std::size_t(std::numeric_limits<std::int64_t>::max())&&first<=std::numeric_limits<std::int64_t>::max()-std::int64_t(n),"SUBBLOCK_GRID_RANGE","source index range overflows");
        require(r.mother.lower[axis]>=first&&r.mother.upper[axis]<=first+std::int64_t(n)&&r.mother.lower[axis]<r.mother.upper[axis],"SUBBLOCK_MOTHER_RANGE","mother must be a nonempty aligned rectangular subset of the source");
        auto width=std::size_t(r.mother.upper[axis]-r.mother.lower[axis]);
        require(selected_count<=std::numeric_limits<std::size_t>::max()/width,"SUBBLOCK_GRID_RANGE","mother cell count overflows");selected_count*=width;
        lower[axis]=grid.original.edges[axis].at(std::size_t(r.mother.lower[axis]-first));upper[axis]=grid.original.edges[axis].at(std::size_t(r.mother.upper[axis]-first));
        const auto lo=original_rational(lower[axis],4096),hi=original_rational(upper[axis],4096);
        const auto root_lo=original_rational(r.root.lower[axis],4096),root_hi=original_rational(r.root.upper[axis],4096);
        require(root_lo<root_hi&&root_lo<=lo&&hi<=root_hi,"SUBBLOCK_ROOT_SCOPE","mother physical bounds must be inside the declared exact root scope");
        if(r.analysis_path.empty())require(root_lo==lo&&root_hi==hi,"SUBBLOCK_ANALYSIS_PATH","a proper root subset requires its explicit analysis path");
    }
    require(source.cells().size()==grid.cell_count&&assembly.cells().size()==grid.cell_count,"SUBBLOCK_CELL_COVERAGE","complete source cells must cover the exact tensor descriptor");
    charge_record(22+r.analysis_path.size());
    b.input=std::make_shared<SubblockInput>(SubblockInput{source,r.root,r.analysis_path,r.mother,lower,upper,r.limits,{},{},{},{}});
    b.out=std::make_shared<SubblockData>();b.out->input=b.input;
    b.count(b.out->capacity.cells,r.limits.cells,grid.cell_count,"SUBBLOCK_CELL_BUDGET");
    b.count(b.out->capacity.fragments,r.limits.fragments,source.fragments().size(),"SUBBLOCK_FRAGMENT_BUDGET");
    charge_record(2*grid.cell_count);std::vector<std::optional<CellPartition>> partitions(grid.cell_count);
    std::vector<std::optional<ImplicitCellId>> source_cells(grid.cell_count);
    for(const auto& cell:assembly.cells()){
        charge_node();auto dense=dense_index(cell.key,grid);
        require(!partitions[dense]&&cell.partition.completeness()==LineCompleteness::Complete,"SUBBLOCK_CELL_COVERAGE","source leaf partitions must be complete and nonoverlapping");
        for(int axis=0;axis<3;++axis){charge_node();const auto at=std::size_t(cell.key.index[axis]-grid.original.first_cell[axis]);require(compare_parameters(cell.partition.request().lower[axis],grid.original.edges[axis][at])==0&&compare_parameters(cell.partition.request().upper[axis],grid.original.edges[axis][at+1])==0,"SUBBLOCK_CELL_SCOPE","actual leaf support must equal its exact grid cell");}
        partitions[dense]=cell.partition;
    }
    for(std::size_t index=0;index<source.cells().size();++index){
        charge_node();const auto& cell=source.cells()[index];auto actual=value(source.cell(cell.id));
        require(actual==&cell&&cell.id.ordinal()==index,"SUBBLOCK_CELL_OWNER","source cell IDs must address their actual registered records");
        auto dense=dense_index(cell.cell,grid);require(!source_cells[dense],"SUBBLOCK_CELL_COVERAGE","two source cells cover one tensor leaf");source_cells[dense]=cell.id;
    }
    b.input->cells.reserve(grid.cell_count);
    for(std::size_t dense=0;dense<grid.cell_count;++dense){
        charge_node();require(partitions[dense]&&source_cells[dense],"SUBBLOCK_CELL_COVERAGE","the source tensor cover has a missing cell");
        const auto& record=source.cells().at(source_cells[dense]->ordinal());const auto& partition=*partitions[dense];
        charge_record(partition.regions().size());std::vector<std::size_t> regions(partition.regions().size(),source.fragments().size());
        const bool in=selected(record.cell,r.mother);b.input->cells.push_back({*source_cells[dense],partition,in,std::move(regions)});
        if(in){charge_record();b.input->selected_cells.push_back(record.id);}
    }
    require(b.input->selected_cells.size()==selected_count,"SUBBLOCK_CELL_COVERAGE","mother cell cover must have the exact tensor cardinality");
    if(r.cell_order){
        require(r.cell_order->size()==selected_count,"SUBBLOCK_CELL_ORDER","cell order must be exactly a permutation of the mother cells");
        charge_record(grid.cell_count);std::vector<bool> seen(grid.cell_count,false);
        for(const auto& id:*r.cell_order){charge_node();const auto* cell=value(source.cell(id));auto dense=dense_index(cell->cell,grid);require(b.input->cells[dense].selected&&!seen[dense],"SUBBLOCK_CELL_ORDER","cell order contains an outside or repeated leaf");seen[dense]=true;}
    }
    b.input->source_to_body.resize(source.fragments().size()); // Prepaid by the fragment-table reservation.
    for(std::size_t index=0;index<source.fragments().size();++index){
        charge_node();const auto& fragment=source.fragments()[index];require(value(source.fragment(fragment.id))==&fragment&&fragment.id.ordinal()==index,"SUBBLOCK_FRAGMENT_OWNER","source fragment must be its actual registered record");
        const auto* cell=value(source.cell(fragment.cell));auto& leaf=b.input->cells[dense_index(cell->cell,grid)];const auto* support=fragment.volume.single_cell_support();
        require(support&&fragment.original_local_region&&*fragment.original_local_region<leaf.regions.size(),"SUBBLOCK_VOLUME_UNSUPPORTED","current adapter needs the actual complete single-cell support and local region");
        require(support->id()==*fragment.original_local_region&&CellAccess::owned(*support)==CellAccess::get(leaf.partition).context,"SUBBLOCK_VOLUME_OWNER","source fragment must retain its actual original cell context");
        auto& slot=leaf.regions[*fragment.original_local_region];require(slot==source.fragments().size(),"SUBBLOCK_REGION_COVERAGE","one local volume cannot have two formal source fragments");slot=index;
    }
    for(const auto& leaf:b.input->cells)for(auto index:leaf.regions){charge_node();require(index<source.fragments().size(),"SUBBLOCK_REGION_COVERAGE","an actual source region has no fragment");}
    auto& key=b.input->identity;b.add(key,"subblock-analysis-v1");b.add(key,source.identity_key());b.add(key,source.signature());
    b.add(key,r.root.cell.grid);b.add(key,r.root.cell.version);b.number(key,std::size_t(r.root.cell.layer.ml));b.number(key,std::size_t(r.root.cell.layer.mg));
    for(int axis=0;axis<3;++axis){b.add(key,std::to_string(r.root.cell.index[axis]));b.add(key,r.root.lower[axis]);b.add(key,r.root.upper[axis]);b.add(key,lower[axis]);b.add(key,upper[axis]);}
    for(auto part:r.analysis_path)b.number(key,part);
}
void build_components(Builder& b){
    const auto& source=b.source;std::map<std::string,MaterialId,StringLess> materials;std::size_t members=0;
    const auto& grid=subblock_source_complex(source).preparation().assembly().descriptor();
    for(const auto& fragment:source.fragments()){
        charge_node();auto dense=dense_index(source.cells().at(fragment.cell.ordinal()).cell,grid);
        if(!b.input->cells[dense].selected)continue;
        ++members;if(!materials.count(fragment.material.value)){charge_record();materials.emplace(fragment.material.value,fragment.material);}
    }
    require(members<=b.request.limits.members,"SUBBLOCK_MEMBER_BUDGET","all selected source fragments must fit before component growth");
    require(members<=b.request.limits.queue,"SUBBLOCK_QUEUE_BUDGET","complete induced traversal must fit its cumulative queue bound");
    b.out->capacity.queue=members;
    for(const auto& entry:materials){
        charge_node();MaterialComponentsRequest request;request.material=entry.second;request.budget=b.work.budget;
        charge_record(b.input->selected_cells.size());request.cells=b.input->selected_cells;
        request.maximum_components=b.request.limits.bodies-b.out->capacity.bodies;request.maximum_members=b.request.limits.members-b.out->capacity.members;request.maximum_queue=b.request.limits.queue;
        auto result=value(components_with_work(ImplicitTopologyAccess::get(source),request,b.work));subblock_check_work(b.work);
        if(!result.result){require(!result.failures.empty()&&!result.failures.front().diagnostics.empty(),"SUBBLOCK_COMPONENT_UNRESOLVED","induced component traversal did not complete");const auto& error=result.failures.front().diagnostics.front();fail(error.code,error.message,error.location);}
        for(const auto& component:result.result->components){
            b.count(b.out->capacity.bodies,b.request.limits.bodies,1,"SUBBLOCK_BODY_BUDGET");
            SubblockBodyRecord body{b.out->bodies.size(),{},entry.second,{},{},{}};
            b.add(body.key,"body");b.add(body.key,entry.first);
            for(const auto& id:component){
                charge_node();const auto* fragment=value(source.fragment(id));auto& parent=b.input->source_to_body.at(id.ordinal());require(!parent,"SUBBLOCK_PARENT_CONFLICT","one source volume cannot have two mother bodies");parent=body.id;
                b.count(b.out->capacity.members,b.request.limits.members,1,"SUBBLOCK_MEMBER_BUDGET");
                const auto* support=fragment->volume.single_cell_support();body.pieces.push_back({id,fragment->cell,fragment->volume,support->sign(),support->id()});b.add(body.key,fragment->key);
            }
            b.out->bodies.push_back(std::move(body));
        }
    }
    require(b.out->capacity.members==members,"SUBBLOCK_PARENT_COVERAGE","every selected source fragment needs exactly one parent");
}
void build_faces(Builder& b){
    for(std::size_t index=0;index<b.source.faces().size();++index){
        charge_node();const auto& face=b.source.faces()[index];require(value(b.source.face(face.id))==&face&&face.id.ordinal()==index,"SUBBLOCK_FACE_OWNER","source face must be its actual registered record");
        std::array<SubblockFaceSide,2> sides;std::size_t inside=0;
        for(std::size_t side=0;side<2;++side){
            charge_node();const auto& actual=face.sides[side];require((actual.kind==ImplicitSideKind::Fragment)==bool(actual.fragment),"SUBBLOCK_SIDE_SOURCE","source side kind and actual fragment must agree");
            require(actual.sigma==1||actual.sigma==-1,"SUBBLOCK_SIDE_DIRECTION","actual side needs its explicit incidence direction");
            std::optional<std::size_t> parent;if(actual.fragment){value(b.source.fragment(*actual.fragment));parent=b.input->source_to_body.at(actual.fragment->ordinal());}
            auto kind=parent?SubblockSideKind::ParentBody:actual.fragment?SubblockSideKind::ScopeOutside:SubblockSideKind::PhysicalExterior;
            sides[side]={kind,actual,parent};inside+=parent.has_value();
        }
        auto disposition=inside?SubblockFaceDisposition::Retained:SubblockFaceDisposition::OutsideScope;
        if(inside==2&&face.role==FaceRole::OrdinaryChannel){
            const auto* patch=face.geometry.grid_patch();require(patch&&(patch->sign()==Sign::Negative||patch->sign()==Sign::Positive)&&face.direction.kind==ImplicitDirectionKind::GridAxis&&face.direction.axis==patch->chart().normal_axis,
                "SUBBLOCK_CHANNEL_SOURCE","analysis channel requires its actual strict canonical grid patch");
            require(sides[0].body==sides[1].body&&sides[0].original.sigma==-sides[1].original.sigma,"SUBBLOCK_CHANNEL_PARENT","both actual channel sides must map to the same mother");
            const auto& key=patch->key();require(key.fixed_index>b.request.mother.lower[key.axis]&&key.fixed_index<b.request.mother.upper[key.axis],"SUBBLOCK_CHANNEL_SCOPE","removed channel must be strictly inside the mother index range");
            for(const auto& side:sides){const auto& fragment=*value(b.source.fragment(*side.original.fragment));require(fragment.material==b.out->bodies[*side.body].material&&fragment.volume.single_cell_support()->sign()==patch->sign(),"SUBBLOCK_CHANNEL_MATERIAL","source sides, strict sign and material must retain their actual evidence");}
            disposition=SubblockFaceDisposition::Internal;
        }
        b.count(b.out->capacity.faces,b.request.limits.faces,1,"SUBBLOCK_FACE_BUDGET");
        b.out->faces.push_back({face.id,face.geometry,face.role,face.direction,disposition,std::move(sides)});
        const auto& row=b.out->faces.back();
        if(disposition==SubblockFaceDisposition::Internal){charge_record();b.out->bodies[*row.sides[0].body].internal_faces.push_back(index);}
        else if(disposition==SubblockFaceDisposition::Retained)for(std::size_t side=0;side<2;++side)if(row.sides[side].body){charge_record();b.out->bodies[*row.sides[side].body].boundary_faces.push_back({index,side,row.sides[side].original.sigma});}
    }
}
void build_occurrences(Builder& b){
    const auto& source=b.source;const auto& complex=subblock_source_complex(source);const auto& preparation=complex.preparation();
    charge_record(source.features().size());
    for(const auto& feature:source.features())b.out->features.push_back({feature.id,{},{},{},{}});
    charge_record(complex.face_uses().size()+complex.point_uses().size()+preparation.faces().size());
    std::vector<std::optional<std::size_t>> edge_map(complex.face_uses().size()),point_map(complex.point_uses().size()),face_map(preparation.faces().size());
    for(const auto& face:source.faces()){
        charge_node();
        const auto id=face.geometry.id().value;
        // A certified ring wraps, and owns, the exact preparation face.
        // Compare the actual original object even when the formal view is lifted.
        const auto& owner=BoundaryAccess::get(oblique_internal::original(face.geometry));
        require(id<face_map.size()&&!face_map[id]&& &owner==&BoundaryAccess::get(preparation.faces()[id]),
                "SUBBLOCK_GEOMETRY_OWNER","formal face must keep its actual complete geometric owner");
        face_map[id]=face.id.ordinal();
    }
    for(std::size_t i=0;i<source.edge_uses().size();++i){
        charge_node();const auto& use=source.edge_uses()[i];require(value(source.edge_use(use.id))==&use&&use.id.ordinal()==i&&use.original_use&&use.original_use->value<edge_map.size()&&!edge_map[use.original_use->value],"SUBBLOCK_EDGE_SOURCE","every actual source edge use needs one complete original occurrence");
        edge_map[use.original_use->value]=i;SubblockOccurrence row{};row.kind=SubblockOccurrenceKind::EdgeUse;row.source_index=i;row.face=use.face.ordinal();row.disposition=b.out->faces.at(row.face).disposition;row.feature=use.feature.ordinal();row.edge_use=i;row.direction=complex.face_uses()[use.original_use->value].parameter_direction;b.append(std::move(row));
    }
    for(std::size_t i=0;i<source.point_uses().size();++i){
        charge_node();const auto& use=source.point_uses()[i];require(value(source.point_use(use.id))==&use&&use.id.ordinal()==i&&use.original_use&&use.original_use->value<point_map.size()&&!point_map[use.original_use->value],"SUBBLOCK_POINT_SOURCE","every actual source point use needs its complete original occurrence");point_map[use.original_use->value]=i;
        SubblockOccurrence row{};row.kind=SubblockOccurrenceKind::PointUse;row.source_index=i;row.face=use.face.ordinal();row.disposition=b.out->faces.at(row.face).disposition;row.feature=use.feature.ordinal();row.point_use=i;row.isolated=use.isolated;b.append(row);
        for(std::size_t j=0;j<use.branches.size();++j){
            charge_node();const auto& branch=use.branches[j];const auto* edge=value(source.edge_use(branch.use));require(edge->face==use.face&&branch.end_occurrence<source.features().at(edge->feature.ordinal()).boundary_features.size()&&source.features().at(edge->feature.ordinal()).boundary_features[branch.end_occurrence]==use.feature,"SUBBLOCK_POINT_BRANCH","actual point branch must retain its true face and complete curve end");
            row.kind=SubblockOccurrenceKind::PointBranch;row.branch=j;row.edge_use=branch.use.ordinal();row.end=branch.end_occurrence;b.append(row);
        }
    }
    for(std::size_t i=0;i<source.edge_uses().size();++i){
        charge_node();const auto& use=source.edge_uses()[i];const auto& feature=source.features().at(use.feature.ordinal());const auto* curve=feature.geometry.boundary_curve();require(curve,"SUBBLOCK_FEATURE_UNSUPPORTED","complete current curve backend is required for original end occurrences");
        if(curve->end_occurrences())for(std::size_t end=0;end<2;++end){
            charge_node();require(feature.boundary_features.size()==2,"SUBBLOCK_CURVE_ENDS","Open source curve keeps both actual end occurrences");
            SubblockOccurrence row{};row.kind=SubblockOccurrenceKind::CurveEnd;row.source_index=i;row.face=use.face.ordinal();row.disposition=b.out->faces.at(row.face).disposition;row.feature=feature.boundary_features[end].ordinal();row.edge_use=i;row.end=end;b.append(std::move(row));
        }
    }
    const auto& data=ComplexAccess::get(complex);
    require(preparation.original_boundaries().empty()||data.planned_relations,"SUBBLOCK_RAW_UNSUPPORTED","raw A1 boundaries need their actual complete original walk transfer");
    if(data.planned_relations){
        const auto& relations=*data.planned_relations;
        std::map<Address,std::size_t,AddressLess> spans;
        for(std::size_t i=0;i<relations.walks.size();++i){charge_node();const auto& span=relations.walks[i];charge_record();require(spans.emplace(Address{span.original,span.ancestor,span.walk,span.use,span.isolated},i).second,"SUBBLOCK_RAW_DUPLICATE","one original span cannot have two transfer records");}
        // Build the original isolated-use inverse once. A separate search
        // through every point proof for each raw isolated use would repeat
        // work quadratically and obscure its actual storage cost.
        std::map<Address,std::vector<std::size_t>,AddressLess> isolated_targets;
        for(const auto& proof:relations.point_uses){
            charge_node();
            if(!proof.isolated)continue;
            const auto& address=*proof.isolated;
            require(address.input==0&&address.kind==PlanOriginalKind::IsolatedUse&&address.ancestor&&address.use&&!address.walk&&proof.public_use<point_map.size()&&point_map[proof.public_use],
                "SUBBLOCK_RAW_POINT","raw point transfer must keep its actual single preparation and formal use");
            const Address key{address.entity,*address.ancestor,0,*address.use,true};
            auto at=isolated_targets.find(key);
            if(at==isolated_targets.end()){
                charge_record();at=isolated_targets.emplace(key,std::vector<std::size_t>{}).first;
            }
            charge_record();at->second.push_back(*point_map[proof.public_use]);
        }
        std::size_t raw_count=0;
        for(std::size_t o=0;o<preparation.original_boundaries().size();++o){
            const auto& original=preparation.original_boundaries()[o];require(face_map.at(original.face().id().value).has_value(),"SUBBLOCK_RAW_OWNER","raw boundary belongs to an actual source face");const auto face=*face_map[original.face().id().value];
            for(std::size_t a=0;a<original.ancestors().size();++a){const auto& ancestor=original.ancestors()[a];
                auto emit=[&](std::size_t w,std::size_t u,bool isolated,std::size_t stratum,int direction,OriginalUseRole role){
                    charge_node();auto found=spans.find(Address{o,a,w,u,isolated});require(found!=spans.end(),"SUBBLOCK_RAW_COVERAGE","every original raw occurrence needs its actual transfer record");const auto& span=relations.walks[found->second];
                    require(span.stratum==stratum&&span.direction==direction&&span.auxiliary==(role==OriginalUseRole::InteriorBacking),"SUBBLOCK_RAW_SOURCE","raw role, native stratum and direction cannot change");
                    SubblockOccurrence row{};row.kind=isolated?SubblockOccurrenceKind::NativeIsolated:SubblockOccurrenceKind::NativeWalkUse;row.source_index=found->second;row.face=face;row.disposition=b.out->faces[face].disposition;row.original=o;row.ancestor=a;if(!isolated)row.walk=w;row.use=u;row.stratum=stratum;row.direction=direction;row.auxiliary=span.auxiliary;row.isolated=isolated;
                    charge_record(span.logical_uses.size()+span.restrictions.size());row.restrictions=span.restrictions;
                    for(auto index:span.logical_uses){charge_node();require(index<edge_map.size()&&edge_map[index],"SUBBLOCK_RAW_EDGE","actual raw span lost its original complete logical use");row.edge_targets.push_back(*edge_map[index]);}
                    if(isolated){
                        const auto targets=isolated_targets.find(Address{o,a,0,u,true});
                        if(targets!=isolated_targets.end()){
                            charge_record(targets->second.size());row.point_targets=targets->second;
                        }
                    }
                    b.append(std::move(row));++raw_count;
                };
                for(std::size_t w=0;w<ancestor.walks.size();++w)for(std::size_t u=0;u<ancestor.walks[w].uses.size();++u){const auto& use=ancestor.walks[w].uses[u];emit(w,u,false,use.source_stratum,use.direction,use.role);}
                for(std::size_t u=0;u<ancestor.isolated_points.size();++u){const auto& use=ancestor.isolated_points[u];emit(0,u,true,use.source_point,0,use.role);}
            }
        }
        require(raw_count==relations.walks.size(),"SUBBLOCK_RAW_COVERAGE","original transfer table cannot contain a fabricated or missing occurrence");
    }
    for(std::size_t f=0;f<b.out->features.size();++f){
        auto& row=b.out->features[f];const auto& original=source.features()[f];
        for(const auto& id:original.fragments){charge_node();const auto& parent=b.input->source_to_body.at(id.ordinal());if(!parent)continue;bool present=false;for(auto existing:row.bodies){charge_node();present|=existing==*parent;}if(!present){charge_record();row.bodies.push_back(*parent);}}
        std::sort(row.bodies.begin(),row.bodies.end(),[](auto a,auto c){charge_node();return a<c;});
    }
}
void validate(Builder& b){
    require(b.out->faces.size()==b.source.faces().size()&&b.out->features.size()==b.source.features().size(),"SUBBLOCK_INVENTORY_COVERAGE","all source faces and features must retain their complete mapping tables");
    for(const auto& body:b.out->bodies){
        charge_node();require(!body.pieces.empty(),"SUBBLOCK_EMPTY_BODY","a mother body needs every actual source support piece");
        for(const auto& piece:body.pieces){charge_node();require(b.input->source_to_body.at(piece.source.ordinal())==body.id&&b.source.fragments()[piece.source.ordinal()].material==body.material,"SUBBLOCK_PARENT_CONFLICT","body members and source parent mapping disagree");}
        for(const auto& incidence:body.boundary_faces){charge_node();const auto& face=b.out->faces.at(incidence.face);require(face.disposition==SubblockFaceDisposition::Retained&&face.sides.at(incidence.side).body==body.id&&face.sides[incidence.side].original.sigma==incidence.sigma,"SUBBLOCK_BOUNDARY_INCIDENCE","retained source sides require their exact reverse body incidence");}
        for(auto index:body.internal_faces){charge_node();const auto& face=b.out->faces.at(index);require(face.disposition==SubblockFaceDisposition::Internal&&face.sides[0].body==body.id&&face.sides[1].body==body.id,"SUBBLOCK_INTERNAL_INCIDENCE","internal provenance must retain both actual same-parent sides");}
    }
    for(const auto& row:b.out->occurrences){charge_node();require(row.face<b.out->faces.size()&&row.disposition==b.out->faces[row.face].disposition,"SUBBLOCK_OCCURRENCE_TARGET","every actual occurrence has its own face destination");}
}
}
Result<SubblockAggregationOutcome> aggregate_subblock_with_work(const ImplicitTopologySnapshot& source,const SubblockRequest& request,AnalysisWork& work){
    const auto before=work.used;SubblockAggregationOutcome result;
    try{
        subblock_check_work(work);AnalysisScope scope(work);Builder builder{source,request,work,{},{}};
        adapt_source(builder);build_components(builder);build_faces(builder);build_occurrences(builder);validate(builder);subblock_check_work(work);
        builder.out->used=difference(work.used,before);result.result=SubblockAccess::result(std::move(builder.out));
    }catch(const Failure& error){result.diagnostics.push_back(subblock_diagnostic(work,error.diagnostic));}
    result.consumption=difference(work.used,before);return success(std::move(result));
}
const std::string& SubblockAggregationRef::identity_key()const noexcept{return data_->input->identity;}
const ImplicitTopologySnapshot& SubblockAggregationRef::source()const noexcept{return data_->input->source;}
const SubblockInput& SubblockAggregationRef::input()const noexcept{return *data_->input;}
const std::vector<SubblockBodyRecord>& SubblockAggregationRef::bodies()const noexcept{return data_->bodies;}
const std::vector<SubblockFaceRecord>& SubblockAggregationRef::faces()const noexcept{return data_->faces;}
const std::vector<SubblockOccurrence>& SubblockAggregationRef::occurrences()const noexcept{return data_->occurrences;}
const std::vector<SubblockFeatureMapping>& SubblockAggregationRef::features()const noexcept{return data_->features;}
const SubblockCapacityUsed& SubblockAggregationRef::capacity()const noexcept{return data_->capacity;}
const AnalysisConsumption& SubblockAggregationRef::consumption()const noexcept{return data_->used;}
Result<SubblockVolumeRef> SubblockAggregationRef::volume(std::size_t body)const{if(body>=data_->bodies.size())return {std::nullopt,{{"SUBBLOCK_BODY_RANGE","body index belongs to this owning aggregation only","subblock volume"}}};return success(SubblockVolumeRef(data_,body));}
const std::string& SubblockVolumeRef::aggregation_key()const noexcept{return data_->input->identity;}
const SubblockBodyRecord& SubblockVolumeRef::body()const noexcept{return data_->bodies[body_];}
const SubblockInput& SubblockVolumeRef::input()const noexcept{return *data_->input;}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:38 +0800 | Kunpeng Zhong | edit (Codex-assisted)
