#include "regalloc/generator.hpp"

#include <algorithm>
#include <cmath>
#include <random>

#include "regalloc/merge_sort.hpp"

namespace ra {
namespace {

class Rng {
public:
    explicit Rng(std::uint64_t seed) : eng_(seed) {}
    // [0, 1)
    double uniform() { return static_cast<double>(eng_() >> 11) * (1.0 / 9007199254740992.0); }
    // [a, b] (dahil)
    int between(int a, int b) {
        return a + static_cast<int>(eng_() % static_cast<std::uint64_t>(b - a + 1));
    }
    // Ortalaması `mean` olan üstel dağılım.
    double exponential(double mean) { return -mean * std::log(1.0 - uniform()); }

private:
    std::mt19937_64 eng_;  // mt19937_64'ün çıktısı standartla sabitlenmiştir
};

// [start, end) aralığını 1-2 boşlukla 2-3 parçaya böler.
std::vector<Segment> punchHoles(Rng& rng, int start, int end) {
    int holes = rng.between(1, 2);
    // Boşluk sınırları için (start, end-1) içinden farklı noktalar seç.
    std::vector<int> cuts;
    while (static_cast<int>(cuts.size()) < 2 * holes) {
        int c = rng.between(start + 1, end - 2);
        if (std::find(cuts.begin(), cuts.end(), c) == cuts.end()) cuts.push_back(c);
    }
    mergeSort(cuts, [](int a, int b) { return a < b; });
    std::vector<Segment> segs;
    int segStart = start;
    for (int h = 0; h < holes; ++h) {
        int a = cuts[2 * h], b = cuts[2 * h + 1];
        if (a > segStart && b > a) {
            segs.push_back({segStart, a});
            segStart = b;
        }
    }
    segs.push_back({segStart, end});
    return segs;
}

}  // namespace

std::vector<Variable> generate(int n, std::uint64_t seed, const GeneratorOptions& opt) {
    Rng rng(seed * 0x9E3779B97F4A7C15ULL + 12345);
    const int programLen = std::max(10, static_cast<int>(opt.density * n));
    std::vector<Variable> vars;
    vars.reserve(n);
    for (int i = 0; i < n; ++i) {
        int length;
        if (rng.uniform() < opt.longRatio)
            length = rng.between(20, 200);
        else
            length = 1 + static_cast<int>(rng.exponential(7.0));
        int start = rng.between(0, programLen - 1);
        int end = start + length;

        Variable v;
        v.id = i;
        if (length >= 20 && rng.uniform() < opt.holeRatio)
            v.segments = punchHoles(rng, start, end);
        else
            v.segments = {{start, end}};

        int uses = rng.between(1, 8);
        double r = rng.uniform();
        int depth = r < 0.6 ? 0 : (r < 0.9 ? 1 : 2);  // ağırlıklar 6:3:1
        v.spillCost = uses * std::pow(10.0, depth);
        v.width = rng.uniform() < opt.wideRatio ? 2 : 1;
        vars.push_back(std::move(v));
    }
    return vars;
}

}  // namespace ra
