#include "hw_track.h"

#include <cstdint>
#include <cstdlib>

// Header word before each block stores the requested size. 16-byte
// header keeps the payload 16-byte aligned on 64-bit hosts, matching
// malloc's alignment guarantee so LVGL structs stay happy.
namespace {
constexpr std::size_t kHeader = 16;
std::size_t g_live = 0;
std::size_t g_high = 0;
unsigned long g_allocs = 0;
unsigned long g_frees = 0;

void note_alloc(std::size_t n) {
    g_live += n;
    if (g_live > g_high) g_high = g_live;
    ++g_allocs;
}
} // namespace

extern "C" {

void *hw_alloc(size_t size) {
    if (size == 0) size = 1;
    auto *raw = static_cast<unsigned char *>(std::malloc(size + kHeader));
    if (raw == nullptr) return nullptr;
    *reinterpret_cast<std::size_t *>(raw) = size;
    note_alloc(size);
    return raw + kHeader;
}

void hw_free(void *ptr) {
    if (ptr == nullptr) return;
    auto *raw = static_cast<unsigned char *>(ptr) - kHeader;
    const std::size_t size = *reinterpret_cast<std::size_t *>(raw);
    g_live -= size;
    ++g_frees;
    std::free(raw);
}

void *hw_realloc(void *ptr, size_t size) {
    if (ptr == nullptr) return hw_alloc(size);
    if (size == 0) {
        hw_free(ptr);
        return nullptr;
    }
    auto *raw = static_cast<unsigned char *>(ptr) - kHeader;
    const std::size_t old = *reinterpret_cast<std::size_t *>(raw);
    auto *nraw = static_cast<unsigned char *>(std::realloc(raw, size + kHeader));
    if (nraw == nullptr) return nullptr;
    *reinterpret_cast<std::size_t *>(nraw) = size;
    g_live = g_live - old + size;
    if (g_live > g_high) g_high = g_live;
    ++g_allocs;
    return nraw + kHeader;
}

size_t hw_live_bytes() { return g_live; }
size_t hw_high_water() { return g_high; }
void hw_reset_high_water() { g_high = g_live; }
unsigned long hw_alloc_calls() { return g_allocs; }
unsigned long hw_free_calls() { return g_frees; }

} // extern "C"
