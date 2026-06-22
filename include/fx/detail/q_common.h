/**
 * @file q_common.h
 * @brief Shared template for Q-format fixed-point C headers — arithmetic & rounding.
 *
 * This file is NOT meant to be included directly. Include one of the
 * Q-format headers (e.g. q1_15.h, q16.h) instead.
 *
 * Before including this file, define:
 *   FX_Q_NAME       — token suffix, e.g. q1_15, q16
 *   FX_Q_INT_TYPE   — raw storage type (int16_t / int32_t / int64_t)
 *   FX_Q_INT_BITS   — total bits of INT_TYPE (16 / 32 / 64)
 *   FX_Q_FRAC_BITS  — number of fractional bits (15 / 24 / 16 / 32)
 *   FX_Q_SCALE      — 2^FRAC_BITS as an integer literal that fits in INT_TYPE
 *   FX_Q_FRAC_MASK  — low FRAC_BITS bits set (e.g. 0x7FFF, 0xFFFF, 0xFFFFFF)
 *   FX_Q_INT_MAX    — maximum raw value (e.g. INT16_MAX, INT32_MAX)
 *   FX_Q_INT_MIN    — minimum raw value (e.g. INT16_MIN, INT32_MIN)
 *   FX_Q_WIDE_TYPE  — next-wider signed type for intermediates
 *                      (int32_t for int16_t, int64_t for int32_t, __int128 for int64_t)
 *
 * Constants (ZERO, ONE, HALF, MAX, MIN), the type definition, and the
 * FX_Q_*_DEFINED guard are format-specific and remain in each Q header
 * (the typedef must precede this inclusion so constants can use it).
 *
 * Generates:
 *   - Construction: from_raw, from_int, from_float, from_double
 *   - Conversion:   to_float, to_double, to_int
 *   - Arithmetic:   add, sub, mul, div, neg, neg_sat, abs, abs_sat
 *   - Saturating:   add_sat, sub_sat, mul_sat, div_sat
 *   - Bit extract:  integer_part, fractional_part
 *   - Rounding:     floor, ceil, round, trunc
 *
 * All function names are built via token pasting with FX_Q_NAME.
 * All functions are static inline, zero-overhead abstractions.
 * Ordinary arithmetic does not check for overflow (caller ensures range);
 * _sat suffixed versions use wider intermediate types for clamping.
 *
 * Note: q64_64 uses a fundamentally different hi/lo storage layout and does
 * NOT use this template for arithmetic. It only uses q_template.h for
 * comparisons/query/utility functions.
 */

/* ============================================================================
 *  Internal name-building helpers
 * ============================================================================ */

#define FX_Q_CAT_INNER(a, b) a##b
#define FX_Q_CAT(a, b) FX_Q_CAT_INNER(a, b)

#define FX_Q_TY       FX_Q_CAT(fx_, FX_Q_NAME)
#define FX_Q_FN(name) FX_Q_CAT(FX_Q_TY, FX_Q_CAT(_, name))

/* Derived helpers */
#define FX_Q_SCALE_F      ((float)(FX_Q_SCALE))
#define FX_Q_SCALE_D      ((double)(FX_Q_SCALE))
#define FX_Q_FRAC_MASK_D  ((FX_Q_INT_TYPE)(FX_Q_FRAC_MASK))

/* ============================================================================
 *  Construction & Conversion
 * ============================================================================ */

/** From raw integer value. */
static inline FX_Q_TY FX_Q_FN(from_raw)(FX_Q_INT_TYPE raw)
{
    FX_Q_TY r;
    r.raw = raw;
    return r;
}

/**
 * From int64_t.
 * Left-shifts into Q format. Uses wider intermediate to avoid overflow.
 */
static inline FX_Q_TY FX_Q_FN(from_int)(int64_t n)
{
    FX_Q_TY r;
    r.raw = (FX_Q_INT_TYPE)((FX_Q_WIDE_TYPE)n << FX_Q_FRAC_BITS);
    return r;
}

/**
 * From float.
 * Saturates on overflow; NaN returns zero.
 */
static inline FX_Q_TY FX_Q_FN(from_float)(float f)
{
    float scaled = f * FX_Q_SCALE_F;
    if (scaled != scaled) { FX_Q_TY r = {0}; return r; }
    FX_Q_TY r;
    if (scaled >= (float)FX_Q_INT_MAX) {
        r.raw = FX_Q_INT_MAX;
    } else if (scaled <= (float)FX_Q_INT_MIN) {
        r.raw = FX_Q_INT_MIN;
    } else {
        r.raw = (FX_Q_INT_TYPE)scaled;
    }
    return r;
}

/**
 * From double.
 * Saturates on overflow; NaN returns zero.
 */
