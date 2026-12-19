// Welsh-Powell açgözlü graf boyama.
//
// Düğümler (değişkenler) dereceye göre azalan sırada (merge sort ile) dizilir;
// her düğüme komşularının kullanmadığı en küçük numaralı register(lar) verilir.
// Klasik "renk renk dolaş" anlatımıyla bu "sırayla en küçük uygun renk" anlatımı
// aynı sıralamada aynı boyamayı üretir; ikincisi register çiftlerini (width=2)
// doğal biçimde desteklediği için tercih edildi.
//
// Çakışma grafiğinin kendisiyle çalıştığından Linear Scan'in aksine yaşam
// aralığındaki boşlukları görür ve o bölgelerde register paylaştırabilir.
// Bedeli grafiği kurmanın zamanı ve belleğidir.
//
// k register yetmediğinde uygun register bulunamayan değişken spill edilir.
// Zaman: O(V log V + E + V·k), grafik kurulumu hariç.
// Bellek: O(V + E) çakışma grafiği + O(V) sıra dizisi ve register tablosu + O(k)
// işaret dizisi.
#pragma once

#include <vector>

#include "regalloc/graph.hpp"
#include "regalloc/model.hpp"

namespace ra {

// Grafiği kendisi kurar (süre ölçümü adil olsun diye); kurulum süresi graphMs'e yazılır.
Allocation welshPowell(const std::vector<Variable>& vars, int k);

// Hazır grafikle çalışır.
Allocation welshPowell(const std::vector<Variable>& vars, int k, const Graph& g);

}  // namespace ra
