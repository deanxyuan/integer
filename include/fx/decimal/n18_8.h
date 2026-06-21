/**
 * @file n18_8.h
 * @brief NUMERIC(18,8) decimal fixed-point C API
 *
 * NUMERIC(18,8) format: 18 digits total, 8 digits after decimal point
 *   - Range:   [-99999999.99999999, 99999999.99999999]
 *   - Precision: 1/100000000 = 0.00000001
 *   - Storage:   single int64_t, value = real * 100000000
 *   - scale_factor = 100000000 (10^8)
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

#ifndef FX_DEC_N18_8_DEFINED
#define FX_DEC_N18_8_DEFINED
/** NUMERIC(18,8) decimal: raw value unit is 0.00000001 */
typedef struct { int64_t raw; } fx_dec_n18_8;
#endif

/* ============================================================================
 *  Constants
 * ============================================================================ */

/** scale_factor = 10^8 */
#define FX_DEC_N18_8_SCALE  INT64_C(100000000)

/** max_raw = 10^18 - 1 */
#define FX_DEC_N18_8_MAX_RAW   INT64_C(999999999999999999)

/** min_raw = -(10^18 - 1) */
#define FX_DEC_N18_8_MIN_RAW   INT64_C(-999999999999999999)

/* C99 compound literal vs C++ brace initialization */
#ifdef __cplusplus
/** 0.00000000 */
#define FX_DEC_N18_8_ZERO  (fx_dec_n18_8{ 0 })
/** 1.00000000 */
#define FX_DEC_N18_8_ONE   (fx_dec_n18_8{ INT64_C(100000000) })
/** Maximum positive value: 99999999.99999999 */
#define FX_DEC_N18_8_MAX   (fx_dec_n18_8{ INT64_C(999999999999999999) })
/** Minimum negative value: -99999999.99999999 */
#define FX_DEC_N18_8_MIN   (fx_dec_n18_8{ INT64_C(-999999999999999999) })
#else
/** 0.00000000 */
#define FX_DEC_N18_8_ZERO  ((fx_dec_n18_8){ 0 })
/** 1.00000000 */
#define FX_DEC_N18_8_ONE   ((fx_dec_n18_8){ INT64_C(100000000) })
/** Maximum positive value: 99999999.99999999 */
#define FX_DEC_N18_8_MAX   ((fx_dec_n18_8){ INT64_C(999999999999999999) })
/** Minimum negative value: -99999999.99999999 */
#define FX_DEC_N18_8_MIN   ((fx_dec_n18_8){ INT64_C(-999999999999999999) })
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
static inline uint64_t fx__udivmod128_n188(uint64_t uh, uint64_t ul,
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

/**
 * Signed 128-bit multiply, returning low 64 bits and storing high in *hi.
 */
static inline int64_t fx__mul128_n188(int64_t a, int64_t b, int64_t* hi)
{
    return _mul128(a, b, hi);
}

#  else /* MSVC but no _mul128 (e.g. x86) */

static inline void fx__mul64u_n188(uint64_t a, uint64_t b,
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

static inline uint64_t fx__udivmod128_n188(uint64_t uh, uint64_t ul,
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

static inline int64_t fx__mul128_n188(int64_t a, int64_t b, int64_t* hi)
{
    int neg = ((a < 0) != (b < 0));
    uint64_t ua = (uint64_t)(a < 0 ? -a : a);
    uint64_t ub = (uint64_t)(b < 0 ? -b : b);
    uint64_t rhi, rlo;
    fx__mul64u_n188(ua, ub, &rhi, &rlo);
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

/** From raw int64_t value. raw unit is 0.00000001. */
static inline fx_dec_n18_8 fx_dec_n18_8_from_raw(int64_t raw)
{
    fx_dec_n18_8 r;
    r.raw = raw;
    return r;
}

/**
 * From int64_t integer.
 * Computes n * 100000000, saturates on overflow.
 */
static inline fx_dec_n18_8 fx_dec_n18_8_from_int(int64_t n)
{
    fx_dec_n18_8 r;
#if defined(FX_HAS_INT128)
    __int128 val = (__int128)n * INT64_C(100000000);
    if (val > FX_DEC_N18_8_MAX_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (val < FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
    } else {
        r.raw = (int64_t)val;
    }
#else
    if (n > FX_DEC_N18_8_MAX_RAW / INT64_C(100000000)) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (n < FX_DEC_N18_8_MIN_RAW / INT64_C(100000000)) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
    } else {
        r.raw = n * INT64_C(100000000);
    }
#endif
    return r;
}

/**
 * From float.
 * Saturates on overflow.
 */
static inline fx_dec_n18_8 fx_dec_n18_8_from_float(float f)
{
    float scaled = f * 100000000.0f;
    fx_dec_n18_8 r;
    if (scaled >= (float)FX_DEC_N18_8_MAX_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (scaled <= (float)FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
    } else {
        r.raw = (int64_t)scaled;
    }
    return r;
}

/**
 * From double.
 * Saturates on overflow.
 */
static inline fx_dec_n18_8 fx_dec_n18_8_from_double(double d)
{
    double scaled = d * 100000000.0;
    fx_dec_n18_8 r;
    if (scaled >= (double)FX_DEC_N18_8_MAX_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (scaled <= (double)FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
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
 *   Examples: "123.45678901", "-0.5", "+100", "42"
 */
static inline int fx_dec_n18_8_try_from_str(const char* str, fx_dec_n18_8* out)
{
    fx_dec_n18_8 zero = { 0 };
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
    const int64_t max_int_part = FX_DEC_N18_8_MAX_RAW / FX_DEC_N18_8_SCALE;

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
            if (frac_digits < 8) { /* Scale = 8 */
                frac_part = frac_part * 10 + (*p - '0');
                frac_digits++;
            }
            p++;
        }
    }

    /* Pad fractional part to Scale digits */
    while (frac_digits < 8) { /* Scale = 8 */
        frac_part *= 10;
        frac_digits++;
    }

    /* Combine: int_part * scale + frac_part, saturate on overflow */
    int64_t result;
    if (int_part > max_int_part) {
        result = negative ? FX_DEC_N18_8_MIN_RAW : FX_DEC_N18_8_MAX_RAW;
    } else {
        result = int_part * FX_DEC_N18_8_SCALE + frac_part;
        if (negative) result = -result;
        if (result > FX_DEC_N18_8_MAX_RAW) result = FX_DEC_N18_8_MAX_RAW;
        if (result < FX_DEC_N18_8_MIN_RAW) result = FX_DEC_N18_8_MIN_RAW;
    }

    if (out) out->raw = result;
    return 0;
}

/**
 * From string: parses "123456.78901234" format.
 * Returns zero on failure.
 */
static inline fx_dec_n18_8 fx_dec_n18_8_from_str(const char* str)
{
    fx_dec_n18_8 out;
    fx_dec_n18_8_try_from_str(str, &out);
    return out;
}

/**
 * To string: writes "[-]int.frac" to buf.
 * Returns number of characters written (excluding null terminator),
 * or -1 if buf is NULL or size is too small.
 * Always null-terminates if size > 0.
 */
static inline int fx_dec_n18_8_to_str(fx_dec_n18_8 x, char* buf, size_t size)
{
    if (!buf || size < 12) return -1; /* minimum: "-0.00000000\0" = 12 bytes */

    int64_t raw = x.raw;
    int neg = (raw < 0);
    int64_t abs_raw = neg ? -raw : raw;

    int64_t int_part = abs_raw / FX_DEC_N18_8_SCALE;
    int64_t frac_part = abs_raw % FX_DEC_N18_8_SCALE;

    /* Build string backwards into local buffer, then copy */
    char tmp[32];
    int pos = 0;

    /* Fractional part (Scale digits) */
    for (int i = 0; i < 8; i++) { /* Scale = 8 */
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
static inline float fx_dec_n18_8_to_float(fx_dec_n18_8 x)
{
    return (float)x.raw / 100000000.0f;
}

/** To double. */
static inline double fx_dec_n18_8_to_double(fx_dec_n18_8 x)
{
    return (double)x.raw / 100000000.0;
}

/**
 * To int64_t, truncating fractional part (toward zero).
 * Example: 42.75000000 -> 42, -42.75000000 -> -42
 */
static inline int64_t fx_dec_n18_8_to_int(fx_dec_n18_8 x)
{
    return x.raw / INT64_C(100000000);
}

/**
 * Extract integer part (truncates toward zero).
 */
static inline int64_t fx_dec_n18_8_integer_part(fx_dec_n18_8 x)
{
    return x.raw / INT64_C(100000000);
}

/**
 * Extract fractional part (keeps sign).
 * Example:  3.75000000 -> 75000000, -3.75000000 -> -75000000
 */
static inline int64_t fx_dec_n18_8_fractional_part(fx_dec_n18_8 x)
{
    return x.raw % INT64_C(100000000);
}

/* ============================================================================
 *  Arithmetic (no overflow check, caller ensures range)
 * ============================================================================ */

/** Addition: a + b */
static inline fx_dec_n18_8 fx_dec_n18_8_add(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    fx_dec_n18_8 r;
    r.raw = a.raw + b.raw;
    return r;
}

/** Subtraction: a - b */
static inline fx_dec_n18_8 fx_dec_n18_8_sub(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    fx_dec_n18_8 r;
    r.raw = a.raw - b.raw;
    return r;
}

/**
 * Multiplication: a * b
 * Uses 128-bit intermediate to avoid 64x64 overflow.
 * Result = (a.raw * b.raw) / 100000000, with HALF_UP rounding.
 */
static inline fx_dec_n18_8 fx_dec_n18_8_mul(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    fx_dec_n18_8 r;
#if defined(FX_HAS_INT128)
    __int128 product = (__int128)a.raw * b.raw;
    int sign = (product < 0) ? -1 : 1;
    __int128 abs_product = (product < 0) ? -product : product;
    __int128 q = abs_product / INT64_C(100000000);
    __int128 rem = abs_product % INT64_C(100000000);
    if (rem >= INT64_C(50000000)) q += 1;
    r.raw = (int64_t)(sign * q);
#elif defined(FX_COMPILER_MSVC)
    int64_t hi;
    int64_t lo = fx__mul128_n188(a.raw, b.raw, &hi);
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
    uint64_t q = fx__udivmod128_n188(uhi, ulo, INT64_C(100000000), &rem);
    if (rem >= INT64_C(50000000)) q += 1;
    r.raw = (int64_t)q * sign;
#else
#  error "fx_dec_n18_8_mul requires __int128 or MSVC"
#endif
    return r;
}

/**
 * Division: a / b
 * Uses 128-bit intermediate.
 * Result = (a.raw * 100000000) / b.raw, with HALF_UP rounding.
 *
 * Division by zero:
 *   - a == 0  -> FX_DEC_N18_8_ZERO
 *   - a >  0  -> FX_DEC_N18_8_MAX
 *   - a <  0  -> FX_DEC_N18_8_MIN
 * FX_DEBUG mode also triggers assert.
 */
static inline fx_dec_n18_8 fx_dec_n18_8_div(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_dec_n18_8_div: division by zero");
#endif

    if (b.raw == 0) {
        if (a.raw == 0) return FX_DEC_N18_8_ZERO;
        return (a.raw > 0) ? FX_DEC_N18_8_MAX : FX_DEC_N18_8_MIN;
    }

    fx_dec_n18_8 r;
#if defined(FX_HAS_INT128)
    __int128 num = (__int128)a.raw * INT64_C(100000000);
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
    int64_t num_lo = fx__mul128_n188(a.raw, INT64_C(100000000), &num_hi);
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
    uint64_t q = fx__udivmod128_n188(uhi, ulo, abs_b, &rem);
    if (rem * 2 >= abs_b) q += 1;
    r.raw = (int64_t)q * sign;
#else
#  error "fx_dec_n18_8_div requires __int128 or MSVC"
#endif
    return r;
}

/**
 * Unary negation: -a
 * Special case: -FX_DEC_N18_8_MIN saturates to FX_DEC_N18_8_MAX.
 */
static inline fx_dec_n18_8 fx_dec_n18_8_neg(fx_dec_n18_8 a)
{
    fx_dec_n18_8 r;
    if (a.raw == FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else {
        r.raw = -a.raw;
    }
    return r;
}

/**
 * Absolute value: |a|
 * Special case: |FX_DEC_N18_8_MIN| saturates to FX_DEC_N18_8_MAX.
 */
static inline fx_dec_n18_8 fx_dec_n18_8_abs(fx_dec_n18_8 a)
{
    fx_dec_n18_8 r;
    if (a.raw == FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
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
static inline fx_dec_n18_8 fx_dec_n18_8_add_sat(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    fx_dec_n18_8 r;
#if defined(FX_HAS_INT128)
    __int128 result = (__int128)a.raw + b.raw;
    if (result > FX_DEC_N18_8_MAX_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (result < FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#else
    int64_t result = a.raw + b.raw;
    if (result > FX_DEC_N18_8_MAX_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (result < FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
    } else {
        r.raw = result;
    }
#endif
    return r;
}

/** Saturating subtraction: clamp(a - b, MIN, MAX) */
static inline fx_dec_n18_8 fx_dec_n18_8_sub_sat(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    fx_dec_n18_8 r;
#if defined(FX_HAS_INT128)
    __int128 result = (__int128)a.raw - b.raw;
    if (result > FX_DEC_N18_8_MAX_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (result < FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#else
    int64_t result = a.raw - b.raw;
    if (result > FX_DEC_N18_8_MAX_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (result < FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
    } else {
        r.raw = result;
    }
#endif
    return r;
}

/** Saturating multiplication: clamp((a * b) / 100000000, MIN, MAX), HALF_UP */
static inline fx_dec_n18_8 fx_dec_n18_8_mul_sat(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    fx_dec_n18_8 r;
#if defined(FX_HAS_INT128)
    __int128 product = (__int128)a.raw * b.raw;
    int sign = (product < 0) ? -1 : 1;
    __int128 abs_product = (product < 0) ? -product : product;
    __int128 q = abs_product / INT64_C(100000000);
    __int128 rem = abs_product % INT64_C(100000000);
    if (rem >= INT64_C(50000000)) q += 1;
    __int128 result = sign * q;
    if (result > FX_DEC_N18_8_MAX_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (result < FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#elif defined(FX_COMPILER_MSVC)
    int64_t hi;
    int64_t lo = fx__mul128_n188(a.raw, b.raw, &hi);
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
    uint64_t q = fx__udivmod128_n188(uhi, ulo, INT64_C(100000000), &rem);
    if (rem >= INT64_C(50000000)) q += 1;
    int64_t result = (int64_t)q * sign;
    if (uhi >= (uint64_t)(FX_DEC_N18_8_MAX_RAW / INT64_C(100000000)) + 1) {
        r.raw = (sign > 0) ? FX_DEC_N18_8_MAX_RAW : FX_DEC_N18_8_MIN_RAW;
    } else {
        if (result > FX_DEC_N18_8_MAX_RAW) {
            r.raw = FX_DEC_N18_8_MAX_RAW;
        } else if (result < FX_DEC_N18_8_MIN_RAW) {
            r.raw = FX_DEC_N18_8_MIN_RAW;
        } else {
            r.raw = result;
        }
    }
#else
#  error "fx_dec_n18_8_mul_sat requires __int128 or MSVC"
#endif
    return r;
}

/**
 * Saturating division: clamp((a * 100000000) / b, MIN, MAX), HALF_UP
 *
 * Division by zero:
 *   - a == 0  -> FX_DEC_N18_8_ZERO
 *   - a >  0  -> FX_DEC_N18_8_MAX
 *   - a <  0  -> FX_DEC_N18_8_MIN
 * FX_DEBUG mode also triggers assert.
 */
static inline fx_dec_n18_8 fx_dec_n18_8_div_sat(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "fx_dec_n18_8_div_sat: division by zero");
#endif

    if (b.raw == 0) {
        if (a.raw == 0) return FX_DEC_N18_8_ZERO;
        return (a.raw > 0) ? FX_DEC_N18_8_MAX : FX_DEC_N18_8_MIN;
    }

    fx_dec_n18_8 r;
#if defined(FX_HAS_INT128)
    __int128 num = (__int128)a.raw * INT64_C(100000000);
    int sign_num = (num < 0) ? -1 : 1;
    int sign_b = (b.raw < 0) ? -1 : 1;
    int sign = sign_num * sign_b;
    __int128 abs_num = (num < 0) ? -num : num;
    __int128 abs_b = (b.raw < 0) ? -(__int128)b.raw : (__int128)b.raw;
    __int128 q = abs_num / abs_b;
    __int128 rem = abs_num % abs_b;
    if (rem * 2 >= abs_b) q += 1;
    __int128 result = sign * q;
    if (result > FX_DEC_N18_8_MAX_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (result < FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#elif defined(FX_COMPILER_MSVC)
    int64_t num_hi;
    int64_t num_lo = fx__mul128_n188(a.raw, INT64_C(100000000), &num_hi);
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
    uint64_t q = fx__udivmod128_n188(uhi, ulo, abs_b, &rem);
    if (rem * 2 >= abs_b) q += 1;
    int64_t result = (int64_t)q * sign;
    if (result > FX_DEC_N18_8_MAX_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
    } else if (result < FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MIN_RAW;
    } else {
        r.raw = result;
    }
#else
#  error "fx_dec_n18_8_div_sat requires __int128 or MSVC"
#endif
    return r;
}

/** Saturating negation: -a, MIN -> MAX */
static inline fx_dec_n18_8 fx_dec_n18_8_neg_sat(fx_dec_n18_8 a)
{
    fx_dec_n18_8 r;
    if (a.raw == FX_DEC_N18_8_MIN_RAW) {
        r.raw = FX_DEC_N18_8_MAX_RAW;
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
static inline int fx_dec_n18_8_eq(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    return a.raw == b.raw;
}

/** a != b */
static inline int fx_dec_n18_8_ne(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    return a.raw != b.raw;
}

/** a < b */
static inline int fx_dec_n18_8_lt(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    return a.raw < b.raw;
}

/** a <= b */
static inline int fx_dec_n18_8_le(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    return a.raw <= b.raw;
}

/** a > b */
static inline int fx_dec_n18_8_gt(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    return a.raw > b.raw;
}

/** a >= b */
static inline int fx_dec_n18_8_ge(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    return a.raw >= b.raw;
}

/**
 * Three-way comparison: a <=> b
 * Returns: -1 (a < b), 0 (a == b), 1 (a > b)
 */
static inline int fx_dec_n18_8_cmp(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    if (a.raw < b.raw) return -1;
    if (a.raw > b.raw) return 1;
    return 0;
}

/* ============================================================================
 *  Query
 * ============================================================================ */

/** Is zero? */
static inline int fx_dec_n18_8_is_zero(fx_dec_n18_8 a)
{
    return a.raw == 0;
}

/** Is negative? */
static inline int fx_dec_n18_8_is_negative(fx_dec_n18_8 a)
{
    return a.raw < 0;
}

/** Is positive? */
static inline int fx_dec_n18_8_is_positive(fx_dec_n18_8 a)
{
    return a.raw > 0;
}

/* ============================================================================
 *  Value operations
 * ============================================================================ */

/** Minimum of a and b (returns a on tie). */
static inline fx_dec_n18_8 fx_dec_n18_8_min(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    return (a.raw <= b.raw) ? a : b;
}

/** Maximum of a and b (returns a on tie). */
static inline fx_dec_n18_8 fx_dec_n18_8_max(fx_dec_n18_8 a, fx_dec_n18_8 b)
{
    return (a.raw >= b.raw) ? a : b;
}

/** Clamp v to [lo, hi]. */
static inline fx_dec_n18_8 fx_dec_n18_8_clamp(fx_dec_n18_8 v,
                                               fx_dec_n18_8 lo,
                                               fx_dec_n18_8 hi)
{
    if (v.raw < lo.raw) return lo;
    if (v.raw > hi.raw) return hi;
    return v;
}

/* ============================================================================
 *  Rounding to integer (returns same type with fractional part removed)
 * ============================================================================ */

/** Truncate toward zero: 3.7 -> 3, -3.7 -> -3 */
static inline fx_dec_n18_8 fx_dec_n18_8_trunc(fx_dec_n18_8 x)
{
    fx_dec_n18_8 r;
    r.raw = x.raw / FX_DEC_N18_8_SCALE * FX_DEC_N18_8_SCALE;
    return r;
}

/** Round half away from zero: 3.5 -> 4, -3.5 -> -4, 3.4 -> 3 */
static inline fx_dec_n18_8 fx_dec_n18_8_round(fx_dec_n18_8 x)
{
    int64_t q = x.raw / FX_DEC_N18_8_SCALE;
    int64_t r = x.raw % FX_DEC_N18_8_SCALE;
    int64_t abs_r = (r < 0) ? -r : r;
    if (abs_r >= FX_DEC_N18_8_SCALE / 2) {
        q = (x.raw >= 0) ? q + 1 : q - 1;
    }
    fx_dec_n18_8 result;
    int64_t qr = q * FX_DEC_N18_8_SCALE;
    if (qr > FX_DEC_N18_8_MAX_RAW) result.raw = FX_DEC_N18_8_MAX_RAW;
    else if (qr < FX_DEC_N18_8_MIN_RAW) result.raw = FX_DEC_N18_8_MIN_RAW;
    else result.raw = qr;
    return result;
}

/** Floor (toward negative infinity): 3.7 -> 3, -3.7 -> -4 */
static inline fx_dec_n18_8 fx_dec_n18_8_floor(fx_dec_n18_8 x)
{
    int64_t q = x.raw / FX_DEC_N18_8_SCALE;
    int64_t r = x.raw % FX_DEC_N18_8_SCALE;
    if (r < 0) q -= 1;
    fx_dec_n18_8 result;
    int64_t qr = q * FX_DEC_N18_8_SCALE;
    if (qr > FX_DEC_N18_8_MAX_RAW) result.raw = FX_DEC_N18_8_MAX_RAW;
    else if (qr < FX_DEC_N18_8_MIN_RAW) result.raw = FX_DEC_N18_8_MIN_RAW;
    else result.raw = qr;
    return result;
}

/** Ceil (toward positive infinity): 3.2 -> 4, -3.2 -> -3 */
static inline fx_dec_n18_8 fx_dec_n18_8_ceil(fx_dec_n18_8 x)
{
    int64_t q = x.raw / FX_DEC_N18_8_SCALE;
    int64_t r = x.raw % FX_DEC_N18_8_SCALE;
    if (r > 0) q += 1;
    fx_dec_n18_8 result;
    int64_t qr = q * FX_DEC_N18_8_SCALE;
    if (qr > FX_DEC_N18_8_MAX_RAW) result.raw = FX_DEC_N18_8_MAX_RAW;
    else if (qr < FX_DEC_N18_8_MIN_RAW) result.raw = FX_DEC_N18_8_MIN_RAW;
    else result.raw = qr;
    return result;
}
