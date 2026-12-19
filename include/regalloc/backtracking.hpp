// Geri izleme (backtracking) ile optimal register tahsisi.
//
// İki soru kesin olarak çözülür:
//   * backtrackingMinSpill: k register ile toplam spill maliyeti en az olan
//     atama (dal-sınır / branch & bound).
//   * backtrackingMinRegisters: hiç spill olmadan gereken en az register sayısı
//     (çakışma grafiğinin kromatik sayısı; register çiftleriyle ağırlıklı).
//
// Her değişken için seçenekler: komşularıyla çakışmayan bir register kümesi ya da
// spill. Arama uzayı (k+1)^n olduğundan yalnızca küçük örneklerde çalıştırılır;
// açgözlü yöntemlerin kalitesini ölçmek için referans görevi görür.
//
// Budamalar:
//   * Sınır: şimdiye kadarki maliyet en iyi çözümü geçemiyorsa dal kesilir.
//     Başlangıç üst sınırı açgözlü yöntemlerden gelir.
//   * Alt sınır: her program noktasında canlı değişkenler bir klik oluşturur. Bir
//     klikte register'da kalabilecek genişlik k'yı aşıyorsa fazlalık spill edilmek
//     zorundadır; en ucuz (kesirli knapsack) maliyeti bir alt sınırdır. Birbirinden
//     ayrık kliklerin sınırları toplanır: maliyet + alt sınır >= en iyi ise dal kesilir.
//   * Simetri kırma: henüz hiç kullanılmamış register'lar birbirinin aynısıdır;
//     bu yüzden yeni register gerektiğinde yalnızca sıradaki ilk boş numara denenir.
//   * Düğüm sınırı (nodeLimit) aşılırsa arama durur ve sonuç "optimal
//     kanıtlanmadı" olarak işaretlenir.
//
// Zaman: en kötü O((k+1)^n · n) (her düğümde komşu maskeleri ve alt sınır).
// Bellek: O(n) register maskesi + O(n) derinlikli özyineleme + O(n · c) klik listesi
// (c = en büyük klik). Arama uzayı üstel olsa da yalnızca o anki yol tutulur.
#pragma once

#include <vector>

#include "regalloc/graph.hpp"
#include "regalloc/model.hpp"

namespace ra {

constexpr long long kDefaultNodeLimit = 20'000'000;

// k en fazla 63 olabilir (register kümeleri 64-bit maske ile tutulur).
// initial: varsa açgözlü bir çözüm; maliyeti başlangıç üst sınırı olur ve daha
// iyisi bulunamazsa optimal çözüm olarak döndürülür.
Allocation backtrackingMinSpill(const std::vector<Variable>& vars, int k, const Graph& g,
                                const Allocation* initial = nullptr,
                                long long nodeLimit = kDefaultNodeLimit);

Allocation backtrackingMinRegisters(const std::vector<Variable>& vars, const Graph& g,
                                    const Allocation* initial = nullptr,
                                    long long nodeLimit = kDefaultNodeLimit);

}  // namespace ra
