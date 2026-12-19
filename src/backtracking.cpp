#include "regalloc/backtracking.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>

#include "regalloc/merge_sort.hpp"

namespace ra {
namespace {

using Mask = std::uint64_t;

class Search {
public:
    Search(const std::vector<Variable>& vars, const Graph& g, long long nodeLimit)
        : vars_(vars), g_(g), nodeLimit_(nodeLimit), order_(vars.size()) {
        for (size_t i = 0; i < vars.size(); ++i) order_[i] = static_cast<int>(i);
        // Başlangıca göre sıra: aynı anda canlı değişkenler art arda karar verilir,
        // böylece çakışmalar erken fark edilir ve budama güçlenir.
        mergeSort(order_, [&](int a, int b) {
            if (vars[a].start() != vars[b].start()) return vars[a].start() < vars[b].start();
            return vars[a].spillCost > vars[b].spillCost;
        });
        pos_.resize(vars.size());
        for (size_t i = 0; i < order_.size(); ++i) pos_[order_[i]] = static_cast<int>(i);
        buildCliques();
    }

    // Maliyeti upperBound'dan kesin küçük bir çözüm arar. Dönüş: çözüm bulundu mu.
    bool run(int k, double upperBound, bool allowSpill) {
        if (k > 63) throw std::invalid_argument("backtracking: k en fazla 63 olabilir");
        k_ = k;
        allowSpill_ = allowSpill;
        best_ = upperBound;
        found_ = false;
        aborted_ = false;
        masks_.assign(vars_.size(), 0);
        solve(0, 0.0, 0);
        return found_;
    }

    bool complete() const { return !aborted_; }
    long long nodes() const { return nodes_; }
    double best() const { return best_; }
    const std::vector<Mask>& bestMasks() const { return bestMasks_; }

private:
    // Her parça başlangıcında canlı olan değişkenler bir klik oluşturur. Alt sınır
    // için bu klikler bir kez hesaplanır; üyeler maliyet/genişlik oranına göre
    // artan sırada tutulur (kesirli knapsack için).
    void buildCliques() {
        std::vector<int> points;
        for (const auto& v : vars_)
            for (const auto& s : v.segments) points.push_back(s.start);
        mergeSort(points, [](int a, int b) { return a < b; });
        points.erase(std::unique(points.begin(), points.end()), points.end());
        for (int t : points) {
            std::vector<int> members;
            for (const auto& v : vars_)
                for (const auto& s : v.segments)
                    if (s.start <= t && t < s.end) {
                        members.push_back(v.id);
                        break;
                    }
            if (members.size() < 2) continue;
            mergeSort(members, [&](int a, int b) {
                return vars_[a].spillCost / vars_[a].width < vars_[b].spillCost / vars_[b].width;
            });
            cliques_.push_back(std::move(members));
        }
        mergeSort(cliques_,
                  [](const std::vector<int>& a, const std::vector<int>& b) { return a < b; });
        cliques_.erase(std::unique(cliques_.begin(), cliques_.end()), cliques_.end());
        // Ortak üyesi olmayan kliklerin alt sınırları toplanabilir: büyükten küçüğe
        // açgözlü seçimle ayrık bir klik ailesi kur.
        std::vector<int> idx(cliques_.size());
        for (size_t i = 0; i < idx.size(); ++i) idx[i] = static_cast<int>(i);
        mergeSort(idx, [&](int a, int b) { return cliques_[a].size() > cliques_[b].size(); });
        std::vector<char> used(vars_.size(), 0);
        for (int ci : idx) {
            bool disjoint = true;
            for (int v : cliques_[ci]) disjoint &= !used[v];
            if (!disjoint) continue;
            for (int v : cliques_[ci]) used[v] = 1;
            disjoint_.push_back(ci);
        }
    }

    // Tek bir klik için gereken en ucuz (kesirli) spill maliyeti; olanaksızsa sonsuz.
    double cliqueBound(const std::vector<int>& c, int i) const {
        int excess = -k_;
        for (int v : c)
            if (pos_[v] >= i || masks_[v] != 0) excess += vars_[v].width;
        if (excess <= 0) return 0.0;
        if (!allowSpill_) return std::numeric_limits<double>::infinity();
        double cost = 0.0;
        for (int v : c) {
            if (pos_[v] < i) continue;
            int take = std::min(excess, vars_[v].width);
            cost += vars_[v].spillCost * take / vars_[v].width;
            excess -= take;
            if (excess == 0) break;
        }
        return cost;
    }

    // Kalan kararlar için kabul edilebilir (iyimser) bir maliyet alt sınırı.
    // Bir klikte register'da tutulan + henüz karar verilmemiş değişkenlerin toplam
    // genişliği k'yı aşıyorsa, karar verilmemişlerden en az o fazlalık kadar
    // genişlik spill edilmelidir; bunun en ucuz (kesirli) maliyeti bir alt sınırdır.
    // Klikler örtüşebildiğinden yalnızca ortak üyesi olmayan (ayrık) kliklerin
    // sınırları toplanır; ayrık aile buildCliques()'te seçilir.
    double lowerBound(int i) const {
        double sum = 0.0;
        for (int ci : disjoint_) sum += cliqueBound(cliques_[ci], i);
        return sum;
    }

