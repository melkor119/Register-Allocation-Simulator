#include "regalloc/model.hpp"

#include <set>

namespace ra {

bool Variable::overlaps(const Variable& other) const {
    const auto& a = segments;
    const auto& b = other.segments;
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i].start < b[j].end && b[j].start < a[i].end) return true;
        if (a[i].end <= b[j].end)
            ++i;
        else
            ++j;
    }
    return false;
}

int Allocation::spillCount() const {
    int c = 0;
    for (const auto& r : regs) c += r.spilled() ? 1 : 0;
    return c;
}

int Allocation::registersUsed() const {
    std::set<int> used;
    for (const auto& r : regs)
        for (int i = 0; i < r.count; ++i) used.insert(r.reg[i]);
    return static_cast<int>(used.size());
}

Allocation makeAllocation(std::string algorithm, int k, const std::vector<Variable>& vars,
                          std::vector<RegAssign> regs) {
    Allocation a;
    a.algorithm = std::move(algorithm);
    a.k = k;
    for (size_t i = 0; i < vars.size(); ++i)
        if (regs[i].spilled()) a.spillCost += vars[i].spillCost;
    a.regs = std::move(regs);
    return a;
}

}  // namespace ra
