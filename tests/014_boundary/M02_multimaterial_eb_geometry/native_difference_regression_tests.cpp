// SPDX-License-Identifier: GPL-3.0-only
#include "bounded_nef_detail.hpp"
#include "implicit_support_detail.hpp"
#include <CGAL/Gmpq.h>
#include <nlohmann/json.hpp>
#include <array>
#include <functional>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

// Gmpq is only the independent exact arithmetic oracle. No Nef template is
// instantiated here: every set operation and native query goes through the
// opaque bounded API, including the control linked to the original core.
namespace g = algoplasma::geometry;
namespace i = g::implicit;
namespace d = i::detail;
using Q = CGAL::Gmpq;
using P = std::array<Q, 3>;
using J = nlohmann::json;
using Truth = std::function<bool(const P&)>;

void require(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}
std::string text(const Q& value) {
    std::ostringstream out;
    out << value;
    return out.str();
}
std::array<std::string, 3> strings(const P& p) {
    return {text(p[0]), text(p[1]), text(p[2])};
}
P exact(const std::array<std::string, 3>& p) {
    return {Q(p[0].c_str()), Q(p[1].c_str()), Q(p[2].c_str())};
}
Q magnitude(const Q& q) { return q < 0 ? -q : q; }
bool in_box(const P& p) {
    return magnitude(p[0]) <= 4 && magnitude(p[1]) <= 4 && magnitude(p[2]) <= 4;
}
bool sheet_truth(const P& p) {
    return in_box(p) && magnitude(p[0]) <= 1 && magnitude(p[1]) <= 1 && p[2] == 0;
}
bool open_column_truth(const P& p) {
    return in_box(p) && magnitude(p[0]) < Q(1, 2) && magnitude(p[1]) < Q(1, 2);
}
bool closed_column_truth(const P& p) {
    return in_box(p) && magnitude(p[0]) <= Q(1, 2) && magnitude(p[1]) <= Q(1, 2);
}
bool lower_truth(const P& p) { return in_box(p) && p[2] < 0; }
i::AnalysisBudget budget() {
    i::AnalysisBudget b;
    b.maximum_nodes = 67108864;
    b.maximum_records = 67108864;
    b.maximum_comparisons = 4194304;
    b.maximum_location_calls = 1048576;
    return b;
}
std::vector<P> samples() {
    std::vector<P> out;
    for (int x : {-1, 1}) for (int y : {-1, 1}) out.push_back({Q(x, 2), Q(y, 2), 0});
    for (int k : {0, 1}) for (int side : {-1, 1}) {
        P p = {0, 0, 0};
        p[k] = Q(side, 2);
        out.push_back(p);
    }
    for (const P& p : std::vector<P>{{0, 0, 0}, {Q(3, 4), Q(1, 4), 0},
             {1, 0, 0}, {1, 1, 0}, {2, 0, 0}, {5, 0, 0},
             {Q(1, 4), Q(1, 4), Q(-1, 4)}, {Q(3, 4), 0, Q(-1, 4)},
             {Q(1, 2), Q(1, 2), Q(-1, 4)}, {Q(1, 2), Q(1, 2), Q(1, 4)}}) {
        out.push_back(p);
    }
    return out;
}

