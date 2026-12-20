// SPDX-License-Identifier: GPL-3.0-only
#include "implicit_detail.hpp"
#include <nlohmann/json.hpp>
#include <fstream>
#include <algorithm>

namespace algoplasma::geometry::implicit {
namespace {
using Json=nlohmann::json;
using namespace detail;
void keys(const Json& object,std::initializer_list<const char*> allowed,const std::string& path) {
    if(!object.is_object()) fail("TYPE","expected object",path);
    std::set<std::string> names;for(auto name:allowed)names.insert(name);
    for(auto it=object.begin();it!=object.end();++it)
        if(!names.count(it.key())) fail("UNKNOWN_FIELD","unknown field: "+it.key(),path+"/"+it.key());
}
const Json* field(const Json& object,const std::string& name,const std::string& path) {
    if(!object.contains(name))fail("MISSING_FIELD","required field: "+name,path+"/"+name);
    return &object.at(name);
}
std::string string(const Json& value,const std::string& path) {
    if(!value.is_string())fail("TYPE","expected string; numeric sources must remain strings",path);
    return value.get<std::string>();
}
const Json* array(const Json& value,const std::string& path) {
    if(!value.is_array())fail("TYPE","expected array",path);
    if(value.size()>Limits::declarations)fail("INPUT_BUDGET","too many declarations",path);
    return &value;
}
template<class Values,class Key> std::set<std::string> ids(const Values& values,Key key,const std::string& path) {
    if(values.size()>Limits::declarations)fail("INPUT_BUDGET","too many declarations",path);
    std::set<std::string> result;
    for(const auto& value:values) {
        auto name=key(value);
        if(name.empty())fail("EMPTY_ID","declaration identity must not be empty",path);
        if(!result.insert(name).second)fail("DUPLICATE_ID","duplicate declaration: "+name,path+"/"+name);
    }
    return result;
}
}
Result<Input> parse_json(const std::string& text) {
    try {
        if(text.size()>Limits::document_bytes)fail("INPUT_BUDGET","JSON exceeds 1048576 bytes","json");
        std::vector<std::set<std::string>> objects;
        Json::parser_callback_t callback=[&](int depth,Json::parse_event_t event,Json& value) {
            if(depth>32)fail("INPUT_BUDGET","JSON nesting exceeds 32","json");
            if(event==Json::parse_event_t::object_start)objects.emplace_back();
            else if(event==Json::parse_event_t::key) {
                auto name=value.get<std::string>();
                if(!objects.back().insert(name).second)fail("DUPLICATE_KEY","duplicate JSON key: "+name,"json/"+name);
            } else if(event==Json::parse_event_t::object_end)objects.pop_back();
            return true;
        };
        auto json=Json::parse(text,callback);
        keys(json,{"schema_version","coordinates","parameters","functions","materials","rules","surfaces"},"");
        const auto& version=*field(json,"schema_version","");
        if(!version.is_number_integer()||version!=2)fail("SCHEMA_VERSION","requires integer schema_version 2","/schema_version");
        Input input;
        const auto& coordinates=*field(json,"coordinates","");
        keys(coordinates,{"kind","length_unit","angle_unit"},"/coordinates");
        auto kind=string(*field(coordinates,"kind","/coordinates"),"/coordinates/kind");
        if(kind=="xyz")input.coordinates=Coordinates::XYZ;
        else if(kind=="r_phi_z")input.coordinates=Coordinates::RPhiZ;
        else if(kind=="r_theta_z")input.coordinates=Coordinates::RThetaZ;
        else fail("COORDINATES","supported source coordinates: xyz, r_phi_z, r_theta_z","/coordinates/kind");
        input.length_unit=string(*field(coordinates,"length_unit","/coordinates"),"/coordinates/length_unit");
        input.angle_unit=string(*field(coordinates,"angle_unit","/coordinates"),"/coordinates/angle_unit");
        if(json.contains("parameters"))for(const auto& value:*array(json.at("parameters"),"/parameters")) {
            keys(value,{"name","value"},"/parameters");
            input.parameters.push_back({string(*field(value,"name","/parameters"),"/parameters/name"),
                                        string(*field(value,"value","/parameters"),"/parameters/value")});
        }
        for(const auto& value:*array(*field(json,"functions",""),"/functions")) {
            keys(value,{"id","expression"},"/functions");
            input.functions.push_back({{string(*field(value,"id","/functions"),"/functions/id")},
                                       string(*field(value,"expression","/functions"),"/functions/expression")});
        }
        for(const auto& value:*array(*field(json,"materials",""),"/materials"))
            input.materials.push_back({string(value,"/materials")});
        for(const auto& value:*array(*field(json,"rules",""),"/rules")) {
            keys(value,{"region","material","expression"},"/rules");
            input.rules.push_back({{string(*field(value,"region","/rules"),"/rules/region")},
                                   {string(*field(value,"material","/rules"),"/rules/material")},
                                   string(*field(value,"expression","/rules"),"/rules/expression")});
        }
        if(json.contains("surfaces"))for(const auto& value:*array(json.at("surfaces"),"/surfaces")) {
            keys(value,{"tag","source","negative_material","positive_material"},"/surfaces");
            Surface surface;surface.tag={string(*field(value,"tag","/surfaces"),"/surfaces/tag")};
            surface.source={string(*field(value,"source","/surfaces"),"/surfaces/source")};
            if(value.contains("negative_material"))surface.negative_material=MaterialId{string(value.at("negative_material"),"/surfaces/negative_material")};
            if(value.contains("positive_material"))surface.positive_material=MaterialId{string(value.at("positive_material"),"/surfaces/positive_material")};
            input.surfaces.push_back(std::move(surface));
        }
        return success(std::move(input));
    } catch(const Failure& e) {return failure<Input>(e);}
      catch(const Json::exception& e) {return {std::nullopt,{{"JSON_SYNTAX",e.what(),"json"}}};}
}
Result<Input> read_json_file(const std::string& path) {
    std::ifstream input(path,std::ios::binary);
    if(!input)return {std::nullopt,{{"FILE_IO","cannot open input",path}}};
    std::string text(Limits::document_bytes+1,'\0');
    input.read(text.data(),static_cast<std::streamsize>(text.size()));
    text.resize(static_cast<std::size_t>(input.gcount()));
    if(input.bad())return {std::nullopt,{{"FILE_IO","cannot read input",path}}};
    auto result=parse_json(text);for(auto& diagnostic:result.diagnostics)diagnostic.location=path+":"+diagnostic.location;
    return result;
}
Result<CheckedDefinition> check(Input input) {
    try {
        NumericExecutionScope numeric_execution;
        if(input.schema_version!=2)fail("SCHEMA_VERSION","requires schema_version 2","schema_version");
        if(input.coordinates!=Coordinates::XYZ&&!cylindrical_coordinates(input.coordinates))
            fail("COORDINATES","unsupported source coordinates","coordinates");
        if(input.length_unit!="m"||input.angle_unit!="rad")fail("SI_UNITS","requires length_unit=m and angle_unit=rad","coordinates");
        auto materials=ids(input.materials,[](const auto& x){return x.value;},"materials");
        if(materials.empty()||input.rules.empty()||input.functions.empty())
            fail("EMPTY_DEFINITION","requires functions, materials and material rules","definition");
        ids(input.rules,[](const auto& x){return x.region.value;},"rules");
        ids(input.surfaces,[](const auto& x){return x.tag.value;},"surfaces");
        ids(input.parameters,[](const auto& x){return x.name;},"parameters");
        auto functions=ids(input.functions,[](const auto& x){return x.id.value;},"functions");
        for(const auto& rule:input.rules)if(!materials.count(rule.material.value))
            fail("UNDEFINED_MATERIAL","unknown material: "+rule.material.value,"rules/"+rule.region.value);
        for(const auto& surface:input.surfaces) {
            auto location="surfaces/"+surface.tag.value;
            if(!functions.count(surface.source.value))fail("UNDEFINED_SOURCE","unknown surface source",location);
            if(bool(surface.negative_material)!=bool(surface.positive_material))
                fail("MATERIAL_PAIR","supply both material sides or neither",location);
            for(const auto* material:{&surface.negative_material,&surface.positive_material})
                if(*material&&!materials.count((*material)->value))fail("UNDEFINED_MATERIAL","unknown surface material",location);
            if(surface.negative_material&&surface.negative_material==surface.positive_material)
                fail("MATERIAL_PAIR","an interface declaration requires distinct materials",location);
        }
        auto data=std::make_shared<detail::Definition>();data->input=std::move(input);
        detail::compile(*data);
        detail::validate_static(*data);
        return success(CheckedDefinition(std::move(data)));
    } catch(const Failure& e) {return failure<CheckedDefinition>(e);}
}
const Input& CheckedDefinition::input() const noexcept {return data_->input;}
const std::vector<SourceRecord>& CheckedDefinition::sources() const noexcept {return data_->records;}
} // namespace algoplasma::geometry::implicit

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-02 20:35 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
