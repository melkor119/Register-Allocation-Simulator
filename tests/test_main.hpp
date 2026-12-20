// Bağımlılıksız küçük bir test çatısı.
#pragma once

#include <functional>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace test {

struct Case {
    std::string name;
    std::function<void()> fn;
};

inline std::vector<Case>& registry() {
    static std::vector<Case> cases;
    return cases;
}

inline int& failures() {
    static int f = 0;
    return f;
}

struct Registrar {
    Registrar(const char* name, std::function<void()> fn) { registry().push_back({name, std::move(fn)}); }
};

// Kayıtlı testleri çalıştırır. filter boş değilse yalnızca adında filter geçen
// testler çalışır. Hem regalloc_tests hem de `regalloc test` bunu kullanır.
// Dönüş: 0 = hepsi geçti, 1 = başarısız test var ya da filtreye uyan test yok.
inline int runAll(const std::string& filter = "") {
    int ran = 0, failedCases = 0;
    for (const auto& c : registry()) {
        if (!filter.empty() && c.name.find(filter) == std::string::npos) continue;
        int before = failures();
        c.fn();
        bool ok = failures() == before;
        ++ran;
        failedCases += ok ? 0 : 1;
        std::cout << (ok ? "[ OK ] " : "[FAIL] ") << c.name << std::endl;
    }
    if (ran == 0) {
        std::cout << "'" << filter << "' ile eşleşen test yok\n";
        return 1;
    }
    std::cout << ran << " test, " << failedCases << " başarısız\n";
    return failedCases == 0 ? 0 : 1;
}

// Kayıtlı testlerin adlarını yazar.
inline void list() {
    for (const auto& c : registry()) std::cout << c.name << "\n";
}

}  // namespace test

#define TEST_CONCAT2(a, b) a##b
#define TEST_CONCAT(a, b) TEST_CONCAT2(a, b)
#define TEST(name)                                                              \
    static void name();                                                         \
    static test::Registrar TEST_CONCAT(reg_, name)(#name, name);                \
    static void name()

#define CHECK(cond)                                                                       \
    do {                                                                                  \
        if (!(cond)) {                                                                    \
            ++test::failures();                                                           \
            std::cerr << "  BAŞARISIZ " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
        }                                                                                 \
    } while (0)

#define CHECK_EQ(a, b)                                                                  \
    do {                                                                                \
        auto _va = (a);                                                                 \
        auto _vb = (b);                                                                 \
        if (!(_va == _vb)) {                                                            \
            ++test::failures();                                                         \
            std::cerr << "  BAŞARISIZ " << __FILE__ << ":" << __LINE__ << "  " #a " == " #b \
                      << "  (" << _va << " != " << _vb << ")\n";                        \
        }                                                                               \
    } while (0)
