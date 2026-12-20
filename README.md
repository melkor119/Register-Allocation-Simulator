# Register Allocation Simulator (C++)

Derleyicilerde **register tahsisi** (register allocation) problemini dört farklı
algoritma tasarım yaklaşımıyla çözen ve karşılaştıran bir C++17 simülatörü.

## Problem

Bir programdaki her değişkenin bir **yaşam aralığı** vardır: tanımlandığı andan son
kullanıldığı ana kadar. Bu aralıklar sınırlı sayıdaki (k adet) CPU register'ına
yerleştirilir.

* Aynı anda canlı olan iki değişken aynı register'ı paylaşamaz.
* Register'a sığmayan değişkenler belleğe taşınır (**spill**); her spill, belleğe
  yazma/okuma komutları yüzünden bir maliyet doğurur.
* Amaç: spill sayısını ve toplam spill maliyetini en aza indirmek.

Değişkenler düğüm, "aynı anda canlı" ilişkisi kenar olursa **çakışma grafiği**
(interference graph) elde edilir. Register tahsisi bu grafiği k renkle boyamaya
denktir; genel graflarda k-boyama **NP-zordur** (Chaitin, 1981).

> **Not — neden boşluklu aralıklar?** Her değişken tek parça bir aralık olsaydı
> çakışma grafiği bir *aralık grafiği* olurdu; aralık grafikleri mükemmel graflardır ve
> optimal boyanmaları polinom zamanlıdır (gereken register sayısı = en yüksek register
> baskısı). Gerçek derleyicilerde ise bir değişkenin yaşam aralığında **boşluklar**
> (lifetime holes) olur: değişken bir süre ölü olup sonra tekrar canlanır. Boşluklar
> grafiği genel bir grafa dönüştürür ve problemi gerçekten zorlaştırır. Bu yüzden
> üreteç değişkenlerin bir kısmına boşluk ekler.

### Model

| Kavram | Bu projedeki karşılığı |
|---|---|
| Yaşam aralığı | Bir veya birkaç yarı açık `[start, end)` parçası |
| Genişlik | 1 veya 2 register (ör. 32-bit makinede 64-bit değer → register çifti) |
| Spill maliyeti | `kullanım sayısı × 10^döngü derinliği` (Chaitin tarzı tahmin) |
| Spill modeli | *spill-everywhere*: spill edilen değişken ömrü boyunca bellekte yaşar |

## Algoritmalar ve tasarım yaklaşımları

| Algoritma | Yaklaşım | Görevi | Zaman | Ek bellek | Dosya |
|---|---|---|---|---|---|
| **Merge Sort** | Böl ve yönet | Aralıkları başlangıca, düğümleri dereceye göre sıralar | O(n log n) | O(n) | [merge_sort.hpp](include/regalloc/merge_sort.hpp) |
| **Linear Scan** | Açgözlü | Sıralı aralıkları tek geçişte register'lara atar; yer yoksa en geç biteni spill eder | O(n log n + n·k) | O(n + k) | [linear_scan.cpp](src/linear_scan.cpp) |
| **Welsh-Powell** | Açgözlü | Çakışma grafiğini derece sırasıyla boyar; uygun renk yoksa spill | O(V log V + E + V·k) + grafik kurulumu | O(V + E) | [welsh_powell.cpp](src/welsh_powell.cpp) |
| **Backtracking** | Geri izleme (dal-sınır) | Küçük örneklerde optimal çözümü bulur; açgözlülerin kalitesini ölçmek için referans | Üstel, O((k+1)^n) | O(n · c) | [backtracking.cpp](src/backtracking.cpp) |
| **0/1 Knapsack** | Dinamik programlama | Register yetmediğinde hangi değişkenlerin register'da kalacağını seçer | Karar başına O(k²) | Karar başına O(k²) | [knapsack.cpp](src/knapsack.cpp) |

n = V = değişken sayısı, E = çakışma kenarı sayısı, S = yaşam aralığı parçası sayısı,
k = register sayısı, c = en büyük klik (aynı anda canlı değişken) sayısı.
"Ek bellek" girdinin kendisini saymaz.

**Bellek karmaşıklığının ayrıntısı:**

* **Merge Sort:** O(n) boyutunda tek bir yardımcı dizi + O(log n) özyineleme yığını.
* **Çakışma grafiği:** O(S + E) — parça listesi ve komşuluk listeleri; aktif parça
  yığını en fazla en yüksek register baskısı kadardır.
