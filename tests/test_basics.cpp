#include <algorithm>
#include <random>
#include <utility>
#include <vector>

#include "regalloc/generator.hpp"
#include "regalloc/merge_sort.hpp"
#include "test_main.hpp"

using namespace ra;

TEST(merge_sort_matches_std_sort) {
    std::mt19937 rng(1);
    for (int n : {0, 1, 2, 15, 16, 17, 100, 1000, 5000}) {
        std::vector<int> a(n);
        for (auto& x : a) x = static_cast<int>(rng() % 101) - 50;
        auto b = a;
        mergeSort(a, [](int x, int y) { return x < y; });
        std::sort(b.begin(), b.end());
        CHECK(a == b);
    }
}

TEST(merge_sort_is_stable) {
    std::mt19937 rng(2);
    std::vector<std::pair<int, int>> a;
    for (int i = 0; i < 500; ++i) a.push_back({static_cast<int>(rng() % 6), i});
    auto b = a;
    auto byFirst = [](const auto& x, const auto& y) { return x.first < y.first; };
    mergeSort(a, byFirst);
    std::stable_sort(b.begin(), b.end(), byFirst);
    CHECK(a == b);
}

TEST(merge_sort_sorts_intervals_by_start) {
    auto vs = generate(300, 3);
    mergeSort(vs, [](const Variable& x, const Variable& y) { return x.start() < y.start(); });
    for (size_t i = 1; i < vs.size(); ++i) CHECK(vs[i - 1].start() <= vs[i].start());
}

TEST(generator_is_deterministic) {
    auto a = generate(200, 7), b = generate(200, 7);
    bool same = true;
    for (size_t i = 0; i < a.size(); ++i) {
        same &= a[i].width == b[i].width && a[i].spillCost == b[i].spillCost &&
                a[i].segments.size() == b[i].segments.size() && a[i].start() == b[i].start() &&
                a[i].end() == b[i].end();
    }
    CHECK(same);
}

TEST(generator_segments_well_formed) {
    for (const auto& v : generate(2000, 4)) {
        for (size_t i = 0; i < v.segments.size(); ++i) {
            CHECK(v.segments[i].start < v.segments[i].end);
            if (i > 0) CHECK(v.segments[i - 1].end < v.segments[i].start);  // gerçek boşluk
        }
    }
}

TEST(overlap_is_half_open_and_respects_holes) {
    Variable a{0, {{0, 5}}}, b{1, {{5, 9}}};
    CHECK(!a.overlaps(b));
    Variable h{2, {{0, 3}, {8, 10}}};
    CHECK(!h.overlaps(Variable{3, {{3, 8}}}));
    CHECK(h.overlaps(Variable{4, {{7, 9}}}));
}
