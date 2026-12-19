// Merge Sort (böl ve yönet).
//
// Yaşam aralıklarını başlangıç noktasına göre sıralamak için kullanılır
// (Linear Scan'in ön koşulu). Welsh-Powell'de düğümleri dereceye göre, çakışma
// grafiği kurulurken de parçaları sıralamak için aynı fonksiyon kullanılır.
//
// Kararlıdır (eşit anahtarlar özgün sırasını korur).
// Zaman: her durumda O(n log n).
// Bellek: O(n) yardımcı dizi + O(log n) özyineleme yığını.
#pragma once

#include <cstddef>
#include <utility>
#include <vector>

namespace ra {
namespace detail {

constexpr std::size_t kInsertionCutoff = 16;

template <class T, class Less>
void mergeSortRec(std::vector<T>& a, std::vector<T>& buf, std::size_t lo, std::size_t hi,
                  Less& less) {
    if (hi - lo <= kInsertionCutoff) {
        // Küçük alt problemlerde ekleme sıralaması (sabit çarpanı düşürür).
        for (std::size_t i = lo + 1; i < hi; ++i) {
            T x = std::move(a[i]);
            std::size_t j = i;
            while (j > lo && less(x, a[j - 1])) {
                a[j] = std::move(a[j - 1]);
                --j;
            }
            a[j] = std::move(x);
        }
        return;
    }
    std::size_t mid = lo + (hi - lo) / 2;
    mergeSortRec(a, buf, lo, mid, less);  // böl
    mergeSortRec(a, buf, mid, hi, less);
    if (!less(a[mid], a[mid - 1])) return;  // zaten sıralı

    // Birleştir (yönet). Eşitlikte soldan almak kararlılığı sağlar.
    for (std::size_t i = lo; i < hi; ++i) buf[i] = std::move(a[i]);
    std::size_t i = lo, j = mid, k = lo;
    while (i < mid && j < hi) {
        if (less(buf[j], buf[i]))
            a[k++] = std::move(buf[j++]);
        else
            a[k++] = std::move(buf[i++]);
    }
    while (i < mid) a[k++] = std::move(buf[i++]);
    while (j < hi) a[k++] = std::move(buf[j++]);
}

}  // namespace detail

// `a`'yı yerinde, `less` karşılaştırmasına göre kararlı biçimde sıralar.
template <class T, class Less>
void mergeSort(std::vector<T>& a, Less less) {
    if (a.size() <= 1) return;
    std::vector<T> buf(a.size());
    detail::mergeSortRec(a, buf, 0, a.size(), less);
}

}  // namespace ra
