// Linear Scan register tahsisi (açgözlü) — Poletto & Sarkar, 1999.
//
// Aralıklar başlangıca göre merge sort ile sıralanır ve tek geçişte işlenir.
// Her aralığın başında, bitmiş aktif aralıkların register'ları serbest bırakılır.
// Yeterli register yoksa açgözlü bir kararla bir değişken bütünüyle spill edilir
// (spill-everywhere modeli).
//
// Linear Scan çakışma grafiğini kurmaz; boşluklu aralıkları tek parça
// [ilk başlangıç, son bitiş) olarak görür. Bu yüzden çok hızlıdır ama boşluklarda
// register paylaşma fırsatlarını kaçırabilir — yani yaklaşık bir çözümdür.
//
// Zaman: O(n log n) sıralama + O(n · k) tarama.
// Bellek: O(n) sıra dizisi ve register tablosu + O(k) serbest register yığını ve
// aktif liste, yani O(n + k).
#pragma once

#include <functional>
#include <string>
#include <vector>

#include "regalloc/model.hpp"

namespace ra {

// Register yetmediğinde çağrılır: spill edilecek değişkenlerin id'lerini döndürür.
// Dönüş cur.id'yi içeriyorsa yalnızca yeni değişken spill edilir.
using SpillPolicy = std::function<std::vector<int>(
    const std::vector<const Variable*>& active, const Variable& cur, int freeRegs, int k)>;

// Klasik sezgisel: en geç biten aralıkları spill et. En uzağa kadar yaşayan
// değişken register'ı en uzun süre işgal edecek olandır. Yeni aralıktan daha geç
// biten aktiflerden yeterli register boşaltılamıyorsa yeni aralık spill edilir.
std::vector<int> furthestEndPolicy(const std::vector<const Variable*>& active,
                                   const Variable& cur, int freeRegs, int k);

// k == kUnlimited ise spill olmaz; kaç register gerektiği ölçülür.
Allocation linearScan(const std::vector<Variable>& vars, int k,
                      const SpillPolicy& policy = furthestEndPolicy,
                      const std::string& name = "linear_scan");

}  // namespace ra
