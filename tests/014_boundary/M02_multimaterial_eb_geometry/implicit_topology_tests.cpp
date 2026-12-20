// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_topology_detail.hpp"
#include <algorithm>
#include <iostream>
#include <set>
#include <stdexcept>
namespace g=algoplasma::geometry;
namespace v=g::implicit;
namespace d=v::detail;
namespace {
std::size_t checks=0;
void expect(bool b,const std::string& message){++checks;if(!b)throw std::runtime_error(message);}
template<class T>T take(g::Result<T> result) {
    if(!result){for(const auto& e:result.diagnostics)std::cerr<<e.code<<" "<<e.message<<'\n';throw std::runtime_error("operation failed");}
    return std::move(*result.value);
}
v::Input input(const std::string& expression) {
    v::Input in;in.functions={{{"f"},expression}};in.materials={{"minus"},{"plus"}};
    in.rules={{{"negative"},{"minus"},"f<0"},{{"positive"},{"plus"},"f>0"}};
    in.surfaces={{{"wall"},{"f"},{},{}}};return in;
}
v::ImplicitTopologyRequest request() {
    v::ImplicitTopologyRequest r;r.version="formal-v1";
    auto& f=r.boundary.preparation.faces;f.source={"f"};f.geometry_version="geometry";
    f.grid.id="grid";f.grid.version="grid-v1";f.grid.layer={2,3};
    for(auto& e:f.grid.edges)e={"-1","1"};
    f.budget.maximum_traces=4096;f.budget.maximum_nodes=1048576;
    f.budget.maximum_evaluations=524288;f.budget.maximum_records=2097152;
    f.budget.maximum_comparisons=1048576;f.budget.maximum_location_calls=131072;
    return r;
}
v::ImplicitTopologySnapshot build(const v::Input& in,const v::ImplicitTopologyRequest& r) {
    auto out=take(v::build_implicit_topology(take(v::check(in)),r));
    if(!out.snapshot) {
        for(const auto& f:out.failures){std::cerr<<f.stage<<'\n';for(const auto& e:f.diagnostics)std::cerr<<e.code<<" "<<e.message<<'\n';}
        throw std::runtime_error("formal topology incomplete");
    }
    return std::move(*out.snapshot);
}
v::MaterialComponents components(const v::ImplicitTopologySnapshot& s,const std::string& material,
    std::optional<std::vector<v::ImplicitCellId>> cells={}) {
    v::MaterialComponentsRequest r;r.material={material};r.cells=std::move(cells);
    auto out=take(s.material_components(r));expect(out.result.has_value(),"complete bounded induced-subgraph query");
    return std::move(*out.result);
}
void verify(const v::ImplicitTopologySnapshot& s,std::size_t fragments,std::size_t faces,std::size_t incidences,
            std::size_t minus_components=1,std::size_t plus_components=1) {
    expect(s.fragments().size()==fragments && s.faces().size()==faces && s.incidences().size()==incidences,"analytic actual fragment/face/incidence counts");
    const auto* complex=s.boundary_complex();expect(complex && s.current_build_request(),"complete optional current backend is readable");
    expect(s.features().size()==complex->vertices().size()+complex->curves().size(),"all original canonical features mapped once");
    expect(s.edge_uses().size()==complex->face_uses().size() && s.point_uses().size()==complex->point_uses().size(),"every original edge/point occurrence has one formal use");
    std::size_t actual=0;
    for(const auto& f:s.fragments()) {
        expect(take(s.fragment(f.id))==&f && !f.region_tags.empty() && f.original_local_region,"checked own ID and actual region tags");
        expect(f.volume.single_cell_support() && f.volume.single_cell_support()->id()==*f.original_local_region,"optional backend is the entire actual local volume");
        expect(f.material.value==(f.volume.single_cell_support()->sign()==v::Sign::Negative?"minus":"plus"),"G.B material agrees with original strict volume sign");
        auto cell=take(s.cell(f.cell));expect(cell->cell==f.volume.scope().cell,"owning volume retains exact target cell scope");
        expect(std::find(cell->fragments.begin(),cell->fragments.end(),f.id)!=cell->fragments.end(),"cell/fragment relation is bidirectionally consistent");
        for(auto id:f.incidences)expect(take(s.incidence(id))->fragment==f.id,"all fragment incidences derive from actual sides");
    }
    for(const auto& face:s.faces()) {
        expect(take(s.face(face.id))==&face,"face ID resolves current table");
        expect(face.sides[0].sigma==1 && face.sides[1].sigma==-1,"explicit face sigma directions");
        std::size_t real=0;
        for(std::size_t slot=0;slot<2;++slot) {
            const auto& side=face.sides[slot];
            expect((side.kind==v::ImplicitSideKind::Fragment)==side.fragment.has_value(),"Exterior is not a material or a fictitious fragment");
            if(!side.fragment)continue;
            ++real;++actual;const auto* fragment=take(s.fragment(*side.fragment));
            std::size_t matches=0;for(auto id:fragment->incidences){auto p=take(s.incidence(id));matches+=p->face==face.id && p->side==slot && p->sigma==side.sigma;}
            expect(matches==1,"one and only one incidence for each actual side");
            if(face.direction.kind==v::ImplicitDirectionKind::SourceGradient)
                expect(fragment->volume.single_cell_support()->sign()==(side.sigma==1?v::Sign::Negative:v::Sign::Positive),"source-gradient orientation uses actual original negative/positive sign");
        }
        expect((real==1)==(face.role==g::FaceRole::PhysicalExterior),"face role agrees with actual physical exterior");
        if(face.role==g::FaceRole::OrdinaryChannel)
            expect(take(s.fragment(*face.sides[0].fragment))->material==take(s.fragment(*face.sides[1].fragment))->material,"ordinary channels are real same-material interfaces");
        if(face.direction.kind==v::ImplicitDirectionKind::GridAxis)
            expect(face.direction.axis && !face.direction.source && face.surface_tags.empty(),"nonzero grid face has no zero-surface tag");
        else expect(face.direction.source && !face.direction.axis && face.surface_tags.size()==1 && face.surface_tags[0].value=="wall","source-zero face keeps actual source tags");
        for(auto id:face.edge_uses)expect(take(s.edge_use(id))->face==face.id,"actual edge use owner");
        for(auto id:face.point_uses)expect(take(s.point_use(id))->face==face.id,"actual point use owner");
    }
    expect(actual==incidences,"no Exterior incidence counted");
    for(const auto& feature:s.features()) {
        expect(feature.dimension==feature.geometry.dimension() && take(s.feature(feature.id))==&feature,"formal feature owns complete dimensioned geometry");
        std::set<std::size_t> expected_faces,expected_fragments;
        for(auto id:feature.edge_uses){auto p=take(s.edge_use(id));expect(p->feature==feature.id && p->original_use,"actual original edge occurrence");expected_faces.insert(p->face.ordinal());}
        for(auto id:feature.point_uses){auto p=take(s.point_use(id));expect(p->feature==feature.id && p->original_use,"actual original point occurrence");expected_faces.insert(p->face.ordinal());}
        expect(expected_faces.size()==feature.faces.size(),"face closure uses all real occurrences, not a guessed neighborhood");
        for(auto id:feature.faces) {
            expect(expected_faces.count(id.ordinal())==1,"no invented feature face");
            for(const auto& side:take(s.face(id))->sides)if(side.fragment)expected_fragments.insert(side.fragment->ordinal());
        }
        expect(expected_fragments.size()==feature.fragments.size(),"feature fragment closure is exactly the actual side closure");
        for(auto id:feature.fragments)expect(expected_fragments.count(id.ordinal())==1,"no low-dimensional fictitious body closure");
        if(feature.dimension==0)expect(feature.geometry.boundary_vertex() && !feature.geometry.boundary_curve() && feature.boundary_features.empty(),"0D complete backend and empty lower boundary");
        else {
            expect(feature.geometry.boundary_curve() && !feature.geometry.boundary_vertex() && feature.boundary_features.size()==2,"current open-curve backend supplies its actual two vertices");
            const auto& ends=*feature.geometry.boundary_curve()->end_occurrences();
            for(std::size_t i=0;i<2;++i)expect(take(s.feature(feature.boundary_features[i]))->geometry.boundary_vertex()->key()==ends[i].vertex.key(),"formal low-dimensional boundary preserves exact original endpoint identity");
        }
    }
    for(const auto& use:s.point_uses()) {
        const auto& original=complex->point_uses().at(use.original_use->value);
        expect(use.isolated==original.isolated && use.branches.size()==original.branches.size(),"real point-sector branch cardinality retained");
        for(auto id:use.branches) {
            auto branch=take(s.edge_use(id.use));expect(branch->face==use.face,"point branch belongs to the actual face occurrence");
            auto feature=take(s.feature(branch->feature));
            expect(std::find(feature->boundary_features.begin(),feature->boundary_features.end(),use.feature)!=feature->boundary_features.end(),"point branch has this actual canonical endpoint");
        }
    }
    auto minus=components(s,"minus"),plus=components(s,"plus");
    expect(minus.components.size()==minus_components && plus.components.size()==plus_components,"analytic global same-material connectivity");
    for(std::size_t i=0;i<s.fragments().size();++i)expect((minus.labels[i].has_value())==(s.fragments()[i].material.value=="minus"),"other-material labels remain empty");
    auto empty=components(s,"minus",std::vector<v::ImplicitCellId>{});expect(empty.components.empty(),"explicit empty cell request gives no branches");
    for(const auto& label:empty.labels)expect(!label,"explicit empty request still has full unassigned labels");
    std::vector<v::ImplicitCellId> all;for(auto it=s.cells().rbegin();it!=s.cells().rend();++it)all.push_back(it->id);
    all.push_back(s.cells().front().id);
    expect(components(s,"minus",all).labels==minus.labels,"cell order/duplicates do not change induced components");
    std::cout<<"fragments="<<fragments<<" faces="<<faces<<" incidences="<<incidences<<" features="<<s.features().size()<<'\n';
}

void paraboloid() {
    auto r = request();
    auto& grid = r.boundary.preparation.faces.grid;
    grid.edges = {std::vector<std::string>{"-0.5","0.5"}, {"0","1"}, {"-1","0","1"}};
    const auto s = build(input("z-x^2"), r);
    verify(s, 4, 20, 24);
    const auto openings = std::count_if(s.faces().begin(), s.faces().end(), [](const auto& face) {
        return face.role == g::FaceRole::OrdinaryChannel;
    });
    expect(openings == 2, "the paraboloid has two openings on the shared grid face");
    std::size_t containing = 0;
    for (const auto& fragment : s.fragments()) {
        const auto hit = take(fragment.volume.query({v::Coordinates::XYZ, {"0.25", "0.5", "0.01"}}));
        containing += hit.state == v::FragmentPointState::Interior;
    }
    expect(containing == 1, "the probe lies in exactly one physical fragment");
    for (const auto& cell : s.cells()) {
        const bool lower = cell.cell.index[2] == 0;
        const std::vector<v::ImplicitCellId> local{cell.id};
        expect(components(s, "minus", local).components.size() == (lower ? 1 : 2),
               "the two negative lobes connect only through the lower cell");
        expect(components(s, "plus", local).components.size() == (lower ? 0 : 1),
               "the positive region exists only in the upper cell");
    }
}

void budgets() {
    for(int k=0;k<10;++k) {
        auto r=request();if(k==0)r.maximum_fragments=0;if(k==1)r.maximum_faces=0;if(k==2)r.maximum_features=0;
        if(k==3)r.maximum_incidences=0;if(k==4)r.maximum_relations=0;if(k==5)r.maximum_identity_characters=0;if(k==6)r.maximum_signature_characters=0;
        if(k==7)r.boundary.preparation.faces.budget.maximum_records=0;if(k==8)r.boundary.preparation.faces.budget.maximum_evaluations=0;if(k==9)r.boundary.preparation.faces.budget.maximum_nodes=0;
        auto out=take(v::build_implicit_topology(take(v::check(input("z"))),r));
        expect(!out.snapshot&&!out.failures.empty()&&out.failures.front().kind==v::ImplicitTopologyFailureKind::BudgetExhausted,"every graph scale/parent budget fails without a partial snapshot");
    }
    auto s=build(input("z"),request());auto n=s.fragments().size();
    for(int k=0;k<6;++k) {
        v::MaterialComponentsRequest r;r.material={"minus"};
        if(k==0)r.budget.maximum_records=0;if(k==1)r.budget.maximum_records=n+s.cells().size()-1;
        if(k==2)r.maximum_components=0;if(k==3)r.maximum_members=0;if(k==4)r.maximum_queue=0;if(k==5)r.budget.maximum_nodes=0;
        auto out=take(s.material_components(r));expect(!out.result&&!out.failures.empty()&&out.failures[0].kind==v::ImplicitTopologyFailureKind::BudgetExhausted,"component failure retains work and no partial labels/members");
        expect(out.consumption.records<=r.budget.maximum_records,"component arrays/queues obey cumulative record allowance");
        if(k==1)expect(out.consumption.records==n,"full labels are charged before selected-cell allocation refuses remaining records");
    }
}

}
int main() try {
    paraboloid();
    budgets();
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
// 2026-12-01 16:22 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-14 13:17 +0800 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:33 +0800 | Kunpeng Zhong | edit (Codex-assisted)
