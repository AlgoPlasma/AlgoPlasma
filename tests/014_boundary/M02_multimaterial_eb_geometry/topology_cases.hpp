// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <algoplasma/geometry/topology_support.hpp>
#include <algorithm>
#include <stdexcept>
namespace topology_cases {
using namespace algoplasma::geometry;
template<class T> T take(Result<T> r) {
    if(!r){std::string s;for(const auto& d:r.diagnostics)s+=d.code+"@"+d.location+": "+d.message+"; ";throw std::runtime_error(s);}
    return std::move(*r.value);
}
inline Exact q(const std::string& s){return take(exact_number(s));}
inline DefinitionInput uniform() {
    DefinitionInput d;d.coordinates.kind=Coordinates::Cartesian2;d.coordinates.length_unit="m";
    d.materials={MaterialId{"fluid"}};d.regions={{{"A"},{"fluid"}}};d.root={"a"};
    d.partition={{{"a"},RegionTag{"A"},std::nullopt,std::nullopt,std::nullopt}};return d;
}
inline PartitionInput leaf(const std::string& id,const std::string& r){return {{id},RegionTag{r},std::nullopt,std::nullopt,std::nullopt};}
inline PartitionInput split(const std::string& id,const std::string& source,const std::string& n,const std::string& p){return {{id},std::nullopt,SourceId{source},SplitUseId{n},SplitUseId{p}};}
inline SourceInput line(const std::string& id,const std::string& x,const std::string& y,const std::string& offset){return {{id},Operation::Affine,{x,y},offset,{}};}
inline DefinitionInput cut(const std::string& x="1/2") {
    auto d=uniform();d.materials.push_back({"solid"});d.regions.push_back({{"B"},{"solid"}});
    d.sources={line("x","1","0",exact_string(-q(x)))};d.root={"cut"};
    d.partition={split("cut","x","a","b"),leaf("a","A"),leaf("b","B")};
    d.surfaces={{{"wall"},{"cut"},std::nullopt,std::nullopt,std::nullopt,std::nullopt}};return d;
}
inline DefinitionInput rectangle(const std::string& x0="1/4",const std::string& x1="3/4",
                                  const std::string& y0="1/4",const std::string& y1="3/4") {
    auto d=cut();d.sources={line("left","-1","0",x0),line("right","1","0",exact_string(-q(x1))),
        line("bottom","0","-1",y0),line("top","0","1",exact_string(-q(y1))),
        {{"box"},Operation::Maximum,{},"",{{"left"},{"right"},{"bottom"},{"top"}}}};
    d.partition={split("cut","box","b","a"),leaf("a","A"),leaf("b","B")};return d;
}
inline DefinitionInput apertures(){return rectangle("1/2","3/2","1","2");}
inline DefinitionInput double_interface() {
    auto d=apertures();d.materials={MaterialId{"A"},MaterialId{"B"},MaterialId{"C"}};
    d.regions={{{"a"},{"A"}},{{"b"},{"B"}},{{"c"},{"C"}}};d.sources.push_back(line("middle","1","0","-1"));
    d.partition={split("cut","box","c","outside"),split("outside","middle","a","b"),leaf("a","a"),leaf("b","b"),leaf("c","c")};d.surfaces.clear();return d;
}
inline DefinitionInput segmented(bool reverse=false) {
    auto d=cut();d.regions={{{"A0"},{"fluid"}},{{"A1"},{"fluid"}},{{"B0"},{"solid"}},{{"B1"},{"solid"}}};
    d.sources.push_back(line("y","0","1","-1/2"));if(reverse)d.sources.push_back(line("minus_x","-1","0","1/2"));
    d.root={"rows"};d.partition={split("rows","y","lower","upper"),split("lower","x","a0","b0"),
        split("upper",reverse?"minus_x":"x",reverse?"b1":"a1",reverse?"a1":"b1"),
        leaf("a0","A0"),leaf("a1","A1"),leaf("b0","B0"),leaf("b1","B1")};
    d.surfaces.clear();if(!reverse)d.surfaces={{{"lower_wall"},{"lower"},{},{},{},{}},{{"upper_wall"},{"upper"},{},{},{},{}}};return d;
}
inline DefinitionInput point_contact() {
    auto d=cut();d.sources.push_back(line("y","0","1","-1/2"));d.root={"first"};
    d.partition={split("first","x","left","right"),split("left","y","a0","b0"),split("right","y","b1","a1"),leaf("a0","A"),leaf("a1","A"),leaf("b0","B"),leaf("b1","B")};d.surfaces.clear();return d;
}
inline DefinitionInput rz(DefinitionInput d,bool full=true) {
    d.coordinates.kind=Coordinates::CylindricalRZ;d.coordinates.angle_unit="rad";d.coordinates.theta_start="0";d.coordinates.full_circle=full;
    if(!full)d.coordinates.theta_width="1";
    return d;
}
inline BuildRequest grid(std::vector<std::string> x={"0","1"},std::vector<std::string> y={"0","1"}) {
    BuildRequest r;r.topology_version="topology-v1";r.grid.version="grid-v1";r.grid.x=std::move(x);r.grid.y=std::move(y);return r;
}
inline BuildRequest benchmark_grid(unsigned n,unsigned threads=1) {
    auto r=grid();r.grid.x.clear();r.grid.y.clear();
    for(unsigned i=0;i<=n;++i){r.grid.x.push_back(exact_string(Exact(2)*Exact(i)/Exact(n)));r.grid.y.push_back(exact_string(Exact(3)*Exact(i)/Exact(n)));}
    r.threads=threads;return r;
}
inline std::size_t roles(const TopologyView& g,FaceRole role) {
    return static_cast<std::size_t>(std::count_if(g.faces().begin(),g.faces().end(),[&](const auto& f){return f.role==role;}));
}
} // namespace topology_cases

// 2026-12-27 15:04 +0800 | Kunpeng Zhong | edit (Codex-assisted)