static inline FX_Q_TY FX_Q_FN(from_double)(double d)
{
    double scaled = d * FX_Q_SCALE_D;
    if (scaled != scaled) { FX_Q_TY r = {0}; return r; }
    FX_Q_TY r;
    if (scaled >= (double)FX_Q_INT_MAX) {
        r.raw = FX_Q_INT_MAX;
    } else if (scaled <= (double)FX_Q_INT_MIN) {
        r.raw = FX_Q_INT_MIN;
    } else {
        r.raw = (FX_Q_INT_TYPE)scaled;
    }
    return r;
}

/** To float (may lose precision). */
static inline float FX_Q_FN(to_float)(FX_Q_TY x)
{
    return (float)x.raw / FX_Q_SCALE_F;
}

/** To double (retains full precision for types up to 32 bits). */
static inline double FX_Q_FN(to_double)(FX_Q_TY x)
{
    return (double)x.raw / FX_Q_SCALE_D;
}

/**
 * To int64_t, truncating fractional part (toward zero).
 * Uses wider type for division to handle sign correctly.
 */
static inline int64_t FX_Q_FN(to_int)(FX_Q_TY x)
{
    return (int64_t)((FX_Q_WIDE_TYPE)x.raw / (FX_Q_WIDE_TYPE)FX_Q_SCALE);
}

/* ============================================================================
 *  Arithmetic (no overflow check, caller ensures range)
 * ============================================================================ */

/** Addition: a + b */
static inline FX_Q_TY FX_Q_FN(add)(FX_Q_TY a, FX_Q_TY b)
{
    FX_Q_TY r;
    r.raw = a.raw + b.raw;
    return r;
}

/** Subtraction: a - b */
static inline FX_Q_TY FX_Q_FN(sub)(FX_Q_TY a, FX_Q_TY b)
{
    FX_Q_TY r;
    r.raw = a.raw - b.raw;
    return r;
}

/**
 * Multiplication: a * b
 * Uses wider intermediate to avoid overflow, with HALF_UP rounding.
 */
static inline FX_Q_TY FX_Q_FN(mul)(FX_Q_TY a, FX_Q_TY b)
{
    FX_Q_WIDE_TYPE product = (FX_Q_WIDE_TYPE)a.raw * b.raw;
    FX_Q_TY r;
    r.raw = (FX_Q_INT_TYPE)(
        (product + ((FX_Q_WIDE_TYPE)1 << (FX_Q_FRAC_BITS - 1))) >> FX_Q_FRAC_BITS);
    return r;
}

/**
 * Division: a / b
 * Left-shifts dividend into wider type, with HALF_UP rounding.
 *
 * Division by zero:
 *   - a == 0  -> ZERO
 *   - a >  0  -> MAX
 *   - a <  0  -> MIN
 * FX_DEBUG mode also triggers assert.
 */
static inline FX_Q_TY FX_Q_FN(div)(FX_Q_TY a, FX_Q_TY b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "division by zero");
#endif

    if (FX_UNLIKELY(b.raw == 0)) {
        if (a.raw == 0) return FX_Q_FN(from_raw)(0);
        return (a.raw > 0) ? FX_Q_FN(from_raw)(FX_Q_INT_MAX)
                            : FX_Q_FN(from_raw)(FX_Q_INT_MIN);
    }

    FX_Q_WIDE_TYPE dividend = (FX_Q_WIDE_TYPE)a.raw << FX_Q_FRAC_BITS;
    FX_Q_WIDE_TYPE offset = (dividend ^ b.raw) >= 0
        ? (FX_Q_WIDE_TYPE)(b.raw / 2)
        : -(FX_Q_WIDE_TYPE)(b.raw / 2);
    FX_Q_TY r;
    r.raw = (FX_Q_INT_TYPE)((dividend + offset) / b.raw);
    return r;
}

/** Unary negation: -a (no overflow check) */
static inline FX_Q_TY FX_Q_FN(neg)(FX_Q_TY a)
{
    FX_Q_TY r;
    r.raw = -a.raw;
    return r;
}

/**
 * Saturating negation: -a
 * Special case: -MIN overflows, saturates to MAX.
 */
static inline FX_Q_TY FX_Q_FN(neg_sat)(FX_Q_TY a)
{
    FX_Q_TY r;
    if (a.raw == FX_Q_INT_MIN) {
        r.raw = FX_Q_INT_MAX;
    } else {
        r.raw = -a.raw;
    }
    return r;
}

/** Absolute value: |a| (no overflow check) */
static inline FX_Q_TY FX_Q_FN(abs)(FX_Q_TY a)
{
    FX_Q_TY r;
    r.raw = (a.raw < 0) ? -a.raw : a.raw;
    return r;
}

/**
 * Saturating absolute value: |a|
 * Special case: |MIN| overflows, saturates to MAX.
 */
