/**
 * @file align.h
 * @brief Power-of-2 alignment and bit manipulation utilities
 *
 * Provides alignment, bit-ceil, bit-floor, and bit-width functions
 * modeled after C++20's <bit> header. All functions are
 * static inline FX_CONSTEXPR and evaluate at compile time when
 * called with constant arguments (C++14+). On C++11 they degrade
 * to plain inline functions.
 *
 * @note Uses FX_CONSTEXPR macro: constexpr on C++14+, inline on C++11.
 */

#pragma once

#include <stdint.h>
#include <type_traits>

#include "fx/common/bit_ops.h"

#if !defined(FX_CONSTEXPR)
#if __cplusplus >= 201402L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201402L)
#define FX_CONSTEXPR constexpr
#else
#define FX_CONSTEXPR inline
#endif
#endif

namespace fx {

namespace detail {

/**
 * Internal constexpr CLZ for 32-bit values.
 * Binary-search cascade (5 steps). Handles x == 0 (returns 32).
 */
static inline FX_CONSTEXPR uint32_t constexpr_clz32(uint32_t x)
{
    if (x == 0) return 32;
    uint32_t n = 0;
    if ((x & 0xFFFF0000u) == 0) { n += 16; x <<= 16; }
    if ((x & 0xFF000000u) == 0) { n += 8;  x <<= 8; }
    if ((x & 0xF0000000u) == 0) { n += 4;  x <<= 4; }
    if ((x & 0xC0000000u) == 0) { n += 2;  x <<= 2; }
    if ((x & 0x80000000u) == 0) { n += 1; }
    return n;
}

/**
 * Internal constexpr CLZ for 64-bit values.
 * Binary-search cascade (6 steps). Handles x == 0 (returns 64).
 */
static inline FX_CONSTEXPR uint32_t constexpr_clz64(uint64_t x)
{
    if (x == 0) return 64;
    uint32_t n = 0;
    if ((x & 0xFFFFFFFF00000000ull) == 0) { n += 32; x <<= 32; }
    if ((x & 0xFFFF000000000000ull) == 0) { n += 16; x <<= 16; }
    if ((x & 0xFF00000000000000ull) == 0) { n += 8;  x <<= 8; }
    if ((x & 0xF000000000000000ull) == 0) { n += 4;  x <<= 4; }
    if ((x & 0xC000000000000000ull) == 0) { n += 2;  x <<= 2; }
    if ((x & 0x8000000000000000ull) == 0) { n += 1; }
    return n;
}

} // namespace detail

/* ============================================================================
 *  is_pow2 — power-of-2 check
 * ============================================================================ */

/**
 * Check whether @p x is a power of two.
 *
 * @param x Unsigned integer value.
 * @return true if x is a power of two (1, 2, 4, 8, ...), false otherwise.
 *         Returns false for x == 0.
 */
static inline FX_CONSTEXPR bool is_pow2(uint64_t x)
{
    return x != 0 && (x & (x - 1)) == 0;
}

/* ============================================================================
 *  align_up / align_down — pow2 boundary alignment
 * ============================================================================ */

/**
 * Round @p x up to the nearest multiple of @p align.
 *
 * @tparam T Unsigned integer type (uint32_t or uint64_t).
 * @param x    Value to align.
 * @param align Alignment boundary. Must be a power of two.
 * @return Smallest multiple of @p align that is >= @p x.
 *
 * @pre @p align must be a power of two. Behavior is undefined otherwise.
 */
template <typename T>
static inline FX_CONSTEXPR T align_up(T x, T align)
{
    static_assert(std::is_unsigned<T>::value,
                  "align_up requires an unsigned integer type");
    return static_cast<T>((x + align - 1) & ~(align - 1));
}

/**
 * Round @p x down to the nearest multiple of @p align.
 *
 * @tparam T Unsigned integer type (uint32_t or uint64_t).
 * @param x    Value to align.
 * @param align Alignment boundary. Must be a power of two.
 * @return Largest multiple of @p align that is <= @p x.
 *
 * @pre @p align must be a power of two. Behavior is undefined otherwise.
 */
template <typename T>
static inline FX_CONSTEXPR T align_down(T x, T align)
{
    static_assert(std::is_unsigned<T>::value,
                  "align_down requires an unsigned integer type");
    return static_cast<T>(x & ~(align - 1));
}

/* ============================================================================
 *  bit_ceil32 / bit_ceil64 — smallest pow2 >= x
 * ============================================================================ */

/**
 * Smallest power of two that is >= @p x (32-bit).
 *
 * Equivalent to C++20 std::bit_ceil.
 *
 * @param x Input value.
 * @return Smallest power of two >= @p x.
 *         Returns 1 when x == 0 or x == 1.
 *         Returns 0 when x > 2^31 (overflow: cannot represent).
 */
static inline FX_CONSTEXPR uint32_t bit_ceil32(uint32_t x)
{
    if (x <= 1) return 1;
    if (x > (1u << 31)) return 0; // overflow: no representable power of two
    return 1u << (32 - detail::constexpr_clz32(x - 1));
}

/**
 * Smallest power of two that is >= @p x (64-bit).
 *
 * Equivalent to C++20 std::bit_ceil.
 *
 * @param x Input value.
 * @return Smallest power of two >= @p x.
 *         Returns 1 when x == 0 or x == 1.
 *         Returns 0 when x > 2^63 (overflow: cannot represent).
 */
static inline FX_CONSTEXPR uint64_t bit_ceil64(uint64_t x)
{
    if (x <= 1) return 1;
    if (x > (1ull << 63)) return 0; // overflow: no representable power of two
    return 1ull << (64 - detail::constexpr_clz64(x - 1));
}

/* ============================================================================
 *  bit_floor32 / bit_floor64 — largest pow2 <= x
 * ============================================================================ */

/**
 * Largest power of two that is <= @p x (32-bit).
 *
 * Equivalent to C++20 std::bit_floor.
 *
 * @param x Input value.
 * @return Largest power of two <= @p x. Returns 0 when x == 0.
 */
static inline FX_CONSTEXPR uint32_t bit_floor32(uint32_t x)
{
    if (x == 0) return 0;
    return 1u << (31 - detail::constexpr_clz32(x));
}

/**
 * Largest power of two that is <= @p x (64-bit).
 *
 * Equivalent to C++20 std::bit_floor.
 *
 * @param x Input value.
 * @return Largest power of two <= @p x. Returns 0 when x == 0.
 */
static inline FX_CONSTEXPR uint64_t bit_floor64(uint64_t x)
{
    if (x == 0) return 0;
    return 1ull << (63 - detail::constexpr_clz64(x));
}

/* ============================================================================
 *  bit_width32 / bit_width64 — bit width of x
 * ============================================================================ */

/**
 * Number of bits needed to represent @p x (32-bit).
 *
 * Equivalent to C++20 std::bit_width.
 *
 * @param x Input value.
 * @return ceil(log2(x + 1)), i.e. the number of bits required
 *         to represent @p x. Returns 0 when x == 0.
 */
static inline FX_CONSTEXPR uint32_t bit_width32(uint32_t x)
{
    if (x == 0) return 0;
    return 32 - detail::constexpr_clz32(x);
}

/**
 * Number of bits needed to represent @p x (64-bit).
 *
 * Equivalent to C++20 std::bit_width.
 *
 * @param x Input value.
 * @return ceil(log2(x + 1)), i.e. the number of bits required
 *         to represent @p x. Returns 0 when x == 0.
 */
static inline FX_CONSTEXPR uint32_t bit_width64(uint64_t x)
{
    if (x == 0) return 0;
    return 64 - detail::constexpr_clz64(x);
}

} // namespace fx
