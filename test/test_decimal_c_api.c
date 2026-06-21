/**
 * @file test_decimal_c_api.c
 * @brief NUMERIC(18,2) decimal fixed-point C API tests
 */

#include "fx/decimal/n18_2.h"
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
    printf("=== N18.2 Construction & Conversion ===\n");

    /* from_raw / to_double round-trip */
    fx_dec_n18_2 x = fx_dec_n18_2_from_raw(100); /* 1.00 */
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(x), 1.0, 1e-9);

    x = fx_dec_n18_2_from_raw(314); /* 3.14 */
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(x), 3.14, 1e-9);

    x = fx_dec_n18_2_from_raw(-500); /* -5.00 */
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(x), -5.0, 1e-9);

    /* from_int */
    x = fx_dec_n18_2_from_int(42);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(x), 42.0, 1e-9);
    TEST(x.raw == 4200, "from_int(42).raw == 4200");

    x = fx_dec_n18_2_from_int(-7);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(x), -7.0, 1e-9);

    /* from_float */
    x = fx_dec_n18_2_from_float(3.14f);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_float(x), 3.14f, 0.01f);

    /* from_double */
    x = fx_dec_n18_2_from_double(2.71);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(x), 2.71, 0.01);

    /* to_int truncation toward zero */
    x = fx_dec_n18_2_from_raw(375); /* 3.75 */
    TEST(fx_dec_n18_2_to_int(x) == 3, "to_int(3.75) == 3");

    x = fx_dec_n18_2_from_raw(-375); /* -3.75 */
    TEST(fx_dec_n18_2_to_int(x) == -3, "to_int(-3.75) == -3");

    /* integer_part */
    x = fx_dec_n18_2_from_raw(4275); /* 42.75 */
    TEST(fx_dec_n18_2_integer_part(x) == 42, "integer_part(42.75) == 42");

    x = fx_dec_n18_2_from_raw(-4275);
    TEST(fx_dec_n18_2_integer_part(x) == -42, "integer_part(-42.75) == -42");

    /* fractional_part */
    x = fx_dec_n18_2_from_raw(375); /* 3.75 */
    TEST(fx_dec_n18_2_fractional_part(x) == 75, "fractional_part(3.75) == 75");

    x = fx_dec_n18_2_from_raw(-375);
    TEST(fx_dec_n18_2_fractional_part(x) == -75, "fractional_part(-3.75) == -75");

    /* from_int large value within range */
    x = fx_dec_n18_2_from_int(INT64_C(9999999999999999)); /* MAX_RAW/100, safe */
    TEST(x.raw == INT64_C(9999999999999999) * 100, "from_int large positive");

    x = fx_dec_n18_2_from_int(INT64_C(99999999999999999)); /* would overflow */
    TEST(x.raw == FX_DEC_N18_2_MAX_RAW, "from_int saturates to MAX");
}

/* ============================================================================
 *  Constants
 * ============================================================================ */

static void test_constants(void)
{
    printf("=== N18.2 Constants ===\n");

    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(FX_DEC_N18_2_ZERO), 0.0, 1e-9);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(FX_DEC_N18_2_ONE), 1.0, 1e-9);

    TEST(FX_DEC_N18_2_MAX.raw == INT64_C(999999999999999999), "MAX.raw == 10^18-1");
    TEST(FX_DEC_N18_2_MIN.raw == INT64_C(-999999999999999999), "MIN.raw == -(10^18-1)");

    /* MAX.raw = 10^18-1, to_double ≈ 1e16 (double precision loss at 18 digits) */
    double max_val = fx_dec_n18_2_to_double(FX_DEC_N18_2_MAX);
    TEST(max_val > 9.99e15 && max_val < 1.01e16, "MAX in range");
}

/* ============================================================================
 *  Arithmetic
 * ============================================================================ */

