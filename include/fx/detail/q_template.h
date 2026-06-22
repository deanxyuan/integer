/**
 * @file q_template.h
 * @brief Shared template for Q-format fixed-point C headers.
 *
 * This file is NOT meant to be included directly. Include one of the
 * Q-format headers (e.g. q1_15.h, q16.h) instead.
 *
 * Before including this file, define:
 *   FX_Q_NAME   — token suffix, e.g. q1_15, q16, q64_64
 *   FX_Q_INT_TYPE — raw storage type for single-field types (int16_t/int32_t/int64_t)
 *   FX_Q_USE_HILO — define if the type uses hi/lo dual-field storage (q64_64)
 *
 * All function names are built via token pasting with FX_Q_NAME.
 * All functions are static inline, zero-overhead abstractions.
 *
 * Generates:
 *   - Comparison: eq, ne, lt, le, gt, ge, cmp
 *   - Query:      is_zero, is_negative, is_positive
 *   - Utility:    min, max, clamp
 */

/* ============================================================================
 *  Internal name-building helpers
 * ============================================================================ */

#define FX_Q_CAT_INNER(a, b) a##b
#define FX_Q_CAT(a, b) FX_Q_CAT_INNER(a, b)

#define FX_Q_TY       FX_Q_CAT(fx_, FX_Q_NAME)
#define FX_Q_FN(name) FX_Q_CAT(FX_Q_TY, FX_Q_CAT(_, name))

/* ============================================================================
 *  Comparison operations
 * ============================================================================ */

#if defined(FX_Q_USE_HILO)

/** a == b */
static inline int FX_Q_FN(eq)(FX_Q_TY a, FX_Q_TY b)
{
    return a.hi == b.hi && a.lo == b.lo;
}

/** a != b */
static inline int FX_Q_FN(ne)(FX_Q_TY a, FX_Q_TY b)
{
    return a.hi != b.hi || a.lo != b.lo;
}

/** a < b */
static inline int FX_Q_FN(lt)(FX_Q_TY a, FX_Q_TY b)
{
    if (a.hi != b.hi) return a.hi < b.hi;
    return a.lo < b.lo;
}

/** a <= b */
static inline int FX_Q_FN(le)(FX_Q_TY a, FX_Q_TY b)
{
    if (a.hi != b.hi) return a.hi < b.hi;
    return a.lo <= b.lo;
}

/** a > b */
static inline int FX_Q_FN(gt)(FX_Q_TY a, FX_Q_TY b)
{
    if (a.hi != b.hi) return a.hi > b.hi;
    return a.lo > b.lo;
}

/** a >= b */
static inline int FX_Q_FN(ge)(FX_Q_TY a, FX_Q_TY b)
{
    if (a.hi != b.hi) return a.hi > b.hi;
    return a.lo >= b.lo;
}

/**
 * Three-way comparison: a <=> b
 * Returns: -1 (a < b), 0 (a == b), 1 (a > b)
 */
static inline int FX_Q_FN(cmp)(FX_Q_TY a, FX_Q_TY b)
{
    if (a.hi != b.hi) return (a.hi < b.hi) ? -1 : 1;
    if (a.lo < b.lo) return -1;
    if (a.lo > b.lo) return 1;
    return 0;
}

#else /* single-field raw storage */

/** a == b */
static inline int FX_Q_FN(eq)(FX_Q_TY a, FX_Q_TY b)
{
    return a.raw == b.raw;
}

/** a != b */
static inline int FX_Q_FN(ne)(FX_Q_TY a, FX_Q_TY b)
{
    return a.raw != b.raw;
}

/** a < b */
static inline int FX_Q_FN(lt)(FX_Q_TY a, FX_Q_TY b)
{
    return a.raw < b.raw;
}

/** a <= b */
static inline int FX_Q_FN(le)(FX_Q_TY a, FX_Q_TY b)
{
    return a.raw <= b.raw;
}

/** a > b */
static inline int FX_Q_FN(gt)(FX_Q_TY a, FX_Q_TY b)
{
    return a.raw > b.raw;
}

/** a >= b */
static inline int FX_Q_FN(ge)(FX_Q_TY a, FX_Q_TY b)
{
    return a.raw >= b.raw;
}

/**
 * Three-way comparison: a <=> b
 * Returns: -1 (a < b), 0 (a == b), 1 (a > b)
 */
static inline int FX_Q_FN(cmp)(FX_Q_TY a, FX_Q_TY b)
{
    if (a.raw < b.raw) return -1;
    if (a.raw > b.raw) return 1;
    return 0;
}

#endif /* FX_Q_USE_HILO */

/* ============================================================================
 *  Query functions
 * ============================================================================ */

#if defined(FX_Q_USE_HILO)

/** Test if value is zero */
static inline int FX_Q_FN(is_zero)(FX_Q_TY a)
{
    return a.hi == 0 && a.lo == 0;
}

/** Test if value is negative (excluding zero) */
static inline int FX_Q_FN(is_negative)(FX_Q_TY a)
{
    return a.hi < 0;
}

/** Test if value is positive (excluding zero) */
static inline int FX_Q_FN(is_positive)(FX_Q_TY a)
{
    return a.hi > 0 || (a.hi == 0 && a.lo != 0);
}

#else

/** Test if value is zero */
static inline int FX_Q_FN(is_zero)(FX_Q_TY a)
{
    return a.raw == 0;
}

/** Test if value is negative (excluding zero) */
static inline int FX_Q_FN(is_negative)(FX_Q_TY a)
{
    return a.raw < 0;
}

/** Test if value is positive (excluding zero) */
static inline int FX_Q_FN(is_positive)(FX_Q_TY a)
{
    return a.raw > 0;
}

#endif /* FX_Q_USE_HILO */

/* ============================================================================
 *  Utility: min, max, clamp
 *
 *  Define FX_Q_NO_MIN_MAX_CLAMP before including to skip generation
 *  (e.g. when these are already defined elsewhere, like math_sqrt.h for q16).
 * ============================================================================ */

#if !defined(FX_Q_NO_MIN_MAX_CLAMP)

/** Return the smaller of two values */
static inline FX_Q_TY FX_Q_FN(min)(FX_Q_TY a, FX_Q_TY b)
{
    return FX_Q_FN(lt)(a, b) ? a : b;
}

/** Return the larger of two values */
static inline FX_Q_TY FX_Q_FN(max)(FX_Q_TY a, FX_Q_TY b)
{
    return FX_Q_FN(gt)(a, b) ? a : b;
}

/** Clamp value to [lo, hi] range */
static inline FX_Q_TY FX_Q_FN(clamp)(FX_Q_TY x, FX_Q_TY lo, FX_Q_TY hi)
{
    if (FX_Q_FN(lt)(x, lo)) return lo;
    if (FX_Q_FN(gt)(x, hi)) return hi;
    return x;
}

#endif /* !FX_Q_NO_MIN_MAX_CLAMP */

/* ============================================================================
 *  Undefine internal macros to avoid pollution
 * ============================================================================ */

#undef FX_Q_CAT_INNER
#undef FX_Q_CAT
#undef FX_Q_TY
#undef FX_Q_FN
#undef FX_Q_NO_MIN_MAX_CLAMP
