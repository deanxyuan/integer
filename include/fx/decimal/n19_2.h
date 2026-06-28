/**
 * @file n19_2.h
 * @brief NUMERIC(19,2) decimal fixed-point C API
 *
 * NUMERIC(19,2) format: 19 digits total, 2 digits after decimal point
 *   - Range:   [-99999999999999999.99, 99999999999999999.99]
 *   - Precision: 1/100 = 0.01
 *   - Storage:   single int128, value = real * 100
 *   - scale_factor = 100 (10^2)
 *
 * All functions are static inline, zero-overhead abstractions.
 * Ordinary arithmetic does not check for overflow (caller ensures range);
 * _sat suffixed versions saturate to [MIN, MAX].
 *
 * NOTE: 仅 GCC/Clang（__int128）可用。MSVC 不支持 __int128 且无软件回退。
 *       需要在 MSVC 上使用 ≥18 位精度的，请用 n18_* 系列（底层使用 int64_t
 *       配合 _mul128/_umul128 实现 128 位中间运算）。
 */

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <limits.h>

#include "fx/detail/platform.h"

#if FX_DEBUG
#  include <assert.h>
#endif

/* ============================================================================
 *  Type definition
 * ============================================================================ */

#if defined(FX_HAS_INT128)

#ifndef FX_DEC_N19_2_DEFINED
#define FX_DEC_N19_2_DEFINED
/** NUMERIC(19,2) decimal: raw value unit is 0.01. Storage: __int128. */
typedef struct { __int128 raw; } fx_dec_n19_2;
#endif

/* ============================================================================
 *  Constants
 * ============================================================================ */

/** scale_factor = 10^2 */
#define FX_DEC_N19_2_SCALE  ((__int128)100)

/** max_raw = 10^19 - 1 */
#define FX_DEC_N19_2_MAX_RAW   ((__int128)9999999999999999999LL)

/** min_raw = -(10^19 - 1) */
#define FX_DEC_N19_2_MIN_RAW   ((__int128)-9999999999999999999LL)

#ifdef __cplusplus
/** 0.00 */
#define FX_DEC_N19_2_ZERO  (fx_dec_n19_2{ 0 })
/** 1.00 */
#define FX_DEC_N19_2_ONE   (fx_dec_n19_2{ 100 })
/** Maximum positive value: 99999999999999999.99 */
#define FX_DEC_N19_2_MAX   (fx_dec_n19_2{ FX_DEC_N19_2_MAX_RAW })
/** Minimum negative value: -99999999999999999.99 */
#define FX_DEC_N19_2_MIN   (fx_dec_n19_2{ FX_DEC_N19_2_MIN_RAW })
#else
/** 0.00 */
#define FX_DEC_N19_2_ZERO  ((fx_dec_n19_2){ 0 })
/** 1.00 */
#define FX_DEC_N19_2_ONE   ((fx_dec_n19_2){ 100 })
/** Maximum positive value: 99999999999999999.99 */
#define FX_DEC_N19_2_MAX   ((fx_dec_n19_2){ FX_DEC_N19_2_MAX_RAW })
/** Minimum negative value: -99999999999999999.99 */
#define FX_DEC_N19_2_MIN   ((fx_dec_n19_2){ FX_DEC_N19_2_MIN_RAW })
#endif

/* ============================================================================
 *  Construction
 * ============================================================================ */

/** From raw __int128 value. raw unit is 0.01. */
static inline fx_dec_n19_2 fx_dec_n19_2_from_raw(__int128 raw)
{
    fx_dec_n19_2 r;
    r.raw = raw;
    return r;
}

/**
 * From int64_t integer.
 * Computes n * 100, saturates on overflow.
 */
