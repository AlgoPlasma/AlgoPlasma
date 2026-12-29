// SPDX-License-Identifier: GPL-3.0-only
#include "topology_detail.hpp"
#include <set>
namespace algoplasma::geometry::topology_detail {
std::shared_ptr<TopologyStorage> subdivide_storage(std::shared_ptr<const TopologyStorage> parent,
                                                 std::size_t cell,const SubdivisionRequest& r) {
    if(r.expected_parent_version!=parent->version)fail("STALE_PARENT","subdivision request names another parent version","subdivision");
    if(cell>=parent->cells.size())fail("NEED_SOURCE_DATA","parent block is outside the available graph",std::to_string(cell));
    auto rx=r.ratio[0],ry=r.ratio[1];
    if(rx==0||ry==0||(rx==1&&ry==1))fail("INVALID_SUBDIVISION","positive integer ratios must refine at least one direction","subdivision/ratio");
    if(rx>r.budget.max_cells/ry)fail("BUDGET_EXHAUSTED","subdivision cell budget exceeded","subdivision");
    const auto& box=parent->boxes[cell];std::vector<Piece> sources;std::vector<FaceSupport2> constraints;
    std::set<std::size_t> source_faces;
    for(auto f:parent->cells[cell].fragments) {
        FragmentParent p{parent->fragments[f].id,parent->purpose==TopologyPurpose::FormalLayer?parent->fragments[f].id:parent->fragment_parents[f].root};
        for(auto v:parent->fragments[f].supports)sources.push_back({parent->volume_supports[v],p});
        for(auto i:parent->fragments[f].incidences)source_faces.insert(parent->incidences[i].face);
    }
    if(sources.empty())fail("NEED_SOURCE_DATA","parent cell has no complete convex support","subdivision");
    for(auto f:source_faces)for(auto p:parent->faces[f].supports)constraints.push_back(parent->face_supports[p]);
    auto path=parent->path+"/B"+std::to_string(cell)+"/"+std::to_string(rx)+"x"+std::to_string(ry);
    auto version=packed(parent->version)+"Integration"+packed(path);
    std::vector<CellWork> work;std::vector<CellId> ids;std::size_t total=0;
    for(unsigned j=0;j<ry;++j)for(unsigned i=0;i<rx;++i) {
        // Integer rational interpolation produces exact nested grids; no coordinate rounding.
        Box2 child{box.x0+(box.x1-box.x0)*Exact(i)/Exact(rx),box.y0+(box.y1-box.y0)*Exact(j)/Exact(ry),
                   box.x0+(box.x1-box.x0)*Exact(i+1)/Exact(rx),box.y0+(box.y1-box.y0)*Exact(j+1)/Exact(ry)};
        work.push_back(partition_cell(parent->geometry,child,r.budget,&sources,&constraints));
        total+=work.back().pieces.size();if(total>r.budget.max_total_pieces)fail("BUDGET_EXHAUSTED","local convex-piece budget exceeded",path);
        ids.push_back({packed(parent->cells[cell].id.value)+packed(path)+"Block"+std::to_string(i)+","+std::to_string(j)});
    }
    auto result=assemble(parent->geometry,std::move(work),ids,std::move(version),parent->grid_version,parent->layer,
                         TopologyPurpose::IntegrationSubdivision,parent,cell);
    result->path=std::move(path);result->root_cell=parent->purpose==TopologyPurpose::FormalLayer?parent->cells[cell].id:parent->root_cell;
    validate_storage(*result);
    return result;
}
} // namespace algoplasma::geometry::topology_detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
