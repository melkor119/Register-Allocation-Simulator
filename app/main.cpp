// Register Allocation Simulator — komut satırı arayüzü.
//
// Kullanım:
//   regalloc demo  [--n 12] [--k 3] [--seed 4]   küçük örneği zaman çizelgesiyle göster
//   regalloc large [--quick] [--out results]     100-50.000 aralık deneyi -> large.csv
//   regalloc small [--quick] [--out results]     backtracking'li küçük deney -> small.csv
//   regalloc all   [--quick] [--out results]     ikisi birden
//   regalloc test  [AD]                          birim testleri (AD: adında AD geçenler)
//   regalloc test  --list                        test adlarını listele
//   Ek seçenekler: --sizes 100,1000 (boyutlar)  --seeds 3 (tohum sayısı)
//
// Argümansız çalıştırılırsa (ör. çift tıklanınca) etkileşimli oturum açılır:
// program kendini tanıtır ve `regalloc>` istemiyle komut bekler; pencere
// `çık` yazılana kadar açık kalır.
//
// Grafikler CSV'lerden scripts/plot_results.py ile üretilir.

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "regalloc/backtracking.hpp"
#include "regalloc/benchmark.hpp"
#include "regalloc/generator.hpp"
#include "regalloc/graph.hpp"
#include "regalloc/knapsack.hpp"
#include "regalloc/linear_scan.hpp"
#include "regalloc/welsh_powell.hpp"
#include "test_main.hpp"

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

using namespace ra;

