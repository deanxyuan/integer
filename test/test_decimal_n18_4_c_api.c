/**
 * @file test_decimal_n18_4_c_api.c
 * @brief NUMERIC(18,4) decimal fixed-point C API tests
 */

#include "fx/decimal/n18_4.h"
#include <stdio.h>
#include <math.h>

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
    printf("=== N18.4 Construction & Conversion ===\n");

    /* from_raw / to_double round-trip */
    fx_dec_n18_4 x = fx_dec_n18_4_from_raw(10000); /* 1.0000 */
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(x), 1.0, 1e-9);

    x = fx_dec_n18_4_from_raw(31415); /* 3.1415 */
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(x), 3.1415, 1e-9);

    x = fx_dec_n18_4_from_raw(-50000); /* -5.0000 */
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(x), -5.0, 1e-9);

    /* from_int */
    x = fx_dec_n18_4_from_int(42);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(x), 42.0, 1e-9);
    TEST(x.raw == 420000, "from_int(42).raw == 420000");

    x = fx_dec_n18_4_from_int(-7);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(x), -7.0, 1e-9);

    /* from_float */
    x = fx_dec_n18_4_from_float(3.1415f);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_float(x), 3.1415f, 0.001f);

    /* from_double */
    x = fx_dec_n18_4_from_double(2.7182);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(x), 2.7182, 0.001);

    /* to_int truncation toward zero */
    x = fx_dec_n18_4_from_raw(37500); /* 3.7500 */
    TEST(fx_dec_n18_4_to_int(x) == 3, "to_int(3.75) == 3");

    x = fx_dec_n18_4_from_raw(-37500);
    TEST(fx_dec_n18_4_to_int(x) == -3, "to_int(-3.75) == -3");

    /* integer_part */
    x = fx_dec_n18_4_from_raw(427500); /* 42.7500 */
    TEST(fx_dec_n18_4_integer_part(x) == 42, "integer_part(42.75) == 42");

    x = fx_dec_n18_4_from_raw(-427500);
    TEST(fx_dec_n18_4_integer_part(x) == -42, "integer_part(-42.75) == -42");

    /* fractional_part */
    x = fx_dec_n18_4_from_raw(37525); /* 3.7525 */
    TEST(fx_dec_n18_4_fractional_part(x) == 7525, "fractional_part(3.7525) == 7525");

    x = fx_dec_n18_4_from_raw(-37525);
    TEST(fx_dec_n18_4_fractional_part(x) == -7525, "fractional_part(-3.7525) == -7525");

    /* from_int saturation */
    x = fx_dec_n18_4_from_int(INT64_C(999999999999)); /* MAX_RAW/10000, safe */
    TEST(x.raw == INT64_C(999999999999) * 10000, "from_int large positive");

    x = fx_dec_n18_4_from_int(INT64_C(999999999999999)); /* would overflow */
    TEST(x.raw == FX_DEC_N18_4_MAX_RAW, "from_int saturates to MAX");
}

/* ============================================================================
 *  Constants
 * ============================================================================ */

static void test_constants(void)
{
    printf("=== N18.4 Constants ===\n");

    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(FX_DEC_N18_4_ZERO), 0.0, 1e-9);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(FX_DEC_N18_4_ONE), 1.0, 1e-9);

    TEST(FX_DEC_N18_4_MAX.raw == INT64_C(9999999999999999), "MAX.raw == 10^16-1");
    TEST(FX_DEC_N18_4_MIN.raw == INT64_C(-9999999999999999), "MIN.raw == -(10^16-1)");

    /* MAX raw fits in int64_t, to_double is exact enough to verify */
    double max_val = fx_dec_n18_4_to_double(FX_DEC_N18_4_MAX);
    TEST(max_val > 999999999999.0 && max_val < 10000000000001.0, "MAX in range");
}

/* ============================================================================
 *  Arithmetic
 * ============================================================================ */

