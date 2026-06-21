/**
 * @file test_decimal_n19_6_c_api.c
 * @brief NUMERIC(19,6) decimal fixed-point C API tests
 */

#include "fx/decimal/n19_6.h"

#if !defined(FX_HAS_INT128)
/* Skip entire test file on platforms without __int128 */
#include <stdio.h>
int main(void) {
    printf("SKIP: __int128 not available\n");
    return 0;
}
#else

#include <stdio.h>
#include <math.h>
#include <string.h>

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

#define TEST_FLOAT_EQ(a, b, eps) TEST(fabs((double)(a) - (double)(b)) < (eps), #a " ~= " #b)

/* ============================================================================
 *  Construction & Conversion
 * ============================================================================ */

static void test_construction(void)
{
    printf("=== N19.6 Construction & Conversion ===\n");

    /* from_raw / to_double round-trip */
    fx_dec_n19_6 x = fx_dec_n19_6_from_raw(1000000); /* 1.000000 */
    TEST_FLOAT_EQ(fx_dec_n19_6_to_double(x), 1.0, 1e-9);

    x = fx_dec_n19_6_from_raw(3141500); /* 3.141500 */
    TEST_FLOAT_EQ(fx_dec_n19_6_to_double(x), 3.1415, 1e-9);

    x = fx_dec_n19_6_from_raw(-5000000); /* -5.000000 */
    TEST_FLOAT_EQ(fx_dec_n19_6_to_double(x), -5.0, 1e-9);

    /* from_int */
    x = fx_dec_n19_6_from_int(42);
    TEST_FLOAT_EQ(fx_dec_n19_6_to_double(x), 42.0, 1e-9);
    TEST(x.raw == 42000000, "from_int(42).raw == 42000000");

    x = fx_dec_n19_6_from_int(-7);
    TEST_FLOAT_EQ(fx_dec_n19_6_to_double(x), -7.0, 1e-9);

    /* from_float */
    x = fx_dec_n19_6_from_float(3.1415f);
    TEST_FLOAT_EQ(fx_dec_n19_6_to_float(x), 3.1415f, 0.001f);

    /* from_double */
    x = fx_dec_n19_6_from_double(2.7182);
    TEST_FLOAT_EQ(fx_dec_n19_6_to_double(x), 2.7182, 0.001);

    /* to_int truncation toward zero */
    x = fx_dec_n19_6_from_raw(3750000); /* 3.750000 */
    TEST(fx_dec_n19_6_to_int(x) == 3, "to_int(3.75) == 3");

    x = fx_dec_n19_6_from_raw(-3750000); /* -3.750000 */
    TEST(fx_dec_n19_6_to_int(x) == -3, "to_int(-3.75) == -3");

    /* integer_part */
    x = fx_dec_n19_6_from_raw(42750000); /* 42.750000 */
    TEST(fx_dec_n19_6_integer_part(x) == 42, "integer_part(42.75) == 42");

    x = fx_dec_n19_6_from_raw(-42750000);
    TEST(fx_dec_n19_6_integer_part(x) == -42, "integer_part(-42.75) == -42");

    /* fractional_part */
    x = fx_dec_n19_6_from_raw(3752500); /* 3.752500 */
    TEST(fx_dec_n19_6_fractional_part(x) == 752500, "fractional_part(3.752500) == 752500");

    x = fx_dec_n19_6_from_raw(-3752500);
    TEST(fx_dec_n19_6_fractional_part(x) == -752500, "fractional_part(-3.752500) == -752500");

    /* from_int large value within range */
    x = fx_dec_n19_6_from_int(INT64_C(9999999999999)); /* MAX_RAW/1000000, safe */
    TEST(x.raw == (__int128)INT64_C(9999999999999) * 1000000, "from_int large positive");

    x = fx_dec_n19_6_from_int(INT64_C(9999999999999999)); /* would overflow */
    TEST(x.raw == FX_DEC_N19_6_MAX_RAW, "from_int saturates to MAX");
}

/* ============================================================================
 *  Constants
 * ============================================================================ */