static inline FX_Q_TY FX_Q_FN(abs_sat)(FX_Q_TY a)
{
    FX_Q_TY r;
    if (a.raw == FX_Q_INT_MIN) {
        r.raw = FX_Q_INT_MAX;
    } else {
        r.raw = (a.raw < 0) ? -a.raw : a.raw;
    }
    return r;
}

/* ============================================================================
 *  Saturating arithmetic (_sat suffix)
 *
 *  Uses wider intermediate type for computation, then clamps to
 *  [FX_Q_INT_MIN, FX_Q_INT_MAX].
 *  Division by zero behavior same as ordinary version.
 * ============================================================================ */

/** Saturating addition: clamp(a + b, MIN, MAX) */
static inline FX_Q_TY FX_Q_FN(add_sat)(FX_Q_TY a, FX_Q_TY b)
{
    FX_Q_WIDE_TYPE result = (FX_Q_WIDE_TYPE)a.raw + b.raw;
    FX_Q_TY r;
    if (result > FX_Q_INT_MAX) {
        r.raw = FX_Q_INT_MAX;
    } else if (result < FX_Q_INT_MIN) {
        r.raw = FX_Q_INT_MIN;
    } else {
        r.raw = (FX_Q_INT_TYPE)result;
    }
    return r;
}

/** Saturating subtraction: clamp(a - b, MIN, MAX) */
static inline FX_Q_TY FX_Q_FN(sub_sat)(FX_Q_TY a, FX_Q_TY b)
{
    FX_Q_WIDE_TYPE result = (FX_Q_WIDE_TYPE)a.raw - b.raw;
    FX_Q_TY r;
    if (result > FX_Q_INT_MAX) {
        r.raw = FX_Q_INT_MAX;
    } else if (result < FX_Q_INT_MIN) {
        r.raw = FX_Q_INT_MIN;
    } else {
        r.raw = (FX_Q_INT_TYPE)result;
    }
    return r;
}

/** Saturating multiplication: clamp(mul(a, b), MIN, MAX) */
static inline FX_Q_TY FX_Q_FN(mul_sat)(FX_Q_TY a, FX_Q_TY b)
{
    FX_Q_WIDE_TYPE result =
        ((FX_Q_WIDE_TYPE)a.raw * b.raw + ((FX_Q_WIDE_TYPE)1 << (FX_Q_FRAC_BITS - 1)))
        >> FX_Q_FRAC_BITS;
    FX_Q_TY r;
    if (result > FX_Q_INT_MAX) {
        r.raw = FX_Q_INT_MAX;
    } else if (result < FX_Q_INT_MIN) {
        r.raw = FX_Q_INT_MIN;
    } else {
        r.raw = (FX_Q_INT_TYPE)result;
    }
    return r;
}

/**
 * Saturating division: clamp(div(a, b), MIN, MAX)
 *
 * Division by zero:
 *   - a == 0  -> ZERO
 *   - a >  0  -> MAX
 *   - a <  0  -> MIN
 * FX_DEBUG mode also triggers assert.
 */
static inline FX_Q_TY FX_Q_FN(div_sat)(FX_Q_TY a, FX_Q_TY b)
{
#if FX_DEBUG
    assert(b.raw != 0 && "division by zero");
#endif

    if (FX_UNLIKELY(b.raw == 0)) {
        if (a.raw == 0) return FX_Q_FN(from_raw)(0);
        return (a.raw > 0) ? FX_Q_FN(from_raw)(FX_Q_INT_MAX)
                            : FX_Q_FN(from_raw)(FX_Q_INT_MIN);
    }

    FX_Q_WIDE_TYPE dividend = (FX_Q_WIDE_TYPE)a.raw << FX_Q_FRAC_BITS;
    FX_Q_WIDE_TYPE offset = (dividend ^ b.raw) >= 0
        ? (FX_Q_WIDE_TYPE)(b.raw / 2)
        : -(FX_Q_WIDE_TYPE)(b.raw / 2);
    FX_Q_WIDE_TYPE result = (dividend + offset) / b.raw;
    FX_Q_TY r;
    if (result > FX_Q_INT_MAX) {
        r.raw = FX_Q_INT_MAX;
    } else if (result < FX_Q_INT_MIN) {
        r.raw = FX_Q_INT_MIN;
    } else {
        r.raw = (FX_Q_INT_TYPE)result;
    }
    return r;
}

/* ============================================================================
 *  Bit extraction
 * ============================================================================ */

/**
 * Extract integer part (arithmetic right shift, floor semantics for negatives).
 */
static inline FX_Q_INT_TYPE FX_Q_FN(integer_part)(FX_Q_TY a)
{
    return (FX_Q_INT_TYPE)(a.raw >> FX_Q_FRAC_BITS);
}