static void test_arithmetic(void)
{
    printf("=== N18.2 Arithmetic ===\n");

    fx_dec_n18_2 a = fx_dec_n18_2_from_double(3.0);
    fx_dec_n18_2 b = fx_dec_n18_2_from_double(2.0);

    /* add */
    fx_dec_n18_2 r = fx_dec_n18_2_add(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(r), 5.0, 1e-9);

    /* sub */
    r = fx_dec_n18_2_sub(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(r), 1.0, 1e-9);

    /* mul: 3.00 * 2.00 = 6.00 */
    r = fx_dec_n18_2_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(r), 6.0, 1e-9);

    /* mul: 1.50 * 2.00 = 3.00 */
    a = fx_dec_n18_2_from_raw(150);
    r = fx_dec_n18_2_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(r), 3.0, 1e-9);

    /* mul HALF_UP rounding: 1.05 * 1.05 = 1.1025 -> raw 110.25 -> 110 */
    a = fx_dec_n18_2_from_raw(105);
    b = fx_dec_n18_2_from_raw(105);
    r = fx_dec_n18_2_mul(a, b);
    /* (105 * 105) / 100 = 11025 / 100 = 110.25 -> HALF_UP -> 110 */
    /* Wait: 11025 / 100 = 110 remainder 25. 25 < 50 so round down -> 110 */
    TEST(r.raw == 110, "mul(1.05, 1.05) HALF_UP = 1.10");

    /* mul rounding: 1.15 * 1.15 = 1.3225 -> raw 132.25 -> 132 */
    a = fx_dec_n18_2_from_raw(115);
    b = fx_dec_n18_2_from_raw(115);
    r = fx_dec_n18_2_mul(a, b);
    /* (115 * 115) / 100 = 13225 / 100 = 132 remainder 25 -> 132 */
    TEST(r.raw == 132, "mul(1.15, 1.15) = 1.32");

    /* mul rounding: 1.01 * 1.01 = 1.0201 -> raw 102.01 -> 102 */
    a = fx_dec_n18_2_from_raw(101);
    b = fx_dec_n18_2_from_raw(101);
    r = fx_dec_n18_2_mul(a, b);
    /* (101 * 101) / 100 = 10201 / 100 = 102.01 -> remainder 1 -> 102 */
    TEST(r.raw == 102, "mul(1.01, 1.01) = 1.02");

    /* negative mul: -2.00 * 3.00 = -6.00 */
    a = fx_dec_n18_2_from_raw(-200);
    b = fx_dec_n18_2_from_raw(300);
    r = fx_dec_n18_2_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(r), -6.0, 1e-9);

    /* negative mul: -2.00 * -3.00 = 6.00 */
    b = fx_dec_n18_2_from_raw(-300);
    r = fx_dec_n18_2_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(r), 6.0, 1e-9);

    /* div: 6.00 / 2.00 = 3.00 */
    a = fx_dec_n18_2_from_raw(600);
    b = fx_dec_n18_2_from_raw(200);
    r = fx_dec_n18_2_div(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_2_to_double(r), 3.0, 1e-9);

    /* div: 1.00 / 3.00 = 0.33... -> raw 33 */
    a = fx_dec_n18_2_from_raw(100);
    b = fx_dec_n18_2_from_raw(300);
    r = fx_dec_n18_2_div(a, b);
    /* (100 * 100) / 300 = 10000 / 300 = 33 remainder 100 -> 33*2=66 < 300 -> 33 */
    TEST(r.raw == 33, "div(1.00, 3.00) = 0.33");

    /* div: 1.00 / 6.00 = 0.166... -> raw 17 (HALF_UP) */
    a = fx_dec_n18_2_from_raw(100);
    b = fx_dec_n18_2_from_raw(600);
    r = fx_dec_n18_2_div(a, b);
    /* (100 * 100) / 600 = 10000 / 600 = 16 remainder 400 -> 400*2=800 >= 600 -> 17 */
    TEST(r.raw == 17, "div(1.00, 6.00) = 0.17");

    /* neg */
    a = fx_dec_n18_2_from_raw(300);
    r = fx_dec_n18_2_neg(a);
    TEST(r.raw == -300, "neg(3.00) == -3.00");

    /* neg(MIN) -> MAX */
    r = fx_dec_n18_2_neg(FX_DEC_N18_2_MIN);
    TEST(r.raw == FX_DEC_N18_2_MAX_RAW, "neg(MIN) saturates to MAX");

    /* abs */
    a = fx_dec_n18_2_from_raw(-500);
    r = fx_dec_n18_2_abs(a);
    TEST(r.raw == 500, "abs(-5.00) == 5.00");

    r = fx_dec_n18_2_abs(FX_DEC_N18_2_MIN);
    TEST(r.raw == FX_DEC_N18_2_MAX_RAW, "abs(MIN) saturates to MAX");
}

/* ============================================================================
 *  Saturating Arithmetic
 * ============================================================================ */

