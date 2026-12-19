# Register Allocation Simulator (C++)

Derleyicilerde register tahsisi (register allocation) problemini farklı algoritma
tasarım yaklaşımlarıyla çözüp karşılaştıran C++ simülatörü.

> Çalışma devam ediyor: algoritmalar adım adım ekleniyor.

## Derleme ve testler

```
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```
