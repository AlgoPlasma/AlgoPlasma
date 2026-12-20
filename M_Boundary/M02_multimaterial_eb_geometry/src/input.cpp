// SPDX-License-Identifier: GPL-3.0-only
#include "detail.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <fstream>
#include <functional>
#include <sstream>
#include <cmath>
#include <tuple>

namespace algoplasma::geometry {
namespace {
using Json=nlohmann::json;
void keys(const Json& j,std::initializer_list<const char*> allowed,const std::string& p) {
    if (!j.is_object()) fail("TYPE","expected object",p);
    std::set<std::string> names; for(auto k:allowed) names.insert(k);
    for(auto it=j.begin();it!=j.end();++it)
        if(!names.count(it.key())) fail("UNKNOWN_FIELD","unknown field: "+it.key(),p+"/"+it.key());
}
const Json* field(const Json& j,std::string k,std::string p) {
    if(!j.contains(k)) fail("MISSING_FIELD","required field: "+k,p+"/"+k);
    return &j.at(k);
}
std::string str(const Json& j,const std::string& p) {
    if(!j.is_string()) fail("TYPE","expected string (numeric data must be exact strings)",p);
    return j.get<std::string>();
}
const Json* array(const Json& j,std::string p) {
    if(!j.is_array()) fail("TYPE","expected array",p);
    return &j;
}
Exact number(const std::string& s,const std::string& p) {
    auto x=exact_number(s);if(!x) { auto d=x.diagnostics.front();fail(d.code,d.message,p); }return *x.value;
}
template<class IdT> void unique_ids(const std::vector<IdT>& ids,const std::string& p) {
    std::set<std::string> seen;
    for(const auto& id:ids) {
        if(id.value.empty()) fail("EMPTY_ID","declaration ID must not be empty",p);
        if(!seen.insert(id.value).second) fail("DUPLICATE_ID","duplicate ID: "+id.value,p+"/"+id.value);
    }
}
}
Result<DefinitionInput> parse_json(const std::string& text) {
    try {
        // The parser callback sees keys before a DOM can overwrite duplicates.
        std::vector<std::set<std::string>> objects;
        Json::parser_callback_t callback=[&](int depth,Json::parse_event_t event,Json& parsed) {
            if(depth>256) fail("INPUT_BUDGET","JSON nesting exceeds 256", "json/depth");
            if(event==Json::parse_event_t::object_start) objects.emplace_back();
            else if(event==Json::parse_event_t::key) {
                auto k=parsed.get<std::string>();
                if(!objects.back().insert(k).second)
                    fail("DUPLICATE_KEY","duplicate JSON object key: "+k,"json/depth="+std::to_string(depth)+"/"+k);
            } else if(event==Json::parse_event_t::object_end) objects.pop_back();
            return true;
        };
        auto j=Json::parse(text,callback);
        keys(j,{"schema_version","coordinates","materials","regions","sources","partition","surfaces"},"");
        DefinitionInput d;
        const auto& v=*field(j,"schema_version","");
        if(!v.is_number_integer() || v!=1) fail("SCHEMA_VERSION","only integer schema_version 1 is supported","/schema_version");
        const auto& q=*field(j,"coordinates","");
        keys(q,{"kind","length_unit","angle_unit","angular_domain"},"/coordinates");
        auto kind=str(*field(q,"kind","/coordinates"),"/coordinates/kind");
        if(kind=="Cartesian2")d.coordinates.kind=Coordinates::Cartesian2;
        else if(kind=="Cartesian3")d.coordinates.kind=Coordinates::Cartesian3;
        else if(kind=="CylindricalRZ")d.coordinates.kind=Coordinates::CylindricalRZ;
        else fail("COORDINATE_CAPABILITY","unsupported coordinate kind: "+kind,"/coordinates/kind");
        d.coordinates.length_unit=str(*field(q,"length_unit","/coordinates"),"/coordinates/length_unit");
        if(d.coordinates.kind==Coordinates::CylindricalRZ) {
            d.coordinates.angle_unit=str(*field(q,"angle_unit","/coordinates"),"/coordinates/angle_unit");
            const auto& a=*field(q,"angular_domain","/coordinates");
            keys(a,{"full_circle","theta_start","theta_width"},"/coordinates/angular_domain");
            const auto& f=*field(a,"full_circle","/coordinates/angular_domain");
            if(!f.is_boolean())fail("TYPE","full_circle must be boolean","/coordinates/angular_domain/full_circle");
            d.coordinates.full_circle=f.get<bool>();
            d.coordinates.theta_start=str(*field(a,"theta_start","/coordinates/angular_domain"),"/coordinates/angular_domain/theta_start");
            if(*d.coordinates.full_circle) {
                if(a.contains("theta_width"))fail("ANGULAR_DOMAIN","full_circle has the fixed width 2*pi; omit theta_width","/coordinates/angular_domain/theta_width");
            } else d.coordinates.theta_width=str(*field(a,"theta_width","/coordinates/angular_domain"),"/coordinates/angular_domain/theta_width");
        } else if(q.contains("angle_unit")||q.contains("angular_domain"))
            fail("COORDINATE_FIELDS","angular declarations are only valid for CylindricalRZ","/coordinates");
        for(const auto& x:*array(*field(j,"materials",""),"/materials"))d.materials.push_back({str(x,"/materials")});
        std::size_t i=0;
        for(const auto& x:*array(*field(j,"regions",""),"/regions")) {
            auto p="/regions/"+std::to_string(i++);keys(x,{"id","material"},p);
            d.regions.push_back({{str(*field(x,"id",p),p+"/id")},{str(*field(x,"material",p),p+"/material")}});
        }
        i=0;
        for(const auto& x:*array(*field(j,"sources",""),"/sources")) {
            auto p="/sources/"+std::to_string(i++);keys(x,{"id","op","a","b","operands"},p);
            SourceInput s;s.id={str(*field(x,"id",p),p+"/id")};
            auto op=str(*field(x,"op",p),p+"/op");
            if(op=="affine") {
                s.operation=Operation::Affine;
                if(x.contains("operands"))fail("OPERATION_FIELDS","affine does not accept operands",p+"/operands");
                for(const auto& a:*array(*field(x,"a",p),p+"/a"))s.coefficients.push_back(str(a,p+"/a"));
                s.offset=str(*field(x,"b",p),p+"/b");
            } else {
                if(op=="min")s.operation=Operation::Minimum;
                else if(op=="max")s.operation=Operation::Maximum;
                else if(op=="neg")s.operation=Operation::Negate;
                else fail("SOURCE_CAPABILITY","unsupported source operation: "+op,p+"/op");
                if(x.contains("a")||x.contains("b"))fail("OPERATION_FIELDS","composite sources do not accept affine fields",p);
                for(const auto& y:*array(*field(x,"operands",p),p+"/operands"))s.operands.push_back({str(y,p+"/operands")});
            }
            d.sources.push_back(std::move(s));
        }
        const auto& tree=*field(j,"partition","");keys(tree,{"root","nodes"},"/partition");
        d.root={str(*field(tree,"root","/partition"),"/partition/root")};i=0;
        for(const auto& x:*array(*field(tree,"nodes","/partition"),"/partition/nodes")) {
            auto p="/partition/nodes/"+std::to_string(i++);keys(x,{"id","region","source","negative","positive"},p);
            PartitionInput n;n.id={str(*field(x,"id",p),p+"/id")};
            if(x.contains("region"))n.region=RegionTag{str(x.at("region"),p+"/region")};
            if(x.contains("source"))n.source=SourceId{str(x.at("source"),p+"/source")};
            if(x.contains("negative"))n.negative=SplitUseId{str(x.at("negative"),p+"/negative")};
            if(x.contains("positive"))n.positive=SplitUseId{str(x.at("positive"),p+"/positive")};
            d.partition.push_back(std::move(n));
        }
        if(j.contains("surfaces"))for(const auto& x:*array(j.at("surfaces"),"/surfaces")) {
            auto p=std::string("/surfaces");keys(x,{"id","use","negative_region","positive_region","negative_material","positive_material"},p);
            SurfaceInput s;s.id={str(*field(x,"id",p),p+"/id")};s.use={str(*field(x,"use",p),p+"/use")};
            if(x.contains("negative_region"))s.negative_region=RegionTag{str(x.at("negative_region"),p+"/negative_region")};
            if(x.contains("positive_region"))s.positive_region=RegionTag{str(x.at("positive_region"),p+"/positive_region")};
            if(x.contains("negative_material"))s.negative_material=MaterialId{str(x.at("negative_material"),p+"/negative_material")};
            if(x.contains("positive_material"))s.positive_material=MaterialId{str(x.at("positive_material"),p+"/positive_material")};
            d.surfaces.push_back(std::move(s));
        }
        return good(std::move(d));
    } catch(const Failure& e) { return bad<DefinitionInput>(e); }
      catch(const Json::exception& e) { return {std::nullopt,{{"JSON_SYNTAX",e.what(),"json"}}}; }
}
Result<DefinitionInput> read_json_file(const std::string& path) {
    std::ifstream in(path);if(!in)return {std::nullopt,{{"FILE_IO","cannot open input",path}}};
    std::ostringstream text;text<<in.rdbuf();
    if(in.bad())return {std::nullopt,{{"FILE_IO","cannot read input",path}}};
    auto result=parse_json(text.str());for(auto& e:result.diagnostics)e.location=path+":"+e.location;return result;
}
Result<CheckedDefinition> normalize_validate(DefinitionInput d) {
    try {
        DefinitionInput declared=d;
        if(d.schema_version!=1)fail("SCHEMA_VERSION","only schema version 1 is supported","schema_version");
        int dim=0;
        switch(d.coordinates.kind) {
        case Coordinates::Cartesian2:case Coordinates::CylindricalRZ:dim=2;break;
        case Coordinates::Cartesian3:dim=3;break;
        default:fail("COORDINATE_CAPABILITY","coordinate kind must be explicit","coordinates/kind");
        }
        Exact scale;
        if(d.coordinates.length_unit=="m")scale=1;
        else if(d.coordinates.length_unit=="cm")scale=Exact(1)/100;
        else if(d.coordinates.length_unit=="mm")scale=Exact(1)/1000;
        else fail("LENGTH_UNIT","supported length units are m, cm and mm","coordinates/length_unit");
        if(d.coordinates.kind==Coordinates::CylindricalRZ) {
            if(!d.coordinates.full_circle)fail("MISSING_ANGULAR_DOMAIN","RZ requires an explicit full_circle declaration","coordinates/full_circle");
            if(d.coordinates.angle_unit!="rad"&&d.coordinates.angle_unit!="deg")
                fail("ANGLE_UNIT","supported angle units are rad and deg","coordinates/angle_unit");
            double factor=d.coordinates.angle_unit=="deg"?std::acos(-1.)/180.:1.;
            auto start=number(d.coordinates.theta_start,"coordinates/theta_start");
            if(!std::isfinite(CGAL::to_double(start)*factor))fail("ANGULAR_DOMAIN","non-finite start","coordinates/theta_start");
            d.coordinates.theta_start=exact_string(start);
            if(*d.coordinates.full_circle) {
                if(!d.coordinates.theta_width.empty())fail("ANGULAR_DOMAIN","full circle width is fixed; omit theta_width","coordinates/theta_width");
            } else {
                auto width=number(d.coordinates.theta_width,"coordinates/theta_width");
                double w=CGAL::to_double(width)*factor;
                if(width<=0||w<=0||!std::isfinite(w)||w>2*std::acos(-1.))fail("ANGULAR_DOMAIN","width must be positive and at most a full revolution","coordinates/theta_width");
                d.coordinates.theta_width=exact_string(width);
            }
        } else if(d.coordinates.full_circle||!d.coordinates.angle_unit.empty()||!d.coordinates.theta_start.empty()||!d.coordinates.theta_width.empty())
            fail("COORDINATE_FIELDS","Cartesian coordinates cannot carry angular declarations","coordinates");
        d.coordinates.length_unit="m";
        if(d.sources.size()>1024||d.partition.empty()||d.partition.size()>4096)
            fail("INPUT_BUDGET","allow 0..1024 sources and require 1..4096 partition nodes","definition");
        unique_ids(d.materials,"materials");
        std::vector<RegionTag> regions;for(auto& x:d.regions)regions.push_back(x.id);unique_ids(regions,"regions");
        std::vector<SourceId> sources;for(auto& x:d.sources)sources.push_back(x.id);unique_ids(sources,"sources");
        std::vector<SplitUseId> uses;for(auto& x:d.partition)uses.push_back(x.id);unique_ids(uses,"partition");
        std::vector<SurfaceTag> surfaces;for(auto& x:d.surfaces)surfaces.push_back(x.id);unique_ids(surfaces,"surfaces");
        std::set<std::string> mats;for(auto& m:d.materials)mats.insert(m.value);
        std::map<std::string,MaterialId> material;
        for(auto& q:d.regions) { if(!mats.count(q.material.value))fail("UNKNOWN_MATERIAL","undeclared material",q.id.value); material[q.id.value]=q.material; }
        std::map<std::string,std::size_t> si,pi;
        for(std::size_t i=0;i<d.sources.size();++i)si[d.sources[i].id.value]=i;
        for(std::size_t i=0;i<d.partition.size();++i)pi[d.partition[i].id.value]=i;
        for(auto& s:d.sources) {
            if(s.operation==Operation::Affine) {
                if(int(s.coefficients.size())!=dim)fail("DIMENSION","affine coefficient count does not match coordinates",s.id.value);
                if(!s.operands.empty())fail("OPERATION_FIELDS","affine source cannot have operands",s.id.value);
                bool zero=true;
                for(auto& a:s.coefficients) { auto x=number(a,s.id.value+"/a");zero&=x==0;a=exact_string(x); }
                auto b=number(s.offset,s.id.value+"/b")*scale;s.offset=exact_string(b);
                (void)number(s.offset,s.id.value+"/b (normalized SI)");
                if(zero&&b==0)fail("ZERO_SOURCE","an identically zero affine source is not a signed partition or regular surface",s.id.value);
            } else {
                if(s.operation!=Operation::Minimum&&s.operation!=Operation::Maximum&&s.operation!=Operation::Negate)
                    fail("SOURCE_CAPABILITY","unsupported source operation",s.id.value);
                if(!s.coefficients.empty()||!s.offset.empty())fail("OPERATION_FIELDS","composite source has affine fields",s.id.value);
                if((s.operation==Operation::Negate&&s.operands.size()!=1)||(s.operation!=Operation::Negate&&s.operands.size()<2))
                    fail("ARITY","neg requires 1 operand; min/max require at least 2",s.id.value);
                for(auto& q:s.operands)if(!si.count(q.value))fail("UNKNOWN_SOURCE","undeclared source operand",s.id.value+"/"+q.value);
            }
        }
        std::vector<int> state(d.sources.size()),height(d.sources.size());
        std::function<int(std::size_t)> visit=[&](std::size_t i) {
            if(state[i]==1)fail("SOURCE_CYCLE","source DAG cycle",d.sources[i].id.value);
            if(state[i]==2)return height[i];
            state[i]=1;
            for(auto& x:d.sources[i].operands)height[i]=std::max(height[i],1+visit(si.at(x.value)));
            if(height[i]>256)fail("INPUT_BUDGET","source DAG depth exceeds 256",d.sources[i].id.value);
            state[i]=2;
            return height[i];
        };
        for(std::size_t i=0;i<d.sources.size();++i)visit(i);
        if(!pi.count(d.root.value))fail("UNKNOWN_ROOT","partition root is not declared",d.root.value);
        std::map<std::string,int> parents;
        for(auto& n:d.partition) {
            if(n.region) {
                if(n.source||n.negative||n.positive)fail("PARTITION_SHAPE","leaf cannot also split",n.id.value);
                if(!material.count(n.region->value))fail("UNKNOWN_REGION","undeclared leaf region",n.id.value);
            } else {
                if(!n.source||!n.negative||!n.positive)fail("MISSING_BRANCH","split requires source, negative and positive branches",n.id.value);
                if(!si.count(n.source->value))fail("UNKNOWN_SOURCE","undeclared split source",n.id.value);
                for(auto child:{*n.negative,*n.positive}) {
                    if(!pi.count(child.value))fail("UNKNOWN_USE","undeclared partition child",n.id.value+"/"+child.value);
                    ++parents[child.value];
                }
            }
        }
        std::vector<int> pst(d.partition.size());std::map<std::string,std::set<std::string>> descendants;
        std::function<std::set<std::string>(std::size_t,int)> tree=[&](std::size_t i,int depth) {
            const auto& n=d.partition[i];
            if(depth>256)fail("INPUT_BUDGET","partition depth exceeds 256",n.id.value);
            if(pst[i]==1)fail("PARTITION_CYCLE","partition cycle",n.id.value);
            if(pst[i]==2)return descendants.at(n.id.value);
            pst[i]=1;std::set<std::string> set;
            if(n.region)set.insert(n.region->value);
            else for(auto child:{*n.negative,*n.positive}) {auto v=tree(pi.at(child.value),depth+1);set.insert(v.begin(),v.end());}
            pst[i]=2;descendants[n.id.value]=set;return set;
        };
        tree(pi.at(d.root.value),0);
        for(std::size_t i=0;i<pst.size();++i)if(!pst[i])fail("UNREACHABLE_USE","partition node is not reachable from root",d.partition[i].id.value);
        for(const auto& n:d.partition)
            if(parents[n.id.value]!=(n.id==d.root?0:1))fail("PARTITION_NOT_TREE","each non-root use must have exactly one parent",n.id.value);
        std::set<std::tuple<SplitUseId,std::optional<RegionTag>,std::optional<RegionTag>,std::optional<MaterialId>,std::optional<MaterialId>>> selectors;
        for(auto& s:d.surfaces) {
            if(!pi.count(s.use.value)||d.partition[pi.at(s.use.value)].region)fail("SURFACE_USE","surface must select a split use",s.id.value);
            const auto& n=d.partition[pi.at(s.use.value)];
            for(auto pair:{std::make_pair(s.negative_region,n.negative),std::make_pair(s.positive_region,n.positive)})
                if(pair.first&&(!material.count(pair.first->value)||!descendants[pair.second->value].count(pair.first->value)))
                    fail("SELECTOR_SCOPE","selected region is outside the declared split side",s.id.value);
            for(auto m:{s.negative_material,s.positive_material})if(m&&!mats.count(m->value))fail("UNKNOWN_MATERIAL","undeclared selector material",s.id.value);
            if(s.negative_region&&s.negative_material&&material.at(s.negative_region->value)!=*s.negative_material)fail("SELECTOR_CONFLICT","negative region/material mismatch",s.id.value);
            if(s.positive_region&&s.positive_material&&material.at(s.positive_region->value)!=*s.positive_material)fail("SELECTOR_CONFLICT","positive region/material mismatch",s.id.value);
            for(auto pair:{std::make_pair(s.negative_material,n.negative),std::make_pair(s.positive_material,n.positive)}) {
                if(!pair.first)continue;
                const auto& side=descendants.at(pair.second->value);
                if(std::none_of(side.begin(),side.end(),[&](const auto& region){return material.at(region)==*pair.first;}))
                    fail("SELECTOR_SCOPE","selected material is outside the declared split side",s.id.value);
            }
            auto key=std::make_tuple(s.use,s.negative_region,s.positive_region,s.negative_material,s.positive_material);
            if(!selectors.insert(key).second)fail("SELECTOR_CONFLICT","duplicate surface selector",s.id.value);
        }
        return good(CheckedDefinition(std::move(d),std::move(declared)));
    } catch(const Failure& e) { return bad<CheckedDefinition>(e); }
}
} // namespace algoplasma::geometry

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
