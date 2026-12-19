#include "regalloc/knapsack.hpp"

#include <algorithm>

#include "regalloc/linear_scan.hpp"

namespace ra {

KnapsackResult knapsack01(const std::vector<int>& weights, const std::vector<double>& values,
                          int capacity) {
    const int n = static_cast<int>(weights.size());
    std::vector<std::vector<double>> dp(n + 1, std::vector<double>(capacity + 1, 0.0));
    for (int i = 1; i <= n; ++i) {
        const int w = weights[i - 1];
        const double val = values[i - 1];
        for (int c = 0; c <= capacity; ++c) {
            dp[i][c] = dp[i - 1][c];  // i. eşyayı alma
            if (w <= c && dp[i - 1][c - w] + val > dp[i][c]) dp[i][c] = dp[i - 1][c - w] + val;
        }
    }
    // Tablodan geriye doğru seçimleri çıkar.
    KnapsackResult res;
    res.value = dp[n][capacity];
    int c = capacity;
    for (int i = n; i >= 1; --i) {
        if (dp[i][c] != dp[i - 1][c]) {
            res.chosen.push_back(i - 1);
            c -= weights[i - 1];
        }
    }
    std::reverse(res.chosen.begin(), res.chosen.end());
    return res;
}

// Değer olarak amaç fonksiyonunun kendisi, yani spill maliyeti kullanılır:
// register'da tutulanların toplam maliyeti en büyükse spill edilenlerinki en küçüktür.
std::vector<int> knapsackPolicy(const std::vector<const Variable*>& active, const Variable& cur,
                                int /*freeRegs*/, int k) {
    std::vector<const Variable*> cand(active);
    cand.push_back(&cur);
    std::vector<int> weights;
    std::vector<double> values;
    for (const Variable* v : cand) {
        weights.push_back(v->width);
        values.push_back(v->spillCost);
    }
    // Serbest register'lar + aktiflerin tuttukları = k: kapasite tüm register dosyası.
    KnapsackResult res = knapsack01(weights, values, k);
    std::vector<char> keep(cand.size(), 0);
    for (int i : res.chosen) keep[i] = 1;
    std::vector<int> victims;
    for (size_t i = 0; i < cand.size(); ++i)
        if (!keep[i]) victims.push_back(cand[i]->id);
    return victims;
}

Allocation linearScanKnapsack(const std::vector<Variable>& vars, int k) {
    return linearScan(vars, k, knapsackPolicy, "linear_scan_knapsack");
}

}  // namespace ra