static inline fx_dec_n19_2 fx_dec_n19_2_from_int(int64_t n)
{
    fx_dec_n19_2 r;
    __int128 val = (__int128)n * 100;
    if (val > FX_DEC_N19_2_MAX_RAW) {
        r.raw = FX_DEC_N19_2_MAX_RAW;
    } else if (val < FX_DEC_N19_2_MIN_RAW) {
        r.raw = FX_DEC_N19_2_MIN_RAW;
    } else {
        r.raw = val;
    }
    return r;
}

/**
 * From float.
 * Saturates on overflow.
 */
static inline fx_dec_n19_2 fx_dec_n19_2_from_float(float f)
{
    float scaled = f * 100.0f;
    if (scaled != scaled) {  // NaN check
        fx_dec_n19_2 r = {0};
        return r;
    }
    fx_dec_n19_2 r;
    if (scaled >= (float)FX_DEC_N19_2_MAX_RAW) {
        r.raw = FX_DEC_N19_2_MAX_RAW;
    } else if (scaled <= (float)FX_DEC_N19_2_MIN_RAW) {
        r.raw = FX_DEC_N19_2_MIN_RAW;
    } else {
        r.raw = (__int128)scaled;
    }
    return r;
}

/**
 * From double.
 * Saturates on overflow.
 */
static inline fx_dec_n19_2 fx_dec_n19_2_from_double(double d)
{
    double scaled = d * 100.0;
    if (scaled != scaled) {  // NaN check
        fx_dec_n19_2 r = {0};
        return r;
    }
    fx_dec_n19_2 r;
    if (scaled >= (double)FX_DEC_N19_2_MAX_RAW) {
        r.raw = FX_DEC_N19_2_MAX_RAW;
    } else if (scaled <= (double)FX_DEC_N19_2_MIN_RAW) {
        r.raw = FX_DEC_N19_2_MIN_RAW;
    } else {
        r.raw = (__int128)scaled;
    }
    return r;
}

/**
 * From string with error indication.
 * Returns:
 *    0  on success (exact, no saturation)
 *    1  on success with saturation (value was clamped to MAX/MIN)
 *   -1  on failure (invalid format: NULL, empty, non-numeric, etc.)
 *
 * On success (0 or 1), *out is set to the parsed value (clamped on overflow).
 * On failure (-1), *out is set to zero.
 *
 * Accepted formats:
 *   [+-]? digits ['.' digits]
 *   Examples: "123.45", "-0.5", "+100", "42"
 */
static inline int fx_dec_n19_2_try_from_string(const char* str, fx_dec_n19_2* out)
{
    fx_dec_n19_2 zero = { 0 };
    if (out) *out = zero;
    if (!str || !*str) return -1;

    int negative = 0;
    const char* p = str;
    if (*p == '-') { negative = 1; p++; }
    else if (*p == '+') { p++; }

    if (*p == '\0') return -1; /* just a sign */

    /* Parse integer part */
    __int128 int_part = 0;
    int frac_digits = 0;
    int64_t frac_part = 0;
    int overflowed = 0;

    /* Max integer part that won't overflow when multiplied by scale */
    const __int128 max_int_part = FX_DEC_N19_2_MAX_RAW / FX_DEC_N19_2_SCALE;

    while (*p && *p != '.') {
        if (*p < '0' || *p > '9') {
            if (out) *out = zero;
            return -1;
        }
        if (int_part <= ((__int128)INT64_MAX * 10 + 9) / 10) {
            int_part = int_part * 10 + (*p - '0');
        } else {
            int_part = max_int_part + 1; /* will saturate below */
            overflowed = 1;
        }
        p++;
    }

    if (*p == '.') {
        p++;
        while (*p) {
            if (*p < '0' || *p > '9') {
                if (out) *out = zero;
                return -1;
            }
            if (frac_digits < 2) { /* Scale = 2 */
                frac_part = frac_part * 10 + (*p - '0');
                frac_digits++;
            }
            p++;
        }
    }

    /* Pad fractional part to Scale digits */
    while (frac_digits < 2) { /* Scale = 2 */
        frac_part *= 10;
        frac_digits++;
    }

    /* Combine: int_part * scale + frac_part, saturate on overflow */
    int saturated = 0;
    __int128 result;
    if (int_part > max_int_part) {
        result = negative ? FX_DEC_N19_2_MIN_RAW : FX_DEC_N19_2_MAX_RAW;
        saturated = 1;
    } else {
        result = int_part * FX_DEC_N19_2_SCALE + frac_part;
        if (negative) result = -result;
        if (result > FX_DEC_N19_2_MAX_RAW) { result = FX_DEC_N19_2_MAX_RAW; saturated = 1; }
        if (result < FX_DEC_N19_2_MIN_RAW) { result = FX_DEC_N19_2_MIN_RAW; saturated = 1; }
    }

    if (out) out->raw = result;
    return saturated ? 1 : 0;
}

