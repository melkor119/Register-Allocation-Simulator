#include "regalloc/linear_scan.hpp"

#include <algorithm>
#include <functional>
#include <queue>
#include <utility>

#include "regalloc/merge_sort.hpp"

namespace ra {

std::vector<int> furthestEndPolicy(const std::vector<const Variable*>& active,
                                   const Variable& cur, int freeRegs, int /*k*/) {
    std::vector<const Variable*> byEnd(active);
    std::sort(byEnd.begin(), byEnd.end(),
              [](const Variable* a, const Variable* b) { return a->end() > b->end(); });
    int need = cur.width - freeRegs;
    std::vector<int> victims;
    for (const Variable* v : byEnd) {
        if (need <= 0 || v->end() <= cur.end()) break;
        victims.push_back(v->id);
        need -= v->width;
    }
    if (need > 0) return {cur.id};
    return victims;
}

Allocation linearScan(const std::vector<Variable>& vars, int k, const SpillPolicy& policy,
                      const std::string& name) {
    const int n = static_cast<int>(vars.size());
    std::vector<int> order(n);
    for (int i = 0; i < n; ++i) order[i] = i;
    mergeSort(order, [&](int a, int b) { return vars[a].start() < vars[b].start(); });

    std::vector<RegAssign> regs(n);
    std::priority_queue<int, std::vector<int>, std::greater<int>> freeRegs;  // en küçük önce
    if (k != kUnlimited)
        for (int r = 0; r < k; ++r) freeRegs.push(r);
    int nextReg = 0;                            // sınırsız modda yeni register
    std::vector<std::pair<int, int>> active;   // (end, id), bitişe göre sıralı

    auto release = [&](int id) {
        for (int j = 0; j < regs[id].count; ++j) freeRegs.push(regs[id].reg[j]);
    };

    std::vector<const Variable*> actVars;
    for (int id : order) {
        const Variable& cur = vars[id];
        // 1) Süresi dolanları serbest bırak.
        size_t expired = 0;
        while (expired < active.size() && active[expired].first <= cur.start())
            release(active[expired++].second);
        active.erase(active.begin(), active.begin() + static_cast<std::ptrdiff_t>(expired));

        // 2) Yer yoksa spill kararı.
        if (k != kUnlimited && static_cast<int>(freeRegs.size()) < cur.width) {
            actVars.clear();
            for (const auto& a : active) actVars.push_back(&vars[a.second]);
            std::vector<int> victims = policy(actVars, cur, static_cast<int>(freeRegs.size()), k);
            if (std::find(victims.begin(), victims.end(), cur.id) != victims.end())
                continue;  // yeni aralık spill edildi; aktifler yerinde kalır
            for (int v : victims) {
                active.erase(std::find(active.begin(), active.end(),
                                       std::make_pair(vars[v].end(), v)));
                release(v);
                regs[v] = RegAssign{};
            }
        }

        // 3) Register ata (en küçük numaralılar tercih edilir).
        if (k == kUnlimited)
            while (static_cast<int>(freeRegs.size()) < cur.width) freeRegs.push(nextReg++);
        RegAssign r;
        r.count = cur.width;
        for (int j = 0; j < cur.width; ++j) {
            r.reg[j] = freeRegs.top();
            freeRegs.pop();
        }
        regs[id] = r;
        auto entry = std::make_pair(cur.end(), cur.id);
        active.insert(std::upper_bound(active.begin(), active.end(), entry), entry);
    }
    return makeAllocation(name, k, vars, std::move(regs));
}

}  // namespace ra
