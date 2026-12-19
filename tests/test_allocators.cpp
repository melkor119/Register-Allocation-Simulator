#include <set>
#include <vector>

#include "regalloc/generator.hpp"
#include "regalloc/graph.hpp"
#include "regalloc/linear_scan.hpp"
#include "regalloc/welsh_powell.hpp"
#include "test_main.hpp"

using namespace ra;

namespace {

std::vector<Variable> hull(const std::vector<Variable>& vs) {
    std::vector<Variable> out;
    for (const auto& v : vs) out.push_back(Variable{v.id, {{v.start(), v.end()}}, v.width, v.spillCost});
    return out;
}

}  // namespace

TEST(interference_matches_bruteforce) {
    auto vs = generate(250, 11);
    auto g = buildInterference(vs);
    for (size_t u = 0; u < vs.size(); ++u) {
        std::set<int> expected;
        for (size_t w = 0; w < vs.size(); ++w)
            if (w != u && vs[u].overlaps(vs[w])) expected.insert(static_cast<int>(w));
        CHECK(std::set<int>(g[u].begin(), g[u].end()) == expected);
    }
}

TEST(linear_scan_valid_with_limited_registers) {
    for (int seed = 0; seed < 5; ++seed) {
        auto vs = generate(1500, seed);
        auto g = buildInterference(vs);
        for (int k : {4, 8, 16}) {
            auto a = linearScan(vs, k);
            CHECK(validate(vs, a, g).empty());
            CHECK(a.registersUsed() <= k);
        }
    }
}

TEST(linear_scan_unlimited_uses_hull_pressure) {
    auto vs = generate(2000, 5);
    auto a = linearScan(vs, kUnlimited);
    CHECK_EQ(a.spillCount(), 0);
    CHECK(validate(vs, a, buildInterference(vs)).empty());
    // Aralıkları tek parça gördüğü için tam olarak bu kadar register kullanır.
    CHECK_EQ(a.registersUsed(), maxPressure(hull(vs)));
    CHECK(a.registersUsed() >= maxPressure(vs));
}

TEST(welsh_powell_valid) {
    for (int seed = 0; seed < 5; ++seed) {
        auto vs = generate(1500, seed);
        auto g = buildInterference(vs);
        for (int k : {kUnlimited, 4, 8, 16}) {
            auto a = welshPowell(vs, k, g);
            CHECK(validate(vs, a, g).empty());
            if (k == kUnlimited) {
                CHECK_EQ(a.spillCount(), 0);
                CHECK(a.registersUsed() >= maxPressure(vs));
            } else {
                CHECK(a.registersUsed() <= k);
            }
        }
    }
}

TEST(welsh_powell_builds_graph_itself) {
    auto vs = generate(500, 9);
    auto a = welshPowell(vs, 8);
    auto b = welshPowell(vs, 8, buildInterference(vs));
    CHECK_EQ(a.spillCost, b.spillCost);
    CHECK(a.graphMs >= 0.0);
}

TEST(welsh_powell_classic_c5) {
    // 5'lik döngü (C5) 3 renk ister; kenarsız graf 1 renk.
    std::vector<Variable> vs;
    for (int i = 0; i < 5; ++i) vs.push_back(Variable{i, {{i, i + 1}}});
    Graph c5(5), empty(5);
    for (int i = 0; i < 5; ++i) c5[i] = {(i + 4) % 5, (i + 1) % 5};
    CHECK_EQ(welshPowell(vs, kUnlimited, c5).registersUsed(), 3);
    CHECK_EQ(welshPowell(vs, kUnlimited, empty).registersUsed(), 1);
}
