#include "regalloc/graph.hpp"

#include <algorithm>
#include <functional>
#include <utility>

#include "regalloc/merge_sort.hpp"

namespace ra {

Graph buildInterference(const std::vector<Variable>& vars) {
    struct Seg {
        int start, end, owner;
    };
    std::vector<Seg> segs;
    for (const auto& v : vars)
        for (const auto& s : v.segments) segs.push_back({s.start, s.end, v.id});
    mergeSort(segs, [](const Seg& a, const Seg& b) { return a.start < b.start; });

    Graph g(vars.size());
    // Aktif parçalar: bitişe göre min-heap (end, owner).
    std::vector<std::pair<int, int>> active;
    auto cmp = std::greater<std::pair<int, int>>();
    for (const auto& s : segs) {
        while (!active.empty() && active.front().first <= s.start) {
            std::pop_heap(active.begin(), active.end(), cmp);
            active.pop_back();
        }
        for (const auto& a : active) {
            if (a.second != s.owner) {
                g[s.owner].push_back(a.second);
                g[a.second].push_back(s.owner);
            }
        }
        active.push_back({s.end, s.owner});
        std::push_heap(active.begin(), active.end(), cmp);
    }
    // Boşluklu iki değişken birden çok parça çiftinde çakışabilir: tekrarları at.
    for (auto& nbrs : g) {
        mergeSort(nbrs, [](int a, int b) { return a < b; });
        nbrs.erase(std::unique(nbrs.begin(), nbrs.end()), nbrs.end());
        nbrs.shrink_to_fit();
    }
    return g;
}

long long edgeCount(const Graph& g) {
    long long s = 0;
    for (const auto& n : g) s += static_cast<long long>(n.size());
    return s / 2;
}

int maxPressure(const std::vector<Variable>& vars) {
    std::vector<std::pair<int, int>> events;  // (zaman, +genişlik / -genişlik)
    for (const auto& v : vars)
        for (const auto& s : v.segments) {
            events.push_back({s.start, v.width});
            events.push_back({s.end, -v.width});
        }
    // Zamana göre; aynı anda önce ölenler (negatif değişim) gelir.
    mergeSort(events, [](const std::pair<int, int>& a, const std::pair<int, int>& b) {
        return a.first != b.first ? a.first < b.first : a.second < b.second;
    });
    int cur = 0, best = 0;
    for (const auto& e : events) {
        cur += e.second;
        best = std::max(best, cur);
    }
    return best;
}

std::vector<std::string> validate(const std::vector<Variable>& vars, const Allocation& a,
                                  const Graph& g) {
    std::vector<std::string> errors;
    for (size_t i = 0; i < vars.size(); ++i) {
        const auto& r = a.regs[i];
        if (r.spilled()) continue;
        if (r.count != vars[i].width || (r.count == 2 && r.reg[0] == r.reg[1]))
            errors.push_back(vars[i].name() + ": yanlış sayıda register");
        for (int j = 0; j < r.count; ++j)
            if (r.reg[j] < 0 || (a.k != kUnlimited && r.reg[j] >= a.k))
                errors.push_back(vars[i].name() + ": register sınır dışı");
    }
    for (size_t u = 0; u < g.size(); ++u) {
        const auto& ru = a.regs[u];
        if (ru.spilled()) continue;
        for (int w : g[u]) {
            if (w <= static_cast<int>(u)) continue;
            const auto& rw = a.regs[w];
            for (int x = 0; x < ru.count; ++x)
                for (int y = 0; y < rw.count; ++y)
                    if (ru.reg[x] == rw.reg[y])
                        errors.push_back("v" + std::to_string(u) + " ve v" + std::to_string(w) +
                                         " aynı anda canlı ama register paylaşıyor");
        }
    }
    return errors;
}

}  // namespace ra
