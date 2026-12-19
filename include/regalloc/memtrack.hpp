// Bellek ölçümü: global operator new/delete değiştirilerek o anki ve en yüksek
// heap kullanımı sayılır. Tek iş parçacıklı ölçüm için tasarlanmıştır.
#pragma once

#include <cstddef>

namespace ra::mem {

std::size_t current();  // şu an ayrılmış bayt
std::size_t peak();     // resetPeak()'ten beri en yüksek değer
void resetPeak();       // peak = current

}  // namespace ra::mem
