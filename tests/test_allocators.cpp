#include <set>
#include <vector>

#include "regalloc/generator.hpp"
#include "regalloc/graph.hpp"
#include "regalloc/linear_scan.hpp"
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
