// Deneyler: algoritmaları çalıştırır, ölçer ve CSV'ye yazar.
//
// Ölçülenler:
//   * registers_used — kullanılan farklı fiziksel register sayısı
//   * spill_count / spill_cost — spill edilen değişken sayısı ve toplam maliyeti
//   * time_ms — çalışma süresi (Welsh-Powell için çakışma grafiği kurulumu dahil;
//     ayrıca graph_ms sütununda). Kısa süren çalıştırmalar en az 50 ms dolana kadar
//     tekrarlanıp ortalanır.
//   * peak_kb — heap'te ayrılan en yüksek ek bellek (girdi hariç; memtrack ile)
#pragma once

#include <cstdint>
#include <ostream>
#include <string>
#include <vector>

namespace ra {

struct Row {
    std::string experiment;
    int n = 0;
    int k = 0;  // kUnlimited = sınırsız
    std::uint64_t seed = 0;
    std::string algorithm;
    int registersUsed = 0;
    int spillCount = 0;
    double spillCost = 0.0;
    double timeMs = 0.0;
    double graphMs = 0.0;
    double peakKb = 0.0;
    int maxPressure = 0;
    long long edges = 0;
    std::string optimal;  // "True" / "False" / "" (backtracking dışında)
    long long nodes = 0;
    bool valid = false;
};

struct LargeConfig {
    std::vector<int> sizes{100, 500, 1000, 2500, 5000, 10000, 25000, 50000};
    std::vector<int> ks{-1, 8, 16};  // -1 = sınırsız
    int seeds = 3;
};

struct SmallConfig {
    std::vector<int> sizes{10, 15, 20, 25, 30, 35};
    std::vector<int> ks{-1, 3, 4};
    int seeds = 10;
    long long nodeLimit = 100'000'000;
};

// 100-50.000 aralık: Linear Scan, Linear Scan + Knapsack, Welsh-Powell.
std::vector<Row> runLarge(const LargeConfig& cfg, std::ostream* log);

// Küçük örnekler: açgözlü yöntemler + optimal referans (backtracking).
std::vector<Row> runSmall(const SmallConfig& cfg, std::ostream* log);

void writeCsv(const std::vector<Row>& rows, const std::string& path);

}  // namespace ra
