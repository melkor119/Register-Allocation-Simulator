// 0/1 Knapsack (dinamik programlama) ile spill seçimi.
//
// Linear Scan'de register yetmediği anda o an canlı olan değişkenler (aktifler +
// yeni gelen) arasından hangilerinin register'da kalacağı seçilmelidir:
//
//     * Sırt çantası kapasitesi = k (toplam register)
//     * Eşya ağırlığı          = değişkenin genişliği (1 veya 2 register)
//     * Eşya değeri            = değişkenin spill maliyeti
//
// Register'da kalanların toplam değeri en büyüklenir; geri kalanlar spill edilir.
// Tüm genişlikler 1 olsaydı en değerli k tanesini seçmek yeterdi; register
// çiftleri (width=2) yüzünden açgözlü seçim yanılabilir, DP ise yerel olarak
// optimaldir.
//
// Zaman ve bellek: m eşya ve k kapasite için O(m · k). Eşya sayısı en fazla k+1
// olduğundan her spill kararı O(k²) zaman ve O(k²) bellek (DP tablosu) kullanır.
#pragma once

#include <vector>

#include "regalloc/model.hpp"

namespace ra {

struct KnapsackResult {
    double value = 0.0;
    std::vector<int> chosen;  // seçilen eşyaların indeksleri (artan sırada)
};

// Klasik 0/1 knapsack: dp[i][c] = ilk i eşyayla c kapasitede en büyük değer.
KnapsackResult knapsack01(const std::vector<int>& weights, const std::vector<double>& values,
                          int capacity);

// Linear Scan için spill politikası.
std::vector<int> knapsackPolicy(const std::vector<const Variable*>& active, const Variable& cur,
                                int freeRegs, int k);

// Linear Scan; spill kararları 0/1 knapsack ile verilir.
Allocation linearScanKnapsack(const std::vector<Variable>& vars, int k);

}  // namespace ra
