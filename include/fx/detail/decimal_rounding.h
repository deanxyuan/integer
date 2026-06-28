#pragma once

#include <cstdint>

#include "fx/detail/platform.h"
#include "fx/detail/int128.h"

namespace fx {

// ============================================================================
//  Rounding mode enumeration
// ============================================================================

enum class rounding_mode {
    HALF_UP,    // round half away from zero (default)
    HALF_EVEN,  // banker's rounding (round half to even)
    HALF_DOWN,  // round half toward zero
    TRUNCATE,   // truncate toward zero
    CEILING,    // round toward +infinity
    FLOOR       // round toward -infinity
};

namespace detail {

// ============================================================================
//  round_div helpers — divide (num / den) with specified rounding
//  den must be positive (it's a power of 10)
// ============================================================================

// Safely compute absolute value of num without UB for INT64_MIN
inline uint64_t safe_abs64(int64_t num) {
    // -(num + 1) avoids overflow for INT64_MIN; then +1 recovers correct abs
    return (uint64_t)(-(num + 1)) + 1;
}

// HALF_UP: round half away from zero
inline int64_t round_div_half_up(int64_t num, int64_t den) {
    if (num >= 0) {
        return (num + den / 2) / den;
    } else {
        return -(int64_t)((safe_abs64(num) + den / 2) / den);
    }
}

// TRUNCATE: C++ integer division already truncates toward zero
inline int64_t round_div_truncate(int64_t num, int64_t den) {
    return num / den;
}

// HALF_EVEN: banker's rounding (round half to even)
inline int64_t round_div_half_even(int64_t num, int64_t den) {
    int64_t q = num / den;
    int64_t r = num % den;
    if (r < 0) r = -r;
    int64_t half = den / 2;
    if (r < half) return q;
    if (r > half) return (num >= 0) ? q + 1 : q - 1;
    // Exactly half: round to even quotient
    if (q % 2 == 0) return q;
    return (num >= 0) ? q + 1 : q - 1;
}

// HALF_DOWN: round half toward zero
inline int64_t round_div_half_down(int64_t num, int64_t den) {
    if (num >= 0) {
        return (num + (den - 1) / 2) / den;
    } else {
        return -(int64_t)((safe_abs64(num) + (den - 1) / 2) / den);
    }
}

// CEILING: round toward +infinity
inline int64_t round_div_ceiling(int64_t num, int64_t den) {
    if (num >= 0) {
        return (num + den - 1) / den;
    } else {
        return -(int64_t)(safe_abs64(num) / den);
    }
}

// FLOOR: round toward -infinity
inline int64_t round_div_floor(int64_t num, int64_t den) {
    if (num >= 0) {
        return num / den;
    } else {
        return -(int64_t)((safe_abs64(num) + den - 1) / den);
    }
}

// ============================================================================
//  round_div<Mode> — compile-time dispatch by rounding mode
// ============================================================================

template <rounding_mode Mode>
inline int64_t round_div(int64_t num, int64_t den);

template <>
inline int64_t round_div<rounding_mode::HALF_UP>(int64_t num, int64_t den) {
    return round_div_half_up(num, den);
}

template <>
inline int64_t round_div<rounding_mode::HALF_EVEN>(int64_t num, int64_t den) {
    return round_div_half_even(num, den);
}

template <>
inline int64_t round_div<rounding_mode::HALF_DOWN>(int64_t num, int64_t den) {
    return round_div_half_down(num, den);
}

template <>
inline int64_t round_div<rounding_mode::TRUNCATE>(int64_t num, int64_t den) {
    return round_div_truncate(num, den);
}

template <>
inline int64_t round_div<rounding_mode::CEILING>(int64_t num, int64_t den) {
    return round_div_ceiling(num, den);
}

template <>
inline int64_t round_div<rounding_mode::FLOOR>(int64_t num, int64_t den) {
    return round_div_floor(num, den);
}

} // namespace detail
} // namespace fx