namespace {

void demo(int n, int k, int seed) {
    GeneratorOptions opt;
    opt.density = 3.0;
    auto vs = generate(n, seed, opt);
    Graph g = buildInterference(vs);
    int span = 0;
    for (const auto& v : vs) span = std::max(span, v.end());
    const int scale = std::max(1, (span + 69) / 70);  // satır en fazla ~70 karakter
    const int width = span / scale + 1;

    std::cout << n << " değişken, k=" << k << " register, en yüksek baskı=" << maxPressure(vs)
              << ", çakışma kenarı=" << edgeCount(g) << "\n\n";

    std::vector<Allocation> algs{linearScan(vs, k), linearScanKnapsack(vs, k), welshPowell(vs, k, g)};
    const Allocation* best = &algs[0];
    for (const auto& a : algs)
        if (a.spillCost < best->spillCost) best = &a;
    Allocation init = *best;
    algs.push_back(backtrackingMinSpill(vs, k, g, &init));
    const char* shortNames[] = {"LS", "LS+KS", "WP", "BT"};

    std::printf("%5s %1s %5s  %-*s", "", "w", "cost", width, "yaşam aralığı");
    for (const char* s : shortNames) std::printf(" %6s", s);
    std::printf("\n");
    for (const auto& v : vs) {
        std::vector<std::string> line(width, " ");
        for (size_t s = 0; s < v.segments.size(); ++s) {
            for (int t = v.segments[s].start; t < v.segments[s].end; ++t) line[t / scale] = "█";
            if (s + 1 < v.segments.size())
                for (int t = v.segments[s].end; t < v.segments[s + 1].start; ++t)
                    if (line[t / scale] == " ") line[t / scale] = "·";
        }
        std::string bar;
        for (const auto& c : line) bar += c;
        std::printf("%5s %1d %5.0f  %s", v.name().c_str(), v.width, v.spillCost, bar.c_str());
        for (const auto& a : algs) {
            const RegAssign& r = a.regs[v.id];
            std::string cell = r.spilled() ? "SPILL" : "r" + std::to_string(r.reg[0]);
            if (r.count == 2) cell += ",r" + std::to_string(r.reg[1]);
            std::printf(" %6s", cell.c_str());
        }
        std::printf("\n");
    }
    std::printf("\n");
    for (size_t i = 0; i < algs.size(); ++i) {
        const auto& a = algs[i];
        std::printf("%6s: register=%d  spill=%d  maliyet=%g  geçerli=%s", shortNames[i],
                    a.registersUsed(), a.spillCount(), a.spillCost,
                    validate(vs, a, g).empty() ? "evet" : "HAYIR");
        if (a.hasOptimal) std::printf("  (optimal kanıtlandı: %s)", a.optimal ? "evet" : "hayır");
        std::printf("\n");
    }
}

// Hatalı komut ya da seçenek. Komut satırı modunda kullanım yazılıp çıkılır,
// etkileşimli modda mesaj yazılıp yeni komut beklenir.
struct UsageError : std::runtime_error {
    using std::runtime_error::runtime_error;
};

void printCommands() {
    std::cout << "Komutlar:\n"
                 "  demo  [--n 12] [--k 3] [--seed 4]   küçük bir örneği zaman çizelgesiyle göster\n"
                 "  test  [AD]                          birim testlerini çalıştır (AD: adında AD geçenler)\n"
                 "  test  --list                        test adlarını listele\n"
                 "  large [--quick] [--out results]     büyük deney (n = 100-50.000) -> large.csv\n"
                 "  small [--quick] [--out results]     backtracking'li küçük deney -> small.csv\n"
                 "  all   [--quick] [--out results]     ikisi birden\n"
                 "  Ek seçenekler: --sizes 100,1000 (boyutlar)  --seeds 3 (tohum sayısı)\n";
}

int toInt(const std::string& opt, const std::string& value) {
    try {
        size_t used = 0;
        int v = std::stoi(value, &used);
        if (used == value.size()) return v;
    } catch (const std::exception&) {
    }
    throw UsageError(opt + " için sayı bekleniyordu: '" + value + "'");
}

// Tek bir komutu çalıştırır; args[0] komuttur. Hatalı girişte UsageError atar.
int runCommand(const std::vector<std::string>& args) {
    const std::string& cmd = args[0];
    if (cmd == "test") {
        if (args.size() > 2) throw UsageError("test en fazla bir argüman alır");
        std::string arg = args.size() == 2 ? args[1] : "";
        if (arg == "--list") {
            test::list();
            return 0;
        }
        if (!arg.empty() && arg[0] == '-') throw UsageError("bilinmeyen seçenek: " + arg);
        return test::runAll(arg);
    }
    if (cmd != "demo" && cmd != "large" && cmd != "small" && cmd != "all")
        throw UsageError("bilinmeyen komut: " + cmd);

    bool quick = false;
    std::string out = "results";
    int n = 12, k = 3, seed = 4, seeds = 0;
    std::vector<int> sizes;
    for (size_t i = 1; i < args.size(); ++i) {
        const std::string& a = args[i];
        auto next = [&]() -> std::string {
            if (i + 1 >= args.size()) throw UsageError(a + " bir değer bekliyor");
            return args[++i];
        };
        if (a == "--quick") quick = true;
        else if (a == "--out") out = next();
        else if (a == "--n") n = toInt(a, next());
        else if (a == "--k") k = toInt(a, next());
        else if (a == "--seed") seed = toInt(a, next());
        else if (a == "--seeds") seeds = toInt(a, next());
        else if (a == "--sizes") {
            std::string list = next();
            for (size_t p = 0; p < list.size();) {
                size_t q = list.find(',', p);
                if (q == std::string::npos) q = list.size();
                int v = toInt(a, list.substr(p, q - p));
                if (v < 1) throw UsageError("--sizes değerleri pozitif olmalı");
                sizes.push_back(v);
                p = q + 1;
            }
        }
        else throw UsageError("bilinmeyen seçenek: " + a);
    }

    if (cmd == "demo") {
        if (n < 1 || n > 40) throw UsageError("demo için --n 1 ile 40 arasında olmalı");
        if (k < 1 || k > 63) throw UsageError("--k 1 ile 63 arasında olmalı");
        demo(n, k, seed);
        return 0;
    }
    if (seeds < 0) throw UsageError("--seeds negatif olamaz");
    if (cmd == "large" || cmd == "all") {
        LargeConfig cfg;
        if (quick) {
            cfg.sizes = {100, 1000, 5000};
            cfg.seeds = 1;
        }
        if (!sizes.empty()) cfg.sizes = sizes;
        if (seeds > 0) cfg.seeds = seeds;
        writeCsv(runLarge(cfg, &std::cout), out + "/large.csv");
        std::cout << "yazıldı: " << out << "/large.csv\n";
    }
    if (cmd == "small" || cmd == "all") {
        SmallConfig cfg;
        if (quick) {
            cfg.sizes = {10, 15};
            cfg.seeds = 2;
        }
        if (!sizes.empty()) cfg.sizes = sizes;
        if (seeds > 0) cfg.seeds = seeds;
        writeCsv(runSmall(cfg, &std::cout), out + "/small.csv");
        std::cout << "yazıldı: " << out << "/small.csv\n";
    }
    return 0;
}

void printIntro() {
    std::cout <<
        "==============================================================\n"
        "  REGISTER ALLOCATION SIMULATOR\n"
        "  BMT317 Algoritmalar Dönem Projesi\n"
        "==============================================================\n"
        "\n"
        "Derleyicilerde register tahsisi: değişkenlerin yaşam aralıklarını k\n"
        "register'a yerleştirir, sığmayanları belleğe taşır (spill) ve toplam\n"
        "spill maliyetini en aza indirmeye çalışır. Aynı problem dört yöntemle\n"
        "çözülür ve sonuçlar karşılaştırılır:\n"
        "\n"
        "  Linear Scan             açgözlü; aralıkları tek geçişte atar, en hızlısı\n"
        "  Linear Scan + Knapsack  spill kararını 0/1 knapsack (dinamik programlama) verir\n"
        "  Welsh-Powell            çakışma grafiğini açgözlü olarak boyar\n"
        "  Backtracking            küçük örneklerde kesin optimal çözümü bulur\n"
        "\n"
        "Bütün sıralamalar projenin kendi merge sort'uyla (böl ve yönet) yapılır.\n"
        "\n";
    printCommands();
    std::cout << "  yardım                              bu listeyi yeniden göster\n"
                 "  çık                                 programdan çık\n"
                 "\n"
                 "Başlamak için 'demo' ya da 'test' yazın.\n";
}

std::vector<std::string> splitWords(const std::string& line) {
    std::istringstream in(line);
    std::vector<std::string> words;
    for (std::string w; in >> w;) words.push_back(w);
    return words;
}

// Argümansız çalıştırıldığında: tanıtım + komut istemi. `çık` ya da dosya sonu
// (Ctrl+Z, Enter) ile biter.
int interactive() {
    printIntro();
    std::string line;
    while (true) {
        std::cout << "\nregalloc> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        std::vector<std::string> args = splitWords(line);
        if (!args.empty() && args[0] == "regalloc") args.erase(args.begin());
        if (args.empty()) continue;
        const std::string& cmd = args[0];
        // Bazı konsollar Türkçe karakterleri okuyamaz; ASCII karşılıkları da kabul edilir.
        if (cmd == "çık" || cmd == "cik" || cmd == "exit" || cmd == "quit" || cmd == "q") break;
        if (cmd == "yardım" || cmd == "yardim" || cmd == "help" || cmd == "?") {
            printCommands();
            continue;
        }
        try {
            runCommand(args);
        } catch (const UsageError& e) {
            std::cout << "hata: " << e.what() << "  ('yardım' komutların listesini gösterir)\n";
        } catch (const std::exception& e) {
            std::cout << "beklenmeyen hata: " << e.what() << "\n";
        }
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);  // Türkçe karakterler ve blok çizimi için
    SetConsoleCP(CP_UTF8);
#endif
    if (argc < 2) return interactive();
    std::vector<std::string> args(argv + 1, argv + argc);
    try {
        return runCommand(args);
    } catch (const UsageError& e) {
        std::cerr << "hata: " << e.what() << "\n"
                  << "kullanım: regalloc demo|large|small|all [--quick] [--out DIZIN] "
                     "[--sizes N1,N2,...] [--seeds S] [--n N] [--k K] [--seed S]\n"
                     "          regalloc test [AD | --list]\n"
                     "          regalloc            (argümansız: etkileşimli oturum)\n";
        return 2;
    }
}