* **Linear Scan:** O(n) sıra dizisi ve register tablosu + O(k) serbest register yığını
  ve aktif liste. Ölçülen değer bununla uyumlu: n = 50.000'de ~0,8 MB.
* **Welsh-Powell:** O(V + E) çakışma grafiği + O(V) sıra dizisi ve register tablosu +
  O(k) "kullanılan register" işaret dizisi. Linear Scan'den fazla bellek kullanmasının
  sebebi grafiktir (n = 50.000'de ~4,4 MB).
* **Backtracking:** O(n) register maskesi + O(n) derinlikli özyineleme + alt sınır için
  O(n · c) klik listesi (c ≤ n olduğundan en kötü O(n²)). Arama uzayı üstel olsa da
  bellek polinomdur: yalnızca o anki yol tutulur.
* **0/1 Knapsack:** Her spill kararında (k+2) × (k+1) boyutlu DP tablosu, yani O(k²);
  karar bitince serbest bırakılır. Linear Scan + Knapsack toplamda O(n + k²).

Register atamasını **üç farklı yöntem** yapar (Linear Scan, Welsh-Powell,
Backtracking); Knapsack, Linear Scan'in spill kararını değiştiren dördüncü bir
varyant (`Linear Scan + Knapsack`) üretir. Böylece aynı alt problem farklı tasarım
yaklaşımlarıyla çözülmüş olur.

Ayrıntılar:

* **Linear Scan** (Poletto & Sarkar, 1999) çakışma grafiğini hiç kurmaz, boşluklu
  aralıkları tek parça `[ilk başlangıç, son bitiş)` olarak görür. Çok hızlı ve az
  bellekli, ama boşluklardaki paylaşım fırsatlarını kaçırır ve spill kararında
  maliyete bakmaz. Spill kararı değiştirilebilir bir politika (`SpillPolicy`) olarak
  yazıldı; Knapsack varyantı bu noktadan takılır.
* **Welsh-Powell** düğümleri derece azalan sırada dizip her birine komşularının
  kullanmadığı en küçük register'ı verir (klasik "renk renk dolaş" anlatımıyla aynı
  boyamayı üretir). Grafiği gördüğü için boşluklardan yararlanır; bedeli grafiğin
  kurulum zamanı ve belleğidir.
* **Backtracking** her değişken için "uygun bir register kümesi" ya da "spill"
  seçeneklerini dener. Register kümeleri 64-bit maskelerle tutulur. Budamalar:
  1. açgözlü sonuç başlangıç üst sınırıdır;
  2. **alt sınır:** her program noktasında canlı değişkenler bir kliktir; bir klikte
     register'da kalabilecek genişlik k'yı aşıyorsa fazlalığın en ucuz (kesirli
     knapsack) spill maliyeti bir alt sınırdır. Birbirinden ayrık kliklerin sınırları
     toplanır ve `maliyet + alt sınır ≥ en iyi` olan dal kesilir;
  3. simetri kırma — hiç kullanılmamış register'lar birbirinin aynısı olduğundan
     yalnızca sıradaki ilk yeni register denenir;
  4. düğüm sınırı aşılırsa sonuç "optimal kanıtlanmadı" diye işaretlenir.

  İki soruyu yanıtlar: k register ile en az spill maliyeti ve spill'siz gereken en az
  register sayısı.
* **0/1 Knapsack**: register yetmediği anda o an canlı değişkenler eşya, register
  sayısı k kapasite, genişlik ağırlık, spill maliyeti değerdir. Register'da kalanların
  değeri en büyüklenir, kalanlar spill edilir. Register çiftleri yüzünden açgözlü seçim
  yanılabilir; DP yerel olarak optimaldir.

## Kullanılan hazır fonksiyonlar ve gerekçeleri

Algoritmaların temel mantığı projede kodlandı: merge sort, çakışma grafiğini kuran
süpürme, Linear Scan ve spill politikaları, Welsh-Powell, backtracking ve alt sınırı,
knapsack DP tablosu ve seçimlerin geri çıkarılması, atama doğrulayıcı, bellek ölçümü ve
test çatısı. **Bütün sıralamalar projenin kendi merge sort'uyla yapılır; `std::sort`
kullanılmaz.** Standart kütüphaneden kalanlar yalnızca veri yapısı, küçük yardımcı
işlem ya da giriş/çıkış içindir:

| Hazır öğe | Nerede | Ne için | Gerekçe |
|---|---|---|---|
| `std::priority_queue` (ikili yığın) | linear_scan.cpp | Serbest register'lardan en küçük numaralıyı O(log k)'da almak | Yığın, karşılaştırılan algoritmalardan biri değil, yardımcı veri yapısı. Standart ikili yığın; boyutu en fazla k. |
| `std::push_heap` / `std::pop_heap` | graph.cpp | Süpürmede aktif parçaları bitişe göre tutmak | Aynı yığın; aktif parçaların hepsini gezmek gerektiği için `priority_queue` yerine `vector` üzerinde kullanıldı. |
| `std::upper_bound` (ikili arama) | linear_scan.cpp | Aktif listeye bitiş sırasını bozmadan ekleme yeri bulmak | O(log k) ikili arama; liste en fazla k elemanlı. |
| `std::unique` | graph.cpp, backtracking.cpp | Sıralanmış listedeki tekrarları silmek | Tek geçişlik O(n) yardımcı işlem; sıralama merge sort ile yapılır. |
| `std::find` | linear_scan.cpp, generator.cpp | Çok küçük listelerde doğrusal arama (en fazla k+1 ya da 4 eleman) | O(n) doğrusal arama, ek bir mantık taşımaz. |
| `std::reverse` | knapsack.cpp | DP tablosundan geriye doğru çıkarılan seçimleri artan sıraya çevirmek | O(m) yardımcı işlem. |
| `std::min`, `std::max` | çeşitli | İki değerden küçüğü/büyüğü | Önemsiz. |
| `std::vector`, `std::string`, `std::pair`, `std::function` | her yerde | Dinamik dizi, metin, ikili, değiştirilebilir spill politikası | Temel kaplar; algoritma değildir. |
| `std::mt19937_64` | generator.cpp | Rastgele sayı üreteci | Çıktısı C++ standardıyla sabitlenmiştir, bu yüzden test verisi her derleyicide aynıdır. Tekdüze ve üstel dağılımlar ise elle yazıldı: `std::*_distribution` sınıflarının sonucu derleyiciye göre değişebilir. |
| `std::log`, `std::pow` | generator.cpp | Üstel dağılım ve `10^derinlik` | Matematik fonksiyonları. |
| `std::chrono::steady_clock` | benchmark.cpp, welsh_powell.cpp | Süre ölçümü | Monoton (geri gitmeyen) saat. |
| `std::malloc` / `std::free` | memtrack.cpp | Bellek ölçümü için değiştirilen `operator new/delete`'in altındaki ham ayırma | `operator new`'in içinde yeniden `new` çağrılamaz. |
| `std::filesystem`, `std::ofstream`, `printf` | benchmark.cpp, main.cpp | CSV yazma ve ekran çıktısı | Giriş/çıkış. |
| matplotlib (Python) | scripts/plot_results.py | CSV'lerden grafik çizmek | C++ standart kütüphanesinde grafik yoktur. Betik yalnızca C++ programının ürettiği sonuçları çizer; hiçbir algoritmayı içermez. |

Birim testleri için de hazır bir test kütüphanesi (ör. GoogleTest) kullanılmadı;
[tests/test_main.hpp](tests/test_main.hpp) içindeki küçük test çatısı projede yazıldı.

## Deney düzeni

* **Büyük deney:** n = 100, 500, 1.000, 2.500, 5.000, 10.000, 25.000, 50.000 aralık;
  k = sınırsız, 8, 16; her boyut için 3 farklı tohum (sonuçlar ortalanır).
  Backtracking burada çalıştırılmaz.
* **Küçük deney:** n = 10, 15, 20, 25, 30, 35; k = sınırsız, 3, 4; 10 tohum.
  Backtracking optimal referans olarak çalışır (düğüm sınırı 100 milyon).
* **Ölçülenler:** kullanılan register sayısı, spill sayısı, spill maliyeti, süre ve
  bellek.
  * Süre `std::chrono::steady_clock` ile ölçülür; tek çalıştırma 50 ms'den kısa
    sürüyorsa toplam 50 ms dolana kadar tekrarlanıp ortalaması alınır.
  * Bellek, global `operator new/delete` değiştirilerek ([memtrack.cpp](src/memtrack.cpp))
    ayrı bir çalıştırmada ölçülür: girdi dışındaki en yüksek ek heap kullanımı.
  * Welsh-Powell'in süresine çakışma grafiğinin kurulumu dahildir (ayrıca `graph_ms`).
