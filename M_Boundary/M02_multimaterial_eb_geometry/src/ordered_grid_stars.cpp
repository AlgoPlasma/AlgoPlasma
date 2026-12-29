// SPDX-License-Identifier: GPL-3.0-only
#include "ordered_grid_detail.hpp"
#include <algorithm>
namespace algoplasma::geometry::implicit::detail {
void ordered_grid_stars(OrderedGridBuilder& b){
    auto& c=*b.context;auto& data=*b.data;auto& w=b.w();w.record(c.features.size()*3);data.feature_faces.resize(c.features.size());data.feature_fragments.resize(c.features.size());data.contacts.resize(c.features.size());
    auto add=[&](auto& values,std::size_t value){for(auto old:values){w.comparison();if(old==value)return;}b.relation();values.push_back(value);};
    for(std::size_t fi=0;fi<data.published.size();++fi){const auto& face=c.faces[data.published[fi].geometry];auto relate=[&](std::size_t feature){add(data.feature_faces[feature],fi);for(auto fragment:face.layers)if(fragment)add(data.feature_fragments[feature],*fragment);};for(const auto& cycle:face.cycles)for(auto occurrence:cycle)relate(c.occurrences[occurrence].feature);for(auto point:face.point_uses)relate(c.occurrences[point.occurrence].feature);for(auto occurrence:face.isolated)relate(c.occurrences[occurrence].feature);}
    for(std::size_t fi=0;fi<c.features.size();++fi)if(c.features[fi].dimension==1)for(auto endpoint:c.features[fi].endpoints){for(auto face:data.feature_faces[fi])add(data.feature_faces[endpoint],face);for(auto fragment:data.feature_fragments[fi])add(data.feature_fragments[endpoint],fragment);}
    for(std::size_t fi=0;fi<c.features.size();++fi){auto& faces=data.feature_faces[fi];auto& fragments=data.feature_fragments[fi];std::sort(faces.begin(),faces.end());std::sort(fragments.begin(),fragments.end());
        // Include every donor in the entire aligned grid, including diagonal
        // cells. Its true finite-face closure supplies this component evidence.
        for(auto donor:data.feature_donors[fi]){const auto& local=*data.cells[donor.first].geometry;const auto& actual=local.features[donor.second];if(!actual.physical)continue;for(const auto& face:local.faces){bool incident=false;for(const auto& cycle:face.cycles)for(auto use:cycle)incident|=local.occurrences[use].feature==donor.second;for(auto point:face.point_uses)incident|=local.occurrences[point.occurrence].feature==donor.second;if(incident)for(auto layer:face.layers)if(layer)support_internal::require(std::find(fragments.begin(),fragments.end(),3*donor.first+*layer)!=fragments.end(),"ORDERED_STAR_COVERAGE","complete published closure must retain every actual donor component");}}
        for(std::size_t a=0;a<fragments.size();++a)for(std::size_t z=a+1;z<fragments.size();++z){bool represented=false;for(auto index:faces){w.comparison();const auto& sides=c.faces[data.published[index].geometry].layers;if(sides[0]&&sides[1])represented|=(*sides[0]==fragments[a]&&*sides[1]==fragments[z])||(*sides[1]==fragments[a]&&*sides[0]==fragments[z]);}if(!represented){b.relation();data.contacts[fi].emplace_back(fragments[a],fragments[z]);}}
    }
}
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
