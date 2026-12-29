// SPDX-License-Identifier: GPL-3.0-only
#include "transverse_union_detail.hpp"
#include <numeric>
#include <tuple>
namespace algoplasma::geometry::implicit::detail {
namespace {
struct Line {std::string key;int axis=-1,direction=1;std::array<std::size_t,2> ends{};};
TransverseCarrier original_carrier(const TransverseContext& c,const TransverseFeature& f,geometry_internal::Work& w){
    const auto& native=f.arcs.front().native;
    for(auto face:f.faces){w.node();if(c.faces[face].chart==native.chart)return transverse_carrier(c,face,native.stratum,w);}
    fail("TRANSVERSE_UNION_CARRIER_OWNER","carrier needs the actual owning chart and face","transverse union");
}
std::optional<std::pair<std::string,int>> child_line(const TransverseContext& c,const TransverseArcOrigin& child,geometry_internal::Work& w){
    const auto& chart=c.charts.at(child.native.chart);
    const auto* physical=std::get_if<TransversePhysicalEmbedding>(&chart.embedding);
    if(!physical)return {}; // A straight projection is not a physical line.
    const auto& stratum=chart.partition.strata().at(child.native.stratum);
    const auto& support=chart.partition.supports().at(child.native.stratum);
    if(stratum.dimension!=1||!support.arc||support.request_edges.empty())return {};
    std::array<bool,2> zero{};
    for(unsigned source=0;source<2;++source)for(const auto& plane:chart.partition.planes())if(plane.spec.source==c.proof->sources[source].id)
        for(const auto& fact:stratum.signs)if(fact.trace==plane.spec.key)zero[source]=fact.sign==Sign::Zero;
    if(zero[0]&&zero[1])return {}; // Genuine source intersection retains its class.
    const auto edge=static_cast<std::size_t>(support.request_edges.front());
    support_internal::require(edge<4,"TRANSVERSE_UNION_EDGE_CERTIFICATE","actual rectangle edge ordinal required");
    const int first=physical->chart.normal_axis,second=physical->chart.axes[edge/2];
    support_internal::require(first!=second,"TRANSVERSE_UNION_EDGE_CERTIFICATE","two distinct physical fixed axes are required");
    const int free=3-first-second;
    if(chart.partition.request().axes[child.trim.vertical?1:0]!=free)return {};
    // request_edges belongs to this same owning dimension-one native arc. It
    // certifies the entire parent arc, hence its actual finite child trim.
    auto a=w.text(geometry_internal::decimal_number(physical->chart.fixed,w));
    auto b=w.text(geometry_internal::decimal_number(edge%2?physical->chart.upper[edge/2]:physical->chart.lower[edge/2],w));
    w.record(w.sum(32,w.sum(a.size(),b.size())));
    std::array<std::string,3> values;values[first]=std::move(a);values[second]=std::move(b);
    std::vector<std::string> parts{"physical-grid-line",std::to_string(free)};
    for(unsigned axis=0;axis<3;++axis)if(!values[axis].empty()){w.record(w.sum(16,values[axis].size()));parts.push_back(std::to_string(axis)+"="+values[axis]);}
    std::size_t cost=32;for(const auto& part:parts)cost=w.sum(cost,w.sum(part.size(),8));w.record(w.product(2,cost));
    return std::make_pair(checked_key(parts,65536),free);
}
std::optional<Line> complete_line(const TransverseContext& c,const TransverseFeature& f,geometry_internal::Work& w){
    if(f.closed||f.finite.endpoints.size()!=2||f.finite.endpoints[0]==f.finite.endpoints[1]||f.arcs.empty()||f.backings.size()!=f.arcs.size())return {};
    Line line;line.ends={f.finite.endpoints[0],f.finite.endpoints[1]};std::size_t current=line.ends[0];bool first=true;
    for(std::size_t i=0;i<f.arcs.size();++i){
        const auto& child=f.arcs[i];std::optional<std::pair<std::string,int>> actual;
        for(const auto& backing:f.backings[i]){
            if(!((backing.endpoints==child.endpoints)||(backing.endpoints[0]==child.endpoints[1]&&backing.endpoints[1]==child.endpoints[0])))continue;
            auto candidate=child_line(c,backing,w);if(candidate){actual=std::move(candidate);break;}
        }
        if(!actual)return {};
        if(first){line.key=std::move(actual->first);line.axis=actual->second;line.direction=child.parameter_direction;first=false;}
        else if(line.key!=actual->first||line.axis!=actual->second||line.direction!=child.parameter_direction)return {};
        const auto& chart=c.charts[child.native.chart];
        if(chart.partition.request().axes[child.trim.vertical?1:0]!=line.axis)return {};
        if(child.parameter_direction!=1&&child.parameter_direction!=-1)return {};
        if(child.endpoints[0]==child.endpoints[1]||child.endpoints[child.parameter_direction>0?0:1]!=current)return {};
        current=child.endpoints[child.parameter_direction>0?1:0];
    }
    if(current!=line.ends[1])return {};
    // Each child is positive-width in the same actual free physical parameter;
    // consistent strict direction and real end-to-start identities prove a
    // once-only full finite interval, not equality inferred from two endpoints.
    return line;
}
}
void transverse_union_aliases(TransverseUnionBuilder& b){
    if(geometry_internal::stopped(b.parent.work))fail(b.parent.work.failure->code,b.parent.work.failure->message,b.parent.work.failure->location);
    auto& c=*b.context;const auto& a=*c.atomic;auto& w=b.w();const auto n=a.features.size();
    w.record(w.product(n,24));c.curve_alias_map.resize(n);std::iota(c.curve_alias_map.begin(),c.curve_alias_map.end(),0);
    c.curve_alias_direction.assign(n,1);c.curve_aliases.resize(n);c.curve_carriers.resize(n);
    std::map<std::tuple<std::string,std::size_t,std::size_t>,std::pair<std::size_t,int>> groups;
    for(std::size_t i=0;i<n;++i){
        const auto& feature=a.features[i];if(feature.finite.dimension!=1)continue;
        auto carrier=original_carrier(a,feature,w);std::optional<Line> line;
        if(carrier.kind!=TransverseCarrierKind::SourceIntersection)line=complete_line(a,feature,w);
        if(line){
            const auto lo=std::min(line->ends[0],line->ends[1]),hi=std::max(line->ends[0],line->ends[1]);
            w.record(w.sum(32,w.product(2,line->key.size())));auto key=std::make_tuple(line->key,lo,hi);auto found=groups.find(key);
            if(found==groups.end()){groups.emplace(std::move(key),std::make_pair(i,line->direction));c.curve_carriers[i]=std::move(line->key);}
            else{
                auto representative=found->second.first;const auto& ends=a.features[representative].finite.endpoints;
                const int direction=line->ends[0]==ends[0]?1:-1;
                support_internal::require(line->direction==found->second.second*direction,"TRANSVERSE_UNION_ALIAS_DIRECTION","equal full physical intervals retain their actual strict direction");
                c.curve_alias_map[i]=representative;c.curve_alias_direction[i]=direction;
                w.record(c.curve_carriers[representative].size()+1);c.curve_carriers[i]=c.curve_carriers[representative];
            }
        }else c.curve_carriers[i]=std::move(carrier.key);
        w.record();c.curve_aliases[c.curve_alias_map[i]].push_back(i);
    }
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