static void test_constants(void)
{
    printf("=== N19.6 Constants ===\n");

    TEST_FLOAT_EQ(fx_dec_n19_6_to_double(FX_DEC_N19_6_ZERO), 0.0, 1e-9);
    TEST_FLOAT_EQ(fx_dec_n19_6_to_double(FX_DEC_N19_6_ONE), 1.0, 1e-9);

    TEST(FX_DEC_N19_6_MAX.raw == (__int128)9999999999999999999LL, "MAX.raw == 10^19-1");
    TEST(FX_DEC_N19_6_MIN.raw == -((__int128)9999999999999999999LL), "MIN.raw == -(10^19-1)");
}

/* ============================================================================
 *  String
 * ============================================================================ */

static void test_string(void)
{
    printf("=== N19.6 String ===\n");

    char buf[64];
    int len;

    /* to_str basic */
    fx_dec_n19_6 x = fx_dec_n19_6_from_raw(123456700); /* 123.456700 */
    len = fx_dec_n19_6_to_str(x, buf, sizeof(buf));
    TEST(len > 0 && strcmp(buf, "123.456700") == 0, "to_str(123.456700)");

    /* to_str negative */
    x = fx_dec_n19_6_from_raw(-5000000); /* -5.000000 */
    len = fx_dec_n19_6_to_str(x, buf, sizeof(buf));
    TEST(len > 0 && strcmp(buf, "-5.000000") == 0, "to_str(-5.000000)");

    /* to_str zero */
    x = fx_dec_n19_6_from_raw(0);
    len = fx_dec_n19_6_to_str(x, buf, sizeof(buf));
    TEST(len > 0 && strcmp(buf, "0.000000") == 0, "to_str(0.000000)");

    /* from_str basic */
    x = fx_dec_n19_6_from_str("123.456700");
    TEST(x.raw == 123456700, "from_str(123.456700).raw == 123456700");

    x = fx_dec_n19_6_from_str("-0.500000");
    TEST(x.raw == -500000, "from_str(-0.500000).raw == -500000");

    x = fx_dec_n19_6_from_str("42");
    TEST(x.raw == 42000000, "from_str(42).raw == 42000000");

    /* from_str large value */
    x = fx_dec_n19_6_from_str("9999999999999.999999");
    TEST(x.raw == FX_DEC_N19_6_MAX_RAW, "from_str(MAX)");

    /* try_from_str error */
    fx_dec_n19_6 out;
    TEST(fx_dec_n19_6_try_from_str(NULL, &out) == -1, "try_from_str(NULL)");
    TEST(fx_dec_n19_6_try_from_str("", &out) == -1, "try_from_str(\"\")");
    TEST(fx_dec_n19_6_try_from_str("abc", &out) == -1, "try_from_str(abc)");

    /* to_str large value */
    x = fx_dec_n19_6_from_raw(FX_DEC_N19_6_MAX_RAW);
    len = fx_dec_n19_6_to_str(x, buf, sizeof(buf));
    TEST(len > 0 && strcmp(buf, "9999999999999.999999") == 0, "to_str(MAX)");
}

/* ============================================================================
 *  Arithmetic
 * ============================================================================ */

static void test_arithmetic(void)
{
    printf("=== N19.6 Arithmetic ===\n");

    fx_dec_n19_6 a, b, r;

    /* Addition */
    a = fx_dec_n19_6_from_raw(1000000); /* 1.000000 */
    b = fx_dec_n19_6_from_raw(2000000); /* 2.000000 */
    r = fx_dec_n19_6_add(a, b);
    TEST(r.raw == 3000000, "1.000000 + 2.000000 = 3.000000");

    /* Subtraction */
    r = fx_dec_n19_6_sub(a, b);
    TEST(r.raw == -1000000, "1.000000 - 2.000000 = -1.000000");

    /* Multiplication: 1.500000 * 2.000000 = 3.000000 */
    a = fx_dec_n19_6_from_raw(1500000);
    b = fx_dec_n19_6_from_raw(2000000);
    r = fx_dec_n19_6_mul(a, b);
    TEST(r.raw == 3000000, "1.500000 * 2.000000 = 3.000000");

    /* Division: 6.000000 / 2.000000 = 3.000000 */
    a = fx_dec_n19_6_from_raw(6000000);
    b = fx_dec_n19_6_from_raw(2000000);
    r = fx_dec_n19_6_div(a, b);
    TEST(r.raw == 3000000, "6.000000 / 2.000000 = 3.000000");

    /* Negation */
    a = fx_dec_n19_6_from_raw(42000000);
    r = fx_dec_n19_6_neg(a);
    TEST(r.raw == -42000000, "neg(42.000000) = -42.000000");

    /* Absolute value */
    a = fx_dec_n19_6_from_raw(-42000000);
    r = fx_dec_n19_6_abs(a);
    TEST(r.raw == 42000000, "abs(-42.000000) = 42.000000");
}

