// Register Allocation Simulator — komut satırı arayüzü.
//
// Kullanım:
//   regalloc demo  [--n 12] [--k 3] [--seed 4]   küçük örneği zaman çizelgesiyle göster
//   regalloc large [--quick] [--out results]     100-50.000 aralık deneyi -> large.csv
//   regalloc small [--quick] [--out results]     backtracking'li küçük deney -> small.csv
//   regalloc all   [--quick] [--out results]     ikisi birden
//   Ek seçenekler: --sizes 100,1000 (boyutlar)  --seeds 3 (tohum sayısı)
//
// Grafikler CSV'lerden scripts/plot_results.py ile üretilir.

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "regalloc/backtracking.hpp"
#include "regalloc/benchmark.hpp"
#include "regalloc/generator.hpp"
#include "regalloc/graph.hpp"
#include "regalloc/knapsack.hpp"
#include "regalloc/linear_scan.hpp"
#include "regalloc/welsh_powell.hpp"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace ra;

namespace {

void demo(int n, int k, int seed) {
    GeneratorOptions opt;
    opt.density = 3.0;
    auto vs = generate(n, seed, opt);
    Graph g = buildInterference(vs);
    int span = 0;
    for (const auto& v : vs) span = std::max(span, v.end());
    const int scale = std::max(1, (span + 69) / 70);  // satır en fazla ~70 karakter
    const int width = span / scale + 1;

    std::cout << n << " değişken, k=" << k << " register, en yüksek baskı=" << maxPressure(vs)
              << ", çakışma kenarı=" << edgeCount(g) << "\n\n";

    std::vector<Allocation> algs{linearScan(vs, k), linearScanKnapsack(vs, k), welshPowell(vs, k, g)};
    const Allocation* best = &algs[0];
    for (const auto& a : algs)
        if (a.spillCost < best->spillCost) best = &a;
    Allocation init = *best;
    algs.push_back(backtrackingMinSpill(vs, k, g, &init));
    const char* shortNames[] = {"LS", "LS+KS", "WP", "BT"};

    std::printf("%5s %1s %5s  %-*s", "", "w", "cost", width, "yaşam aralığı");
    for (const char* s : shortNames) std::printf(" %6s", s);
    std::printf("\n");
    for (const auto& v : vs) {
        std::vector<std::string> line(width, " ");
        for (size_t s = 0; s < v.segments.size(); ++s) {
            for (int t = v.segments[s].start; t < v.segments[s].end; ++t) line[t / scale] = "█";
            if (s + 1 < v.segments.size())
                for (int t = v.segments[s].end; t < v.segments[s + 1].start; ++t)
                    if (line[t / scale] == " ") line[t / scale] = "·";
        }
        std::string bar;
        for (const auto& c : line) bar += c;
        std::printf("%5s %1d %5.0f  %s", v.name().c_str(), v.width, v.spillCost, bar.c_str());
        for (const auto& a : algs) {
            const RegAssign& r = a.regs[v.id];
            std::string cell = r.spilled() ? "SPILL" : "r" + std::to_string(r.reg[0]);
            if (r.count == 2) cell += ",r" + std::to_string(r.reg[1]);
            std::printf(" %6s", cell.c_str());
        }
        std::printf("\n");
    }
    std::printf("\n");
    for (size_t i = 0; i < algs.size(); ++i) {
        const auto& a = algs[i];
        std::printf("%6s: register=%d  spill=%d  maliyet=%g  geçerli=%s", shortNames[i],
                    a.registersUsed(), a.spillCount(), a.spillCost,
                    validate(vs, a, g).empty() ? "evet" : "HAYIR");
        if (a.hasOptimal) std::printf("  (optimal kanıtlandı: %s)", a.optimal ? "evet" : "hayır");
        std::printf("\n");
    }
}

int usage() {
    std::cerr << "kullanım: regalloc demo|large|small|all [--quick] [--out DIZIN] "
                 "[--sizes N1,N2,...] [--seeds S] [--n N] [--k K] [--seed S]\n";
    return 2;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);  // Türkçe karakterler ve blok çizimi için
#endif
    if (argc < 2) return usage();
    std::string cmd = argv[1];
    bool quick = false;
    std::string out = "results";
    int n = 12, k = 3, seed = 4, seeds = 0;
    std::vector<int> sizes;
    for (int i = 2; i < argc; ++i) {
        std::string a = argv[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= argc) std::exit(usage());
            return argv[++i];
        };
        if (a == "--quick") quick = true;
        else if (a == "--out") out = next();
        else if (a == "--n") n = std::stoi(next());
        else if (a == "--k") k = std::stoi(next());
        else if (a == "--seed") seed = std::stoi(next());
        else if (a == "--seeds") seeds = std::stoi(next());
        else if (a == "--sizes") {
            std::string list = next();
            for (size_t p = 0; p < list.size();) {
                size_t q = list.find(',', p);
                if (q == std::string::npos) q = list.size();
                sizes.push_back(std::stoi(list.substr(p, q - p)));
                p = q + 1;
            }
        }
        else return usage();
    }

    if (cmd == "demo") {
        demo(n, k, seed);
        return 0;
    }
    if (cmd != "large" && cmd != "small" && cmd != "all") return usage();
    if (cmd == "large" || cmd == "all") {
        LargeConfig cfg;
        if (quick) {
            cfg.sizes = {100, 1000, 5000};
            cfg.seeds = 1;
        }
        if (!sizes.empty()) cfg.sizes = sizes;
        if (seeds > 0) cfg.seeds = seeds;
        writeCsv(runLarge(cfg, &std::cout), out + "/large.csv");
        std::cout << "yazıldı: " << out << "/large.csv\n";
    }
    if (cmd == "small" || cmd == "all") {
        SmallConfig cfg;
        if (quick) {
            cfg.sizes = {10, 15};
            cfg.seeds = 2;
        }
        if (!sizes.empty()) cfg.sizes = sizes;
        if (seeds > 0) cfg.seeds = seeds;
        writeCsv(runSmall(cfg, &std::cout), out + "/small.csv");
        std::cout << "yazıldı: " << out << "/small.csv\n";
    }
    return 0;
}