/**
 * From string: parses "123456.78" format.
 * Returns zero on failure.
 */
static inline fx_dec_n19_2 fx_dec_n19_2_from_string(const char* str)
{
    fx_dec_n19_2 out;
    fx_dec_n19_2_try_from_string(str, &out);
    return out;
}

/**
 * To string: writes "[-]int.frac" to buf.
 * Returns number of characters written (excluding null terminator),
 * or -1 if buf is NULL or size is too small.
 * Always null-terminates if size > 0.
 */
static inline int fx_dec_n19_2_to_string(fx_dec_n19_2 x, char* buf, size_t size)
{
    if (!buf || size < 4) return -1; /* minimum: "-0.0\0" */

    __int128 raw = x.raw;
    int neg = (raw < 0);
    __int128 abs_raw = neg ? -raw : raw;

    int64_t int_part = (int64_t)(abs_raw / FX_DEC_N19_2_SCALE);
    int64_t frac_part = (int64_t)(abs_raw % FX_DEC_N19_2_SCALE);

    /* Build string backwards into local buffer, then copy */
    char tmp[32];
    int pos = 0;

    /* Fractional part (Scale digits) */
    for (int i = 0; i < 2; i++) { /* Scale = 2 */
        tmp[pos++] = '0' + (char)(frac_part % 10);
        frac_part /= 10;
    }
    tmp[pos++] = '.';

    /* Integer part */
    if (int_part == 0) {
        tmp[pos++] = '0';
    } else {
        while (int_part > 0) {
            tmp[pos++] = '0' + (char)(int_part % 10);
            int_part /= 10;
        }
    }

    /* Sign */
    if (neg) tmp[pos++] = '-';

    /* Check buffer size */
    if ((size_t)pos + 1 > size) return -1;

    /* Reverse into buf */
    int len = pos;
    for (int i = 0; i < pos; i++) {
        buf[i] = tmp[pos - 1 - i];
    }
    buf[len] = '\0';
    return len;
}

/* ============================================================================
 *  Conversion
 * ============================================================================ */

/** To float (may lose precision). */
static inline float fx_dec_n19_2_to_float(fx_dec_n19_2 x)
{
    return (float)((double)x.raw / 100.0);
}

/** To double. */
static inline double fx_dec_n19_2_to_double(fx_dec_n19_2 x)
{
    return (double)x.raw / 100.0;
}

/**
 * To int64_t, truncating fractional part (toward zero).
 * Example: 42.75 -> 42, -42.75 -> -42
 */
static inline int64_t fx_dec_n19_2_to_int(fx_dec_n19_2 x)
{
    return (int64_t)(x.raw / 100);
}

/**
 * Extract integer part (truncates toward zero).
 * Example:  3.75 -> 3, -3.75 -> -3
 */
static inline int64_t fx_dec_n19_2_integer_part(fx_dec_n19_2 x)
{
    return (int64_t)(x.raw / 100);
}

/**
 * Extract fractional part (keeps sign).
 * Example:  3.75 -> 75, -3.75 -> -75
 */