/* ============================================================================
 *  Saturating Arithmetic
 * ============================================================================ */

static void test_sat(void)
{
    printf("=== N19.6 Saturation ===\n");

    fx_dec_n19_6 a, b, r;

    /* add_sat: MAX + 1 -> MAX */
    a = fx_dec_n19_6_from_raw(FX_DEC_N19_6_MAX_RAW);
    b = fx_dec_n19_6_from_raw(1);
    r = fx_dec_n19_6_add_sat(a, b);
    TEST(r.raw == FX_DEC_N19_6_MAX_RAW, "add_sat(MAX, 1) = MAX");

    /* sub_sat: MIN - 1 -> MIN */
    a = fx_dec_n19_6_from_raw(FX_DEC_N19_6_MIN_RAW);
    b = fx_dec_n19_6_from_raw(1);
    r = fx_dec_n19_6_sub_sat(a, b);
    TEST(r.raw == FX_DEC_N19_6_MIN_RAW, "sub_sat(MIN, 1) = MIN");

    /* neg_sat: -MIN -> MAX */
    a = fx_dec_n19_6_from_raw(FX_DEC_N19_6_MIN_RAW);
    r = fx_dec_n19_6_neg_sat(a);
    TEST(r.raw == FX_DEC_N19_6_MAX_RAW, "neg_sat(MIN) = MAX");

    /* div_sat: a / 0 */
    a = fx_dec_n19_6_from_raw(1000000);
    b = fx_dec_n19_6_from_raw(0);
    r = fx_dec_n19_6_div_sat(a, b);
    TEST(r.raw == FX_DEC_N19_6_MAX_RAW, "div_sat(1, 0) = MAX");

    a = fx_dec_n19_6_from_raw(-1000000);
    r = fx_dec_n19_6_div_sat(a, b);
    TEST(r.raw == FX_DEC_N19_6_MIN_RAW, "div_sat(-1, 0) = MIN");
}

/* ============================================================================
 *  Comparison & Query
 * ============================================================================ */

static void test_comparison(void)
{
    printf("=== N19.6 Comparison & Query ===\n");

    fx_dec_n19_6 a = fx_dec_n19_6_from_raw(1000000);
    fx_dec_n19_6 b = fx_dec_n19_6_from_raw(2000000);
    fx_dec_n19_6 c = fx_dec_n19_6_from_raw(1000000);

    TEST(fx_dec_n19_6_eq(a, c), "1.000000 == 1.000000");
    TEST(fx_dec_n19_6_ne(a, b), "1.000000 != 2.000000");
    TEST(fx_dec_n19_6_lt(a, b), "1.000000 < 2.000000");
    TEST(fx_dec_n19_6_le(a, b), "1.000000 <= 2.000000");
    TEST(fx_dec_n19_6_le(a, c), "1.000000 <= 1.000000");
    TEST(fx_dec_n19_6_gt(b, a), "2.000000 > 1.000000");
    TEST(fx_dec_n19_6_ge(b, a), "2.000000 >= 1.000000");
    TEST(fx_dec_n19_6_ge(a, c), "1.000000 >= 1.000000");

    TEST(fx_dec_n19_6_cmp(a, b) == -1, "cmp(1, 2) == -1");
    TEST(fx_dec_n19_6_cmp(a, c) == 0, "cmp(1, 1) == 0");
    TEST(fx_dec_n19_6_cmp(b, a) == 1, "cmp(2, 1) == 1");

    /* Query */
    fx_dec_n19_6 zero = fx_dec_n19_6_from_raw(0);
    TEST(fx_dec_n19_6_is_zero(zero), "is_zero(0)");
    TEST(!fx_dec_n19_6_is_zero(a), "!is_zero(1)");
    TEST(fx_dec_n19_6_is_negative(fx_dec_n19_6_from_raw(-1)), "is_negative(-1)");
    TEST(fx_dec_n19_6_is_positive(a), "is_positive(1)");
}

