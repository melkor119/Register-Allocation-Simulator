// Temel veri yapıları: değişken (yaşam aralığı) ve tahsis sonucu.
//
// Yaşam aralıkları yarı açık [start, end) biçimindedir: `end` anında ölen bir
// değişkenin register'ı aynı anda tanımlanan başka bir değişkene verilebilir.
//
// Bir değişkenin yaşam aralığı birden fazla parçadan (segment) oluşabilir;
// parçalar arasındaki boşluklar ("lifetime hole") değişkenin canlı olmadığı
// bölgelerdir. Boşluklar çakışma grafiğini genel (aralık grafiği olmayan) bir
// grafa dönüştürür; k-renklendirmenin NP-zor olmasının sebebi budur.
#pragma once

#include <string>
#include <vector>

namespace ra {

struct Segment {
    int start;
    int end;  // dahil değil
};

struct Variable {
    int id = 0;
    std::vector<Segment> segments;  // sıralı, çakışmayan parçalar
    int width = 1;                  // 1 = tek register, 2 = register çifti
    double spillCost = 1.0;         // kullanım sayısı × 10^döngü derinliği

    int start() const { return segments.front().start; }
    int end() const { return segments.back().end; }
    std::string name() const { return "v" + std::to_string(id); }

    // İki değişken aynı anda canlı mı? (Parçalar üzerinde iki işaretçi.)
    bool overlaps(const Variable& other) const;
};

// Bir değişkene verilen register'lar. count == 0 ise değişken spill edilmiştir.
struct RegAssign {
    int count = 0;
    int reg[2] = {-1, -1};

    bool spilled() const { return count == 0; }
    static RegAssign of(int a) { return {1, {a, -1}}; }
    static RegAssign of(int a, int b) { return {2, {a, b}}; }
};

constexpr int kUnlimited = -1;  // sınırsız register

struct Allocation {
    std::string algorithm;
    int k = kUnlimited;
    std::vector<RegAssign> regs;
    double spillCost = 0.0;
    // Algoritmaya özel ek bilgiler.
    double graphMs = 0.0;     // çakışma grafiği kurulum süresi
    bool hasOptimal = false;  // backtracking: sonuç anlamlı mı
    bool optimal = false;     // backtracking: optimal olduğu kanıtlandı mı
    long long nodes = 0;      // backtracking: ziyaret edilen düğüm

    int spillCount() const;
    int registersUsed() const;
};

// regs'ten spill maliyetini hesaplayıp Allocation kurar.
Allocation makeAllocation(std::string algorithm, int k, const std::vector<Variable>& vars,
                          std::vector<RegAssign> regs);

}  // namespace ra