static void test_arithmetic(void)
{
    printf("=== N18.4 Arithmetic ===\n");

    fx_dec_n18_4 a = fx_dec_n18_4_from_double(3.0);
    fx_dec_n18_4 b = fx_dec_n18_4_from_double(2.0);

    /* add */
    fx_dec_n18_4 r = fx_dec_n18_4_add(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(r), 5.0, 1e-9);

    /* sub */
    r = fx_dec_n18_4_sub(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(r), 1.0, 1e-9);

    /* mul: 3.0000 * 2.0000 = 6.0000 */
    r = fx_dec_n18_4_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(r), 6.0, 1e-9);

    /* mul: 1.5000 * 2.0000 = 3.0000 */
    a = fx_dec_n18_4_from_raw(15000);
    r = fx_dec_n18_4_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(r), 3.0, 1e-9);

    /* mul HALF_UP rounding: 1.0005 * 1.0005 = 1.00100025 -> raw 10010.0025 -> 10010 */
    a = fx_dec_n18_4_from_raw(10005);
    b = fx_dec_n18_4_from_raw(10005);
    r = fx_dec_n18_4_mul(a, b);
    /* (10005 * 10005) / 10000 = 100100025 / 10000 = 10010 remainder 25 -> 10010 */
    TEST(r.raw == 10010, "mul(1.0005, 1.0005) = 1.0010");

    /* negative mul: -2.0000 * 3.0000 = -6.0000 */
    a = fx_dec_n18_4_from_raw(-20000);
    b = fx_dec_n18_4_from_raw(30000);
    r = fx_dec_n18_4_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(r), -6.0, 1e-9);

    /* div: 6.0000 / 2.0000 = 3.0000 */
    a = fx_dec_n18_4_from_raw(60000);
    b = fx_dec_n18_4_from_raw(20000);
    r = fx_dec_n18_4_div(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(r), 3.0, 1e-9);

    /* div: 1.0000 / 3.0000 = 0.3333... -> raw 3333 */
    a = fx_dec_n18_4_from_raw(10000);
    b = fx_dec_n18_4_from_raw(30000);
    r = fx_dec_n18_4_div(a, b);
    /* (10000 * 10000) / 30000 = 100000000 / 30000 = 3333 remainder 10000
       10000*2=20000 < 30000 -> 3333 */
    TEST(r.raw == 3333, "div(1.0000, 3.0000) = 0.3333");

    /* neg */
    a = fx_dec_n18_4_from_raw(30000);
    r = fx_dec_n18_4_neg(a);
    TEST(r.raw == -30000, "neg(3.0000) == -3.0000");

    /* neg(MIN) -> MAX */
    r = fx_dec_n18_4_neg(FX_DEC_N18_4_MIN);
    TEST(r.raw == FX_DEC_N18_4_MAX_RAW, "neg(MIN) saturates to MAX");

    /* abs */
    a = fx_dec_n18_4_from_raw(-50000);
    r = fx_dec_n18_4_abs(a);
    TEST(r.raw == 50000, "abs(-5.0000) == 5.0000");

    r = fx_dec_n18_4_abs(FX_DEC_N18_4_MIN);
    TEST(r.raw == FX_DEC_N18_4_MAX_RAW, "abs(MIN) saturates to MAX");
}

/* ============================================================================
 *  Saturating Arithmetic
 * ============================================================================ */

