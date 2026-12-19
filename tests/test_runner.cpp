#include <iostream>

#include "test_main.hpp"

int main() {
    int failedCases = 0;
    for (const auto& c : test::registry()) {
        int before = test::failures();
        c.fn();
        bool ok = test::failures() == before;
        failedCases += ok ? 0 : 1;
        std::cout << (ok ? "[ OK ] " : "[FAIL] ") << c.name << "\n";
    }
    std::cout << test::registry().size() << " test, " << failedCases << " başarısız\n";
    return failedCases == 0 ? 0 : 1;
}
