/**
 * @file test_numeric_limits.cpp
 * @brief std::numeric_limits specializations correctness tests
 *
 * Verifies compile-time (static_assert) and runtime properties for:
 *   - fx::fx_int128  (only when !FX_HAS_INT128, i.e. MSVC software fallback)
 *   - fx::fixed_point<BaseType, IntBits, FracBits>  (all instantiations)
 */

#include <cstdint>
#include <limits>
#include <type_traits>

#include "fx/fx.hpp"
#include "fx/common/numeric_limits.h"
#include "testfx.h"

/* ============================================================================
 *  static_assert: compile-time constants (fixed_point)
 * ============================================================================ */

using NL15 = std::numeric_limits<fx::q1_15>;
using NL16 = std::numeric_limits<fx::q16>;

static_assert(NL15::is_specialized,    "q1_15 is_specialized");
static_assert(NL15::is_signed,         "q1_15 is_signed");
static_assert(!NL15::is_integer,       "q1_15 is not integer");
static_assert(NL15::is_exact,          "q1_15 is_exact");
static_assert(!NL15::has_infinity,     "q1_15 no infinity");
static_assert(!NL15::has_quiet_NaN,    "q1_15 no quiet NaN");
static_assert(!NL15::has_signaling_NaN,"q1_15 no signaling NaN");
static_assert(!NL15::is_iec559,        "q1_15 not IEC 559");
static_assert(NL15::is_bounded,        "q1_15 is_bounded");
static_assert(!NL15::is_modulo,        "q1_15 not modulo");
static_assert(NL15::radix == 2,        "q1_15 radix == 2");
static_assert(NL15::digits == 0,       "q1_15 digits == 0 (no integer bits beyond sign)");
static_assert(NL15::digits10 == 0,     "q1_15 digits10 == 0");

static_assert(NL16::is_specialized,    "q16 is_specialized");
static_assert(NL16::is_signed,         "q16 is_signed");
static_assert(!NL16::is_integer,       "q16 is not integer");
static_assert(NL16::is_exact,          "q16 is_exact");
static_assert(!NL16::has_infinity,     "q16 no infinity");
static_assert(!NL16::is_iec559,        "q16 not IEC 559");
static_assert(NL16::is_bounded,        "q16 is_bounded");
static_assert(!NL16::is_modulo,        "q16 not modulo");
static_assert(NL16::radix == 2,        "q16 radix == 2");
static_assert(NL16::digits == 15,      "q16 digits == 15");
static_assert(NL16::digits10 == 4,     "q16 digits10 == 4");
static_assert(NL16::min_exponent == -16,   "q16 min_exponent == -16");
static_assert(NL16::max_exponent == 15,    "q16 max_exponent == 15");

/* ============================================================================
 *  static_assert: fx_int128 (software fallback only)
 * ============================================================================ */

#if !defined(FX_HAS_INT128)

using NL128 = std::numeric_limits<fx::fx_int128>;

static_assert(NL128::is_specialized,    "fx_int128 is_specialized");
static_assert(NL128::is_signed,         "fx_int128 is_signed");
static_assert(NL128::is_integer,        "fx_int128 is_integer");
static_assert(NL128::is_exact,          "fx_int128 is_exact");
static_assert(!NL128::has_infinity,     "fx_int128 no infinity");
static_assert(!NL128::has_quiet_NaN,    "fx_int128 no quiet NaN");
static_assert(!NL128::has_signaling_NaN,"fx_int128 no signaling NaN");
static_assert(!NL128::is_iec559,        "fx_int128 not IEC 559");
static_assert(NL128::is_bounded,        "fx_int128 is_bounded");
static_assert(NL128::is_modulo,         "fx_int128 is_modulo");
static_assert(NL128::digits == 127,     "fx_int128 digits == 127");
static_assert(NL128::digits10 == 38,    "fx_int128 digits10 == 38");
static_assert(NL128::radix == 2,        "fx_int128 radix == 2");
static_assert(NL128::round_style == std::round_toward_zero, "fx_int128 round toward zero");

#endif // !FX_HAS_INT128

/* ============================================================================
 *  Runtime: numeric_limits<fx::fx_int128>
 * ============================================================================ */

#if !defined(FX_HAS_INT128)

