/**
 * @file decimal_template.h
 * @brief X-macro template for decimal fixed-point C headers.
 *
 * This file is NOT meant to be included directly. Include one of the
 * variant headers (e.g. decimal/n9_2.h) instead.
 *
 * Before including this file, define:
 *   FX_DEC_NAME        — token suffix, e.g. n9_2
 *   FX_DEC_SCALE       — 10^Scale, e.g. INT64_C(100)
 *   FX_DEC_SCALE_DIGITS— number of fractional decimal digits, e.g. 2
 *   FX_DEC_MAX_RAW     — maximum raw value, e.g. INT64_C(999999999)
 *   FX_DEC_MIN_RAW     — minimum raw value, e.g. INT64_C(-999999999)
 *   FX_DEC_NEEDS_WIDE  — define (to 1) if mul/div need 128-bit intermediates
 *
 * All function names are built via token pasting with FX_DEC_NAME.
 * All functions are static inline, zero-overhead abstractions.
 * Ordinary arithmetic does not check for overflow (caller ensures range);
 * _sat suffixed versions use clamping to [MIN, MAX].
 */

/* ============================================================================
 *  Internal name-building helpers
 * ============================================================================ */

#define FX_DEC_CAT_INNER(a, b) a##b
#define FX_DEC_CAT(a, b) FX_DEC_CAT_INNER(a, b)
#define FX_DEC_STR_INNER(x) #x
#define FX_DEC_STR(x) FX_DEC_STR_INNER(x)

#define FX_DEC_TY       FX_DEC_CAT(fx_dec_, FX_DEC_NAME)
#define FX_DEC_FN(name) FX_DEC_CAT(FX_DEC_TY, FX_DEC_CAT(_, name))

#define FX_DEC_SCALE_F  ((float)(FX_DEC_SCALE))

/* ============================================================================
 *  Type definition
 * ============================================================================ */

typedef struct { int64_t raw; } FX_DEC_TY;

/* ============================================================================
 *  128-bit intermediate helpers (MSVC fallback)
 * ============================================================================ */

#if defined(FX_DEC_NEEDS_WIDE) && !defined(FX_HAS_INT128) && defined(FX_COMPILER_MSVC)
#  include <intrin.h>
#  if defined(FX_HAS_MSVC_MUL128)

/**
 * 128-bit / 64-bit 无符号除法。
 * 前提条件: uh < d（高 64 位必须小于除数），否则商丢失。
 *          本库所有调用点均满足此条件（UH 来自 64×64→128 乘法高位，且 d = FX_DEC_SCALE 始终大于该高位）。
 * 返回值: 商
 * rem:    余数（若非 NULL）
 */
