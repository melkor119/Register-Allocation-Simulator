#include "regalloc/benchmark.hpp"

#include <chrono>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <stdexcept>
#include <utility>

#include "regalloc/backtracking.hpp"
#include "regalloc/generator.hpp"
#include "regalloc/graph.hpp"
#include "regalloc/knapsack.hpp"
#include "regalloc/linear_scan.hpp"
#include "regalloc/memtrack.hpp"
#include "regalloc/welsh_powell.hpp"

namespace ra {
namespace {

using Runner = std::function<Allocation()>;

struct Measured {
    Allocation alloc;
    double timeMs = 0.0;
    double peakKb = 0.0;
};

Measured measure(const Runner& fn) {
    using clock = std::chrono::steady_clock;
    Measured m;
    // Süre: tek çalıştırma çok kısaysa en az 50 ms dolana kadar tekrarla.
    auto t0 = clock::now();
    m.alloc = fn();
    double total = std::chrono::duration<double, std::milli>(clock::now() - t0).count();
    double graphTotal = m.alloc.graphMs;
    int reps = 1;
    while (total < 50.0 && reps < 2000) {
        auto t = clock::now();
        Allocation tmp = fn();
        total += std::chrono::duration<double, std::milli>(clock::now() - t).count();
        graphTotal += tmp.graphMs;
        ++reps;
    }
    m.timeMs = total / reps;
    m.alloc.graphMs = graphTotal / reps;
    // Bellek: ayrı bir çalıştırmada, girdi dışındaki en yüksek ek heap kullanımı.
    std::size_t base = mem::current();
    mem::resetPeak();
    {
        Allocation tmp = fn();
    }
    m.peakKb = static_cast<double>(mem::peak() - base) / 1024.0;
    return m;
}

std::vector<std::pair<std::string, Runner>> greedyRunners(const std::vector<Variable>& vs, int k) {
    std::vector<std::pair<std::string, Runner>> r;
    r.emplace_back("linear_scan", [&vs, k] { return linearScan(vs, k); });
    if (k != kUnlimited)  // sınırsız k'da knapsack hiç devreye girmez (= linear_scan)
        r.emplace_back("linear_scan_knapsack", [&vs, k] { return linearScanKnapsack(vs, k); });
    // Welsh-Powell grafiği kendisi kurar: süreye kurulum dahildir.
    r.emplace_back("welsh_powell", [&vs, k] { return welshPowell(vs, k); });
    return r;
}

Row makeRow(const std::string& experiment, int n, int k, std::uint64_t seed, const std::string& name,
            const Measured& m, int pressure, long long edges, bool valid) {
    Row r;
    r.experiment = experiment;
    r.n = n;
    r.k = k;
    r.seed = seed;
    r.algorithm = name;
    r.registersUsed = m.alloc.registersUsed();
    r.spillCount = m.alloc.spillCount();
    r.spillCost = m.alloc.spillCost;
    r.timeMs = m.timeMs;
    r.graphMs = m.alloc.graphMs;
    r.peakKb = m.peakKb;
    r.maxPressure = pressure;
    r.edges = edges;
    if (m.alloc.hasOptimal) r.optimal = m.alloc.optimal ? "True" : "False";
    r.nodes = m.alloc.nodes;
    r.valid = valid;
    return r;
}

std::string kLabel(int k) { return k == kUnlimited ? "inf" : std::to_string(k); }

}  // namespace

std::vector<Row> runLarge(const LargeConfig& cfg, std::ostream* log) {
    std::vector<Row> rows;
    for (int n : cfg.sizes) {
        for (int seed = 0; seed < cfg.seeds; ++seed) {
            auto vs = generate(n, seed);
            Graph g = buildInterference(vs);
            int pressure = maxPressure(vs);
            long long edges = edgeCount(g);
            for (int k : cfg.ks) {
                for (const auto& [name, fn] : greedyRunners(vs, k)) {
                    Measured m = measure(fn);
                    bool ok = validate(vs, m.alloc, g).empty();
                    rows.push_back(makeRow("large", n, k, seed, name, m, pressure, edges, ok));
                    if (log) {
                        char buf[256];
                        std::snprintf(buf, sizeof buf,
                                      "n=%6d seed=%d k=%3s %-21s regs=%3d spills=%5d cost=%9.0f "
                                      "%9.3f ms %9.0f KB%s\n",
                                      n, seed, kLabel(k).c_str(), name.c_str(),
                                      m.alloc.registersUsed(), m.alloc.spillCount(),
                                      m.alloc.spillCost, m.timeMs, m.peakKb, ok ? "" : "  GEÇERSİZ!");
                        *log << buf << std::flush;
                    }
                }
            }
        }
    }
    return rows;
}

std::vector<Row> runSmall(const SmallConfig& cfg, std::ostream* log) {
    std::vector<Row> rows;
    for (int n : cfg.sizes) {
        for (int seed = 0; seed < cfg.seeds; ++seed) {
            auto vs = generate(n, seed);
            Graph g = buildInterference(vs);
            int pressure = maxPressure(vs);
            long long edges = edgeCount(g);
            for (int k : cfg.ks) {
                std::vector<std::pair<std::string, Measured>> results;
                for (const auto& [name, fn] : greedyRunners(vs, k)) results.emplace_back(name, measure(fn));

                // En iyi açgözlü sonuç backtracking'in başlangıç üst sınırı olur.
                const Allocation* init = &results[0].second.alloc;
                for (const auto& r : results) {
                    const Allocation& a = r.second.alloc;
                    bool better = k == kUnlimited ? a.registersUsed() < init->registersUsed()
                                                  : a.spillCost < init->spillCost;
                    if (better) init = &a;
                }
                Allocation initCopy = *init;
                Runner bt = [&]() {
                    return k == kUnlimited
                               ? backtrackingMinRegisters(vs, g, &initCopy, cfg.nodeLimit)
                               : backtrackingMinSpill(vs, k, g, &initCopy, cfg.nodeLimit);
                };
                results.emplace_back("backtracking", measure(bt));

                for (const auto& [name, m] : results) {
                    bool ok = validate(vs, m.alloc, g).empty();
                    rows.push_back(makeRow("small", n, k, seed, name, m, pressure, edges, ok));
                }
                if (log) {
                    *log << "n=" << n << " seed=" << seed << " k=" << kLabel(k);
                    for (const auto& [name, m] : results)
                        *log << " " << name << "="
                             << (k == kUnlimited ? m.alloc.registersUsed() : m.alloc.spillCost);
                    const auto& b = results.back().second;
                    *log << " optimal=" << (b.alloc.optimal ? "True" : "False") << " ("
                         << b.timeMs << " ms)\n"
                         << std::flush;
                }
            }
        }
    }
    return rows;
}

void writeCsv(const std::vector<Row>& rows, const std::string& path) {
    std::filesystem::path p(path);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());
    std::ofstream f(p, std::ios::binary);
    if (!f) throw std::runtime_error("CSV yazılamadı: " + path);
    f << "experiment,n,k,seed,algorithm,registers_used,spill_count,spill_cost,time_ms,graph_ms,"
         "peak_kb,max_pressure,edges,optimal,nodes,valid\n";
    char buf[512];
    for (const auto& r : rows) {
        std::snprintf(buf, sizeof buf, "%s,%d,%s,%llu,%s,%d,%d,%.2f,%.4f,%.4f,%.1f,%d,%lld,%s,%s,%s\n",
                      r.experiment.c_str(), r.n, kLabel(r.k).c_str(),
                      static_cast<unsigned long long>(r.seed), r.algorithm.c_str(), r.registersUsed,
                      r.spillCount, r.spillCost, r.timeMs, r.graphMs, r.peakKb, r.maxPressure,
                      r.edges, r.optimal.c_str(),
                      r.optimal.empty() ? "" : std::to_string(r.nodes).c_str(),
                      r.valid ? "True" : "False");
        f << buf;
    }
}

}  // namespace ra
