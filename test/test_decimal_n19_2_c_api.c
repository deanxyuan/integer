/**
 * @file test_decimal_n19_2_c_api.c
 * @brief NUMERIC(19,2) decimal fixed-point C API tests
 */

#include "fx/decimal/n19_2.h"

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
    printf("=== N19.2 Construction & Conversion ===\n");

    /* from_raw / to_double round-trip */
    fx_dec_n19_2 x = fx_dec_n19_2_from_raw(100); /* 1.00 */
    TEST_FLOAT_EQ(fx_dec_n19_2_to_double(x), 1.0, 1e-9);

    x = fx_dec_n19_2_from_raw(314); /* 3.14 */
    TEST_FLOAT_EQ(fx_dec_n19_2_to_double(x), 3.14, 1e-9);

    x = fx_dec_n19_2_from_raw(-500); /* -5.00 */
    TEST_FLOAT_EQ(fx_dec_n19_2_to_double(x), -5.0, 1e-9);

    /* from_int */
    x = fx_dec_n19_2_from_int(42);
    TEST_FLOAT_EQ(fx_dec_n19_2_to_double(x), 42.0, 1e-9);
    TEST(x.raw == 4200, "from_int(42).raw == 4200");

    x = fx_dec_n19_2_from_int(-7);
    TEST_FLOAT_EQ(fx_dec_n19_2_to_double(x), -7.0, 1e-9);

    /* from_float */
    x = fx_dec_n19_2_from_float(3.14f);
    TEST_FLOAT_EQ(fx_dec_n19_2_to_float(x), 3.14f, 0.01f);

    /* from_double */
    x = fx_dec_n19_2_from_double(2.71);
    TEST_FLOAT_EQ(fx_dec_n19_2_to_double(x), 2.71, 0.01);

    /* to_int truncation toward zero */
    x = fx_dec_n19_2_from_raw(375); /* 3.75 */
    TEST(fx_dec_n19_2_to_int(x) == 3, "to_int(3.75) == 3");

    x = fx_dec_n19_2_from_raw(-375); /* -3.75 */
    TEST(fx_dec_n19_2_to_int(x) == -3, "to_int(-3.75) == -3");

    /* integer_part */
    x = fx_dec_n19_2_from_raw(4275); /* 42.75 */
    TEST(fx_dec_n19_2_integer_part(x) == 42, "integer_part(42.75) == 42");

    x = fx_dec_n19_2_from_raw(-4275);
    TEST(fx_dec_n19_2_integer_part(x) == -42, "integer_part(-42.75) == -42");

    /* fractional_part */
    x = fx_dec_n19_2_from_raw(375); /* 3.75 */
    TEST(fx_dec_n19_2_fractional_part(x) == 75, "fractional_part(3.75) == 75");

    x = fx_dec_n19_2_from_raw(-375);
    TEST(fx_dec_n19_2_fractional_part(x) == -75, "fractional_part(-3.75) == -75");

    /* from_int large value within range */
    x = fx_dec_n19_2_from_int(INT64_C(99999999999999999)); /* MAX_RAW/100, safe */
    TEST(x.raw == (__int128)INT64_C(99999999999999999) * 100, "from_int large positive");

    x = fx_dec_n19_2_from_int(INT64_C(999999999999999999)); /* would overflow */
    TEST(x.raw == FX_DEC_N19_2_MAX_RAW, "from_int saturates to MAX");
}

/* ============================================================================
 *  Constants
 * ============================================================================ */

static void test_constants(void)
{
    printf("=== N19.2 Constants ===\n");

    TEST_FLOAT_EQ(fx_dec_n19_2_to_double(FX_DEC_N19_2_ZERO), 0.0, 1e-9);
    TEST_FLOAT_EQ(fx_dec_n19_2_to_double(FX_DEC_N19_2_ONE), 1.0, 1e-9);

    TEST(FX_DEC_N19_2_MAX.raw == (__int128)9999999999999999999LL, "MAX.raw == 10^19-1");
    TEST(FX_DEC_N19_2_MIN.raw == -((__int128)9999999999999999999LL), "MIN.raw == -(10^19-1)");

    double max_val = fx_dec_n19_2_to_double(FX_DEC_N19_2_MAX);
    TEST(max_val > 9.99e16 && max_val < 1.01e17, "MAX in range");
}

