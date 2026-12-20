// SPDX-License-Identifier: GPL-3.0-only
#include "piecewise_support_internal.hpp"
#include <nlohmann/json.hpp>
#include <iostream>
#include <stdexcept>

namespace g = algoplasma::geometry;
namespace v = g::implicit;
namespace d = v::detail;
using J = nlohmann::json;
namespace {
unsigned checks=0;
void expect(bool b,const std::string& why){++checks;if(!b)throw std::runtime_error(why);}
template<class T>T take(g::Result<T> r){if(!r)throw std::runtime_error(r.diagnostics.front().code+": "+r.diagnostics.front().message);return std::move(*r.value);}
v::AnalysisBudget budget(){v::AnalysisBudget b;b.maximum_nodes=200000000;b.maximum_records=200000000;b.maximum_comparisons=20000000;b.maximum_location_calls=1000000;return b;}
// Keep only the two source-selection controls from reference 1b24a889.
const J& inputs() {
    static const J data = J::parse(R"INPUTS(
[
  {
    "name": "hidden_guard",
    "input": {
      "coordinates": "xyz",
      "functions": [
        {
          "id": "p",
          "expression": "x"
        },
        {
          "id": "q",
          "expression": "max(x,z)"
        }
      ],
      "materials": [
        "A",
        "B"
      ],
      "rules": [
        {
          "region": "negative",
          "material": "A",
          "expression": "p<0||(q<0&&q>0)"
        },
        {
          "region": "positive",
          "material": "B",
          "expression": "p>0"
        }
      ]
    },
    "lower": [
      "-1",
      "-1",
      "-1"
    ],
    "upper": [
      "1",
      "1",
      "1"
    ]
  },
  {
    "name": "l_shape_reordered",
    "input": {
      "coordinates": "xyz",
      "functions": [
        {
          "id": "unused",
          "expression": "sin(z)"
        },
        {
          "id": "q",
          "expression": "-z"
        },
        {
          "id": "p",
          "expression": "x"
        }
      ],
      "materials": [
        "B",
        "A"
      ],
      "rules": [
        {
          "region": "quadrant",
          "material": "A",
          "expression": "p<0&&q>0"
        },
        {
          "region": "remainder",
          "material": "B",
          "expression": "p>0||q<0"
        }
      ]
    },
    "lower": [
      "-1",
      "-1",
      "-1"
    ],
    "upper": [
      "1",
      "1",
      "1"
    ]
  }
]
)INPUTS");
    return data;
}
const J& input_case(const char* name){for(const auto& c:inputs())if(c["name"]==name)return c;throw std::runtime_error("unknown fixture");}
v::Input original_input(const J& c){v::Input in;for(const auto& f:c["input"]["functions"])in.functions.push_back({{f["id"]},f["expression"]});for(const auto& m:c["input"]["materials"])in.materials.push_back({m});for(const auto& r:c["input"]["rules"])in.rules.push_back({{r["region"]},{r["material"]},r["expression"]});return in;}
d::PiecewiseMaterialRef material(const char* name,d::AnalysisWork& work){
    const auto& c=input_case(name);auto def=take(v::check(original_input(c)));d::PiecewiseMaterialRequest request;
    request.lower=c["lower"].get<std::array<std::string,3>>();request.upper=c["upper"].get<std::array<std::string,3>>();
    auto r=d::piecewise_material_with_work(def,request,work);if(!r.partition)throw std::runtime_error(r.diagnostics.front().code);return *r.partition;
}
d::PiecewiseSupportRef support(const char* name){d::AnalysisWork w{budget(),{}};auto owner=material(name,w);auto r=take(d::piecewise_support_with_work(owner,{},w));if(!r.support)throw std::runtime_error(r.diagnostics.front().code);return *r.support;}
std::vector<std::size_t> internal_cells(const d::PiecewiseSupportRef& ref){std::vector<std::size_t> out;for(std::size_t i=0;i<ref.cells().size();++i)if(ref.cells()[i].kind==d::SurfaceCellKind::InternalInterface)out.push_back(i);return out;}
void rule_support(){
    auto hidden=support("hidden_guard");bool lower=false,upper=false;
    for(auto ci:internal_cells(hidden))for(auto ei:hidden.cells()[ci].source_evidence){const auto& e=hidden.source_evidence()[ei];auto id=hidden.sources()[e.c1_source_index].source.value;
        if(id=="p")expect(e.effective&&e.logic==d::LogicalDisposition::Supported,"p remains supported on both real pieces");
        if(id=="q"&&e.geometry==d::SourceGeometryClass::RegularGeometryCandidate){lower=true;expect(!e.effective&&e.logic==d::LogicalDisposition::Unsupported&&e.rule_decision.has_value(),"geometrically regular q rejected only by complete logic proof");const auto& decision=hidden.cells()[ci].rule_support->decisions()[*e.rule_decision];expect(decision.exhaustive&&decision.assignments_examined==3,"q exhausts its actual finite K3 alphabet");}
        if(id=="q"&&e.geometry==d::SourceGeometryClass::NonzeroOnFace){upper=true;expect(!e.effective&&e.logic==d::LogicalDisposition::NotCandidate&&!e.rule_decision,"upper nonzero q never sent as candidate");}}
    expect(lower&&upper,"both actual hidden_guard pieces");
    auto reordered=support("l_shape_reordered");bool mismatch=false;
    for(auto ci:internal_cells(reordered)){const auto& rule=*reordered.cells()[ci].rule_support;for(const auto& slot:rule.universe()){const auto& declared=reordered.material_owner().definition().input().functions[slot.declaration_index];expect(declared.id==slot.source,"C3 U actual declaration mapping");}mismatch|=rule.universe().front().source!=reordered.sources().front().source;}
    expect(mismatch&&reordered.material_owner().definition().input().functions.size()>reordered.sources().size(),"unused declaration kept; C1 and C3 orders are distinct");
}
}

int main() try {
    rule_support();
    std::cout << checks << " checks passed\n";
    return 0;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)

// 2026-12-20 14:29 +0800 | Kunpeng Zhong | edit (Codex-assisted)