static inline int64_t fx_dec_n19_2_fractional_part(fx_dec_n19_2 x)
{
    return (int64_t)(x.raw % 100);
}

/* ============================================================================
 *  Arithmetic (no overflow check, caller ensures range)
 * ============================================================================ */

/** Addition: a + b */
static inline fx_dec_n19_2 fx_dec_n19_2_add(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    fx_dec_n19_2 r;
    r.raw = a.raw + b.raw;
    return r;
}

/** Subtraction: a - b */
static inline fx_dec_n19_2 fx_dec_n19_2_sub(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    fx_dec_n19_2 r;
    r.raw = a.raw - b.raw;
    return r;
}

/**
 * Multiplication: a * b
 * Uses __int128 intermediate (storage IS __int128, so product fits in 128 bits
 * since max |raw| ≈ 10^19, product ≈ 10^38 < 2^127).
 * Result = (a.raw * b.raw) / 100, with HALF_UP rounding.
 */
static inline fx_dec_n19_2 fx_dec_n19_2_mul(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    fx_dec_n19_2 r;
    __int128 product = a.raw * b.raw;
    int sign = (product < 0) ? -1 : 1;
    __int128 abs_product = (product < 0) ? -product : product;
    __int128 q = abs_product / 100;
    __int128 rem = abs_product % 100;
    if (rem >= 50) q += 1;
    r.raw = sign * q;
    return r;
}

/**
 * Division: a / b
 * Result = (a.raw * 100) / b.raw, with HALF_UP rounding.
 *
 * Division by zero:
 *   - a == 0  -> FX_DEC_N19_2_ZERO
 *   - a >  0  -> FX_DEC_N19_2_MAX
 *   - a <  0  -> FX_DEC_N19_2_MIN
 * FX_DEBUG mode also triggers assert.
 */
static inline fx_dec_n19_2 fx_dec_n19_2_div(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_dec_n19_2_div: division by zero");
#endif

    if (b.raw == 0) {
        if (a.raw == 0) return FX_DEC_N19_2_ZERO;
        return (a.raw > 0) ? FX_DEC_N19_2_MAX : FX_DEC_N19_2_MIN;
    }

    fx_dec_n19_2 r;
    __int128 num = a.raw * 100;
    int sign_num = (num < 0) ? -1 : 1;
    int sign_b = (b.raw < 0) ? -1 : 1;
    int sign = sign_num * sign_b;
    __int128 abs_num = (num < 0) ? -num : num;
    __int128 abs_b = (b.raw < 0) ? -b.raw : b.raw;
    __int128 q = abs_num / abs_b;
    __int128 rem = abs_num % abs_b;
    if (rem * 2 >= abs_b) q += 1;
    r.raw = sign * q;
    return r;
}

/**
 * Unary negation: -a
 */
static inline fx_dec_n19_2 fx_dec_n19_2_neg(fx_dec_n19_2 a)
{
    fx_dec_n19_2 r;
    r.raw = -a.raw;
    return r;
}

/**
 * Absolute value: |a|
 * Special case: |FX_DEC_N19_2_MIN| saturates to FX_DEC_N19_2_MAX.
 */
static inline fx_dec_n19_2 fx_dec_n19_2_abs(fx_dec_n19_2 a)
{
    fx_dec_n19_2 r;
    if (a.raw == FX_DEC_N19_2_MIN_RAW) {
        r.raw = FX_DEC_N19_2_MAX_RAW;
    } else {
        r.raw = (a.raw < 0) ? -a.raw : a.raw;
    }
    return r;
}

/* ============================================================================
 *  Saturating arithmetic (_sat suffix)
 *
 *  Clamps to [MIN, MAX].
 *  Division by zero behavior same as ordinary version.
 * ============================================================================ */