/* ============================================================================
 *  String
 * ============================================================================ */

static void test_string(void)
{
    printf("=== N19.2 String ===\n");

    char buf[64];
    int len;

    /* to_str basic */
    fx_dec_n19_2 x = fx_dec_n19_2_from_raw(12345); /* 123.45 */
    len = fx_dec_n19_2_to_str(x, buf, sizeof(buf));
    TEST(len > 0 && strcmp(buf, "123.45") == 0, "to_str(123.45)");

    /* to_str negative */
    x = fx_dec_n19_2_from_raw(-500); /* -5.00 */
    len = fx_dec_n19_2_to_str(x, buf, sizeof(buf));
    TEST(len > 0 && strcmp(buf, "-5.00") == 0, "to_str(-5.00)");

    /* to_str zero */
    x = fx_dec_n19_2_from_raw(0);
    len = fx_dec_n19_2_to_str(x, buf, sizeof(buf));
    TEST(len > 0 && strcmp(buf, "0.00") == 0, "to_str(0.00)");

    /* from_str basic */
    x = fx_dec_n19_2_from_str("123.45");
    TEST(x.raw == 12345, "from_str(123.45).raw == 12345");

    x = fx_dec_n19_2_from_str("-0.50");
    TEST(x.raw == -50, "from_str(-0.50).raw == -50");

    x = fx_dec_n19_2_from_str("42");
    TEST(x.raw == 4200, "from_str(42).raw == 4200");

    /* from_str large value */
    x = fx_dec_n19_2_from_str("99999999999999999.99");
    TEST(x.raw == FX_DEC_N19_2_MAX_RAW, "from_str(MAX)");

    /* try_from_str error */
    fx_dec_n19_2 out;
    TEST(fx_dec_n19_2_try_from_str(NULL, &out) == -1, "try_from_str(NULL)");
    TEST(fx_dec_n19_2_try_from_str("", &out) == -1, "try_from_str(\"\")");
    TEST(fx_dec_n19_2_try_from_str("abc", &out) == -1, "try_from_str(abc)");

    /* to_str large value */
    x = fx_dec_n19_2_from_raw(FX_DEC_N19_2_MAX_RAW);
    len = fx_dec_n19_2_to_str(x, buf, sizeof(buf));
    TEST(len > 0 && strcmp(buf, "99999999999999999.99") == 0, "to_str(MAX)");
}

/* ============================================================================
 *  Arithmetic
 * ============================================================================ */

