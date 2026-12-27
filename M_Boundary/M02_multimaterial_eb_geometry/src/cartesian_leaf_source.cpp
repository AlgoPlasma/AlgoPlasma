// SPDX-License-Identifier: GPL-3.0-only
#include "cartesian_faces_detail.hpp"
#include "implicit_equivalence.hpp"
#include <limits>
namespace algoplasma::geometry::implicit::detail {
struct CartesianLeafSourceData {
    CheckedDefinition definition;
    FaceAssemblyRequest request;
    ExactGridDescriptor descriptor;
    std::vector<FaceAssemblyCell> cells;
    AnalysisConsumption historical;
};
struct CartesianLeafSourceAccess {
    static CartesianLeafSourceRef source(std::shared_ptr<const CartesianLeafSourceData> data){return CartesianLeafSourceRef(std::move(data));}
};
void check_leaf_source_work(AnalysisWork& work){
    if(work.failure)fail(work.failure->code,work.failure->message,work.failure->location);
    if(work.shared)try{(void)remaining_resource(work,AnalysisResource::Nodes);}
    catch(const Failure& error){if(!work.failure)work.failure=error.diagnostic;fail(work.failure->code,work.failure->message,work.failure->location);}
}
namespace {
void require(bool value,const char* code,const char* message){if(!value)fail(code,message,"cartesian leaf source");}
void validate_partition(const CellPartition& p,const CheckedDefinition& definition,const FaceAssemblyRequest& request,
                        const std::array<std::size_t,3>& offset){
    charge_node();const auto& data=CellAccess::get(p);const auto& context=*data.context;
    require(&SupportAccess::definition(field_owner(context.definition))==&SupportAccess::definition(field_owner(definition)),"LEAF_SOURCE_DEFINITION","every cached leaf must own the actual checked-definition instance");
    require(context.definition.input().coordinates==Coordinates::XYZ&&p.request().source==request.source,"LEAF_SOURCE_SOURCE","cached leaf source/coordinates differ from the request");
    require(p.completeness()==LineCompleteness::Complete,"LEAF_SOURCE_PARTIAL","a Partial partition cannot certify a complete tensor cover");
    for(int axis=0;axis<3;++axis){charge_node();require(compare_parameters(p.request().lower[axis],request.grid.edges[axis][offset[axis]])==0&&compare_parameters(p.request().upper[axis],request.grid.edges[axis][offset[axis]+1])==0,"LEAF_SOURCE_SCOPE","cached leaf bounds must equal its actual closed grid slot");}
    require(p.regions().size()==context.regions.size()&&p.root_surfaces().size()==context.surfaces.size(),"LEAF_SOURCE_SUPPORT_CONTEXT","cached public support inventories differ from their actual context");
    for(std::size_t i=0;i<p.regions().size();++i){
        charge_node();const auto& region=p.regions()[i];
        require(region.id==i&&region.sign==context.regions[i].sign&&region.projection_component==context.regions[i].component&&region.support.id()==i&&CellAccess::owned(region.support)==data.context,"LEAF_SOURCE_SUPPORT_CONTEXT","region support must retain the actual leaf context and local identity");
    }
    for(std::size_t i=0;i<p.root_surfaces().size();++i){
        charge_node();const auto& surface=p.root_surfaces()[i];const auto& original=context.surfaces[i];
        require(surface.id==i&&surface.negative_region==original.negative&&surface.positive_region==original.positive&&surface.projection_component==original.component&&surface.support.id()==i&&CellAccess::owned(surface.support)==data.context,"LEAF_SOURCE_SUPPORT_CONTEXT","root support must retain the actual leaf context and source sides");
    }
}
std::vector<FaceAssemblyCell> canonical_cells(const CheckedDefinition& definition,const FaceAssemblyRequest& request,
    const ExactGridDescriptor& descriptor,const std::vector<FaceAssemblyCell>& cells,AnalysisWork& work,
    AnalysisConsumption* historical){
    check_leaf_source_work(work);require(cells.size()==descriptor.cell_count,"LEAF_SOURCE_CELL_COUNT","the actual tensor cache must contain exactly every grid leaf");
    charge_record(cells.size());std::vector<std::optional<std::size_t>> slots(cells.size());
    for(std::size_t i=0;i<cells.size();++i){
        check_leaf_source_work(work);charge_node();const auto& key=cells[i].key;const auto& grid=request.grid;
        require(key.grid==grid.id&&key.version==grid.version&&key.layer.ml==grid.layer.ml&&key.layer.mg==grid.layer.mg,"LEAF_SOURCE_CELL_KEY","cached cell belongs to another grid/version/layer");
        std::array<std::size_t,3> offset{};
        for(int axis=0;axis<3;++axis){
            charge_node();const auto first=grid.first_cell[axis];const auto count=descriptor.cell_shape[axis];
            // validate_grid already bounded these positive offsets and sums.
            require(key.index[axis]>=first&&key.index[axis]<first+std::int64_t(count),"LEAF_SOURCE_CELL_KEY","cached cell key lies outside the exact tensor grid");
            offset[axis]=std::size_t(key.index[axis]-first);
        }
        const auto slot=(offset[0]*descriptor.cell_shape[1]+offset[1])*descriptor.cell_shape[2]+offset[2];
        require(!slots[slot],"LEAF_SOURCE_DUPLICATE","a repeated CellKey cannot stand for a missing leaf");
        validate_partition(cells[i].partition,definition,request,offset);slots[slot]=i;
    }
    charge_record(cells.size());std::vector<FaceAssemblyCell> output;output.reserve(cells.size());
    for(std::size_t slot=0;slot<slots.size();++slot){
        charge_node();require(bool(slots[slot]),"LEAF_SOURCE_MISSING","an exact tensor slot has no actual leaf");
        const auto& original=cells[*slots[slot]];
        output.push_back({slot,original.key,original.partition}); // Prepaid immutable owning reference.
        if(historical)add_consumption(*historical,original.partition.consumption());
    }
    return output;
}
}
Result<CartesianLeafSourceOutcome> make_cartesian_leaf_source_with_work(const CheckedDefinition& definition,
    FaceAssemblyRequest request,const std::vector<FaceAssemblyCell>& cells,AnalysisWork& work){
    const auto before=work.used;CartesianLeafSourceOutcome result;
    try{
        check_leaf_source_work(work);AnalysisScope scope(work);
        // The by-value request already owns the fixed input. Do not duplicate
        // its edge vectors before the validator's current-work precharges.
        const auto original_budget=request.budget;
        request.budget=work.budget;
        auto descriptor=validate_grid(definition,request);
        request.budget=original_budget;
        AnalysisConsumption historical;
        auto canonical=canonical_cells(definition,request,descriptor,cells,work,&historical);
        charge_record();auto data=std::make_shared<const CartesianLeafSourceData>(CartesianLeafSourceData{
            definition,std::move(request),std::move(descriptor),std::move(canonical),historical});
        result.source=CartesianLeafSourceAccess::source(std::move(data));
    }catch(const Failure& error){result.diagnostics.push_back(work.failure?*work.failure:error.diagnostic);}
    result.consumption=difference(work.used,before);return success(std::move(result));
}
std::vector<FaceAssemblyCell> import_cartesian_leaf_source(const CartesianLeafSourceRef& source,
    const CheckedDefinition& definition,const FaceAssemblyRequest& request,const ExactGridDescriptor& descriptor,
    AnalysisWork& work){
    check_leaf_source_work(work);charge_node();
    require(&SupportAccess::definition(source.definition())==&SupportAccess::definition(definition),"LEAF_SOURCE_DEFINITION","the cached source belongs to another checked-definition owner");
    require(source.request().source==request.source,"LEAF_SOURCE_SOURCE","the cached source has another active original function");
    require(source.request().geometry_version==request.geometry_version,"LEAF_SOURCE_GEOMETRY_VERSION","the original geometry version must match the cached source");
    auto compatible=compatible_grid_descriptors(source.descriptor(),descriptor);
    if(!compatible){const auto& e=compatible.diagnostics.front();fail(e.code,e.message,e.location);}
    require(*compatible.value,"LEAF_SOURCE_DESCRIPTOR","the cached source belongs to another exact grid descriptor");
    return canonical_cells(definition,request,descriptor,source.cells(),work,nullptr);
}
const CheckedDefinition& CartesianLeafSourceRef::definition()const noexcept{return data_->definition;}
const FaceAssemblyRequest& CartesianLeafSourceRef::request()const noexcept{return data_->request;}
const ExactGridDescriptor& CartesianLeafSourceRef::descriptor()const noexcept{return data_->descriptor;}
const std::vector<FaceAssemblyCell>& CartesianLeafSourceRef::cells()const noexcept{return data_->cells;}
const AnalysisConsumption& CartesianLeafSourceRef::historical_consumption()const noexcept{return data_->historical;}
} // namespace algoplasma::geometry::implicit::detail

// 2026-12-26 19:05 +0800 | Kunpeng Zhong | edit (Codex-assisted)