/** Saturating addition: clamp(a + b, MIN, MAX) */
static inline fx_dec_n19_2 fx_dec_n19_2_add_sat(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    fx_dec_n19_2 r;
    __int128 result = a.raw + b.raw;
    if (result > FX_DEC_N19_2_MAX_RAW) {
        r.raw = FX_DEC_N19_2_MAX_RAW;
    } else if (result < FX_DEC_N19_2_MIN_RAW) {
        r.raw = FX_DEC_N19_2_MIN_RAW;
    } else {
        r.raw = result;
    }
    return r;
}

/** Saturating subtraction: clamp(a - b, MIN, MAX) */
static inline fx_dec_n19_2 fx_dec_n19_2_sub_sat(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    fx_dec_n19_2 r;
    __int128 result = a.raw - b.raw;
    if (result > FX_DEC_N19_2_MAX_RAW) {
        r.raw = FX_DEC_N19_2_MAX_RAW;
    } else if (result < FX_DEC_N19_2_MIN_RAW) {
        r.raw = FX_DEC_N19_2_MIN_RAW;
    } else {
        r.raw = result;
    }
    return r;
}

/** Saturating multiplication: clamp((a * b) / 100, MIN, MAX), HALF_UP */
static inline fx_dec_n19_2 fx_dec_n19_2_mul_sat(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    fx_dec_n19_2 r;
    __int128 product = a.raw * b.raw;
    int sign = (product < 0) ? -1 : 1;
    __int128 abs_product = (product < 0) ? -product : product;
    __int128 q = abs_product / 100;
    __int128 rem = abs_product % 100;
    if (rem >= 50) q += 1;
    __int128 result = sign * q;
    if (result > FX_DEC_N19_2_MAX_RAW) {
        r.raw = FX_DEC_N19_2_MAX_RAW;
    } else if (result < FX_DEC_N19_2_MIN_RAW) {
        r.raw = FX_DEC_N19_2_MIN_RAW;
    } else {
        r.raw = result;
    }
    return r;
}

/**
 * Saturating division: clamp((a * 100) / b, MIN, MAX), HALF_UP
 *
 * Division by zero:
 *   - a == 0  -> FX_DEC_N19_2_ZERO
 *   - a >  0  -> FX_DEC_N19_2_MAX
 *   - a <  0  -> FX_DEC_N19_2_MIN
 * FX_DEBUG mode also triggers assert.
 */
static inline fx_dec_n19_2 fx_dec_n19_2_div_sat(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_dec_n19_2_div_sat: division by zero");
#endif

    if (b.raw == 0) {
        if (a.raw == 0) return FX_DEC_N19_2_ZERO;
        return (a.raw > 0) ? FX_DEC_N19_2_MAX : FX_DEC_N19_2_MIN;
    }

    fx_dec_n19_2 r;
    __int128 num = a.raw * 100;
    int sign_num = (num < 0) ? -1 : 1;
    int sign_b = (b.raw < 0) ? -1 : 1;
    int sign = sign_num * sign_b;
    __int128 abs_num = (num < 0) ? -num : num;
    __int128 abs_b = (b.raw < 0) ? -b.raw : b.raw;
    __int128 q = abs_num / abs_b;
    __int128 rem = abs_num % abs_b;
    if (rem * 2 >= abs_b) q += 1;
    __int128 result = sign * q;
    if (result > FX_DEC_N19_2_MAX_RAW) {
        r.raw = FX_DEC_N19_2_MAX_RAW;
    } else if (result < FX_DEC_N19_2_MIN_RAW) {
        r.raw = FX_DEC_N19_2_MIN_RAW;
    } else {
        r.raw = result;
    }
    return r;
}

/** Saturating negation: -a, MIN -> MAX */
static inline fx_dec_n19_2 fx_dec_n19_2_neg_sat(fx_dec_n19_2 a)
{
    fx_dec_n19_2 r;
    if (a.raw == FX_DEC_N19_2_MIN_RAW) {
        r.raw = FX_DEC_N19_2_MAX_RAW;
    } else {
        r.raw = -a.raw;
    }
    return r;
}