static void test_saturating(void)
{
    printf("=== N18.2 Saturating Arithmetic ===\n");

    /* add_sat: near MAX + small -> clamp */
    fx_dec_n18_2 a = fx_dec_n18_2_from_raw(FX_DEC_N18_2_MAX_RAW - 50);
    fx_dec_n18_2 b = fx_dec_n18_2_from_raw(200);
    fx_dec_n18_2 r = fx_dec_n18_2_add_sat(a, b);
    TEST(r.raw == FX_DEC_N18_2_MAX_RAW, "add_sat saturates to MAX");

    /* add_sat: near MIN - small -> clamp */
    a = fx_dec_n18_2_from_raw(FX_DEC_N18_2_MIN_RAW + 50);
    b = fx_dec_n18_2_from_raw(-200);
    r = fx_dec_n18_2_add_sat(a, b);
    TEST(r.raw == FX_DEC_N18_2_MIN_RAW, "add_sat saturates to MIN");

    /* sub_sat: near MIN - positive -> clamp */
    a = fx_dec_n18_2_from_raw(FX_DEC_N18_2_MIN_RAW + 50);
    b = fx_dec_n18_2_from_raw(200);
    r = fx_dec_n18_2_sub_sat(a, b);
    TEST(r.raw == FX_DEC_N18_2_MIN_RAW, "sub_sat saturates to MIN");

    /* mul_sat: large values */
    a = fx_dec_n18_2_from_raw(FX_DEC_N18_2_MAX_RAW);
    b = fx_dec_n18_2_from_raw(FX_DEC_N18_2_MAX_RAW);
    r = fx_dec_n18_2_mul_sat(a, b);
    TEST(r.raw == FX_DEC_N18_2_MAX_RAW, "mul_sat saturates large positive values");

    /* mul_sat: large negative */
    a = fx_dec_n18_2_from_raw(FX_DEC_N18_2_MAX_RAW);
    b = fx_dec_n18_2_from_raw(FX_DEC_N18_2_MIN_RAW);
    r = fx_dec_n18_2_mul_sat(a, b);
    TEST(r.raw == FX_DEC_N18_2_MIN_RAW, "mul_sat saturates large negative values");

    /* div_sat by zero: positive dividend */
    a = fx_dec_n18_2_from_raw(100);
    b = fx_dec_n18_2_from_raw(0);
    r = fx_dec_n18_2_div_sat(a, b);
    TEST(r.raw == FX_DEC_N18_2_MAX_RAW, "div_sat(+1, 0) == MAX");

    /* div_sat by zero: negative dividend */
    a = fx_dec_n18_2_from_raw(-100);
    r = fx_dec_n18_2_div_sat(a, b);
    TEST(r.raw == FX_DEC_N18_2_MIN_RAW, "div_sat(-1, 0) == MIN");

    /* div_sat by zero: zero dividend */
    a = fx_dec_n18_2_from_raw(0);
    r = fx_dec_n18_2_div_sat(a, b);
    TEST(r.raw == 0, "div_sat(0, 0) == 0");

    /* neg_sat(MIN) -> MAX */
    r = fx_dec_n18_2_neg_sat(FX_DEC_N18_2_MIN);
    TEST(r.raw == FX_DEC_N18_2_MAX_RAW, "neg_sat(MIN) == MAX");
}

/* ============================================================================
 *  Division Edge Cases
 * ============================================================================ */

static void test_division_edges(void)
{
    printf("=== N18.2 Division Edge Cases ===\n");

    /* positive / 0 -> MAX */
    fx_dec_n18_2 a = fx_dec_n18_2_from_raw(500);
    fx_dec_n18_2 b = fx_dec_n18_2_from_raw(0);
    fx_dec_n18_2 r = fx_dec_n18_2_div(a, b);
    TEST(r.raw == FX_DEC_N18_2_MAX_RAW, "5.00 / 0 == MAX");

    /* negative / 0 -> MIN */
    a = fx_dec_n18_2_from_raw(-500);
    r = fx_dec_n18_2_div(a, b);
    TEST(r.raw == FX_DEC_N18_2_MIN_RAW, "-5.00 / 0 == MIN");

    /* 0 / 0 -> 0 */
    a = fx_dec_n18_2_from_raw(0);
    r = fx_dec_n18_2_div(a, b);
    TEST(r.raw == 0, "0 / 0 == 0");

    /* division by 1 */
    a = fx_dec_n18_2_from_raw(314);
    b = fx_dec_n18_2_from_raw(1);
    r = fx_dec_n18_2_div(a, b);
    /* (314 * 100) / 1 = 31400 */
    TEST(r.raw == 31400, "3.14 / 0.01 = 314.00");
}