static inline uint64_t FX_DEC_FN(w__udivmod128)(uint64_t uh, uint64_t ul,
                                                 uint64_t d, uint64_t* rem)
{
    if (uh == 0) {
        if (rem) *rem = ul % d;
        return ul / d;
    }
#if FX_DEBUG
    if (uh >= d) { if (rem) *rem = 0; return 0; }
#endif
    uint64_t q = 0;
    uint64_t r = 0;
    /* 第一段循环处理 uh：仅推进余数状态，不产生商位（uh < d 保证商来自 ul） */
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

static inline int64_t FX_DEC_FN(w__mul128)(int64_t a, int64_t b, int64_t* hi)
{
    return _mul128(a, b, hi);
}

#  else /* MSVC but no _mul128 (e.g. x86) */

static inline void FX_DEC_FN(w__mul64u)(uint64_t a, uint64_t b,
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

static inline uint64_t FX_DEC_FN(w__udivmod128)(uint64_t uh, uint64_t ul,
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

static inline int64_t FX_DEC_FN(w__mul128)(int64_t a, int64_t b, int64_t* hi)
{
    int neg = ((a < 0) != (b < 0));
    uint64_t ua = (uint64_t)(a < 0 ? -a : a);
    uint64_t ub = (uint64_t)(b < 0 ? -b : b);
    uint64_t rhi, rlo;
    FX_DEC_FN(w__mul64u)(ua, ub, &rhi, &rlo);
    if (neg) {
        rlo = ~rlo + 1;
        rhi = ~rhi + (rlo == 0 ? 1 : 0);
    }
    *hi = (int64_t)rhi;
    return (int64_t)rlo;
}

#  endif /* FX_HAS_MSVC_MUL128 */
#endif /* FX_DEC_NEEDS_WIDE && !FX_HAS_INT128 && FX_COMPILER_MSVC */

/* ============================================================================
 *  Construction
 * ============================================================================ */

/** From raw int64_t value. */
static inline FX_DEC_TY FX_DEC_FN(from_raw)(int64_t raw)
{
    FX_DEC_TY r;
    r.raw = raw;
    return r;
}

/**
 * From int64_t integer.
 * Computes n * SCALE, saturates on overflow.
 */
static inline FX_DEC_TY FX_DEC_FN(from_int)(int64_t n)
{
    FX_DEC_TY r;
#if defined(FX_DEC_NEEDS_WIDE) && defined(FX_HAS_INT128)
    __int128 val = (__int128)n * FX_DEC_SCALE;
    if (val > FX_DEC_MAX_RAW) {
        r.raw = FX_DEC_MAX_RAW;
    } else if (val < FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MIN_RAW;
    } else {
        r.raw = (int64_t)val;
    }
#else
    if (n > FX_DEC_MAX_RAW / FX_DEC_SCALE) {
        r.raw = FX_DEC_MAX_RAW;
    } else if (n < FX_DEC_MIN_RAW / FX_DEC_SCALE) {
        /* C 整数除法向零截断，对于负值等于 ceil 除法。
         * 由于 MAX_RAW = 10^P-1 永不被 SCALE = 10^S 整除，
         * MIN_RAW / SCALE 的 ceil 严格大于 floor，
         * 因此 n < ceil 能正确捕获 floor(n) 的溢出。
         * 例: MIN_RAW=-9999999 SCALE=100 → trunc=-99999, n<-99999 捕获 n=-100000 */
        r.raw = FX_DEC_MIN_RAW;
    } else {
        r.raw = n * FX_DEC_SCALE;
    }
#endif
    return r;
}

/**
 * From float.
 * Saturates on overflow.
 */
static inline FX_DEC_TY FX_DEC_FN(from_float)(float f)
{
    float scaled = f * FX_DEC_SCALE_F;
    if (scaled != scaled) {  /* NaN check */
        FX_DEC_TY r = {0};
        return r;
    }
    FX_DEC_TY r;
    if (scaled >= (float)FX_DEC_MAX_RAW) {
        r.raw = FX_DEC_MAX_RAW;
    } else if (scaled <= (float)FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MIN_RAW;
    } else {
        r.raw = (int64_t)scaled;
    }
    return r;
}

/**
 * From double.
 * Saturates on overflow.
 */
static inline FX_DEC_TY FX_DEC_FN(from_double)(double d)
{
    double scaled = d * (double)FX_DEC_SCALE;
    if (scaled != scaled) {  /* NaN check */
        FX_DEC_TY r = {0};
        return r;
    }
    FX_DEC_TY r;
    if (scaled >= (double)FX_DEC_MAX_RAW) {
        r.raw = FX_DEC_MAX_RAW;
    } else if (scaled <= (double)FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MIN_RAW;
    } else {
        r.raw = (int64_t)scaled;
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
static inline int FX_DEC_FN(try_from_string)(const char* str, FX_DEC_TY* out)
{
    FX_DEC_TY zero = { 0 };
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
    int overflowed = 0;

    /* Max integer part that won't overflow when multiplied by scale */
    const int64_t max_int_part = FX_DEC_MAX_RAW / FX_DEC_SCALE;

    while (*p && *p != '.') {
        if (*p < '0' || *p > '9') {
            if (out) *out = zero;
            return -1;
        }
        if (int_part <= (INT64_MAX - 9) / 10) {
            int_part = int_part * 10 + (*p - '0');
        } else {
            int_part = INT64_MAX; /* will saturate below */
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
            if (frac_digits < FX_DEC_SCALE_DIGITS) {
                frac_part = frac_part * 10 + (*p - '0');
                frac_digits++;
            }
            p++;
        }
    }

    /* Pad fractional part to Scale digits */
    while (frac_digits < FX_DEC_SCALE_DIGITS) {
        frac_part *= 10;
        frac_digits++;
    }

    /* Combine: int_part * scale + frac_part, saturate on overflow */
    int saturated = 0;
    int64_t result;
    if (int_part > max_int_part) {
        result = negative ? FX_DEC_MIN_RAW : FX_DEC_MAX_RAW;
        saturated = 1;
    } else {
        result = int_part * FX_DEC_SCALE + frac_part;
        if (negative) result = -result;
        if (result > FX_DEC_MAX_RAW) { result = FX_DEC_MAX_RAW; saturated = 1; }
        if (result < FX_DEC_MIN_RAW) { result = FX_DEC_MIN_RAW; saturated = 1; }
    }

    if (out) out->raw = result;
    return saturated ? 1 : 0;
}

/**
 * From string: parses "123456.78" format.
 * Returns zero on failure.
 */
static inline FX_DEC_TY FX_DEC_FN(from_string)(const char* str)
{
    FX_DEC_TY out;
    FX_DEC_FN(try_from_string)(str, &out);
    return out;
}

/**
 * To string: writes "[-]int.frac" to buf.
 * Returns number of characters written (excluding null terminator),
 * or -1 if buf is NULL or size is too small.
 * Always null-terminates if size > 0.
 */
static inline int FX_DEC_FN(to_string)(FX_DEC_TY x, char* buf, size_t size)
{
    /* 快速早期检查：至少需要容纳 "0.0\\0" 或 "-0.0\\0" */
    if (!buf || size < 5) return -1;

    int64_t raw = x.raw;
    int neg = (raw < 0);
    int64_t abs_raw = neg ? -raw : raw;

    int64_t int_part = abs_raw / FX_DEC_SCALE;
    int64_t frac_part = abs_raw % FX_DEC_SCALE;

    /* Build string backwards into local buffer, then copy */
    char tmp[32];
    int pos = 0;

    /* Fractional part (Scale digits) */
    for (int i = 0; i < FX_DEC_SCALE_DIGITS; i++) {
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
static inline float FX_DEC_FN(to_float)(FX_DEC_TY x)
{
    return (float)x.raw / FX_DEC_SCALE_F;
}

/** To double. */
static inline double FX_DEC_FN(to_double)(FX_DEC_TY x)
{
    return (double)x.raw / (double)FX_DEC_SCALE;
}

/**
 * To int64_t, truncating fractional part (toward zero).
 * Example: 42.75 -> 42, -42.75 -> -42
 */
static inline int64_t FX_DEC_FN(to_int)(FX_DEC_TY x)
{
    return x.raw / FX_DEC_SCALE;
}

/**
 * Extract integer part (truncates toward zero).
 * Example:  3.75 -> 3, -3.75 -> -3
 */
static inline int64_t FX_DEC_FN(integer_part)(FX_DEC_TY x)
{
    return x.raw / FX_DEC_SCALE;
}

/**
 * Extract fractional part (keeps sign).
 * Example:  3.75 -> 75, -3.75 -> -75
 */
static inline int64_t FX_DEC_FN(fractional_part)(FX_DEC_TY x)
{
    return x.raw % FX_DEC_SCALE;
}

/* ============================================================================
 *  Arithmetic (no overflow check, caller ensures range)
 * ============================================================================ */

/** Addition: a + b */
static inline FX_DEC_TY FX_DEC_FN(add)(FX_DEC_TY a, FX_DEC_TY b)
{
    FX_DEC_TY r;
    r.raw = a.raw + b.raw;
    return r;
}

/** Subtraction: a - b */
static inline FX_DEC_TY FX_DEC_FN(sub)(FX_DEC_TY a, FX_DEC_TY b)
{
    FX_DEC_TY r;
    r.raw = a.raw - b.raw;
    return r;
}

/**
 * Multiplication: a * b
 * Result = (a.raw * b.raw) / SCALE, with HALF_UP rounding.
 */
static inline FX_DEC_TY FX_DEC_FN(mul)(FX_DEC_TY a, FX_DEC_TY b)
{
    FX_DEC_TY r;
#if defined(FX_DEC_NEEDS_WIDE) && defined(FX_HAS_INT128)
    __int128 product = (__int128)a.raw * b.raw;
    int sign = (product < 0) ? -1 : 1;
    __int128 abs_product = (product < 0) ? -product : product;
    __int128 q = abs_product / FX_DEC_SCALE;
    __int128 rem = abs_product % FX_DEC_SCALE;
    if (rem >= FX_DEC_SCALE / 2) q += 1;
    r.raw = (int64_t)(sign * q);
#elif defined(FX_DEC_NEEDS_WIDE) && defined(FX_COMPILER_MSVC)
    int64_t hi;
    int64_t lo = FX_DEC_FN(w__mul128)(a.raw, b.raw, &hi);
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
    uint64_t q = FX_DEC_FN(w__udivmod128)(uhi, ulo, FX_DEC_SCALE, &rem);
    if (rem >= (uint64_t)(FX_DEC_SCALE / 2)) q += 1;
    r.raw = (int64_t)q * sign;
#elif defined(FX_DEC_NEEDS_WIDE)
#  error "mul requires __int128 or MSVC"
#else
    /* No 128-bit needed: max_raw^2 < INT64_MAX */
    int64_t product = a.raw * b.raw;
    int sign = (product < 0) ? -1 : 1;
    int64_t abs_product = (product < 0) ? -product : product;
    int64_t q = abs_product / FX_DEC_SCALE;
    int64_t rem = abs_product % FX_DEC_SCALE;
    if (rem >= FX_DEC_SCALE / 2) q += 1;
    r.raw = sign * q;
#endif
    return r;
}

/**
 * Division: a / b
 * Result = (a.raw * SCALE) / b.raw, with HALF_UP rounding.
 *
 * Division by zero:
 *   - a == 0  -> ZERO
 *   - a >  0  -> MAX
 *   - a <  0  -> MIN
 * FX_DEBUG mode also triggers assert.
 */
static inline FX_DEC_TY FX_DEC_FN(div)(FX_DEC_TY a, FX_DEC_TY b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "decimal division by zero");
#endif

    if (FX_UNLIKELY(b.raw == 0)) {
        FX_DEC_TY zero = { 0 };
        if (a.raw == 0) return zero;
        FX_DEC_TY r;
        r.raw = (a.raw > 0) ? FX_DEC_MAX_RAW : FX_DEC_MIN_RAW;
        return r;
    }

    FX_DEC_TY r;
#if defined(FX_DEC_NEEDS_WIDE) && defined(FX_HAS_INT128)
    __int128 num = (__int128)a.raw * FX_DEC_SCALE;
    int sign_num = (num < 0) ? -1 : 1;
    int sign_b = (b.raw < 0) ? -1 : 1;
    int sign = sign_num * sign_b;
    __int128 abs_num = (num < 0) ? -num : num;
    __int128 abs_b = (b.raw < 0) ? -(__int128)b.raw : (__int128)b.raw;
    __int128 q = abs_num / abs_b;
    __int128 rem = abs_num % abs_b;
    if (rem * 2 >= abs_b) q += 1;
    r.raw = (int64_t)(sign * q);
#elif defined(FX_DEC_NEEDS_WIDE) && defined(FX_COMPILER_MSVC)
    {
        int64_t num_hi;
        int64_t num_lo = FX_DEC_FN(w__mul128)(a.raw, FX_DEC_SCALE, &num_hi);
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
        uint64_t q = FX_DEC_FN(w__udivmod128)(uhi, ulo, abs_b, &rem);
        if (rem * 2 >= abs_b) q += 1;
        r.raw = (int64_t)q * sign;
    }
#elif defined(FX_DEC_NEEDS_WIDE)
#  error "div requires __int128 or MSVC"
#else
    {
        /* No 128-bit needed: max_raw * SCALE < INT64_MAX */
        int64_t num = a.raw * FX_DEC_SCALE;
        int sign_num = (num < 0) ? -1 : 1;
        int sign_b = (b.raw < 0) ? -1 : 1;
        int sign = sign_num * sign_b;
        int64_t abs_num = (num < 0) ? -num : num;
        int64_t abs_b = (b.raw < 0) ? -b.raw : b.raw;
        int64_t q = abs_num / abs_b;
        int64_t rem = abs_num % abs_b;
        if (rem * 2 >= abs_b) q += 1;
        r.raw = sign * q;
    }
#endif
    return r;
}

/** Unary negation: -a */
static inline FX_DEC_TY FX_DEC_FN(neg)(FX_DEC_TY a)
{
    FX_DEC_TY r;
    r.raw = -a.raw;
    return r;
}

/**
 * Absolute value: |a|
 * Special case: |MIN| saturates to MAX.
 */
static inline FX_DEC_TY FX_DEC_FN(abs)(FX_DEC_TY a)
{
    FX_DEC_TY r;
    if (a.raw == FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MAX_RAW;
    } else {
        r.raw = (a.raw < 0) ? -a.raw : a.raw;
    }
    return r;
}

/* ============================================================================
 *  Saturating arithmetic (_sat suffix)
 *
 *  Clamps result to [MIN, MAX].
 *  Division by zero behavior same as ordinary version.
 * ============================================================================ */

/** Saturating addition: clamp(a + b, MIN, MAX) */
static inline FX_DEC_TY FX_DEC_FN(add_sat)(FX_DEC_TY a, FX_DEC_TY b)
{
    FX_DEC_TY r;
#if defined(FX_DEC_NEEDS_WIDE) && defined(FX_HAS_INT128)
    __int128 result = (__int128)a.raw + b.raw;
    if (result > FX_DEC_MAX_RAW) {
        r.raw = FX_DEC_MAX_RAW;
    } else if (result < FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#else
    /* MAX_RAW + MAX_RAW < INT64_MAX, so plain add won't overflow int64.
       Just clamp to the decimal's valid range. */
    int64_t result = a.raw + b.raw;
    if (result > FX_DEC_MAX_RAW) {
        r.raw = FX_DEC_MAX_RAW;
    } else if (result < FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MIN_RAW;
    } else {
        r.raw = result;
    }
#endif
    return r;
}

/** Saturating subtraction: clamp(a - b, MIN, MAX) */
static inline FX_DEC_TY FX_DEC_FN(sub_sat)(FX_DEC_TY a, FX_DEC_TY b)
{
    FX_DEC_TY r;
#if defined(FX_DEC_NEEDS_WIDE) && defined(FX_HAS_INT128)
    __int128 result = (__int128)a.raw - b.raw;
    if (result > FX_DEC_MAX_RAW) {
        r.raw = FX_DEC_MAX_RAW;
    } else if (result < FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#else
    /* MAX_RAW - MIN_RAW = 2*MAX_RAW < INT64_MAX, so plain sub won't overflow int64.
       Just clamp to the decimal's valid range. */
    int64_t result = a.raw - b.raw;
    if (result > FX_DEC_MAX_RAW) {
        r.raw = FX_DEC_MAX_RAW;
    } else if (result < FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MIN_RAW;
    } else {
        r.raw = result;
    }
#endif
    return r;
}

/** Saturating multiplication: clamp((a * b) / SCALE, MIN, MAX), HALF_UP */
static inline FX_DEC_TY FX_DEC_FN(mul_sat)(FX_DEC_TY a, FX_DEC_TY b)
{
    FX_DEC_TY r;
#if defined(FX_DEC_NEEDS_WIDE) && defined(FX_HAS_INT128)
    __int128 product = (__int128)a.raw * b.raw;
    int sign = (product < 0) ? -1 : 1;
    __int128 abs_product = (product < 0) ? -product : product;
    __int128 q = abs_product / FX_DEC_SCALE;
    __int128 rem = abs_product % FX_DEC_SCALE;
    if (rem >= FX_DEC_SCALE / 2) q += 1;
    __int128 result = sign * q;
    if (result > FX_DEC_MAX_RAW) {
        r.raw = FX_DEC_MAX_RAW;
    } else if (result < FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#elif defined(FX_DEC_NEEDS_WIDE) && defined(FX_COMPILER_MSVC)
    {
        int64_t hi;
        int64_t lo = FX_DEC_FN(w__mul128)(a.raw, b.raw, &hi);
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
        uint64_t q = FX_DEC_FN(w__udivmod128)(uhi, ulo, FX_DEC_SCALE, &rem);
        if (rem >= (uint64_t)(FX_DEC_SCALE / 2)) q += 1;
        int64_t result = (int64_t)q * sign;
        /* Saturate: if the 128-bit intermediate exceeded int64 range, clamp */
        if (uhi >= (uint64_t)(FX_DEC_MAX_RAW / FX_DEC_SCALE) + 1) {
            r.raw = (sign > 0) ? FX_DEC_MAX_RAW : FX_DEC_MIN_RAW;
        } else {
            if (result > FX_DEC_MAX_RAW) {
                r.raw = FX_DEC_MAX_RAW;
            } else if (result < FX_DEC_MIN_RAW) {
                r.raw = FX_DEC_MIN_RAW;
            } else {
                r.raw = result;
            }
        }
    }
#elif defined(FX_DEC_NEEDS_WIDE)
#  error "mul_sat requires __int128 or MSVC"
#else
    {
        /* No 128-bit needed: max_raw^2 < INT64_MAX */
        int64_t product = a.raw * b.raw;
        int sign = (product < 0) ? -1 : 1;
        int64_t abs_product = (product < 0) ? -product : product;
        int64_t q = abs_product / FX_DEC_SCALE;
        int64_t rem = abs_product % FX_DEC_SCALE;
        if (rem >= FX_DEC_SCALE / 2) q += 1;
        int64_t result = sign * q;
        if (result > FX_DEC_MAX_RAW) {
            r.raw = FX_DEC_MAX_RAW;
        } else if (result < FX_DEC_MIN_RAW) {
            r.raw = FX_DEC_MIN_RAW;
        } else {
            r.raw = result;
        }
    }
#endif
    return r;
}

/**
 * Saturating division: clamp((a * SCALE) / b, MIN, MAX), HALF_UP
 *
 * Division by zero:
 *   - a == 0  -> ZERO
 *   - a >  0  -> MAX
 *   - a <  0  -> MIN
 * FX_DEBUG mode also triggers assert.
 */
static inline FX_DEC_TY FX_DEC_FN(div_sat)(FX_DEC_TY a, FX_DEC_TY b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "decimal division by zero");
#endif

    if (FX_UNLIKELY(b.raw == 0)) {
        FX_DEC_TY zero = { 0 };
        if (a.raw == 0) return zero;
        FX_DEC_TY r;
        r.raw = (a.raw > 0) ? FX_DEC_MAX_RAW : FX_DEC_MIN_RAW;
        return r;
    }

    FX_DEC_TY r;
#if defined(FX_DEC_NEEDS_WIDE) && defined(FX_HAS_INT128)
    __int128 num = (__int128)a.raw * FX_DEC_SCALE;
    int sign_num = (num < 0) ? -1 : 1;
    int sign_b = (b.raw < 0) ? -1 : 1;
    int sign = sign_num * sign_b;
    __int128 abs_num = (num < 0) ? -num : num;
    __int128 abs_b = (b.raw < 0) ? -(__int128)b.raw : (__int128)b.raw;
    __int128 q = abs_num / abs_b;
    __int128 rem = abs_num % abs_b;
    if (rem * 2 >= abs_b) q += 1;
    __int128 result = sign * q;
    if (result > FX_DEC_MAX_RAW) {
        r.raw = FX_DEC_MAX_RAW;
    } else if (result < FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MIN_RAW;
    } else {
        r.raw = (int64_t)result;
    }
#elif defined(FX_DEC_NEEDS_WIDE) && defined(FX_COMPILER_MSVC)
    {
        int64_t num_hi;
        int64_t num_lo = FX_DEC_FN(w__mul128)(a.raw, FX_DEC_SCALE, &num_hi);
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
        uint64_t q = FX_DEC_FN(w__udivmod128)(uhi, ulo, abs_b, &rem);
        if (rem * 2 >= abs_b) q += 1;
        int64_t result = (int64_t)q * sign;
        if (result > FX_DEC_MAX_RAW) {
            r.raw = FX_DEC_MAX_RAW;
        } else if (result < FX_DEC_MIN_RAW) {
            r.raw = FX_DEC_MIN_RAW;
        } else {
            r.raw = result;
        }
    }
#elif defined(FX_DEC_NEEDS_WIDE)
#  error "div_sat requires __int128 or MSVC"
#else
    {
        /* No 128-bit needed: max_raw * SCALE < INT64_MAX */
        int64_t num = a.raw * FX_DEC_SCALE;
        int sign_num = (num < 0) ? -1 : 1;
        int sign_b = (b.raw < 0) ? -1 : 1;
        int sign = sign_num * sign_b;
        int64_t abs_num = (num < 0) ? -num : num;
        int64_t abs_b = (b.raw < 0) ? -b.raw : b.raw;
        int64_t q = abs_num / abs_b;
        int64_t rem = abs_num % abs_b;
        if (rem * 2 >= abs_b) q += 1;
        int64_t result = sign * q;
        if (result > FX_DEC_MAX_RAW) {
            r.raw = FX_DEC_MAX_RAW;
        } else if (result < FX_DEC_MIN_RAW) {
            r.raw = FX_DEC_MIN_RAW;
        } else {
            r.raw = result;
        }
    }
#endif
    return r;
}

/** Saturating negation: -a, MIN -> MAX */
static inline FX_DEC_TY FX_DEC_FN(neg_sat)(FX_DEC_TY a)
{
    FX_DEC_TY r;
    if (a.raw == FX_DEC_MIN_RAW) {
        r.raw = FX_DEC_MAX_RAW;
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
static inline int FX_DEC_FN(eq)(FX_DEC_TY a, FX_DEC_TY b)
{
    return a.raw == b.raw;
}

/** a != b */
static inline int FX_DEC_FN(ne)(FX_DEC_TY a, FX_DEC_TY b)
{
    return a.raw != b.raw;
}

/** a < b */
static inline int FX_DEC_FN(lt)(FX_DEC_TY a, FX_DEC_TY b)
{
    return a.raw < b.raw;
}

/** a <= b */
static inline int FX_DEC_FN(le)(FX_DEC_TY a, FX_DEC_TY b)
{
    return a.raw <= b.raw;
}

/** a > b */
static inline int FX_DEC_FN(gt)(FX_DEC_TY a, FX_DEC_TY b)
{
    return a.raw > b.raw;
}

/** a >= b */
static inline int FX_DEC_FN(ge)(FX_DEC_TY a, FX_DEC_TY b)
{
    return a.raw >= b.raw;
}

/**
 * Three-way comparison: a <=> b
 * Returns: -1 (a < b), 0 (a == b), 1 (a > b)
 */
static inline int FX_DEC_FN(cmp)(FX_DEC_TY a, FX_DEC_TY b)
{
    if (a.raw < b.raw) return -1;
    if (a.raw > b.raw) return 1;
    return 0;
}

/* ============================================================================
 *  Query
 * ============================================================================ */

/** Is zero? */
static inline int FX_DEC_FN(is_zero)(FX_DEC_TY a)
{
    return a.raw == 0;
}

/** Is negative? */
static inline int FX_DEC_FN(is_negative)(FX_DEC_TY a)
{
    return a.raw < 0;
}

/** Is positive? */
static inline int FX_DEC_FN(is_positive)(FX_DEC_TY a)
{
    return a.raw > 0;
}

/* ============================================================================
 *  Value operations
 * ============================================================================ */

/** Minimum of a and b (returns a on tie). */
static inline FX_DEC_TY FX_DEC_FN(min)(FX_DEC_TY a, FX_DEC_TY b)
{
    return (a.raw <= b.raw) ? a : b;
}

/** Maximum of a and b (returns a on tie). */
static inline FX_DEC_TY FX_DEC_FN(max)(FX_DEC_TY a, FX_DEC_TY b)
{
    return (a.raw >= b.raw) ? a : b;
}

/** Clamp v to [lo, hi]. */
static inline FX_DEC_TY FX_DEC_FN(clamp)(FX_DEC_TY v, FX_DEC_TY lo, FX_DEC_TY hi)
{
    if (v.raw < lo.raw) return lo;
    if (v.raw > hi.raw) return hi;
    return v;
}

/* ============================================================================
 *  Rounding to integer (returns same type with fractional part removed)
 * ============================================================================ */

/** Truncate toward zero: 3.7 -> 3, -3.7 -> -3 */
static inline FX_DEC_TY FX_DEC_FN(trunc)(FX_DEC_TY x)
{
    FX_DEC_TY r;
    r.raw = x.raw / FX_DEC_SCALE * FX_DEC_SCALE;
    return r;
}

/** Round half away from zero: 3.5 -> 4, -3.5 -> -4, 3.4 -> 3 */
static inline FX_DEC_TY FX_DEC_FN(round)(FX_DEC_TY x)
{
    int64_t q = x.raw / FX_DEC_SCALE;
    int64_t r = x.raw % FX_DEC_SCALE;
    int64_t abs_r = (r < 0) ? -r : r;
    if (abs_r >= FX_DEC_SCALE / 2) {
        q = (x.raw >= 0) ? q + 1 : q - 1;
    }
    FX_DEC_TY result;
    int64_t qr = q * FX_DEC_SCALE;
    if (qr > FX_DEC_MAX_RAW) result.raw = FX_DEC_MAX_RAW;
    else if (qr < FX_DEC_MIN_RAW) result.raw = FX_DEC_MIN_RAW;
    else result.raw = qr;
    return result;
}

/** Floor (toward negative infinity): 3.7 -> 3, -3.7 -> -4 */
static inline FX_DEC_TY FX_DEC_FN(floor)(FX_DEC_TY x)
{
    int64_t q = x.raw / FX_DEC_SCALE;
    int64_t r = x.raw % FX_DEC_SCALE;
    if (r < 0) q -= 1;
    FX_DEC_TY result;
    int64_t qr = q * FX_DEC_SCALE;
    if (qr > FX_DEC_MAX_RAW) result.raw = FX_DEC_MAX_RAW;
    else if (qr < FX_DEC_MIN_RAW) result.raw = FX_DEC_MIN_RAW;
    else result.raw = qr;
    return result;
}

/** Ceil (toward positive infinity): 3.2 -> 4, -3.2 -> -3 */
static inline FX_DEC_TY FX_DEC_FN(ceil)(FX_DEC_TY x)
{
    int64_t q = x.raw / FX_DEC_SCALE;
    int64_t r = x.raw % FX_DEC_SCALE;
    if (r > 0) q += 1;
    FX_DEC_TY result;
    int64_t qr = q * FX_DEC_SCALE;
    if (qr > FX_DEC_MAX_RAW) result.raw = FX_DEC_MAX_RAW;
    else if (qr < FX_DEC_MIN_RAW) result.raw = FX_DEC_MIN_RAW;
    else result.raw = qr;
    return result;
}

/* ============================================================================
 *  Mathematical functions
 * ============================================================================ */

/**
 * Decimal square root.
 * Uses Newton-Raphson integer iteration on raw * SCALE.
 * Negative input returns ZERO.
 *
 * Algorithm: result.raw = isqrt(x.raw * SCALE)
 * Because sqrt(v) * SCALE = sqrt(v * SCALE * SCALE) = sqrt(raw * SCALE)
 *
 * @param x Input value (decimal format)
 * @return sqrt(x), decimal format. Negative input returns ZERO.
 */
static inline FX_DEC_TY FX_DEC_FN(sqrt)(FX_DEC_TY x)
{
    FX_DEC_TY zero = { 0 };
    if (x.raw <= 0) return zero;

#if defined(FX_DEC_NEEDS_WIDE) && defined(FX_HAS_INT128)
    /* Wide path: use __int128 for raw * SCALE */
    __int128 n = (__int128)x.raw * (__int128)FX_DEC_SCALE;
    if (n <= 0) return zero;
    /* Newton-Raphson on __int128 */
    __int128 s = (__int128)1;
    {
        __int128 tmp = n;
        int bits = 0;
        while (tmp > 0) { bits++; tmp >>= 1; }
        s = (__int128)1 << ((bits + 1) / 2);
    }
    {
        int i;
        for (i = 0; i < 8; i++) {
            if (s <= 0) break;
            s = (s + n / s) / 2;
        }
    }
    if (s * s > n) s--;
    if ((s + 1) * (s + 1) <= n) s++;
    FX_DEC_TY r;
    r.raw = (int64_t)s;
    return r;
#else
    /* Narrow path: raw and SCALE are int64, product fits in int64 for P<=9 */
    {
        int64_t n = x.raw * FX_DEC_SCALE;
        if (n <= 0) return zero;
        /* 64-bit Newton-Raphson */
        uint64_t un = (uint64_t)n;
        uint64_t s;
        {
            uint64_t tmp = un;
            int bits = 0;
            while (tmp > 0) { bits++; tmp >>= 1; }
            s = (uint64_t)1 << ((bits + 1) / 2);
        }
        {
            int i;
            for (i = 0; i < 6; i++) {
                if (s == 0) break;
                s = (s + un / s) / 2;
            }
        }
        if (s * s > un) s--;
        if ((s + 1) * (s + 1) <= un) s++;
        FX_DEC_TY r;
        r.raw = (int64_t)s;
        return r;
    }
#endif
}

/**
 * Decimal linear interpolation.
 * lerp(a, b, t) = a + (b - a) * t
 *
 * @param a Start value
 * @param b End value
 * @param t Interpolation factor, typically in [0, 1]
 * @return Interpolated value
 */
static inline FX_DEC_TY FX_DEC_FN(lerp)(FX_DEC_TY a, FX_DEC_TY b, FX_DEC_TY t)
{
    FX_DEC_TY diff = FX_DEC_FN(sub)(b, a);
    FX_DEC_TY prod = FX_DEC_FN(mul)(diff, t);
    return FX_DEC_FN(add)(a, prod);
}

/* ============================================================================
 *  Cleanup — undefine all configuration macros so the template can be
 *  re-included with different parameters in the same translation unit.
 * ============================================================================ */

#undef FX_DEC_NAME
#undef FX_DEC_SCALE
#undef FX_DEC_SCALE_DIGITS
#undef FX_DEC_MAX_RAW
#undef FX_DEC_MIN_RAW
#undef FX_DEC_NEEDS_WIDE

/* Internal helpers */
#undef FX_DEC_CAT_INNER
#undef FX_DEC_CAT
#undef FX_DEC_STR_INNER
#undef FX_DEC_STR
#undef FX_DEC_TY
#undef FX_DEC_FN
#undef FX_DEC_SCALE_F
