// KEY2-only candidate: shared state on InputReader's mapper path.
#pragma once
#include <atomic>
#include <cstdint>
#include <linux/input-event-codes.h>
namespace android::athena_typing {
inline std::atomic<int64_t> lastKeyNs{-1000000000LL};
inline std::atomic<uint64_t> downMask{0};
inline constexpr int64_t kQuietNs = 180000000LL;
inline bool isTextKey(int c) {
    return (c >= KEY_1 && c <= KEY_0) || (c >= KEY_Q && c <= KEY_P) ||
           (c >= KEY_A && c <= KEY_L) || (c >= KEY_Z && c <= KEY_M) ||
           c == KEY_SPACE || c == KEY_ENTER || c == KEY_BACKSPACE ||
           c == KEY_COMMA || c == KEY_DOT || c == KEY_SLASH || c == KEY_APOSTROPHE;
}
inline void record(int64_t when, int code, int value) {
    if (!isTextKey(code) || code < 0 || code >= 64) return;
    const uint64_t bit = uint64_t{1} << code;
    if (value == 0) downMask.fetch_and(~bit, std::memory_order_relaxed);
    else if (value == 1 || value == 2) downMask.fetch_or(bit, std::memory_order_relaxed);
    else return;
    lastKeyNs.store(when, std::memory_order_relaxed);
}
inline void reset() {
    downMask.store(0, std::memory_order_relaxed);
    lastKeyNs.store(-1000000000LL, std::memory_order_relaxed);
}
inline bool suppress(int64_t when) {
    const int64_t last = lastKeyNs.load(std::memory_order_relaxed);
    return downMask.load(std::memory_order_relaxed) != 0 ||
           (when >= last && when - last < kQuietNs);
}
} // namespace android::athena_typing