static void test_arithmetic(void)
{
    printf("=== N19.2 Arithmetic ===\n");

    fx_dec_n19_2 a, b, r;

    /* Addition */
    a = fx_dec_n19_2_from_raw(100); /* 1.00 */
    b = fx_dec_n19_2_from_raw(200); /* 2.00 */
    r = fx_dec_n19_2_add(a, b);
    TEST(r.raw == 300, "1.00 + 2.00 = 3.00");

    /* Subtraction */
    r = fx_dec_n19_2_sub(a, b);
    TEST(r.raw == -100, "1.00 - 2.00 = -1.00");

    /* Multiplication: 1.50 * 2.00 = 3.00 (raw: 150 * 200 / 100 = 300) */
    a = fx_dec_n19_2_from_raw(150);
    b = fx_dec_n19_2_from_raw(200);
    r = fx_dec_n19_2_mul(a, b);
    TEST(r.raw == 300, "1.50 * 2.00 = 3.00");

    /* Multiplication with rounding: 1.00 * 3.00 = 3.00 */
    a = fx_dec_n19_2_from_raw(100);
    b = fx_dec_n19_2_from_raw(300);
    r = fx_dec_n19_2_mul(a, b);
    TEST(r.raw == 300, "1.00 * 3.00 = 3.00");

    /* Division: 6.00 / 2.00 = 3.00 (raw: 600 * 100 / 200 = 300) */
    a = fx_dec_n19_2_from_raw(600);
    b = fx_dec_n19_2_from_raw(200);
    r = fx_dec_n19_2_div(a, b);
    TEST(r.raw == 300, "6.00 / 2.00 = 3.00");

    /* Negation */
    a = fx_dec_n19_2_from_raw(4200);
    r = fx_dec_n19_2_neg(a);
    TEST(r.raw == -4200, "neg(42.00) = -42.00");

    /* Absolute value */
    a = fx_dec_n19_2_from_raw(-4200);
    r = fx_dec_n19_2_abs(a);
    TEST(r.raw == 4200, "abs(-42.00) = 42.00");

    /* Large multiplication: 10^15 * 10^2 = 10^17 (raw: 10^17 * 10^2 / 100 = 10^17) */
    a = fx_dec_n19_2_from_raw((__int128)1000000000000000 * 100); /* 10^15.00 */
    b = fx_dec_n19_2_from_raw(10000); /* 100.00 */
    r = fx_dec_n19_2_mul(a, b);
    TEST(r.raw == (__int128)1000000000000000 * 100 * 10000 / 100, "large mul");
}

/* ============================================================================
 *  Saturating Arithmetic
 * ============================================================================ */

static void test_sat(void)
{
    printf("=== N19.2 Saturation ===\n");

    fx_dec_n19_2 a, b, r;

    /* add_sat: MAX + 1 -> MAX */
    a = fx_dec_n19_2_from_raw(FX_DEC_N19_2_MAX_RAW);
    b = fx_dec_n19_2_from_raw(1);
    r = fx_dec_n19_2_add_sat(a, b);
    TEST(r.raw == FX_DEC_N19_2_MAX_RAW, "add_sat(MAX, 1) = MAX");

    /* sub_sat: MIN - 1 -> MIN */
    a = fx_dec_n19_2_from_raw(FX_DEC_N19_2_MIN_RAW);
    b = fx_dec_n19_2_from_raw(1);
    r = fx_dec_n19_2_sub_sat(a, b);
    TEST(r.raw == FX_DEC_N19_2_MIN_RAW, "sub_sat(MIN, 1) = MIN");

    /* neg_sat: -MIN -> MAX */
    a = fx_dec_n19_2_from_raw(FX_DEC_N19_2_MIN_RAW);
    r = fx_dec_n19_2_neg_sat(a);
    TEST(r.raw == FX_DEC_N19_2_MAX_RAW, "neg_sat(MIN) = MAX");

    /* mul_sat: large * large -> MAX */
    a = fx_dec_n19_2_from_raw(FX_DEC_N19_2_MAX_RAW);
    b = fx_dec_n19_2_from_raw(FX_DEC_N19_2_MAX_RAW);
    r = fx_dec_n19_2_mul_sat(a, b);
    TEST(r.raw == FX_DEC_N19_2_MAX_RAW, "mul_sat(MAX, MAX) = MAX");

    /* div_sat: a / 0 */
    a = fx_dec_n19_2_from_raw(100);
    b = fx_dec_n19_2_from_raw(0);
    r = fx_dec_n19_2_div_sat(a, b);
    TEST(r.raw == FX_DEC_N19_2_MAX_RAW, "div_sat(1, 0) = MAX");

    a = fx_dec_n19_2_from_raw(-100);
    r = fx_dec_n19_2_div_sat(a, b);
    TEST(r.raw == FX_DEC_N19_2_MIN_RAW, "div_sat(-1, 0) = MIN");
}

/* ============================================================================
 *  Comparison & Query
 * ============================================================================ */

