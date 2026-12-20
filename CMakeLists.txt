cmake_minimum_required(VERSION 3.16)
project(RegisterAllocationSimulator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  add_compile_options(/W4 /utf-8 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Algoritmalar kütüphanesi
add_library(regalloc
  src/model.cpp
  src/generator.cpp
  src/graph.cpp
  src/linear_scan.cpp
  src/welsh_powell.cpp
  src/backtracking.cpp
  src/knapsack.cpp
  src/memtrack.cpp
  src/benchmark.cpp
)
target_include_directories(regalloc PUBLIC include)

# Test senaryoları. OBJECT kütüphanesi: testler kendilerini statik nesnelerle
# kaydettiği için statik kütüphane olsaydı bağlayıcı onları atabilirdi.
add_library(regalloc_testcases OBJECT
  tests/test_basics.cpp
  tests/test_allocators.cpp
)
target_link_libraries(regalloc_testcases PUBLIC regalloc)
target_include_directories(regalloc_testcases PUBLIC tests)

# Komut satırı uygulaması (`regalloc test` aynı testleri çalıştırır)
add_executable(regalloc_cli app/main.cpp)
target_link_libraries(regalloc_cli PRIVATE regalloc regalloc_testcases)
set_target_properties(regalloc_cli PROPERTIES OUTPUT_NAME regalloc)

# Birim testleri
enable_testing()
add_executable(regalloc_tests tests/test_runner.cpp)
target_link_libraries(regalloc_tests PRIVATE regalloc_testcases)
add_test(NAME regalloc_tests COMMAND regalloc_tests)
