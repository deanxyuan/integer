/**
 * @file n18_2.h
 * @brief NUMERIC(18,2) decimal fixed-point C API
 *
 * NUMERIC(18,2) format: 18 digits total, 2 digits after decimal point
 *   - Range:   [-9999999999999999.99, 9999999999999999.99]
 *   - Precision: 1/100 = 0.01
 *   - Storage:   single int64_t, value = real * 100
 *   - scale_factor = 100 (10^2)
 *
 * All functions are static inline, zero-overhead abstractions.
 * Ordinary arithmetic does not check for overflow (caller ensures range);
 * _sat suffixed versions use __int128 intermediate and saturate.
 */

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <limits.h>

#include "../detail/platform.h"

#if FX_DEBUG
#  include <assert.h>
#endif

/* ============================================================================
 *  Type definition
 * ============================================================================ */

#ifndef FX_DEC_N18_2_DEFINED
#define FX_DEC_N18_2_DEFINED
/** NUMERIC(18,2) decimal: raw value unit is 0.01 */
typedef struct { int64_t raw; } fx_dec_n18_2;
#endif

/* ============================================================================
 *  Constants
 * ============================================================================ */

/** scale_factor = 10^2 */
#define FX_DEC_N18_2_SCALE  100

/** max_raw = 10^18 - 1 */
#define FX_DEC_N18_2_MAX_RAW   INT64_C(999999999999999999)

/** min_raw = -(10^18 - 1) */
#define FX_DEC_N18_2_MIN_RAW   INT64_C(-999999999999999999)

/* C99 compound literal vs C++ brace initialization */
#ifdef __cplusplus
/** 0.00 */
#define FX_DEC_N18_2_ZERO  (fx_dec_n18_2{ 0 })
/** 1.00 */
#define FX_DEC_N18_2_ONE   (fx_dec_n18_2{ 100 })
/** Maximum positive value: 9999999999999999.99 */
#define FX_DEC_N18_2_MAX   (fx_dec_n18_2{ INT64_C(999999999999999999) })
/** Minimum negative value: -9999999999999999.99 */
#define FX_DEC_N18_2_MIN   (fx_dec_n18_2{ INT64_C(-999999999999999999) })
#else
/** 0.00 */
#define FX_DEC_N18_2_ZERO  ((fx_dec_n18_2){ 0 })
/** 1.00 */
#define FX_DEC_N18_2_ONE   ((fx_dec_n18_2){ 100 })
/** Maximum positive value: 9999999999999999.99 */
#define FX_DEC_N18_2_MAX   ((fx_dec_n18_2){ INT64_C(999999999999999999) })
/** Minimum negative value: -9999999999999999.99 */
#define FX_DEC_N18_2_MIN   ((fx_dec_n18_2){ INT64_C(-999999999999999999) })
#endif

/* ============================================================================
 *  128-bit intermediate helpers (MSVC fallback)
 * ============================================================================ */

#if !defined(FX_HAS_INT128) && defined(FX_COMPILER_MSVC)
#  include <intrin.h>
#  if defined(FX_HAS_MSVC_MUL128)

/**
 * Unsigned 128-bit / 64-bit division.
 * Precondition: uh < d (quotient fits in 64 bits).
 */
static inline uint64_t fx__udivmod128(uint64_t uh, uint64_t ul,
                                       uint64_t d, uint64_t* rem)
{
    if (uh == 0) {
        if (rem) *rem = ul % d;
        return ul / d;
    }
    uint64_t q = 0;
    uint64_t r = 0;
    /* Process high 64 bits */
    for (int i = 63; i >= 0; i--) {
        r = (r << 1) | ((uh >> i) & 1);
        if (r >= d) r -= d;
    }
    /* Process low 64 bits */
    for (int i = 63; i >= 0; i--) {
        r = (r << 1) | ((ul >> i) & 1);
        if (r >= d) {
            r -= d;
            q |= (1ULL << i);
        }
    }
    if (rem) *rem = r;
    return q;
}

/**
 * Signed 128-bit multiply, returning low 64 bits and storing high in *hi.
 */
static inline int64_t fx__mul128(int64_t a, int64_t b, int64_t* hi)
{
    return _mul128(a, b, hi);
}

#  else /* MSVC but no _mul128 (e.g. x86) */