* Her atama bir doğrulayıcıdan geçer (çakışan iki değişken aynı register'ı
  paylaşmıyor mu, genişlik ve k sınırı tutuyor mu); CSV'deki `valid` sütunu.
* Üreteç: program uzunluğu 4n olduğundan ortalama register baskısı n'den bağımsızdır;
  aralıkların %85'i kısa (üstel dağılım, ort. ~8), %15'i uzun (20-200); uzunların
  %30'unda 1-2 boşluk; değişkenlerin %10'u register çifti. Rastgelelik `mt19937_64`
  ve kendi dağılım fonksiyonlarıyla üretilir, böylece her derleyicide aynı örnekler
  çıkar.

## Sonuçlar

Ham veriler [results/large.csv](results/large.csv) ve [results/small.csv](results/small.csv)
dosyalarında, tablo hâli [results/summary.md](results/summary.md) dosyasındadır.
852 atamanın hepsi doğrulayıcıdan geçti. (MSVC 2022, Release, Windows 11; süreler
makineye göre değişir, oranlar anlamlıdır.)

### n = 50.000, 3 tohum ortalaması

| k | Algoritma | Register | Spill sayısı | Spill maliyeti | Süre (ms) | Bellek (KB) |
|---|---|---:|---:|---:|---:|---:|
| ∞ | Linear Scan | 20,3 | 0 | 0 | **14** | **782** |
| ∞ | Welsh-Powell | **19,3** | 0 | 0 | 65 | 4.425 |
| 8 | Linear Scan | 8 | **3.042** | 188.336 | **13** | **782** |
| 8 | Linear Scan + Knapsack | 8 | 5.157 | **18.924** | 24 | 783 |
| 8 | Welsh-Powell | 8 | 8.118 | 413.106 | 53 | 4.425 |
| 16 | Linear Scan | 16 | 49 | 2.994 | **11** | **782** |
| 16 | Linear Scan + Knapsack | 16 | 51 | **98** | 12 | 785 |
| 16 | Welsh-Powell | 16 | **34** | 1.739 | 58 | 4.425 |