// Identity is native and owner-local. Closure adjacency is deliberately not
// used as membership: an excluded boundary cell can have selected neighbors.
void identity(const d::BoundedNefStructureRef& ref,
              const d::BoundedNefStructureLocation& q, const P& p) {
    if (q.outside_box) {
        require(!q.ordinal && q.dimension == -1 && q.member == d::BoundedTruth::False,
                "outside-box query exposes no native identity");
        return;
    }
    require(bool(q.ordinal), "in-box query needs an owner-local identity");
    const auto ordinal = *q.ordinal;
    const bool mark = q.member == d::BoundedTruth::True;
    if (q.dimension == 0) {
        const auto& v = ref.vertices().at(ordinal);
        require(exact(v.point) == p && v.mark == mark, "actual native vertex identity/ownmark");
    } else if (q.dimension == 1) {
        const auto& e = ref.edges().at(ordinal);
        const auto a = exact(ref.vertices().at(e.source).point);
        const auto b = exact(ref.vertices().at(e.target).point);
        std::size_t k = 0;
        while (k < 3 && a[k] == b[k]) ++k;
        require(k < 3, "nonzero actual native edge");
        const auto t = (p[k] - a[k]) / (b[k] - a[k]);
        require(t > 0 && t < 1 && e.mark == mark, "strict native edge interior/ownmark");
        for (k = 0; k < 3; ++k) require(a[k] + t * (b[k] - a[k]) == p[k], "native edge support");
    } else if (q.dimension == 2) {
        const auto& f = ref.patches().at(ordinal);
        Q value(f.plane[3].c_str());
        for (std::size_t k = 0; k < 3; ++k) value += Q(f.plane[k].c_str()) * p[k];
        require(value == 0 && f.mark == mark, "actual native facet plane/ownmark");
    } else {
        require(q.dimension == 3 && ref.volumes().at(ordinal).mark == mark,
                "actual native volume identity/ownmark");
    }
}
struct Observation {
    J row;
    std::size_t direct_errors = 0, exported_errors = 0, finite_vertex_errors = 0;
};
Observation observe(const d::BoundedSet& set, const Truth& truth,
                    d::BoundedNefExecution& execution) {
    Observation out;
    const auto ref = d::bounded_nef_structure_with_work(set, {}, execution);
    require(d::bounded_nef_structure_matches(ref, set, execution).state == d::BoundedTruth::True,
            "structure must retain the exact actual operand/result");
    std::map<P, bool> points;
    for (const auto& p : samples()) points[p] = true;
    J vertices = J::array();
    for (std::size_t ordinal = 0; ordinal < ref.vertices().size(); ++ordinal) {
        const auto& v = ref.vertices()[ordinal];
        const auto p = exact(v.point);
        const bool expected = truth(p);
        if (v.mark != expected) ++out.finite_vertex_errors;
        points[p] = true;
        vertices.push_back({{"ordinal", ordinal}, {"point", v.point},
                            {"ownmark", v.mark}, {"expected", expected}});
        if (in_box(p)) {
            const auto q = d::bounded_nef_structure_locate(ref, strings(p), execution);
            require(q.member != d::BoundedTruth::Unresolved, "finite vertex locate resolves");
            require(q.dimension == 0 && q.ordinal == ordinal, "exported finite vertex inverse identity");
            identity(ref, q, p);
        }
    }
    J queries = J::array();
    for (const auto& [p, ignored] : points) {
        (void)ignored;
        const auto direct = d::bounded_nef_locate(set, strings(p), execution);
        const auto exported = d::bounded_nef_structure_locate(ref, strings(p), execution);
        require(direct.member != d::BoundedTruth::Unresolved &&
                exported.member != d::BoundedTruth::Unresolved, "actual bounded queries resolve");
        identity(ref, exported, p);
        require(direct.member == exported.member && direct.dimension == exported.dimension,
                "direct and exported native cells agree");
        const bool expected = truth(p);
        const bool direct_mark = direct.member == d::BoundedTruth::True;
        const bool exported_mark = exported.member == d::BoundedTruth::True;
        if (direct_mark != expected) ++out.direct_errors;
        if (exported_mark != expected) ++out.exported_errors;
        queries.push_back({{"point", strings(p)}, {"expected", expected},
            {"direct_ownmark", direct_mark}, {"exported_ownmark", exported_mark},
            {"dimension", exported.dimension}, {"ordinal", exported.ordinal ? J(*exported.ordinal) : J(nullptr)},
            {"outside_box", exported.outside_box}});
    }
    out.row = {{"queries", queries}, {"finite_vertices", vertices},
               {"direct_errors", out.direct_errors}, {"exported_errors", out.exported_errors},
               {"finite_vertex_errors", out.finite_vertex_errors}};
    return out;
}
d::BoundedSet clipped(const d::BoundedSet& box,
                     const std::vector<d::Affine3Coefficients>& planes,
                     d::BoundedHalfspace side, d::BoundedNefExecution& execution) {
    auto result = d::bounded_nef_alias(box, execution);
    for (const auto& plane : planes) result = d::bounded_nef_clip(result, plane, side, execution);
    return result;
}
int main() try {
    d::AnalysisWork work{budget(), {}};
    d::BoundedNefExecution execution{work, {}, {}};
    const auto box = d::bounded_nef_box({"-4", "-4", "-4"}, {"4", "4", "4"}, execution);
    const auto sheet = clipped(box, {{"-1", "0", "0", "-1"}, {"1", "0", "0", "-1"},
        {"0", "-1", "0", "-1"}, {"0", "1", "0", "-1"},
        {"0", "0", "1", "0"}, {"0", "0", "-1", "0"}}, d::BoundedHalfspace::ClosedNegative, execution);
    const std::vector<d::Affine3Coefficients> column_planes = {{"-2", "0", "0", "-1"},
        {"2", "0", "0", "-1"}, {"0", "-2", "0", "-1"}, {"0", "2", "0", "-1"}};
    const auto open_column = clipped(box, column_planes, d::BoundedHalfspace::OpenNegative, execution);
    const auto closed_column = clipped(box, column_planes, d::BoundedHalfspace::ClosedNegative, execution);
    const auto lower = d::bounded_nef_clip(box, {"0", "0", "1", "0"},
                                          d::BoundedHalfspace::OpenNegative, execution);
    J operands = J::array();
    for (const auto& item : std::vector<std::pair<const d::BoundedSet*, Truth>>{
             {&sheet, sheet_truth}, {&open_column, open_column_truth},
             {&closed_column, closed_column_truth}, {&lower, lower_truth}}) {
        const auto observed = observe(*item.first, item.second, execution);
        require(observed.direct_errors + observed.exported_errors + observed.finite_vertex_errors == 0,
                "independent exact operand marks");
        operands.push_back(observed.row);
    }
    struct Case { const char* name; const d::BoundedSet* a; const d::BoundedSet* b; Truth ta, tb; };
    J cases = J::array();
    std::size_t errors = 0;
    // A second-operand unselected edge meeting a selected facet must retain the
    // center vertex. The complementary mark combination must exclude it.
    for (const auto& c : std::vector<Case>{{"sheet_minus_open_column", &sheet, &open_column, sheet_truth, open_column_truth},
             {"open_column_minus_sheet", &open_column, &sheet, open_column_truth, sheet_truth},
             {"lower_open_minus_closed_column", &lower, &closed_column, lower_truth, closed_column_truth},
             {"closed_column_minus_lower_open", &closed_column, &lower, closed_column_truth, lower_truth}}) {
        const auto result = d::bounded_nef_difference(*c.a, *c.b, execution);
        const auto observed = observe(result, [&](const P& p) { return c.ta(p) && !c.tb(p); }, execution);
        errors += observed.direct_errors + observed.exported_errors + observed.finite_vertex_errors;
        auto row = observed.row;
        row["case"] = c.name;
        cases.push_back(std::move(row));
    }
    std::cout << J{{"status", errors ? "FAIL_NATIVE_DIFFERENCE_MARKS" : "PASS_NATIVE_DIFFERENCE_MARKS"},
        {"operands", operands}, {"cases", cases}, {"errors", errors},
        {"native_calls", execution.statistics.native_calls},
        {"returned_objects", execution.statistics.returned_objects}} << '\n';
    return errors ? 1 : 0;
} catch (const d::Failure& failure) {
    std::cerr << failure.diagnostic.code << ": " << failure.diagnostic.message << '\n';
    return 2;
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 2;
}

// 2026-11-29 14:47 +08:00 | Kunpeng Zhong | edit (Codex-assisted)