/* 32-bit decomposition for multiply */
static inline void fx__mul64u(uint64_t a, uint64_t b,
                               uint64_t* hi, uint64_t* lo)
{
    uint64_t a_lo = (uint32_t)a;
    uint64_t a_hi = a >> 32;
    uint64_t b_lo = (uint32_t)b;
    uint64_t b_hi = b >> 32;

    uint64_t m0 = a_lo * b_lo;
    uint64_t m1 = a_lo * b_hi;
    uint64_t m2 = a_hi * b_lo;
    uint64_t m3 = a_hi * b_hi;

    uint64_t middle = (m0 >> 32) + (uint32_t)m1 + (uint32_t)m2;
    *lo = (m0 & 0xFFFFFFFF) | (middle << 32);
    *hi = m3 + (m1 >> 32) + (m2 >> 32) + (middle >> 32);
}

static inline uint64_t fx__udivmod128(uint64_t uh, uint64_t ul,
                                       uint64_t d, uint64_t* rem)
{
    if (uh == 0) {
        if (rem) *rem = ul % d;
        return ul / d;
    }
    uint64_t q = 0;
    uint64_t r = 0;
    for (int i = 63; i >= 0; i--) {
        r = (r << 1) | ((uh >> i) & 1);
        if (r >= d) r -= d;
    }
    for (int i = 63; i >= 0; i--) {
        r = (r << 1) | ((ul >> i) & 1);
        if (r >= d) {
            r -= d;
            q |= (1ULL << i);
        }
    }
    if (rem) *rem = r;
    return q;
}

static inline int64_t fx__mul128(int64_t a, int64_t b, int64_t* hi)
{
    int neg = ((a < 0) != (b < 0));
    uint64_t ua = (uint64_t)(a < 0 ? -a : a);
    uint64_t ub = (uint64_t)(b < 0 ? -b : b);
    uint64_t rhi, rlo;
    fx__mul64u(ua, ub, &rhi, &rlo);
    if (neg) {
        rlo = ~rlo + 1;
        rhi = ~rhi + (rlo == 0 ? 1 : 0);
    }
    *hi = (int64_t)rhi;
    return (int64_t)rlo;
}

#  endif /* FX_HAS_MSVC_MUL128 */
#endif /* !FX_HAS_INT128 && FX_COMPILER_MSVC */

/* ============================================================================
 *  Construction
 * ============================================================================ */

/** From raw int64_t value. raw unit is 0.01. */
static inline fx_dec_n18_2 fx_dec_n18_2_from_raw(int64_t raw)
{
    fx_dec_n18_2 r;
    r.raw = raw;
    return r;
}

/**
 * From int64_t integer.
 * Computes n * 100, saturates on overflow.
 */
static inline fx_dec_n18_2 fx_dec_n18_2_from_int(int64_t n)
{
    fx_dec_n18_2 r;
#if defined(FX_HAS_INT128)
    __int128 val = (__int128)n * 100;
    if (val > FX_DEC_N18_2_MAX_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (val < FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = (int64_t)val;
    }
#else
    /* Check overflow: |n| > MAX_RAW / 100 */
    if (n > FX_DEC_N18_2_MAX_RAW / 100) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (n < FX_DEC_N18_2_MIN_RAW / 100) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = n * 100;
    }
#endif
    return r;
}

/**
 * From float.
 * Saturates on overflow.
 */