/**
 * Extract fractional part raw bits (unsigned, range [0, FX_Q_FRAC_MASK]).
 * For negatives, returns two's complement low bits.
 */
static inline FX_Q_INT_TYPE FX_Q_FN(fractional_part)(FX_Q_TY a)
{
    return (FX_Q_INT_TYPE)(a.raw & FX_Q_FRAC_MASK);
}

/* ============================================================================
 *  Rounding functions
 *
 *  Returns same type with fractional part zeroed.
 * ============================================================================ */

/**
 * Floor (toward negative infinity).
 * Masks off fractional bits. Works for both positive and negative values.
 */
static inline FX_Q_TY FX_Q_FN(floor)(FX_Q_TY a)
{
    FX_Q_TY r;
    r.raw = (FX_Q_INT_TYPE)(a.raw & ~FX_Q_FRAC_MASK_D);
    return r;
}

/**
 * Ceil (toward positive infinity).
 * Uses wider type to avoid overflow when adding 1.0.
 */
static inline FX_Q_TY FX_Q_FN(ceil)(FX_Q_TY a)
{
    FX_Q_TY r;
    FX_Q_INT_TYPE base = (FX_Q_INT_TYPE)(a.raw & ~FX_Q_FRAC_MASK_D);
    int has_frac = ((a.raw & FX_Q_FRAC_MASK) != 0);
    if (has_frac) {
        FX_Q_WIDE_TYPE result =
            (FX_Q_WIDE_TYPE)base + ((FX_Q_WIDE_TYPE)1 << FX_Q_FRAC_BITS);
        r.raw = (result > FX_Q_INT_MAX) ? FX_Q_INT_MAX : (FX_Q_INT_TYPE)result;
    } else {
        r.raw = base;
    }
    return r;
}

/**
 * Round half away from zero.
 * Uses wider type to avoid overflow in bias addition.
 */
static inline FX_Q_TY FX_Q_FN(round)(FX_Q_TY a)
{
    FX_Q_TY r;
    FX_Q_INT_TYPE half = ((FX_Q_INT_TYPE)1 << (FX_Q_FRAC_BITS - 1));
    if (a.raw >= 0) {
        FX_Q_WIDE_TYPE biased = (FX_Q_WIDE_TYPE)a.raw + half;
        r.raw = (FX_Q_INT_TYPE)(biased & ~FX_Q_FRAC_MASK_D);
        if (biased > FX_Q_INT_MAX) {
            r.raw = (FX_Q_INT_TYPE)(FX_Q_INT_MAX & ~FX_Q_FRAC_MASK_D);
        }
    } else {
        /* Exact integer: no rounding needed */
        if ((a.raw & FX_Q_FRAC_MASK) == 0) return a;
        FX_Q_WIDE_TYPE biased = (FX_Q_WIDE_TYPE)a.raw - half;
        r.raw = (FX_Q_INT_TYPE)(biased & ~FX_Q_FRAC_MASK_D);
        if (biased & FX_Q_FRAC_MASK)
            r.raw += ((FX_Q_INT_TYPE)1 << FX_Q_FRAC_BITS);
    }
    return r;
}

/**
 * Truncate toward zero.
 * Masks off fractional bits, adds 1 integer unit for negative with fractional part.
 */
static inline FX_Q_TY FX_Q_FN(trunc)(FX_Q_TY a)
{
    FX_Q_TY r;
    r.raw = (FX_Q_INT_TYPE)(a.raw & ~FX_Q_FRAC_MASK_D);
    /* Negative with fractional part: round toward zero (add 1 integer unit) */
    if (a.raw < 0 && (a.raw & FX_Q_FRAC_MASK)) {
        r.raw = (FX_Q_INT_TYPE)(
            (FX_Q_WIDE_TYPE)r.raw + ((FX_Q_WIDE_TYPE)1 << FX_Q_FRAC_BITS));
    }
    return r;
}

/* ============================================================================
 *  Cleanup — undefine all configuration macros so the template can be
 *  re-included with different parameters in the same translation unit.
 * ============================================================================ */

/* Configuration macros */
#undef FX_Q_NAME
#undef FX_Q_INT_TYPE
#undef FX_Q_INT_BITS
#undef FX_Q_FRAC_BITS
#undef FX_Q_SCALE
#undef FX_Q_INT_MAX
#undef FX_Q_INT_MIN
#undef FX_Q_WIDE_TYPE
#undef FX_Q_FRAC_MASK

/* Derived helpers */
#undef FX_Q_SCALE_F
#undef FX_Q_SCALE_D
#undef FX_Q_FRAC_MASK_D

/* Internal helpers */
#undef FX_Q_CAT_INNER
#undef FX_Q_CAT
#undef FX_Q_TY
#undef FX_Q_FN