    void assign(int i, double cost, int vid, Mask bits, int newOpened) {
        masks_[vid] = bits;
        solve(i + 1, cost, newOpened);
        masks_[vid] = 0;
    }

    void solve(int i, double cost, int opened) {
        if (aborted_ || cost >= best_) return;
        if (++nodes_ > nodeLimit_) {
            aborted_ = true;
            return;
        }
        if (cost + lowerBound(i) >= best_) return;
        if (i == static_cast<int>(order_.size())) {
            best_ = cost;
            bestMasks_ = masks_;
            found_ = true;
            return;
        }
        const int vid = order_[i];
        const Variable& v = vars_[vid];
        Mask forbidden = 0;
        for (int u : g_[vid]) forbidden |= masks_[u];

        int oldFree[64];
        int nFree = 0;
        for (int r = 0; r < opened; ++r)
            if (!((forbidden >> r) & 1)) oldFree[nFree++] = r;

        // 1) Register ver: önce kullanılmış register'ları, sonra yenilerini dene.
        if (v.width == 1) {
            for (int a = 0; a < nFree; ++a) assign(i, cost, vid, Mask{1} << oldFree[a], opened);
            if (opened + 1 <= k_) assign(i, cost, vid, Mask{1} << opened, opened + 1);
        } else {
            for (int a = 0; a < nFree; ++a)
                for (int b = a + 1; b < nFree; ++b)
                    assign(i, cost, vid, (Mask{1} << oldFree[a]) | (Mask{1} << oldFree[b]),
                           opened);
            if (opened + 1 <= k_)
                for (int a = 0; a < nFree; ++a)
                    assign(i, cost, vid, (Mask{1} << oldFree[a]) | (Mask{1} << opened),
                           opened + 1);
            if (opened + 2 <= k_)
                assign(i, cost, vid, (Mask{1} << opened) | (Mask{1} << (opened + 1)),
                       opened + 2);
        }

        // 2) Spill et.
        if (allowSpill_) solve(i + 1, cost + v.spillCost, opened);
    }

    const std::vector<Variable>& vars_;
    const Graph& g_;
    long long nodeLimit_;
    std::vector<int> order_;
    std::vector<int> pos_;                    // order_ içindeki konum
    std::vector<std::vector<int>> cliques_;
    std::vector<int> disjoint_;               // birbirinden ayrık klikler
    int k_ = 0;
    bool allowSpill_ = true;
    double best_ = 0.0;
    bool found_ = false;
    bool aborted_ = false;
    long long nodes_ = 0;
    std::vector<Mask> masks_, bestMasks_;
};

std::vector<RegAssign> masksToRegs(const std::vector<Mask>& masks) {
    std::vector<RegAssign> out(masks.size());
    for (size_t i = 0; i < masks.size(); ++i)
        for (int r = 0; r < 64; ++r)
            if ((masks[i] >> r) & 1) out[i].reg[out[i].count++] = r;
    return out;
}

}  // namespace

Allocation backtrackingMinSpill(const std::vector<Variable>& vars, int k, const Graph& g,
                                const Allocation* initial, long long nodeLimit) {
    double upper;
    std::vector<RegAssign> fallback;
    if (initial) {
        upper = initial->spillCost;
        fallback = initial->regs;
    } else {
        upper = 1.0;  // hepsini spill et
        for (const auto& v : vars) upper += v.spillCost;
        fallback.assign(vars.size(), RegAssign{});
    }
    Search s(vars, g, nodeLimit);
    bool found = s.run(k, upper, true);
    Allocation a = makeAllocation("backtracking", k, vars,
                                  found ? masksToRegs(s.bestMasks()) : std::move(fallback));
    a.hasOptimal = true;
    a.optimal = s.complete();
    a.nodes = s.nodes();
    return a;
}

Allocation backtrackingMinRegisters(const std::vector<Variable>& vars, const Graph& g,
                                    const Allocation* initial, long long nodeLimit) {
    const int lower = maxPressure(vars);  // klik alt sınırı
    std::vector<RegAssign> best;
    int upper;
    if (initial) {
        best = initial->regs;
        upper = initial->registersUsed();
    } else {
        int next = 0;  // herkese ayrı register
        for (const auto& v : vars) {
            RegAssign r;
            for (int j = 0; j < v.width; ++j) r.reg[r.count++] = next++;
            best.push_back(r);
        }
        upper = next;
    }
    Search s(vars, g, nodeLimit);
    bool complete = true;
    for (int kk = lower; kk < std::min(upper, 64); ++kk) {
        if (s.run(kk, 1.0, false)) {  // maliyet 0 < 1 aranır: spill yok
            best = masksToRegs(s.bestMasks());
            break;
        }
        if (!s.complete()) {
            complete = false;
            break;
        }
    }
    Allocation a = makeAllocation("backtracking", kUnlimited, vars, std::move(best));
    a.hasOptimal = true;
    a.optimal = complete;
    a.nodes = s.nodes();
    return a;
}

}  // namespace ra
