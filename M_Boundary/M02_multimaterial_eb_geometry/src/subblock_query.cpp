// SPDX-License-Identifier: GPL-3.0-only
#include "subblock_aggregation_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
namespace {
void require(bool condition,const char* code,const char* message){if(!condition)fail(code,message,"subblock query");}
void insert(std::vector<std::size_t>& values,std::size_t value){
    for(auto old:values){charge_node();if(old==value)return;}
    charge_record();values.push_back(value);
}
SubblockPointQuery query(const SubblockData& data,const PhysicalPoint& point,AnalysisWork& work){
    const auto before=work.used;SubblockPointQuery out;
    try{
        subblock_check_work(work);AnalysisScope scope(work);const auto& input=*data.input;
        require(point.coordinates==Coordinates::XYZ&&input.root.coordinates==Coordinates::XYZ,"SUBBLOCK_COORDINATES","explicit original XYZ coordinates are required");
        std::array<Rational,3> exact;
        bool outside=false;
        for(int axis=0;axis<3;++axis){
            charge_node();exact[axis]=original_rational(point.values[axis],4096);
            const auto lo=original_rational(input.lower[axis],4096),hi=original_rational(input.upper[axis],4096);
            outside|=exact[axis]<lo||exact[axis]>hi;out.mother_boundary|=exact[axis]==lo||exact[axis]==hi;
        }
        if(outside){out.state=FragmentPointState::Outside;out.consumption=difference(work.used,before);return out;}
        const auto& grid=subblock_source_complex(input.source).preparation().assembly().descriptor();
        std::array<std::vector<std::size_t>,3> incident;
        for(int axis=0;axis<3;++axis){
            const auto first=grid.original.first_cell[axis];
            for(auto cell=input.mother.lower[axis];cell<input.mother.upper[axis];++cell){
                charge_node();const auto index=std::size_t(cell-first);
                const auto lo=original_rational(grid.original.edges[axis][index],4096),hi=original_rational(grid.original.edges[axis][index+1],4096);
                if(lo<=exact[axis]&&exact[axis]<=hi){charge_record();incident[axis].push_back(index);}
            }
            require(!incident[axis].empty()&&incident[axis].size()<=2,"SUBBLOCK_NEIGHBORHOOD","tensor cover must supply every incident interval exactly once");
            if(!out.mother_boundary){
                // At an interior grid vertex both adjacent intervals must be
                // present. These are exact coordinate tests, never offsets.
                bool vertex=false;
                for(auto index:incident[axis])vertex|=exact[axis]==original_rational(grid.original.edges[axis][index],4096)||exact[axis]==original_rational(grid.original.edges[axis][index+1],4096);
                if(vertex)require(incident[axis].size()==2,"SUBBLOCK_NEIGHBORHOOD","interior seam cannot omit an adjacent tensor interval");
            }
        }
        const auto count=incident[0].size()*incident[1].size()*incident[2].size();
        charge_record(count);out.leaves.reserve(count);
        std::optional<std::size_t> unique_parent;
        bool same_parent=true;
        for(auto x:incident[0])for(auto y:incident[1])for(auto z:incident[2]){
            charge_node();const auto dense=(x*grid.cell_shape[1]+y)*grid.cell_shape[2]+z;
            const auto& leaf=input.cells.at(dense);require(leaf.selected,"SUBBLOCK_NEIGHBORHOOD","incident query leaf must be inside the exact mother range");
            out.leaves.push_back({leaf.source,{}}); // Storage was prepaid above.
            auto result=cell_query_with_work(*CellAccess::get(leaf.partition).context,point.values,work);
            rethrow_numeric_environment_failure(result.diagnostics);
            if(!result){require(!result.diagnostics.empty(),"SUBBLOCK_LEAF_UNRESOLVED","leaf query has no reliable result");const auto& d=result.diagnostics.front();fail(d.code,d.message,d.location);}
            auto& row=out.leaves.back().query;row=std::move(*result.value);
            subblock_check_work(work);rethrow_numeric_environment_failure(row.diagnostics);
            if(row.state==CellPointState::Unresolved){
                if(!row.diagnostics.empty()){const auto& d=row.diagnostics.front();fail(d.code,d.message,d.location);}
                fail("SUBBLOCK_LEAF_UNRESOLVED","original leaf membership remains unresolved","subblock query");
            }
            require(row.state!=CellPointState::Outside&&row.sign!=Sign::Unresolved,"SUBBLOCK_LEAF_COVERAGE","closed incident leaf must provide its original sign and complete volume owners");
            if(out.sign==Sign::Unresolved)out.sign=row.sign;
            require(out.sign==row.sign,"SUBBLOCK_SOURCE_SIGN","the same original physical point cannot have contradictory signs");
            std::size_t owners=0;
            auto owner=[&](std::size_t region){
                charge_node();require(region<leaf.regions.size(),"SUBBLOCK_REGION_RANGE","leaf query returned a foreign local region");
                const auto source=leaf.regions[region];const auto parent=input.source_to_body.at(source);
                require(parent&&*parent<data.bodies.size(),"SUBBLOCK_PARENT_COVERAGE","every selected actual region requires its unique mother");
                insert(out.closure_bodies,*parent);++owners;
                if(!unique_parent)unique_parent=*parent;else same_parent&=*unique_parent==*parent;
            };
            for(auto region:row.interior_regions)owner(region);
            for(auto region:row.boundary_regions)owner(region);
            require(owners>0,"SUBBLOCK_LEAF_COVERAGE","actual leaf did not prove any volume closure");
            if(row.sign!=Sign::Zero)require(owners==1,"SUBBLOCK_LEAF_OVERLAP","a strict original point cannot belong to two volume closures in one leaf");
        }
        out.complete_neighborhood=out.leaves.size()==count;
        std::sort(out.closure_bodies.begin(),out.closure_bodies.end(),[](auto a,auto b){charge_node();return a<b;});
        if(out.sign!=Sign::Zero&&!out.mother_boundary){
            require(out.complete_neighborhood&&same_parent&&unique_parent,"SUBBLOCK_INTERIOR_PROOF","all adjacent strict leaves must belong to one mother before removing a seam");
            charge_record();out.interior_bodies.push_back(*unique_parent);out.state=FragmentPointState::Interior;
        }else out.state=FragmentPointState::Boundary;
    }catch(const Failure& error){
        out.state=FragmentPointState::Unresolved;out.complete_neighborhood=false;
        out.interior_bodies.clear();out.closure_bodies.clear();out.diagnostics.push_back(subblock_diagnostic(work,error.diagnostic));
    }
    out.consumption=difference(work.used,before);return out;
}
}
Result<SubblockPointQuery> subblock_query_with_work(const SubblockAggregationRef& ref,const PhysicalPoint& point,AnalysisWork& work){return success(query(SubblockAccess::get(ref),point,work));}
Result<FragmentPointQuery> subblock_volume_query_with_work(const SubblockVolumeRef& ref,const PhysicalPoint& point,AnalysisWork& work){
    const auto before=work.used;FragmentPointQuery out;
    try{
        subblock_check_work(work);AnalysisScope scope(work);
        auto result=query(SubblockAccess::get(ref),point,work);
        if(result.state==FragmentPointState::Unresolved){out.diagnostics=std::move(result.diagnostics);}
        else{
            bool interior=false,boundary=false;
            for(auto body:result.interior_bodies){charge_node();interior|=body==ref.body_index();}
            for(auto body:result.closure_bodies){charge_node();boundary|=body==ref.body_index();}
            out.state=interior?FragmentPointState::Interior:boundary?FragmentPointState::Boundary:FragmentPointState::Outside;
        }
    }catch(const Failure& error){out.state=FragmentPointState::Unresolved;out.diagnostics.push_back(subblock_diagnostic(work,error.diagnostic));}
    out.consumption=difference(work.used,before);return success(std::move(out));
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
