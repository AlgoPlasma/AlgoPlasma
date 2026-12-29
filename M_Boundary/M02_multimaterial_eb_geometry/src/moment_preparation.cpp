// SPDX-License-Identifier: GPL-3.0-only
#include "moments_detail.hpp"

namespace algoplasma::geometry::implicit {
namespace detail {
namespace {
using Shell=std::vector<Contribution>;

std::shared_ptr<MomentTable> start(MomentWork& w,std::size_t bodies,std::size_t faces){
    const auto row=sizeof(MomentPair);
    w.charge(bodies*(row+sizeof(Shell)));
    w.charge(faces*(row+2*sizeof(Contribution)));
    auto table=std::make_shared<MomentTable>();
    table->request=w.request;
    table->faces.reserve(faces);
    table->volumes.reserve(bodies);
    return table;
}
void finish(MomentWork& w,MomentTable& t,const std::vector<Shell>& shells){
    for(const auto& shell:shells){
        w.location="fragment/"+std::to_string(t.volumes.size());
        t.volumes.push_back(recover(w,shell));
    }
    t.report=w.report;
}
auto prepare(MomentWork& w,const ImplicitTopologySnapshot& graph){
    auto table=start(w,graph.fragments().size(),graph.faces().size());
    table->identity=&graph.identity_key();
    std::vector<Shell> shells(graph.fragments().size());
    for(const auto& f:graph.faces()){
        w.location="face/"+std::to_string(f.id.ordinal());
        table->faces.push_back(native(w,f.geometry,f.direction));
    }
    for(const auto& use:graph.incidences())
        shells[use.fragment.ordinal()].push_back({&table->faces[use.face.ordinal()],use.sigma});
    finish(w,*table,shells);
    return MomentAccess::graph(graph,table);
}
}
}

Result<PreparedMoments<MaterialConnectivity>> prepare_moments(const MaterialConnectivity& graph,const MomentRequest& req){
    return detail::publish<PreparedMoments<MaterialConnectivity>>(req,[&](auto& w){return detail::prepare_cartesian(w,graph);});
}
Result<PreparedMoments<ImplicitTopologySnapshot>> prepare_moments(const ImplicitTopologySnapshot& graph,const MomentRequest& req){
    return detail::publish<PreparedMoments<ImplicitTopologySnapshot>>(req,[&](auto& w){return detail::prepare(w,graph);});
}
} // namespace algoplasma::geometry::implicit

// 2026-12-25 17:50 +0800 | Kunpeng Zhong | create (Codex-assisted)