/* ============================================================================
 *  Value operations
 * ============================================================================ */

static void test_value_ops(void)
{
    printf("=== N19.6 Value Operations ===\n");

    fx_dec_n19_6 a = fx_dec_n19_6_from_raw(1000000);
    fx_dec_n19_6 b = fx_dec_n19_6_from_raw(2000000);

    TEST(fx_dec_n19_6_min(a, b).raw == 1000000, "min(1, 2) = 1");
    TEST(fx_dec_n19_6_max(a, b).raw == 2000000, "max(1, 2) = 2");

    fx_dec_n19_6 v = fx_dec_n19_6_from_raw(1500000);
    fx_dec_n19_6 lo = fx_dec_n19_6_from_raw(1000000);
    fx_dec_n19_6 hi = fx_dec_n19_6_from_raw(2000000);
    TEST(fx_dec_n19_6_clamp(v, lo, hi).raw == 1500000, "clamp(1.5, 1, 2) = 1.5");
}

/* ============================================================================
 *  Rounding
 * ============================================================================ */

static void test_rounding(void)
{
    printf("=== N19.6 Rounding ===\n");

    fx_dec_n19_6 x, r;

    /* trunc: truncate toward zero */
    x = fx_dec_n19_6_from_raw(3700000); /* 3.700000 */
    r = fx_dec_n19_6_trunc(x);
    TEST(r.raw == 3000000, "trunc(3.7) = 3");

    x = fx_dec_n19_6_from_raw(-3700000); /* -3.700000 */
    r = fx_dec_n19_6_trunc(x);
    TEST(r.raw == -3000000, "trunc(-3.7) = -3");

    /* round: half away from zero */
    x = fx_dec_n19_6_from_raw(3500000); /* 3.500000 */
    r = fx_dec_n19_6_round(x);
    TEST(r.raw == 4000000, "round(3.5) = 4");

    x = fx_dec_n19_6_from_raw(3400000); /* 3.400000 */
    r = fx_dec_n19_6_round(x);
    TEST(r.raw == 3000000, "round(3.4) = 3");

    x = fx_dec_n19_6_from_raw(-3500000); /* -3.500000 */
    r = fx_dec_n19_6_round(x);
    TEST(r.raw == -4000000, "round(-3.5) = -4");

    /* floor: toward negative infinity */
    x = fx_dec_n19_6_from_raw(3700000); /* 3.700000 */
    r = fx_dec_n19_6_floor(x);
    TEST(r.raw == 3000000, "floor(3.7) = 3");

    x = fx_dec_n19_6_from_raw(-3700000); /* -3.700000 */
    r = fx_dec_n19_6_floor(x);
    TEST(r.raw == -4000000, "floor(-3.7) = -4");

    /* ceil: toward positive infinity */
    x = fx_dec_n19_6_from_raw(3200000); /* 3.200000 */
    r = fx_dec_n19_6_ceil(x);
    TEST(r.raw == 4000000, "ceil(3.2) = 4");

    x = fx_dec_n19_6_from_raw(-3200000); /* -3.200000 */
    r = fx_dec_n19_6_ceil(x);
    TEST(r.raw == -3000000, "ceil(-3.2) = -3");
}

/* ============================================================================
 *  Negation edge case: -MIN
 * ============================================================================ */

static void test_neg_min(void)
{
    printf("=== N19.6 Neg MIN Edge Case ===\n");

    fx_dec_n19_6 min_val = fx_dec_n19_6_from_raw(FX_DEC_N19_6_MIN_RAW);
    fx_dec_n19_6 r = fx_dec_n19_6_neg(min_val);
    TEST(r.raw == FX_DEC_N19_6_MAX_RAW, "neg(MIN) = MAX (saturate)");

    r = fx_dec_n19_6_abs(min_val);
    TEST(r.raw == FX_DEC_N19_6_MAX_RAW, "abs(MIN) = MAX (saturate)");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== NUMERIC(19,6) C API Tests ===\n\n");

    test_construction();
    test_constants();
    test_string();
    test_arithmetic();
    test_sat();
    test_comparison();
    test_value_ops();
    test_rounding();
    test_neg_min();

    printf("\n--- Results: %d pass, %d fail ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}

#endif /* FX_HAS_INT128 */
