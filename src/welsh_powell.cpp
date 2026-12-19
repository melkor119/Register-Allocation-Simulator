#include "regalloc/welsh_powell.hpp"

#include <chrono>
#include <utility>

#include "regalloc/merge_sort.hpp"

namespace ra {

Allocation welshPowell(const std::vector<Variable>& vars, int k) {
    auto t0 = std::chrono::steady_clock::now();
    Graph g = buildInterference(vars);
    double graphMs =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    Allocation a = welshPowell(vars, k, g);
    a.graphMs = graphMs;
    return a;
}

Allocation welshPowell(const std::vector<Variable>& vars, int k, const Graph& g) {
    const int n = static_cast<int>(vars.size());
    std::vector<int> order(n);
    for (int i = 0; i < n; ++i) order[i] = i;
    // Derece azalan; eşitlikte spill maliyeti yüksek olan önce renk alsın.
    mergeSort(order, [&](int a, int b) {
        if (g[a].size() != g[b].size()) return g[a].size() > g[b].size();
        return vars[a].spillCost > vars[b].spillCost;
    });

    std::vector<RegAssign> regs(n);
    // taken[r] == stamp  <=>  r bu düğümün bir komşusunda kullanılıyor.
    std::vector<int> taken;
    int stamp = 0;
    for (int v : order) {
        ++stamp;
        for (int w : g[v])
            for (int j = 0; j < regs[w].count; ++j) {
                int r = regs[w].reg[j];
                if (r >= static_cast<int>(taken.size())) taken.resize(r + 1, 0);
                taken[r] = stamp;
            }
        const int width = vars[v].width;
        RegAssign chosen;
        for (int r = 0; chosen.count < width && (k == kUnlimited || r < k); ++r) {
            bool busy = r < static_cast<int>(taken.size()) && taken[r] == stamp;
            if (!busy) chosen.reg[chosen.count++] = r;
        }
        if (chosen.count == width) regs[v] = chosen;  // aksi halde spill
    }
    return makeAllocation("welsh_powell", k, vars, std::move(regs));
}

}  // namespace ra
