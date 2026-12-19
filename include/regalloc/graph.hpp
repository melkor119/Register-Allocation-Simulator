// Çakışma (interference) grafiği, register baskısı ve doğrulama.
//
// İki değişken aynı anda canlıysa grafikte aralarında kenar vardır; bu iki
// değişken aynı register'ı paylaşamaz. Register tahsisi bu grafiği k renkle
// boyamaya denktir.
#pragma once

#include <string>
#include <vector>

#include "regalloc/model.hpp"

namespace ra {

using Graph = std::vector<std::vector<int>>;  // komşuluk listeleri

// Süpürme doğrusu (sweep line): tüm parçalar başlangıca göre sıralanır, her yeni
// parça o anda aktif olan parçaların sahipleriyle çakışır.
// Zaman O(S log S + E), S = parça sayısı, E = kenar sayısı.
// Bellek O(S + E): parça listesi ve komşuluk listeleri.
Graph buildInterference(const std::vector<Variable>& vars);

long long edgeCount(const Graph& g);

// Herhangi bir anda canlı değişkenlerin toplam genişliğinin maksimumu. Aynı anda
// canlı değişkenler bir klik oluşturduğundan, spill olmadan gereken register
// sayısının alt sınırıdır.
int maxPressure(const std::vector<Variable>& vars);

// Atamanın geçerliliğini denetler; hata mesajlarını döndürür (boş = geçerli).
std::vector<std::string> validate(const std::vector<Variable>& vars, const Allocation& a,
                                  const Graph& g);

}  // namespace ra