![Çalışma süresi](results/plots/time.png)
![Bellek](results/plots/memory.png)
![Spill sayısı](results/plots/spill_count.png)
![Spill maliyeti](results/plots/spill_cost.png)
![Sınırsız k'da register sayısı](results/plots/registers_unlimited.png)

### Teorik ve deneysel karmaşıklık

Ölçülen büyümenin Big-O beklentisiyle karşılaştırması (n = 1.000–50.000; daha küçük
n'lerde sabit maliyetler baskın olduğu için dışarıda bırakıldı). **Artış**, n = 50.000
değerinin n = 1.000 değerine oranıdır (n 50 kat büyüyor). **Üs**, log-log grafikte en
küçük kareler eğimidir: 1,00 doğrusal büyüme demektir; n log n bu aralıkta ~1,11
eğimine karşılık gelir.

| Algoritma | k | Teorik zaman | Süre artışı | Süre üssü | Teorik bellek | Bellek artışı | Bellek üssü |
|---|---|---|---:|---:|---|---:|---:|
| *referans: n* | | O(n) | 50× | 1,00 | O(n) | 50× | 1,00 |
| *referans: n log n* | | O(n log n) | 78× | 1,11 | | | |
| Linear Scan | ∞ | O(n log n + n·k) | 105× | 1,19 | O(n + k) | 49× | 1,00 |
| Linear Scan | 8 | O(n log n + n·k) | 97× | 1,15 | O(n + k) | 49× | 0,99 |
| Linear Scan | 16 | O(n log n + n·k) | 96× | 1,16 | O(n + k) | 49× | 1,00 |
| Linear Scan + Knapsack | 8 | O(n log n + n·k²) | 74× | 1,08 | O(n + k²) | 46× | 0,98 |
| Linear Scan + Knapsack | 16 | O(n log n + n·k²) | 100× | 1,17 | O(n + k²) | 49× | 0,99 |
| Welsh-Powell | ∞ | O(S log S + E + V·k) | 56× | 1,03 | O(V + E) | 49× | 0,99 |
| Welsh-Powell | 8 | O(S log S + E + V·k) | 52× | 1,00 | O(V + E) | 49× | 0,99 |
| Welsh-Powell | 16 | O(S log S + E + V·k) | 56× | 1,04 | O(V + E) | 49× | 0,99 |

* **Bellek teoriyle birebir uyuşuyor:** bütün üsler ~1,00. Welsh-Powell'in O(V + E)
  belleği de burada doğrusal büyüyor, çünkü üreteç register baskısını n'den bağımsız
  tuttuğu için kenar sayısı da doğrusal artıyor (E: 4.962 → 261.955, 53×, üs 1,01).
  Fark sabit çarpanda: Welsh-Powell aynı n için ~5,7 kat fazla bellek kullanıyor.
* **Welsh-Powell'in süresi neredeyse doğrusal (üs 1,00–1,04).** Süreye en çok giren
  grafik kurulumunun E terimi doğrusal; parçaları sıralamanın log n çarpanı bu aralıkta
  belirgin bir fark yaratmıyor. Bu, O(S log S + E) ile tutarlı.
* **Linear Scan n log n'den biraz hızlı büyüyor (üs 1,15–1,19, beklenen ~1,11).** k sabit
  olduğu için O(n · k) terimi doğrusal; aradaki fark büyük olasılıkla bellek hiyerarşisinden
  kaynaklanıyor. n = 1.000'de bütün veri işlemci önbelleğine sığıyor; n = 50.000'de ise
  her değişkenin parça listesi ayrı bir heap bloğunda olduğundan önbellek kaçırmaları
  artıyor. Bu bir açıklama denemesidir, ayrıca ölçülmedi.
* **Linear Scan + Knapsack:** knapsack yalnızca spill anında çalışır ve spill sayısı n ile
  doğrusal artar; k sabit olduğundan karar başına O(k²) maliyet toplam büyümeyi
  değiştirmiyor (üs 1,08–1,17).

### Küçük örnekler: optimal çözüme göre kalite

Oran = açgözlü yöntemin toplam spill maliyeti / backtracking'in optimal maliyeti
(1,00 = optimal). Yalnızca optimalliği kanıtlanmış örnekler sayılır: k'lı 120
örneğin 115'inde backtracking optimalliği kanıtladı; düğüm sınırına takılan 5 örnek
n = 30-35'tedir (bkz. summary.md).

| k | n | Linear Scan | LS + Knapsack | Welsh-Powell |
|---|---:|---:|---:|---:|
| 3 | 10 | 7,92 | **1,01** | 6,70 |
| 3 | 20 | 6,39 | **1,21** | 11,51 |
| 3 | 30 | 4,12 | **1,31** | 9,97 |
| 4 | 10 | 7,53 | **1,11** | 1,53 |
| 4 | 20 | 10,25 | **1,53** | 9,42 |
| 4 | 30 | 7,55 | **1,28** | 17,84 |

Spill'siz gereken register sayısında Welsh-Powell 60 küçük örneğin **60'ında** optimal
değeri buldu; Linear Scan 45'inde.

![Optimal çözüme oran](results/plots/quality_vs_optimal.png)
![Küçük örneklerde süre](results/plots/time_small.png)

### Yorum

1. **Hız ve bellek: Linear Scan.** Grafik kurmadığı için Welsh-Powell'den 4-5 kat hızlı
   ve ~5,7 kat az bellek kullanıyor (50.000 aralıkta 0,8 MB'a karşı 4,4 MB). Welsh-Powell'in
   süresinin %75'i çakışma grafiğinin kurulumu; bellek farkı da grafiğin O(V + E)
   boyutundan geliyor. Üç yöntem de pratikte n log n gibi büyüyor.
2. **Register sayısı: Welsh-Powell.** Grafiği gördüğü için yaşam aralığındaki boşluklarda
   register paylaştırabiliyor; sınırsız k'da Linear Scan'den 1 register az kullanıyor ve
   küçük örneklerin hepsinde optimale ulaştı. Linear Scan boşlukları göremediği için
   örneklerin dörtte birinde optimalden fazla register kullandı.
3. **Spill maliyeti: Knapsack.** Linear Scan'in "en geç biteni spill et" kuralı maliyete
   bakmaz; Welsh-Powell de spill kararını yalnızca dereceye göre verir. Knapsack ile
   spill kararı maliyete göre verilince toplam maliyet k=8'de 10 kat, k=16'da 30 kat
   düştü. Bedeli daha **fazla sayıda** (ama ucuz) değişkenin spill edilmesi: spill sayısını
   ve spill maliyetini aynı anda en aza indiren tek bir yöntem yok. En az spill sayısı
   k=8'de Linear Scan'de, k=16'da Welsh-Powell'de.
4. **Backtracking kesin ama üstel.** Ortalama süre n=10'da mikrosaniyeler düzeyindeyken
   n=35'te ~0,7 s'ye (en kötü 3,4 s) çıkıyor ve bazı örneklerde 100 milyon düğüm sınırı
   aşılıyor. Bu yüzden yalnızca küçük örneklerde referans olarak kullanılabiliyor. Bu
   referansa göre en iyi açgözlü yöntem Linear Scan + Knapsack (optimalin 1,01-2,07
   katı); düz Linear Scan (4,1-21 katı) ve Welsh-Powell (1,5-26 katı) k küçükken çok
   daha pahalı spill kararları veriyor.

## Derleme ve kullanım

C++17 derleyicisi ve CMake 3.16+ gerekir. Yalnızca standart C++17 kullanılır; MSVC 2022 (Windows) ile derlenip denendi.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Uygulama (`build/regalloc` ya da Visual Studio'da `build/Release/regalloc.exe`):

```
regalloc demo                      # küçük bir örneği zaman çizelgesiyle göster
regalloc large                     # büyük deney  -> results/large.csv
regalloc small                     # küçük deney  -> results/small.csv
regalloc all --quick               # ikisinin hızlı bir denemesi
regalloc large --sizes 1000,5000 --seeds 2 --out sonuc
regalloc test                      # 18 birim testini çalıştır
regalloc test knapsack             # yalnızca adında "knapsack" geçen testler
regalloc test --list               # test adlarını listele
```

Argümansız çalıştırılırsa (ör. `regalloc.exe`'ye çift tıklanınca) etkileşimli oturum
açılır: program kendini tanıtır ve `regalloc>` istemiyle komut bekler. Yukarıdaki
komutlar başlarına `regalloc` yazmadan girilir; `yardım` komut listesini gösterir,
pencere `çık` yazılana kadar açık kalır. Türkçe karakterleri okuyamayan konsollar
için `yardim`, `cik`, `help` ve `exit` de kabul edilir.

```
regalloc> test merge
[ OK ] merge_sort_matches_std_sort
[ OK ] merge_sort_is_stable
[ OK ] merge_sort_sorts_intervals_by_start
3 test, 0 başarısız

regalloc> demo --k 4
regalloc> çık
```

Grafikler ve özet tablo (Python + matplotlib):

```
pip install -r scripts/requirements.txt
python scripts/plot_results.py     # -> results/plots/*.png, results/summary.md
```

## Proje yapısı

```
CMakeLists.txt
include/regalloc/
  model.hpp            Variable (yaşam aralığı), RegAssign, Allocation
  generator.hpp        tekrarlanabilir rastgele örnek üreteci
  merge_sort.hpp       merge sort (böl ve yönet, şablon)
  graph.hpp            çakışma grafiği, register baskısı, doğrulayıcı
  linear_scan.hpp      Linear Scan (açgözlü) ve SpillPolicy
  welsh_powell.hpp     Welsh-Powell boyama (açgözlü)
  backtracking.hpp     optimal çözücü (geri izleme, dal-sınır)
  knapsack.hpp         0/1 knapsack ve Linear Scan + Knapsack
  memtrack.hpp         heap kullanımı ölçümü
  benchmark.hpp        deneyler ve CSV
src/                   yukarıdakilerin gerçeklemeleri
app/main.cpp           komut satırı uygulaması (demo, large, small, all)
tests/                 birim testleri (kaba kuvvetle karşılaştırmalar dahil)
scripts/plot_results.py  grafikler ve özet tablo
results/               CSV, grafikler, özet tablo
```

## Kaynaklar

* G. J. Chaitin, "Register allocation & spilling via graph coloring", SIGPLAN 1982.
* M. Poletto, V. Sarkar, "Linear scan register allocation", ACM TOPLAS 1999.
* D. J. A. Welsh, M. B. Powell, "An upper bound for the chromatic number of a graph
  and its application to timetabling problems", The Computer Journal 1967.