static inline fx_dec_n18_2 fx_dec_n18_2_from_float(float f)
{
    float scaled = f * 100.0f;
    fx_dec_n18_2 r;
    if (scaled >= (float)FX_DEC_N18_2_MAX_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (scaled <= (float)FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = (int64_t)scaled;
    }
    return r;
}

/**
 * From double.
 * Saturates on overflow.
 */
static inline fx_dec_n18_2 fx_dec_n18_2_from_double(double d)
{
    double scaled = d * 100.0;
    fx_dec_n18_2 r;
    if (scaled >= (double)FX_DEC_N18_2_MAX_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (scaled <= (double)FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = (int64_t)scaled;
    }
    return r;
}

/**
 * From string with error indication.
 * Returns 0 on success, -1 on failure.
 * On success, *out is set to the parsed value (saturated on overflow).
 * On failure, *out is set to zero.
 *
 * Accepted formats:
 *   [+-]? digits ['.' digits]
 *   Examples: "123.45", "-0.5", "+100", "42"
 */
static inline int fx_dec_n18_2_try_from_str(const char* str, fx_dec_n18_2* out)
{
    fx_dec_n18_2 zero = { 0 };
    if (out) *out = zero;
    if (!str || !*str) return -1;

    int negative = 0;
    const char* p = str;
    if (*p == '-') { negative = 1; p++; }
    else if (*p == '+') { p++; }

    if (*p == '\0') return -1; /* just a sign */

    /* Parse integer part */
    int64_t int_part = 0;
    int frac_digits = 0;
    int64_t frac_part = 0;

    /* Max integer part that won't overflow when multiplied by scale */
    const int64_t max_int_part = FX_DEC_N18_2_MAX_RAW / FX_DEC_N18_2_SCALE;

    while (*p && *p != '.') {
        if (*p < '0' || *p > '9') {
            if (out) *out = zero;
            return -1;
        }
        if (int_part <= (INT64_MAX - 9) / 10) {
            int_part = int_part * 10 + (*p - '0');
        } else {
            int_part = INT64_MAX; /* will saturate below */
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
    int64_t result;
    if (int_part > max_int_part) {
        result = negative ? FX_DEC_N18_2_MIN_RAW : FX_DEC_N18_2_MAX_RAW;
    } else {
        result = int_part * FX_DEC_N18_2_SCALE + frac_part;
        if (negative) result = -result;
        if (result > FX_DEC_N18_2_MAX_RAW) result = FX_DEC_N18_2_MAX_RAW;
        if (result < FX_DEC_N18_2_MIN_RAW) result = FX_DEC_N18_2_MIN_RAW;
    }

    if (out) out->raw = result;
    return 0;
}

/**
 * From string: parses "123456.78" format.
 * Returns zero on failure.
 */
static inline fx_dec_n18_2 fx_dec_n18_2_from_str(const char* str)
{
    fx_dec_n18_2 out;
    fx_dec_n18_2_try_from_str(str, &out);
    return out;
}

/**
 * To string: writes "[-]int.frac" to buf.
 * Returns number of characters written (excluding null terminator),
 * or -1 if buf is NULL or size is too small.
 * Always null-terminates if size > 0.
 */
static inline int fx_dec_n18_2_to_str(fx_dec_n18_2 x, char* buf, size_t size)
{
    if (!buf || size < 4) return -1; /* minimum: "-0.0\0" */

    int64_t raw = x.raw;
    int neg = (raw < 0);
    int64_t abs_raw = neg ? -raw : raw;

    int64_t int_part = abs_raw / FX_DEC_N18_2_SCALE;
    int64_t frac_part = abs_raw % FX_DEC_N18_2_SCALE;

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
static inline float fx_dec_n18_2_to_float(fx_dec_n18_2 x)
{
    return (float)x.raw / 100.0f;
}

/** To double. */
static inline double fx_dec_n18_2_to_double(fx_dec_n18_2 x)
{
    return (double)x.raw / 100.0;
}

/**
 * To int64_t, truncating fractional part (toward zero).
 * Example: 42.75 -> 42, -42.75 -> -42
 */
static inline int64_t fx_dec_n18_2_to_int(fx_dec_n18_2 x)
{
    return x.raw / 100;
}

/**
 * Extract integer part (truncates toward zero).
 * Example:  3.75 -> 3, -3.75 -> -3
 */
static inline int64_t fx_dec_n18_2_integer_part(fx_dec_n18_2 x)
{
    return x.raw / 100;
}

/**
 * Extract fractional part (keeps sign).
 * Example:  3.75 -> 75, -3.75 -> -75
 */
static inline int64_t fx_dec_n18_2_fractional_part(fx_dec_n18_2 x)
{
    return x.raw % 100;
}

/* ============================================================================
 *  Arithmetic (no overflow check, caller ensures range)
 * ============================================================================ */

/** Addition: a + b */
static inline fx_dec_n18_2 fx_dec_n18_2_add(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    fx_dec_n18_2 r;
    r.raw = a.raw + b.raw;
    return r;
}

/** Subtraction: a - b */
static inline fx_dec_n18_2 fx_dec_n18_2_sub(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    fx_dec_n18_2 r;
    r.raw = a.raw - b.raw;
    return r;
}

/**
 * Multiplication: a * b
 * Uses 128-bit intermediate to avoid 64x64 overflow.
 * Result = (a.raw * b.raw) / 100, with HALF_UP rounding.
 */
static inline fx_dec_n18_2 fx_dec_n18_2_mul(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    fx_dec_n18_2 r;
#if defined(FX_HAS_INT128)
    __int128 product = (__int128)a.raw * b.raw;
    int sign = (product < 0) ? -1 : 1;
    __int128 abs_product = (product < 0) ? -product : product;
    __int128 q = abs_product / 100;
    __int128 rem = abs_product % 100;
    if (rem >= 50) q += 1;
    r.raw = (int64_t)(sign * q);
#elif defined(FX_COMPILER_MSVC)
    int64_t hi;
    int64_t lo = fx__mul128(a.raw, b.raw, &hi);
    int sign = (hi < 0) ? -1 : 1;
    uint64_t uhi, ulo;
    if (hi < 0) {
        ulo = ~(uint64_t)lo + 1;
        uhi = ~(uint64_t)hi + (ulo == 0 ? 1 : 0);
    } else {
        uhi = (uint64_t)hi;
        ulo = (uint64_t)lo;
    }
    uint64_t rem;
    uint64_t q = fx__udivmod128(uhi, ulo, 100, &rem);
    if (rem >= 50) q += 1;
    r.raw = (int64_t)q * sign;
#else
#  error "fx_dec_n18_2_mul requires __int128 or MSVC"
#endif
    return r;
}

/**
 * Division: a / b
 * Uses 128-bit intermediate.
 * Result = (a.raw * 100) / b.raw, with HALF_UP rounding.
 *
 * Division by zero:
 *   - a == 0  -> FX_DEC_N18_2_ZERO
 *   - a >  0  -> FX_DEC_N18_2_MAX
 *   - a <  0  -> FX_DEC_N18_2_MIN
 * FX_DEBUG mode also triggers assert.
 */
static inline fx_dec_n18_2 fx_dec_n18_2_div(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_dec_n18_2_div: division by zero");
#endif

    if (b.raw == 0) {
        if (a.raw == 0) return FX_DEC_N18_2_ZERO;
        return (a.raw > 0) ? FX_DEC_N18_2_MAX : FX_DEC_N18_2_MIN;
    }

    fx_dec_n18_2 r;
#if defined(FX_HAS_INT128)
    __int128 num = (__int128)a.raw * 100;
    int sign_num = (num < 0) ? -1 : 1;
    int sign_b = (b.raw < 0) ? -1 : 1;
    int sign = sign_num * sign_b;
    __int128 abs_num = (num < 0) ? -num : num;
    __int128 abs_b = (b.raw < 0) ? -(__int128)b.raw : (__int128)b.raw;
    __int128 q = abs_num / abs_b;
    __int128 rem = abs_num % abs_b;
    if (rem * 2 >= abs_b) q += 1;
    r.raw = (int64_t)(sign * q);
#elif defined(FX_COMPILER_MSVC)
    int64_t num_hi;
    int64_t num_lo = fx__mul128(a.raw, 100, &num_hi);
    int sign_num = (num_hi < 0) ? -1 : 1;
    int sign_b = (b.raw < 0) ? -1 : 1;
    int sign = sign_num * sign_b;
    uint64_t uhi, ulo;
    if (num_hi < 0) {
        ulo = ~(uint64_t)num_lo + 1;
        uhi = ~(uint64_t)num_hi + (ulo == 0 ? 1 : 0);
    } else {
        uhi = (uint64_t)num_hi;
        ulo = (uint64_t)num_lo;
    }
    uint64_t abs_b = (uint64_t)(b.raw < 0 ? -b.raw : b.raw);
    uint64_t rem;
    uint64_t q = fx__udivmod128(uhi, ulo, abs_b, &rem);
    if (rem * 2 >= abs_b) q += 1;
    r.raw = (int64_t)q * sign;
#else
#  error "fx_dec_n18_2_div requires __int128 or MSVC"
#endif
    return r;
}

/**
 * Unary negation: -a
 * Special case: -FX_DEC_N18_2_MIN saturates to FX_DEC_N18_2_MAX.
 */
static inline fx_dec_n18_2 fx_dec_n18_2_neg(fx_dec_n18_2 a)
{
    fx_dec_n18_2 r;
    if (a.raw == FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else {
        r.raw = -a.raw;
    }
    return r;
}

/**
 * Absolute value: |a|
 * Special case: |FX_DEC_N18_2_MIN| saturates to FX_DEC_N18_2_MAX.
 */
static inline fx_dec_n18_2 fx_dec_n18_2_abs(fx_dec_n18_2 a)
{
    fx_dec_n18_2 r;
    if (a.raw == FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else {
        r.raw = (a.raw < 0) ? -a.raw : a.raw;
    }
    return r;
}

/* ============================================================================
 *  Saturating arithmetic (_sat suffix)
 *
 *  Uses 128-bit intermediate and clamps to [MIN, MAX].
 *  Division by zero behavior same as ordinary version.
 * ============================================================================ */

/** Saturating addition: clamp(a + b, MIN, MAX) */
static inline fx_dec_n18_2 fx_dec_n18_2_add_sat(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    fx_dec_n18_2 r;
#if defined(FX_HAS_INT128)
    __int128 result = (__int128)a.raw + b.raw;
    if (result > FX_DEC_N18_2_MAX_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (result < FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#else
    /* MAX_RAW + MAX_RAW < INT64_MAX, so plain add won't overflow int64.
       Just clamp to the decimal's valid range. */
    int64_t result = a.raw + b.raw;
    if (result > FX_DEC_N18_2_MAX_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (result < FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = result;
    }
#endif
    return r;
}

/** Saturating subtraction: clamp(a - b, MIN, MAX) */
static inline fx_dec_n18_2 fx_dec_n18_2_sub_sat(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    fx_dec_n18_2 r;
#if defined(FX_HAS_INT128)
    __int128 result = (__int128)a.raw - b.raw;
    if (result > FX_DEC_N18_2_MAX_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (result < FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#else
    /* MAX_RAW - MIN_RAW = 2*MAX_RAW < INT64_MAX, so plain sub won't overflow int64.
       Just clamp to the decimal's valid range. */
    int64_t result = a.raw - b.raw;
    if (result > FX_DEC_N18_2_MAX_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (result < FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = result;
    }
#endif
    return r;
}

/** Saturating multiplication: clamp((a * b) / 100, MIN, MAX), HALF_UP */
static inline fx_dec_n18_2 fx_dec_n18_2_mul_sat(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    fx_dec_n18_2 r;
#if defined(FX_HAS_INT128)
    __int128 product = (__int128)a.raw * b.raw;
    int sign = (product < 0) ? -1 : 1;
    __int128 abs_product = (product < 0) ? -product : product;
    __int128 q = abs_product / 100;
    __int128 rem = abs_product % 100;
    if (rem >= 50) q += 1;
    __int128 result = sign * q;
    if (result > FX_DEC_N18_2_MAX_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (result < FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#elif defined(FX_COMPILER_MSVC)
    int64_t hi;
    int64_t lo = fx__mul128(a.raw, b.raw, &hi);
    int sign = (hi < 0) ? -1 : 1;
    uint64_t uhi, ulo;
    if (hi < 0) {
        ulo = ~(uint64_t)lo + 1;
        uhi = ~(uint64_t)hi + (ulo == 0 ? 1 : 0);
    } else {
        uhi = (uint64_t)hi;
        ulo = (uint64_t)lo;
    }
    uint64_t rem;
    uint64_t q = fx__udivmod128(uhi, ulo, 100, &rem);
    if (rem >= 50) q += 1;
    int64_t result = (int64_t)q * sign;
    /* Saturate: if the 128-bit intermediate exceeded int64 range, clamp */
    if (uhi >= (uint64_t)FX_DEC_N18_2_MAX_RAW / 100 + 1) {
        r.raw = (sign > 0) ? FX_DEC_N18_2_MAX_RAW : FX_DEC_N18_2_MIN_RAW;
    } else {
        if (result > FX_DEC_N18_2_MAX_RAW) {
            r.raw = FX_DEC_N18_2_MAX_RAW;
        } else if (result < FX_DEC_N18_2_MIN_RAW) {
            r.raw = FX_DEC_N18_2_MIN_RAW;
        } else {
            r.raw = result;
        }
    }
#else
#  error "fx_dec_n18_2_mul_sat requires __int128 or MSVC"
#endif
    return r;
}

/**
 * Saturating division: clamp((a * 100) / b, MIN, MAX), HALF_UP
 *
 * Division by zero:
 *   - a == 0  -> FX_DEC_N18_2_ZERO
 *   - a >  0  -> FX_DEC_N18_2_MAX
 *   - a <  0  -> FX_DEC_N18_2_MIN
 * FX_DEBUG mode also triggers assert.
 */
static inline fx_dec_n18_2 fx_dec_n18_2_div_sat(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_dec_n18_2_div_sat: division by zero");
#endif

    if (b.raw == 0) {
        if (a.raw == 0) return FX_DEC_N18_2_ZERO;
        return (a.raw > 0) ? FX_DEC_N18_2_MAX : FX_DEC_N18_2_MIN;
    }

    fx_dec_n18_2 r;
#if defined(FX_HAS_INT128)
    __int128 num = (__int128)a.raw * 100;
    int sign_num = (num < 0) ? -1 : 1;
    int sign_b = (b.raw < 0) ? -1 : 1;
    int sign = sign_num * sign_b;
    __int128 abs_num = (num < 0) ? -num : num;
    __int128 abs_b = (b.raw < 0) ? -(__int128)b.raw : (__int128)b.raw;
    __int128 q = abs_num / abs_b;
    __int128 rem = abs_num % abs_b;
    if (rem * 2 >= abs_b) q += 1;
    __int128 result = sign * q;
    if (result > FX_DEC_N18_2_MAX_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (result < FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#elif defined(FX_COMPILER_MSVC)
    int64_t num_hi;
    int64_t num_lo = fx__mul128(a.raw, 100, &num_hi);
    int sign_num = (num_hi < 0) ? -1 : 1;
    int sign_b = (b.raw < 0) ? -1 : 1;
    int sign = sign_num * sign_b;
    uint64_t uhi, ulo;
    if (num_hi < 0) {
        ulo = ~(uint64_t)num_lo + 1;
        uhi = ~(uint64_t)num_hi + (ulo == 0 ? 1 : 0);
    } else {
        uhi = (uint64_t)num_hi;
        ulo = (uint64_t)num_lo;
    }
    uint64_t abs_b = (uint64_t)(b.raw < 0 ? -b.raw : b.raw);
    uint64_t rem;
    uint64_t q = fx__udivmod128(uhi, ulo, abs_b, &rem);
    if (rem * 2 >= abs_b) q += 1;
    int64_t result = (int64_t)q * sign;
    if (result > FX_DEC_N18_2_MAX_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else if (result < FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MIN_RAW;
    } else {
        r.raw = result;
    }
#else
#  error "fx_dec_n18_2_div_sat requires __int128 or MSVC"
#endif
    return r;
}

/** Saturating negation: -a, MIN -> MAX */
static inline fx_dec_n18_2 fx_dec_n18_2_neg_sat(fx_dec_n18_2 a)
{
    fx_dec_n18_2 r;
    if (a.raw == FX_DEC_N18_2_MIN_RAW) {
        r.raw = FX_DEC_N18_2_MAX_RAW;
    } else {
        r.raw = -a.raw;
    }
    return r;
}

/* ============================================================================
 *  Comparison
 *
 *  Direct raw comparison: int64_t ordering matches decimal ordering.
 * ============================================================================ */

/** a == b */
static inline int fx_dec_n18_2_eq(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    return a.raw == b.raw;
}

/** a != b */
static inline int fx_dec_n18_2_ne(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    return a.raw != b.raw;
}

/** a < b */
static inline int fx_dec_n18_2_lt(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    return a.raw < b.raw;
}

/** a <= b */
static inline int fx_dec_n18_2_le(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    return a.raw <= b.raw;
}

/** a > b */
static inline int fx_dec_n18_2_gt(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    return a.raw > b.raw;
}

/** a >= b */
static inline int fx_dec_n18_2_ge(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    return a.raw >= b.raw;
}

/**
 * Three-way comparison: a <=> b
 * Returns: -1 (a < b), 0 (a == b), 1 (a > b)
 */
static inline int fx_dec_n18_2_cmp(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    if (a.raw < b.raw) return -1;
    if (a.raw > b.raw) return 1;
    return 0;
}

/* ============================================================================
 *  Query
 * ============================================================================ */

/** Is zero? */
static inline int fx_dec_n18_2_is_zero(fx_dec_n18_2 a)
{
    return a.raw == 0;
}

/** Is negative? */
static inline int fx_dec_n18_2_is_negative(fx_dec_n18_2 a)
{
    return a.raw < 0;
}

/** Is positive? */
static inline int fx_dec_n18_2_is_positive(fx_dec_n18_2 a)
{
    return a.raw > 0;
}

/* ============================================================================
 *  Value operations
 * ============================================================================ */

/** Minimum of a and b (returns a on tie). */
static inline fx_dec_n18_2 fx_dec_n18_2_min(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    return (a.raw <= b.raw) ? a : b;
}

/** Maximum of a and b (returns a on tie). */
static inline fx_dec_n18_2 fx_dec_n18_2_max(fx_dec_n18_2 a, fx_dec_n18_2 b)
{
    return (a.raw >= b.raw) ? a : b;
}

/** Clamp v to [lo, hi]. */
static inline fx_dec_n18_2 fx_dec_n18_2_clamp(fx_dec_n18_2 v,
                                                fx_dec_n18_2 lo,
                                                fx_dec_n18_2 hi)
{
    if (v.raw < lo.raw) return lo;
    if (v.raw > hi.raw) return hi;
    return v;
}

/* ============================================================================
 *  Rounding to integer (returns same type with fractional part removed)
 * ============================================================================ */

/** Truncate toward zero: 3.7 -> 3, -3.7 -> -3 */
static inline fx_dec_n18_2 fx_dec_n18_2_trunc(fx_dec_n18_2 x)
{
    fx_dec_n18_2 r;
    r.raw = x.raw / FX_DEC_N18_2_SCALE * FX_DEC_N18_2_SCALE;
    return r;
}

/** Round half away from zero: 3.5 -> 4, -3.5 -> -4, 3.4 -> 3 */
static inline fx_dec_n18_2 fx_dec_n18_2_round(fx_dec_n18_2 x)
{
    int64_t q = x.raw / FX_DEC_N18_2_SCALE;
    int64_t r = x.raw % FX_DEC_N18_2_SCALE;
    int64_t abs_r = (r < 0) ? -r : r;
    if (abs_r >= FX_DEC_N18_2_SCALE / 2) {
        q = (x.raw >= 0) ? q + 1 : q - 1;
    }
    fx_dec_n18_2 result;
    int64_t qr = q * FX_DEC_N18_2_SCALE;
    if (qr > FX_DEC_N18_2_MAX_RAW) result.raw = FX_DEC_N18_2_MAX_RAW;
    else if (qr < FX_DEC_N18_2_MIN_RAW) result.raw = FX_DEC_N18_2_MIN_RAW;
    else result.raw = qr;
    return result;
}

/** Floor (toward negative infinity): 3.7 -> 3, -3.7 -> -4 */
static inline fx_dec_n18_2 fx_dec_n18_2_floor(fx_dec_n18_2 x)
{
    int64_t q = x.raw / FX_DEC_N18_2_SCALE;
    int64_t r = x.raw % FX_DEC_N18_2_SCALE;
    if (r < 0) q -= 1;
    fx_dec_n18_2 result;
    int64_t qr = q * FX_DEC_N18_2_SCALE;
    if (qr > FX_DEC_N18_2_MAX_RAW) result.raw = FX_DEC_N18_2_MAX_RAW;
    else if (qr < FX_DEC_N18_2_MIN_RAW) result.raw = FX_DEC_N18_2_MIN_RAW;
    else result.raw = qr;
    return result;
}

/** Ceil (toward positive infinity): 3.2 -> 4, -3.2 -> -3 */
static inline fx_dec_n18_2 fx_dec_n18_2_ceil(fx_dec_n18_2 x)
{
    int64_t q = x.raw / FX_DEC_N18_2_SCALE;
    int64_t r = x.raw % FX_DEC_N18_2_SCALE;
    if (r > 0) q += 1;
    fx_dec_n18_2 result;
    int64_t qr = q * FX_DEC_N18_2_SCALE;
    if (qr > FX_DEC_N18_2_MAX_RAW) result.raw = FX_DEC_N18_2_MAX_RAW;
    else if (qr < FX_DEC_N18_2_MIN_RAW) result.raw = FX_DEC_N18_2_MIN_RAW;
    else result.raw = qr;
    return result;
}