static void test_saturating(void)
{
    printf("=== N18.4 Saturating Arithmetic ===\n");

    /* add_sat: near MAX + small -> clamp */
    fx_dec_n18_4 a = fx_dec_n18_4_from_raw(FX_DEC_N18_4_MAX_RAW - 50);
    fx_dec_n18_4 b = fx_dec_n18_4_from_raw(200);
    fx_dec_n18_4 r = fx_dec_n18_4_add_sat(a, b);
    TEST(r.raw == FX_DEC_N18_4_MAX_RAW, "add_sat saturates to MAX");

    /* add_sat: near MIN - small -> clamp */
    a = fx_dec_n18_4_from_raw(FX_DEC_N18_4_MIN_RAW + 50);
    b = fx_dec_n18_4_from_raw(-200);
    r = fx_dec_n18_4_add_sat(a, b);
    TEST(r.raw == FX_DEC_N18_4_MIN_RAW, "add_sat saturates to MIN");

    /* sub_sat: near MIN - positive -> clamp */
    a = fx_dec_n18_4_from_raw(FX_DEC_N18_4_MIN_RAW + 50);
    b = fx_dec_n18_4_from_raw(200);
    r = fx_dec_n18_4_sub_sat(a, b);
    TEST(r.raw == FX_DEC_N18_4_MIN_RAW, "sub_sat saturates to MIN");

    /* mul_sat: large values */
    a = fx_dec_n18_4_from_raw(FX_DEC_N18_4_MAX_RAW);
    b = fx_dec_n18_4_from_raw(FX_DEC_N18_4_MAX_RAW);
    r = fx_dec_n18_4_mul_sat(a, b);
    TEST(r.raw == FX_DEC_N18_4_MAX_RAW, "mul_sat saturates large positive values");

    /* mul_sat: large negative */
    a = fx_dec_n18_4_from_raw(FX_DEC_N18_4_MAX_RAW);
    b = fx_dec_n18_4_from_raw(FX_DEC_N18_4_MIN_RAW);
    r = fx_dec_n18_4_mul_sat(a, b);
    TEST(r.raw == FX_DEC_N18_4_MIN_RAW, "mul_sat saturates large negative values");

    /* div_sat by zero: positive dividend */
    a = fx_dec_n18_4_from_raw(10000);
    b = fx_dec_n18_4_from_raw(0);
    r = fx_dec_n18_4_div_sat(a, b);
    TEST(r.raw == FX_DEC_N18_4_MAX_RAW, "div_sat(+1, 0) == MAX");

    /* div_sat by zero: negative dividend */
    a = fx_dec_n18_4_from_raw(-10000);
    r = fx_dec_n18_4_div_sat(a, b);
    TEST(r.raw == FX_DEC_N18_4_MIN_RAW, "div_sat(-1, 0) == MIN");

    /* div_sat by zero: zero dividend */
    a = fx_dec_n18_4_from_raw(0);
    r = fx_dec_n18_4_div_sat(a, b);
    TEST(r.raw == 0, "div_sat(0, 0) == 0");

    /* neg_sat(MIN) -> MAX */
    r = fx_dec_n18_4_neg_sat(FX_DEC_N18_4_MIN);
    TEST(r.raw == FX_DEC_N18_4_MAX_RAW, "neg_sat(MIN) == MAX");
}

/* ============================================================================
 *  Division Edge Cases
 * ============================================================================ */

static void test_division_edges(void)
{
    printf("=== N18.4 Division Edge Cases ===\n");

    /* positive / 0 -> MAX */
    fx_dec_n18_4 a = fx_dec_n18_4_from_raw(50000);
    fx_dec_n18_4 b = fx_dec_n18_4_from_raw(0);
    fx_dec_n18_4 r = fx_dec_n18_4_div(a, b);
    TEST(r.raw == FX_DEC_N18_4_MAX_RAW, "5.0000 / 0 == MAX");

    /* negative / 0 -> MIN */
    a = fx_dec_n18_4_from_raw(-50000);
    r = fx_dec_n18_4_div(a, b);
    TEST(r.raw == FX_DEC_N18_4_MIN_RAW, "-5.0000 / 0 == MIN");

    /* 0 / 0 -> 0 */
    a = fx_dec_n18_4_from_raw(0);
    r = fx_dec_n18_4_div(a, b);
    TEST(r.raw == 0, "0 / 0 == 0");
}

/* ============================================================================
 *  Comparison
 * ============================================================================ */