/* ============================================================================
 *  Comparison
 * ============================================================================ */

static void test_comparison(void)
{
    printf("=== N18.2 Comparison ===\n");

    fx_dec_n18_2 a = fx_dec_n18_2_from_raw(300); /* 3.00 */
    fx_dec_n18_2 b = fx_dec_n18_2_from_raw(500); /* 5.00 */
    fx_dec_n18_2 c = fx_dec_n18_2_from_raw(300); /* 3.00 */

    TEST(fx_dec_n18_2_eq(a, c), "3.00 == 3.00");
    TEST(!fx_dec_n18_2_eq(a, b), "!(3.00 == 5.00)");
    TEST(fx_dec_n18_2_ne(a, b), "3.00 != 5.00");
    TEST(fx_dec_n18_2_lt(a, b), "3.00 < 5.00");
    TEST(fx_dec_n18_2_le(a, b), "3.00 <= 5.00");
    TEST(fx_dec_n18_2_le(a, c), "3.00 <= 3.00");
    TEST(fx_dec_n18_2_gt(b, a), "5.00 > 3.00");
    TEST(fx_dec_n18_2_ge(b, a), "5.00 >= 3.00");
    TEST(fx_dec_n18_2_ge(a, c), "3.00 >= 3.00");

    TEST(fx_dec_n18_2_cmp(a, b) == -1, "cmp(3,5) == -1");
    TEST(fx_dec_n18_2_cmp(a, c) == 0,  "cmp(3,3) == 0");
    TEST(fx_dec_n18_2_cmp(b, a) == 1,  "cmp(5,3) == 1");

    /* negative comparison */
    a = fx_dec_n18_2_from_raw(-300);
    b = fx_dec_n18_2_from_raw(-500);
    TEST(fx_dec_n18_2_gt(a, b), "-3.00 > -5.00");
    TEST(fx_dec_n18_2_lt(b, a), "-5.00 < -3.00");
}

/* ============================================================================
 *  Query
 * ============================================================================ */

static void test_query(void)
{
    printf("=== N18.2 Query ===\n");

    fx_dec_n18_2 zero = FX_DEC_N18_2_ZERO;
    fx_dec_n18_2 pos = fx_dec_n18_2_from_raw(100);
    fx_dec_n18_2 neg = fx_dec_n18_2_from_raw(-100);

    TEST(fx_dec_n18_2_is_zero(zero), "is_zero(0)");
    TEST(!fx_dec_n18_2_is_zero(pos), "!is_zero(1)");

    TEST(fx_dec_n18_2_is_negative(neg), "is_negative(-1)");
    TEST(!fx_dec_n18_2_is_negative(pos), "!is_negative(1)");
    TEST(!fx_dec_n18_2_is_negative(zero), "!is_negative(0)");

    TEST(fx_dec_n18_2_is_positive(pos), "is_positive(1)");
    TEST(!fx_dec_n18_2_is_positive(neg), "!is_positive(-1)");
    TEST(!fx_dec_n18_2_is_positive(zero), "!is_positive(0)");
}

/* ============================================================================
 *  Value Operations
 * ============================================================================ */

static void test_value_ops(void)
{
    printf("=== N18.2 Value Operations ===\n");

    fx_dec_n18_2 a = fx_dec_n18_2_from_raw(300);
    fx_dec_n18_2 b = fx_dec_n18_2_from_raw(500);

    TEST(fx_dec_n18_2_min(a, b).raw == 300, "min(3,5) == 3");
    TEST(fx_dec_n18_2_max(a, b).raw == 500, "max(3,5) == 5");

    /* clamp */
    fx_dec_n18_2 v = fx_dec_n18_2_from_raw(100);
    fx_dec_n18_2 lo = fx_dec_n18_2_from_raw(200);
    fx_dec_n18_2 hi = fx_dec_n18_2_from_raw(800);
    TEST(fx_dec_n18_2_clamp(v, lo, hi).raw == 200, "clamp(1,2,8) == 2");

    v = fx_dec_n18_2_from_raw(500);
    TEST(fx_dec_n18_2_clamp(v, lo, hi).raw == 500, "clamp(5,2,8) == 5");

    v = fx_dec_n18_2_from_raw(900);
    TEST(fx_dec_n18_2_clamp(v, lo, hi).raw == 800, "clamp(9,2,8) == 8");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== fx_dec_n18_2 C API Tests ===\n\n");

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