static void test_comparison(void)
{
    printf("=== N19.2 Comparison & Query ===\n");

    fx_dec_n19_2 a = fx_dec_n19_2_from_raw(100);
    fx_dec_n19_2 b = fx_dec_n19_2_from_raw(200);
    fx_dec_n19_2 c = fx_dec_n19_2_from_raw(100);

    TEST(fx_dec_n19_2_eq(a, c), "1.00 == 1.00");
    TEST(fx_dec_n19_2_ne(a, b), "1.00 != 2.00");
    TEST(fx_dec_n19_2_lt(a, b), "1.00 < 2.00");
    TEST(fx_dec_n19_2_le(a, b), "1.00 <= 2.00");
    TEST(fx_dec_n19_2_le(a, c), "1.00 <= 1.00");
    TEST(fx_dec_n19_2_gt(b, a), "2.00 > 1.00");
    TEST(fx_dec_n19_2_ge(b, a), "2.00 >= 1.00");
    TEST(fx_dec_n19_2_ge(a, c), "1.00 >= 1.00");

    TEST(fx_dec_n19_2_cmp(a, b) == -1, "cmp(1, 2) == -1");
    TEST(fx_dec_n19_2_cmp(a, c) == 0, "cmp(1, 1) == 0");
    TEST(fx_dec_n19_2_cmp(b, a) == 1, "cmp(2, 1) == 1");

    /* Query */
    fx_dec_n19_2 zero = fx_dec_n19_2_from_raw(0);
    TEST(fx_dec_n19_2_is_zero(zero), "is_zero(0)");
    TEST(!fx_dec_n19_2_is_zero(a), "!is_zero(1)");
    TEST(fx_dec_n19_2_is_negative(fx_dec_n19_2_from_raw(-1)), "is_negative(-1)");
    TEST(fx_dec_n19_2_is_positive(a), "is_positive(1)");
}

/* ============================================================================
 *  Value operations
 * ============================================================================ */

static void test_value_ops(void)
{
    printf("=== N19.2 Value Operations ===\n");

    fx_dec_n19_2 a = fx_dec_n19_2_from_raw(100);
    fx_dec_n19_2 b = fx_dec_n19_2_from_raw(200);

    TEST(fx_dec_n19_2_min(a, b).raw == 100, "min(1, 2) = 1");
    TEST(fx_dec_n19_2_max(a, b).raw == 200, "max(1, 2) = 2");

    fx_dec_n19_2 v = fx_dec_n19_2_from_raw(150);
    fx_dec_n19_2 lo = fx_dec_n19_2_from_raw(100);
    fx_dec_n19_2 hi = fx_dec_n19_2_from_raw(200);
    TEST(fx_dec_n19_2_clamp(v, lo, hi).raw == 150, "clamp(1.5, 1, 2) = 1.5");

    v = fx_dec_n19_2_from_raw(50);
    TEST(fx_dec_n19_2_clamp(v, lo, hi).raw == 100, "clamp(0.5, 1, 2) = 1");

    v = fx_dec_n19_2_from_raw(250);
    TEST(fx_dec_n19_2_clamp(v, lo, hi).raw == 200, "clamp(2.5, 1, 2) = 2");
}

/* ============================================================================
 *  Negation edge case: -MIN
 * ============================================================================ */

static void test_neg_min(void)
{
    printf("=== N19.2 Neg MIN Edge Case ===\n");

    fx_dec_n19_2 min_val = fx_dec_n19_2_from_raw(FX_DEC_N19_2_MIN_RAW);
    fx_dec_n19_2 r = fx_dec_n19_2_neg(min_val);
    TEST(r.raw == FX_DEC_N19_2_MAX_RAW, "neg(MIN) = MAX (saturate)");

    /* abs(MIN) = MAX */
    r = fx_dec_n19_2_abs(min_val);
    TEST(r.raw == FX_DEC_N19_2_MAX_RAW, "abs(MIN) = MAX (saturate)");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== NUMERIC(19,2) C API Tests ===\n\n");

    test_construction();
    test_constants();
    test_string();
    test_arithmetic();
    test_sat();
    test_comparison();
    test_value_ops();
    test_neg_min();

    printf("\n--- Results: %d pass, %d fail ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}

#endif /* FX_HAS_INT128 */