/* ============================================================================
 *  Comparison
 *
 *  Direct raw comparison: __int128 ordering matches decimal ordering.
 * ============================================================================ */

/** a == b */
static inline int fx_dec_n19_2_eq(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    return a.raw == b.raw;
}

/** a != b */
static inline int fx_dec_n19_2_ne(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    return a.raw != b.raw;
}

/** a < b */
static inline int fx_dec_n19_2_lt(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    return a.raw < b.raw;
}

/** a <= b */
static inline int fx_dec_n19_2_le(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    return a.raw <= b.raw;
}

/** a > b */
static inline int fx_dec_n19_2_gt(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    return a.raw > b.raw;
}

/** a >= b */
static inline int fx_dec_n19_2_ge(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    return a.raw >= b.raw;
}

/**
 * Three-way comparison: a <=> b
 * Returns: -1 (a < b), 0 (a == b), 1 (a > b)
 */
static inline int fx_dec_n19_2_cmp(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    if (a.raw < b.raw) return -1;
    if (a.raw > b.raw) return 1;
    return 0;
}

/* ============================================================================
 *  Query
 * ============================================================================ */

/** Is zero? */
static inline int fx_dec_n19_2_is_zero(fx_dec_n19_2 a)
{
    return a.raw == 0;
}

/** Is negative? */
static inline int fx_dec_n19_2_is_negative(fx_dec_n19_2 a)
{
    return a.raw < 0;
}

/** Is positive? */
static inline int fx_dec_n19_2_is_positive(fx_dec_n19_2 a)
{
    return a.raw > 0;
}

/* ============================================================================
 *  Value operations
 * ============================================================================ */

/** Minimum of a and b (returns a on tie). */
static inline fx_dec_n19_2 fx_dec_n19_2_min(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    return (a.raw <= b.raw) ? a : b;
}

/** Maximum of a and b (returns a on tie). */
static inline fx_dec_n19_2 fx_dec_n19_2_max(fx_dec_n19_2 a, fx_dec_n19_2 b)
{
    return (a.raw >= b.raw) ? a : b;
}

/** Clamp v to [lo, hi]. */
static inline fx_dec_n19_2 fx_dec_n19_2_clamp(fx_dec_n19_2 v,
                                               fx_dec_n19_2 lo,
                                               fx_dec_n19_2 hi)
{
    if (v.raw < lo.raw) return lo;
    if (v.raw > hi.raw) return hi;
    return v;
}

/* ============================================================================
 *  Rounding to integer (returns same type with fractional part removed)
 * ============================================================================ */

/** Truncate toward zero: 3.7 -> 3, -3.7 -> -3 */
static inline fx_dec_n19_2 fx_dec_n19_2_trunc(fx_dec_n19_2 x)
{
    fx_dec_n19_2 r;
    r.raw = x.raw / FX_DEC_N19_2_SCALE * FX_DEC_N19_2_SCALE;
    return r;
}

/** Round half away from zero: 3.5 -> 4, -3.5 -> -4, 3.4 -> 3 */
static inline fx_dec_n19_2 fx_dec_n19_2_round(fx_dec_n19_2 x)
{
    __int128 q = x.raw / FX_DEC_N19_2_SCALE;
    __int128 r = x.raw % FX_DEC_N19_2_SCALE;
    __int128 abs_r = (r < 0) ? -r : r;
    if (abs_r >= FX_DEC_N19_2_SCALE / 2) {
        q = (x.raw >= 0) ? q + 1 : q - 1;
    }
    fx_dec_n19_2 result;
    __int128 qr = q * FX_DEC_N19_2_SCALE;
    if (qr > FX_DEC_N19_2_MAX_RAW) result.raw = FX_DEC_N19_2_MAX_RAW;
    else if (qr < FX_DEC_N19_2_MIN_RAW) result.raw = FX_DEC_N19_2_MIN_RAW;
    else result.raw = qr;
    return result;
}

