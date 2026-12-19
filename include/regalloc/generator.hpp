// Rastgele (ama tekrarlanabilir) yaşam aralığı üreteci.
//
// Gerçek programlara benzer bir dağılım hedeflenir:
//   * Çoğu değişken kısa ömürlüdür (geçici değerler), azı uzun ömürlüdür
//     (döngü sayaçları, taban adresler).
//   * Uzun ömürlü değişkenlerin bir kısmının yaşam aralığında boşluk vardır.
//   * Spill maliyeti = kullanım sayısı × 10^döngü_derinliği (Chaitin tarzı tahmin).
//   * Değişkenlerin küçük bir kısmı iki register genişliğindedir (register çifti).
//
// Program uzunluğu n ile orantılı olduğundan ortalama register baskısı n'den
// bağımsız kalır; böylece farklı boyutlardaki örnekler karşılaştırılabilir.
#pragma once

#include <cstdint>
#include <vector>

#include "regalloc/model.hpp"

namespace ra {

struct GeneratorOptions {
    double density = 4.0;     // program uzunluğu = density × n
    double longRatio = 0.15;  // uzun ömürlü değişken oranı
    double holeRatio = 0.30;  // uzun ömürlülerden boşluk içerenlerin oranı
    double wideRatio = 0.10;  // iki register gerektiren değişken oranı
};

// n değişkenlik bir örnek üretir. Aynı (n, seed, options) her derleyicide aynı
// örneği üretir: std::*_distribution yerine kendi dağılımlarımız kullanılır.
std::vector<Variable> generate(int n, std::uint64_t seed, const GeneratorOptions& opt = {});

}  // namespace ra
