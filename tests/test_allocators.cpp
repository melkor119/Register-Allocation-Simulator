#include <algorithm>
#include <functional>
#include <random>
#include <set>
#include <vector>

#include "regalloc/backtracking.hpp"
#include "regalloc/generator.hpp"
#include "regalloc/graph.hpp"
#include "regalloc/knapsack.hpp"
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

namespace {

// Tüm atamaları dener (yalnızca çok küçük örnekler için).
double bruteForceMinSpill(const std::vector<Variable>& vs, const Graph& g, int k) {
    std::vector<std::vector<RegAssign>> options(vs.size());
    for (size_t i = 0; i < vs.size(); ++i) {
        options[i].push_back(RegAssign{});
        for (int a = 0; a < k; ++a) {
            if (vs[i].width == 1) options[i].push_back(RegAssign::of(a));
            else
                for (int b = a + 1; b < k; ++b) options[i].push_back(RegAssign::of(a, b));
        }
    }
    std::vector<RegAssign> cur(vs.size());
    double best = 1e18;
    std::function<void(size_t, double)> rec = [&](size_t i, double cost) {
        if (cost >= best) return;
        if (i == vs.size()) { best = cost; return; }
        for (const auto& o : options[i]) {
            bool ok = true;
            for (int w : g[i])
                if (w < static_cast<int>(i))
                    for (int x = 0; x < o.count; ++x)
                        for (int y = 0; y < cur[w].count; ++y) ok &= o.reg[x] != cur[w].reg[y];
            if (!ok) continue;
            cur[i] = o;
            rec(i + 1, cost + (o.spilled() ? vs[i].spillCost : 0.0));
        }
        cur[i] = RegAssign{};
    };
    rec(0, 0.0);
    return best;
}

}  // namespace

TEST(backtracking_matches_brute_force) {
    GeneratorOptions opt;
    opt.density = 2.0;
    opt.wideRatio = 0.3;
    for (int seed = 0; seed < 15; ++seed) {
        auto vs = generate(8, seed, opt);
        auto g = buildInterference(vs);
        for (int k : {2, 3}) {
            auto bt = backtrackingMinSpill(vs, k, g);
            CHECK(bt.optimal);
            CHECK(validate(vs, bt, g).empty());
            CHECK_EQ(bt.spillCost, bruteForceMinSpill(vs, g, k));
        }
    }
}

TEST(backtracking_never_worse_than_greedy) {
    for (int seed = 0; seed < 6; ++seed) {
        auto vs = generate(18, seed);
        auto g = buildInterference(vs);
        for (int k : {3, 4}) {
            auto ls = linearScan(vs, k);
            auto wp = welshPowell(vs, k, g);
            const Allocation& init = ls.spillCost <= wp.spillCost ? ls : wp;
            auto bt = backtrackingMinSpill(vs, k, g, &init);
            CHECK(validate(vs, bt, g).empty());
            CHECK(bt.spillCost <= init.spillCost);
        }
    }
}

TEST(backtracking_min_registers) {
    for (int seed = 0; seed < 6; ++seed) {
        auto vs = generate(20, seed);
        auto g = buildInterference(vs);
        auto wp = welshPowell(vs, kUnlimited, g);
        auto bt = backtrackingMinRegisters(vs, g, &wp);
        CHECK(validate(vs, bt, g).empty());
        CHECK_EQ(bt.spillCount(), 0);
        CHECK(bt.registersUsed() >= maxPressure(vs));
        CHECK(bt.registersUsed() <= wp.registersUsed());
    }
    // C5 tek genişlikte 3 register ister (klik alt sınırı 1 olsa bile).
    std::vector<Variable> c5v;
    for (int i = 0; i < 5; ++i) c5v.push_back(Variable{i, {{i, i + 1}}});
    Graph c5(5);
    for (int i = 0; i < 5; ++i) c5[i] = {(i + 4) % 5, (i + 1) % 5};
    CHECK_EQ(backtrackingMinRegisters(c5v, c5).registersUsed(), 3);
}

TEST(knapsack_textbook) {
    auto r = knapsack01({1, 3, 4, 5}, {1, 4, 5, 7}, 7);
    CHECK_EQ(r.value, 9.0);
    int w = 0;
    for (int i : r.chosen) w += std::vector<int>{1, 3, 4, 5}[i];
    CHECK_EQ(w, 7);
}

TEST(knapsack_matches_brute_force) {
    std::mt19937 rng(0);
    for (int iter = 0; iter < 300; ++iter) {
        int n = static_cast<int>(rng() % 9), cap = static_cast<int>(rng() % 11);
        std::vector<int> w(n);
        std::vector<double> v(n);
        for (int i = 0; i < n; ++i) {
            w[i] = 1 + static_cast<int>(rng() % 3);
            v[i] = 1.0 + static_cast<double>(rng() % 20);
        }
        double best = 0;
        for (int m = 0; m < (1 << n); ++m) {
            int tw = 0;
            double tv = 0;
            for (int i = 0; i < n; ++i)
                if (m >> i & 1) { tw += w[i]; tv += v[i]; }
            if (tw <= cap) best = std::max(best, tv);
        }
        auto r = knapsack01(w, v, cap);
        CHECK_EQ(r.value, best);
        int tw = 0;
        double tv = 0;
        for (int i : r.chosen) { tw += w[i]; tv += v[i]; }
        CHECK(tw <= cap);
        CHECK_EQ(tv, r.value);
    }
}

TEST(linear_scan_knapsack_valid) {
    for (int seed = 0; seed < 4; ++seed) {
        auto vs = generate(1500, seed);
        auto g = buildInterference(vs);
        for (int k : {4, 8, 16}) {
            auto a = linearScanKnapsack(vs, k);
            CHECK(validate(vs, a, g).empty());
            CHECK(a.registersUsed() <= k);
        }
    }
}
