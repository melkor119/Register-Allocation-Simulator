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