static void test_int128_limits()
{
    std::printf("=== numeric_limits<fx_int128> ===\n");

    using NL = std::numeric_limits<fx::fx_int128>;

    /* type traits (redundant with static_assert, but validates at runtime too) */
    TEST(NL::is_specialized,  "int128: is_specialized");
    TEST(NL::is_signed,       "int128: is_signed");
    TEST(NL::is_integer,      "int128: is_integer");
    TEST(NL::is_exact,        "int128: is_exact");
    TEST(!NL::has_infinity,   "int128: no infinity");
    TEST(!NL::has_quiet_NaN,  "int128: no quiet NaN");
    TEST(NL::is_bounded,      "int128: is_bounded");
    TEST(NL::is_modulo,       "int128: is_modulo");

    /* digit counts */
    TEST(NL::digits == 127,   "int128: digits == 127");
    TEST(NL::digits10 == 38,  "int128: digits10 == 38");
    TEST(NL::radix == 2,      "int128: radix == 2");

    /* min() = -2^127 : hi=0x8000000000000000, lo=0x0000000000000000 */
    {
        fx::fx_int128 mn = NL::min();
        TEST(mn.hi == INT64_MIN, "int128: min().hi == INT64_MIN");
        TEST(mn.lo == 0,         "int128: min().lo == 0");
    }

    /* lowest() same as min() */
    {
        fx::fx_int128 lo = NL::lowest();
        TEST(lo.hi == INT64_MIN, "int128: lowest().hi == INT64_MIN");
        TEST(lo.lo == 0,         "int128: lowest().lo == 0");
    }

    /* max() = 2^127-1 : hi=0x7FFFFFFFFFFFFFFF, lo=0xFFFFFFFFFFFFFFFF */
    {
        fx::fx_int128 mx = NL::max();
        TEST(mx.hi == INT64_MAX, "int128: max().hi == INT64_MAX");
        TEST(mx.lo == (int64_t)UINT64_MAX, "int128: max().lo == UINT64_MAX");
    }

    /* epsilon() = 1 in raw : hi=0, lo=1 */
    {
        fx::fx_int128 ep = NL::epsilon();
        TEST(ep.hi == 0, "int128: epsilon().hi == 0");
        TEST(ep.lo == 1, "int128: epsilon().lo == 1");
    }

    /* N/A values return zero */
    {
        fx::fx_int128 z(0);
        TEST(NL::infinity()      == z, "int128: infinity() == 0");
        TEST(NL::quiet_NaN()     == z, "int128: quiet_NaN() == 0");
        TEST(NL::signaling_NaN() == z, "int128: signaling_NaN() == 0");
        TEST(NL::denorm_min()    == z, "int128: denorm_min() == 0");
        TEST(NL::round_error()   == z, "int128: round_error() == 0");
    }
}

#endif // !FX_HAS_INT128

/* ============================================================================
 *  Runtime: numeric_limits<fx::q1_15>
 * ============================================================================ */

static void test_q1_15_limits()
{
    std::printf("=== numeric_limits<q1_15> ===\n");

    using Fp = fx::q1_15;
    using NL = std::numeric_limits<Fp>;

    /* type traits */
    TEST(NL::is_specialized,  "q1_15: is_specialized");
    TEST(NL::is_signed,       "q1_15: is_signed");
    TEST(!NL::is_integer,     "q1_15: not integer");
    TEST(NL::is_exact,        "q1_15: is_exact");
    TEST(!NL::has_infinity,   "q1_15: no infinity");
    TEST(NL::is_bounded,      "q1_15: is_bounded");

    /* digits */
    TEST(NL::digits == 0,     "q1_15: digits == 0");
    TEST(NL::digits10 == 0,   "q1_15: digits10 == 0");
    TEST(NL::radix == 2,      "q1_15: radix == 2");

    /* min() = 2^(-15) = 1/32768 */
    {
        Fp mn = NL::min();
        TEST(mn.raw() == 1,   "q1_15: min().raw() == 1");
        TEST_FLOAT_EQ(mn.to_double(), 1.0 / 32768.0, 0.0001);
    }

    /* max() = (2^15-1) / 2^15 */
    {
        Fp mx = NL::max();
        TEST(mx.raw() == INT16_MAX, "q1_15: max().raw() == INT16_MAX");
        TEST_FLOAT_EQ(mx.to_double(), 32767.0 / 32768.0, 0.0001);
    }

    /* lowest() = -1.0 (raw = INT16_MIN = -32768) */
    {
        Fp lo = NL::lowest();
        TEST(lo.raw() == INT16_MIN, "q1_15: lowest().raw() == INT16_MIN");
        TEST_FLOAT_EQ(lo.to_double(), -1.0, 0.0001);
    }

    /* epsilon() = 2^(-15) */
    {
        Fp ep = NL::epsilon();
        TEST(ep.raw() == 1,   "q1_15: epsilon().raw() == 1");
        TEST_FLOAT_EQ(ep.to_double(), 1.0 / 32768.0, 0.0001);
    }
}

/* ============================================================================
 *  Runtime: numeric_limits<fx::q16>
 * ============================================================================ */

