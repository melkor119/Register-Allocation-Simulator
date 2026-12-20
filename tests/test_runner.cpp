// Ayrı test programı (ctest bunu çalıştırır). Aynı testler `regalloc test`
// komutuyla da çalıştırılabilir.
#include <string>

#include "test_main.hpp"

int main(int argc, char** argv) {
    return test::runAll(argc > 1 ? argv[1] : "");
}
