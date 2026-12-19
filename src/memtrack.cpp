#include "regalloc/memtrack.hpp"

#include <cstdlib>
#include <new>

namespace {

std::size_t g_current = 0;
std::size_t g_peak = 0;

// Her bloğun önüne boyutu yazılır; 16 bayt, x64'te hizalamayı korur.
constexpr std::size_t kHeader = 16;

void* trackedAlloc(std::size_t n) {
    void* raw = std::malloc(n + kHeader);
    if (!raw) throw std::bad_alloc();
    *static_cast<std::size_t*>(raw) = n;
    g_current += n;
    if (g_current > g_peak) g_peak = g_current;
    return static_cast<char*>(raw) + kHeader;
}

void trackedFree(void* p) noexcept {
    if (!p) return;
    char* raw = static_cast<char*>(p) - kHeader;
    g_current -= *reinterpret_cast<std::size_t*>(raw);
    std::free(raw);
}

}  // namespace

namespace ra::mem {

std::size_t current() { return g_current; }
std::size_t peak() { return g_peak; }
void resetPeak() { g_peak = g_current; }

}  // namespace ra::mem

void* operator new(std::size_t n) { return trackedAlloc(n); }
void* operator new[](std::size_t n) { return trackedAlloc(n); }
void operator delete(void* p) noexcept { trackedFree(p); }
void operator delete[](void* p) noexcept { trackedFree(p); }
void operator delete(void* p, std::size_t) noexcept { trackedFree(p); }
void operator delete[](void* p, std::size_t) noexcept { trackedFree(p); }