static void test_q16_limits()
{
    std::printf("=== numeric_limits<q16> ===\n");

    using Fp = fx::q16;
    using NL = std::numeric_limits<Fp>;

    /* type traits */
    TEST(NL::is_specialized,  "q16: is_specialized");
    TEST(NL::is_signed,       "q16: is_signed");
    TEST(!NL::is_integer,     "q16: not integer");
    TEST(NL::is_exact,        "q16: is_exact");
    TEST(!NL::has_infinity,   "q16: no infinity");
    TEST(NL::is_bounded,      "q16: is_bounded");

    /* digits */
    TEST(NL::digits == 15,    "q16: digits == 15");
    TEST(NL::digits10 == 4,   "q16: digits10 == 4");
    TEST(NL::radix == 2,      "q16: radix == 2");

    /* min() = 2^(-16) */
    {
        Fp mn = NL::min();
        TEST(mn.raw() == 1,   "q16: min().raw() == 1");
        TEST_FLOAT_EQ(mn.to_double(), 1.0 / 65536.0, 0.00002);
    }

    /* max() = (2^31-1) / 2^16 */
    {
        Fp mx = NL::max();
        TEST(mx.raw() == INT32_MAX, "q16: max().raw() == INT32_MAX");
        TEST_FLOAT_EQ(mx.to_double(), (double)INT32_MAX / 65536.0, 0.00002);
    }

    /* lowest() = -32768.0 (raw = INT32_MIN) */
    {
        Fp lo = NL::lowest();
        TEST(lo.raw() == INT32_MIN, "q16: lowest().raw() == INT32_MIN");
        TEST_FLOAT_EQ(lo.to_double(), -32768.0, 0.00002);
    }

    /* epsilon() = 2^(-16) */
    {
        Fp ep = NL::epsilon();
        TEST(ep.raw() == 1,   "q16: epsilon().raw() == 1");
        TEST_FLOAT_EQ(ep.to_double(), 1.0 / 65536.0, 0.00002);
    }
}

/* ============================================================================
 *  Runtime: numeric_limits for additional fixed_point types
 * ============================================================================ */

static void test_q8_24_limits()
{
    std::printf("=== numeric_limits<q8_24> ===\n");

    using Fp = fx::fixed_point<int32_t, 8, 24>;
    using NL = std::numeric_limits<Fp>;

    TEST(NL::is_specialized,  "q8_24: is_specialized");
    TEST(NL::is_signed,       "q8_24: is_signed");
    TEST(!NL::is_integer,     "q8_24: not integer");
    TEST(NL::digits == 7,     "q8_24: digits == 7");
    TEST(NL::digits10 == 2,   "q8_24: digits10 == 2");

    /* min() = 2^(-24) */
    {
        Fp mn = NL::min();
        TEST(mn.raw() == 1,   "q8_24: min().raw() == 1");
        TEST_FLOAT_EQ(mn.to_double(), 1.0 / (1 << 24), 0.0000001);
    }

    /* max(): raw = INT32_MAX */
    {
        Fp mx = NL::max();
        TEST(mx.raw() == INT32_MAX, "q8_24: max().raw() == INT32_MAX");
    }

    /* lowest(): raw = INT32_MIN */
    {
        Fp lo = NL::lowest();
        TEST(lo.raw() == INT32_MIN, "q8_24: lowest().raw() == INT32_MIN");
    }

    /* epsilon() = 2^(-24) */
    {
        Fp ep = NL::epsilon();
        TEST(ep.raw() == 1,   "q8_24: epsilon().raw() == 1");
    }
}

static void test_q32_32_limits()
{
    std::printf("=== numeric_limits<q32_32> ===\n");

    using Fp = fx::fixed_point<int64_t, 32, 32>;
    using NL = std::numeric_limits<Fp>;

    TEST(NL::is_specialized,  "q32_32: is_specialized");
    TEST(NL::is_signed,       "q32_32: is_signed");
    TEST(!NL::is_integer,     "q32_32: not integer");
    TEST(NL::digits == 31,    "q32_32: digits == 31");
    TEST(NL::digits10 == 9,   "q32_32: digits10 == 9");

    /* min() = 2^(-32) */
    {
        Fp mn = NL::min();
        TEST(mn.raw() == 1,   "q32_32: min().raw() == 1");
    }

    /* max(): raw = INT64_MAX */
    {
        Fp mx = NL::max();
        TEST(mx.raw() == INT64_MAX, "q32_32: max().raw() == INT64_MAX");
    }

    /* lowest(): raw = INT64_MIN */
    {
        Fp lo = NL::lowest();
        TEST(lo.raw() == INT64_MIN, "q32_32: lowest().raw() == INT64_MIN");
    }

    /* epsilon() = 2^(-32) */
    {
        Fp ep = NL::epsilon();
        TEST(ep.raw() == 1,   "q32_32: epsilon().raw() == 1");
    }
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== std::numeric_limits Specialization Tests ===\n\n");

#if !defined(FX_HAS_INT128)
    test_int128_limits();
#endif
    test_q1_15_limits();
    test_q16_limits();
    test_q8_24_limits();
    test_q32_32_limits();

    std::printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
