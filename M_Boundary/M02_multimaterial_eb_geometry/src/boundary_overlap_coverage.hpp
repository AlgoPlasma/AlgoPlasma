// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "boundary_common_detail.hpp"
#include <algorithm>
#include <numeric>
namespace algoplasma::geometry::implicit::detail {
/// Actual native intersections are a precondition. This is UNION coverage;
/// callers must separately certify strict nonoverlapping source partitions.
/// The getter borrows supports without allocating another reference array.
template<class Originals,class Get,class Compare,class Room>
WholeArcCoverageProof native_overlap_union_coverage(
    const Originals& originals,
    std::size_t count,Get get,Compare compare,Room room){
    room(count);std::vector<std::size_t> order(count);std::iota(order.begin(),order.end(),0);
    WholeArcCoverageProof coverage;
    std::sort(order.begin(),order.end(),[&](auto a,auto b){return compare(get(a).endpoints[0],get(b).endpoints[0])<0;});
    for(int i=0;i<2;++i){const auto& original=*originals[i];const AlgebraicPointSupport* cursor=&original.endpoints[0];bool gap=false;
        for(auto id:order){const auto& overlap=get(id);if(compare(overlap.endpoints[0],*cursor)>0){gap=true;break;}if(compare(overlap.endpoints[1],*cursor)>0)cursor=&overlap.endpoints[1];}
        coverage.whole[i]=!gap&&compare(*cursor,original.endpoints[1])==0;
    }
    room(1);coverage.overlaps=std::move(order);return coverage;
}
} // namespace algoplasma::geometry::implicit::detail

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