static void test_comparison(void)
{
    printf("=== N18.4 Comparison ===\n");

    fx_dec_n18_4 a = fx_dec_n18_4_from_raw(30000);
    fx_dec_n18_4 b = fx_dec_n18_4_from_raw(50000);
    fx_dec_n18_4 c = fx_dec_n18_4_from_raw(30000);

    TEST(fx_dec_n18_4_eq(a, c), "3.0000 == 3.0000");
    TEST(!fx_dec_n18_4_eq(a, b), "!(3.0000 == 5.0000)");
    TEST(fx_dec_n18_4_ne(a, b), "3.0000 != 5.0000");
    TEST(fx_dec_n18_4_lt(a, b), "3.0000 < 5.0000");
    TEST(fx_dec_n18_4_le(a, b), "3.0000 <= 5.0000");
    TEST(fx_dec_n18_4_le(a, c), "3.0000 <= 3.0000");
    TEST(fx_dec_n18_4_gt(b, a), "5.0000 > 3.0000");
    TEST(fx_dec_n18_4_ge(b, a), "5.0000 >= 3.0000");
    TEST(fx_dec_n18_4_ge(a, c), "3.0000 >= 3.0000");

    TEST(fx_dec_n18_4_cmp(a, b) == -1, "cmp(3,5) == -1");
    TEST(fx_dec_n18_4_cmp(a, c) == 0,  "cmp(3,3) == 0");
    TEST(fx_dec_n18_4_cmp(b, a) == 1,  "cmp(5,3) == 1");

    /* negative comparison */
    a = fx_dec_n18_4_from_raw(-30000);
    b = fx_dec_n18_4_from_raw(-50000);
    TEST(fx_dec_n18_4_gt(a, b), "-3.0000 > -5.0000");
    TEST(fx_dec_n18_4_lt(b, a), "-5.0000 < -3.0000");
}

/* ============================================================================
 *  Query
 * ============================================================================ */

static void test_query(void)
{
    printf("=== N18.4 Query ===\n");

    fx_dec_n18_4 zero = FX_DEC_N18_4_ZERO;
    fx_dec_n18_4 pos = fx_dec_n18_4_from_raw(10000);
    fx_dec_n18_4 neg = fx_dec_n18_4_from_raw(-10000);

    TEST(fx_dec_n18_4_is_zero(zero), "is_zero(0)");
    TEST(!fx_dec_n18_4_is_zero(pos), "!is_zero(1)");

    TEST(fx_dec_n18_4_is_negative(neg), "is_negative(-1)");
    TEST(!fx_dec_n18_4_is_negative(pos), "!is_negative(1)");
    TEST(!fx_dec_n18_4_is_negative(zero), "!is_negative(0)");

    TEST(fx_dec_n18_4_is_positive(pos), "is_positive(1)");
    TEST(!fx_dec_n18_4_is_positive(neg), "!is_positive(-1)");
    TEST(!fx_dec_n18_4_is_positive(zero), "!is_positive(0)");
}

/* ============================================================================
 *  Value Operations
 * ============================================================================ */

static void test_value_ops(void)
{
    printf("=== N18.4 Value Operations ===\n");

    fx_dec_n18_4 a = fx_dec_n18_4_from_raw(30000);
    fx_dec_n18_4 b = fx_dec_n18_4_from_raw(50000);

    TEST(fx_dec_n18_4_min(a, b).raw == 30000, "min(3,5) == 3");
    TEST(fx_dec_n18_4_max(a, b).raw == 50000, "max(3,5) == 5");

    /* clamp */
    fx_dec_n18_4 v = fx_dec_n18_4_from_raw(10000);
    fx_dec_n18_4 lo = fx_dec_n18_4_from_raw(20000);
    fx_dec_n18_4 hi = fx_dec_n18_4_from_raw(80000);
    TEST(fx_dec_n18_4_clamp(v, lo, hi).raw == 20000, "clamp(1,2,8) == 2");

    v = fx_dec_n18_4_from_raw(50000);
    TEST(fx_dec_n18_4_clamp(v, lo, hi).raw == 50000, "clamp(5,2,8) == 5");

    v = fx_dec_n18_4_from_raw(90000);
    TEST(fx_dec_n18_4_clamp(v, lo, hi).raw == 80000, "clamp(9,2,8) == 8");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== fx_dec_n18_4 C API Tests ===\n\n");

    test_construction();
    test_constants();
    test_arithmetic();
    test_saturating();
    test_division_edges();
    test_comparison();
    test_query();
    test_value_ops();

    printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