/** Floor (toward negative infinity): 3.7 -> 3, -3.7 -> -4 */
static inline fx_dec_n19_2 fx_dec_n19_2_floor(fx_dec_n19_2 x)
{
    __int128 q = x.raw / FX_DEC_N19_2_SCALE;
    __int128 r = x.raw % FX_DEC_N19_2_SCALE;
    if (r < 0) q -= 1;
    fx_dec_n19_2 result;
    __int128 qr = q * FX_DEC_N19_2_SCALE;
    if (qr > FX_DEC_N19_2_MAX_RAW) result.raw = FX_DEC_N19_2_MAX_RAW;
    else if (qr < FX_DEC_N19_2_MIN_RAW) result.raw = FX_DEC_N19_2_MIN_RAW;
    else result.raw = qr;
    return result;
}

/** Ceil (toward positive infinity): 3.2 -> 4, -3.2 -> -3 */
static inline fx_dec_n19_2 fx_dec_n19_2_ceil(fx_dec_n19_2 x)
{
    __int128 q = x.raw / FX_DEC_N19_2_SCALE;
    __int128 r = x.raw % FX_DEC_N19_2_SCALE;
    if (r > 0) q += 1;
    fx_dec_n19_2 result;
    __int128 qr = q * FX_DEC_N19_2_SCALE;
    if (qr > FX_DEC_N19_2_MAX_RAW) result.raw = FX_DEC_N19_2_MAX_RAW;
    else if (qr < FX_DEC_N19_2_MIN_RAW) result.raw = FX_DEC_N19_2_MIN_RAW;
    else result.raw = qr;
    return result;
}

/* ============================================================================
 *  Mathematical functions
 * ============================================================================ */

/**
 * Decimal square root (P=19, Scale=2 variant).
 * Uses Newton-Raphson integer iteration on raw * SCALE with __int128.
 * Negative input returns ZERO.
 *
 * Algorithm: result.raw = isqrt(x.raw * SCALE)
 * Because sqrt(v) * SCALE = sqrt(v * SCALE * SCALE) = sqrt(raw * SCALE)
 *
 * @param x Input value (decimal format)
 * @return sqrt(x), decimal format. Negative input returns ZERO.
 */
static inline fx_dec_n19_2 fx_dec_n19_2_sqrt(fx_dec_n19_2 x)
{
    fx_dec_n19_2 zero = { 0 };
    if (x.raw <= 0) return zero;

    __int128 n = x.raw * FX_DEC_N19_2_SCALE;
    if (n <= 0) return zero;

    /* Initial guess: 2^(bits/2) */
    int bits = 0;
    __int128 tmp = n;
    while (tmp > 0) { bits++; tmp >>= 1; }
    __int128 s = (__int128)1 << ((bits + 1) / 2);

    /* Newton iterations (8 is sufficient for 128-bit) */
    int i;
    for (i = 0; i < 8; i++) {
        if (s <= 0) break;
        s = (s + n / s) / 2;
    }
    /* Correction */
    if (s * s > n) s--;
    if ((s + 1) * (s + 1) <= n) s++;

    fx_dec_n19_2 r;
    r.raw = s;
    return r;
}

/**
 * Decimal linear interpolation (P=19, Scale=2 variant).
 * lerp(a, b, t) = a + (b - a) * t
 *
 * @param a Start value
 * @param b End value
 * @param t Interpolation factor, typically in [0, 1]
 * @return Interpolated value
 */
static inline fx_dec_n19_2 fx_dec_n19_2_lerp(fx_dec_n19_2 a, fx_dec_n19_2 b, fx_dec_n19_2 t)
{
    fx_dec_n19_2 diff = fx_dec_n19_2_sub(b, a);
    fx_dec_n19_2 prod = fx_dec_n19_2_mul(diff, t);
    return fx_dec_n19_2_add(a, prod);
}

#endif /* FX_HAS_INT128 */
