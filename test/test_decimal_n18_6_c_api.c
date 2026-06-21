/**
 * @file test_decimal_n18_6_c_api.c
 * @brief NUMERIC(18,6) decimal fixed-point C API tests
 */

#include "fx/decimal/n18_6.h"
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
    printf("=== N18.6 Construction & Conversion ===\n");

    /* from_raw / to_double round-trip */
    fx_dec_n18_6 x = fx_dec_n18_6_from_raw(1000000); /* 1.000000 */
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(x), 1.0, 1e-9);

    x = fx_dec_n18_6_from_raw(3141593); /* 3.141593 */
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(x), 3.141593, 1e-9);

    x = fx_dec_n18_6_from_raw(-5000000); /* -5.000000 */
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(x), -5.0, 1e-9);

    /* from_int */
    x = fx_dec_n18_6_from_int(42);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(x), 42.0, 1e-9);
    TEST(x.raw == 42000000, "from_int(42).raw == 42000000");

    x = fx_dec_n18_6_from_int(-7);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(x), -7.0, 1e-9);

    /* from_float */
    x = fx_dec_n18_6_from_float(3.14f);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_float(x), 3.14f, 0.01f);

    /* from_double */
    x = fx_dec_n18_6_from_double(2.71828);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(x), 2.71828, 0.001);

    /* to_int truncation toward zero */
    x = fx_dec_n18_6_from_raw(3750000); /* 3.750000 */
    TEST(fx_dec_n18_6_to_int(x) == 3, "to_int(3.750000) == 3");

    x = fx_dec_n18_6_from_raw(-3750000); /* -3.750000 */
    TEST(fx_dec_n18_6_to_int(x) == -3, "to_int(-3.750000) == -3");

    /* integer_part */
    x = fx_dec_n18_6_from_raw(42750000); /* 42.750000 */
    TEST(fx_dec_n18_6_integer_part(x) == 42, "integer_part(42.750000) == 42");

    x = fx_dec_n18_6_from_raw(-42750000);
    TEST(fx_dec_n18_6_integer_part(x) == -42, "integer_part(-42.750000) == -42");

    /* fractional_part */
    x = fx_dec_n18_6_from_raw(3750000); /* 3.750000 */
    TEST(fx_dec_n18_6_fractional_part(x) == 750000, "fractional_part(3.750000) == 750000");

    x = fx_dec_n18_6_from_raw(-3750000);
    TEST(fx_dec_n18_6_fractional_part(x) == -750000, "fractional_part(-3.750000) == -750000");

    /* from_int large value within range */
    x = fx_dec_n18_6_from_int(INT64_C(999999999999)); /* MAX_RAW/1000000, safe */
    TEST(x.raw == INT64_C(999999999999) * 1000000, "from_int large positive");

    x = fx_dec_n18_6_from_int(INT64_C(9999999999999)); /* would overflow */
    TEST(x.raw == FX_DEC_N18_6_MAX_RAW, "from_int saturates to MAX");
}

/* ============================================================================
 *  Constants
 * ============================================================================ */

static void test_constants(void)
{
    printf("=== N18.6 Constants ===\n");

    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(FX_DEC_N18_6_ZERO), 0.0, 1e-9);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(FX_DEC_N18_6_ONE), 1.0, 1e-9);

    TEST(FX_DEC_N18_6_MAX.raw == INT64_C(999999999999999999), "MAX.raw == 10^18-1");
    TEST(FX_DEC_N18_6_MIN.raw == INT64_C(-999999999999999999), "MIN.raw == -(10^18-1)");

    /* MAX.raw = 10^18-1, to_double ~ 1e12 (double precision ok here) */
    double max_val = fx_dec_n18_6_to_double(FX_DEC_N18_6_MAX);
    TEST(max_val > 9.999e11 && max_val < 1.001e12, "MAX in range");
}

/* ============================================================================
 *  Arithmetic
 * ============================================================================ */

static void test_arithmetic(void)
{
    printf("=== N18.6 Arithmetic ===\n");

    fx_dec_n18_6 a = fx_dec_n18_6_from_raw(3000000); /* 3.0 */
    fx_dec_n18_6 b = fx_dec_n18_6_from_raw(2000000); /* 2.0 */

    /* add */
    fx_dec_n18_6 r = fx_dec_n18_6_add(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(r), 5.0, 1e-9);

    /* sub */
    r = fx_dec_n18_6_sub(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(r), 1.0, 1e-9);

    /* mul: 3.0 * 2.0 = 6.0 */
    r = fx_dec_n18_6_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(r), 6.0, 1e-9);

    /* mul: 1.5 * 2.0 = 3.0 */
    a = fx_dec_n18_6_from_raw(1500000);
    r = fx_dec_n18_6_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(r), 3.0, 1e-9);

    /* mul HALF_UP round down: 1.000001 * 1.000001 = 1.000002000001 -> raw 1000002 */
    a = fx_dec_n18_6_from_raw(1000001);
    b = fx_dec_n18_6_from_raw(1000001);
    r = fx_dec_n18_6_mul(a, b);
    /* (1000001 * 1000001) = 1000002000001, / 1000000 = 1000002 rem 1 -> 1000002 */
    TEST(r.raw == 1000002, "mul(1.000001, 1.000001) = 1.000002");

    /* mul HALF_UP round up: 1.000001 * 1.500000 = 1.5000015 -> raw 1500002 */
    a = fx_dec_n18_6_from_raw(1000001);
    b = fx_dec_n18_6_from_raw(1500000);
    r = fx_dec_n18_6_mul(a, b);
    /* (1000001 * 1500000) = 1500001500000, / 1000000 = 1500001 rem 500000 -> 1500002 */
    TEST(r.raw == 1500002, "mul(1.000001, 1.500000) HALF_UP = 1.500002");

    /* mul round down: 1.000001 * 1.499999 -> 1500000 rem 499999 -> 1500000 */
    a = fx_dec_n18_6_from_raw(1000001);
    b = fx_dec_n18_6_from_raw(1499999);
    r = fx_dec_n18_6_mul(a, b);
    /* (1000001 * 1499999) = 1500000499999, / 1000000 = 1500000 rem 499999 -> 1500000 */
    TEST(r.raw == 1500000, "mul(1.000001, 1.499999) = 1.500000");

    /* negative mul: -2.0 * 3.0 = -6.0 */
    a = fx_dec_n18_6_from_raw(-2000000);
    b = fx_dec_n18_6_from_raw(3000000);
    r = fx_dec_n18_6_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(r), -6.0, 1e-9);

    /* negative mul: -2.0 * -3.0 = 6.0 */
    b = fx_dec_n18_6_from_raw(-3000000);
    r = fx_dec_n18_6_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(r), 6.0, 1e-9);

    /* div: 6.0 / 2.0 = 3.0 */
    a = fx_dec_n18_6_from_raw(6000000);
    b = fx_dec_n18_6_from_raw(2000000);
    r = fx_dec_n18_6_div(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_6_to_double(r), 3.0, 1e-9);

    /* div: 1.0 / 3.0 = 0.333333 */
    a = fx_dec_n18_6_from_raw(1000000);
    b = fx_dec_n18_6_from_raw(3000000);
    r = fx_dec_n18_6_div(a, b);
    /* (1000000 * 1000000) / 3000000 = 1000000000000 / 3000000 = 333333 rem 1000000 */
    /* 1000000 * 2 = 2000000 < 3000000 -> 333333 */
    TEST(r.raw == 333333, "div(1.0, 3.0) = 0.333333");

    /* div: 1.0 / 6.0 = 0.166667 (HALF_UP) */
    a = fx_dec_n18_6_from_raw(1000000);
    b = fx_dec_n18_6_from_raw(6000000);
    r = fx_dec_n18_6_div(a, b);
    /* (1000000 * 1000000) / 6000000 = 1000000000000 / 6000000 = 166666 rem 4000000 */
    /* 4000000 * 2 = 8000000 >= 6000000 -> 166667 */
    TEST(r.raw == 166667, "div(1.0, 6.0) = 0.166667");

    /* neg */
    a = fx_dec_n18_6_from_raw(3000000);
    r = fx_dec_n18_6_neg(a);
    TEST(r.raw == -3000000, "neg(3.0) == -3.0");

    /* neg(MIN) -> MAX */
    r = fx_dec_n18_6_neg(FX_DEC_N18_6_MIN);
    TEST(r.raw == FX_DEC_N18_6_MAX_RAW, "neg(MIN) saturates to MAX");

    /* abs */
    a = fx_dec_n18_6_from_raw(-5000000);
    r = fx_dec_n18_6_abs(a);
    TEST(r.raw == 5000000, "abs(-5.0) == 5.0");

    r = fx_dec_n18_6_abs(FX_DEC_N18_6_MIN);
    TEST(r.raw == FX_DEC_N18_6_MAX_RAW, "abs(MIN) saturates to MAX");
}

/* ============================================================================
 *  Saturating Arithmetic
 * ============================================================================ */

static void test_saturating(void)
{
    printf("=== N18.6 Saturating Arithmetic ===\n");

    /* add_sat: near MAX + small -> clamp */
    fx_dec_n18_6 a = fx_dec_n18_6_from_raw(FX_DEC_N18_6_MAX_RAW - 50);
    fx_dec_n18_6 b = fx_dec_n18_6_from_raw(200);
    fx_dec_n18_6 r = fx_dec_n18_6_add_sat(a, b);
    TEST(r.raw == FX_DEC_N18_6_MAX_RAW, "add_sat saturates to MAX");

    /* add_sat: near MIN - small -> clamp */
    a = fx_dec_n18_6_from_raw(FX_DEC_N18_6_MIN_RAW + 50);
    b = fx_dec_n18_6_from_raw(-200);
    r = fx_dec_n18_6_add_sat(a, b);
    TEST(r.raw == FX_DEC_N18_6_MIN_RAW, "add_sat saturates to MIN");

    /* sub_sat: near MIN - positive -> clamp */
    a = fx_dec_n18_6_from_raw(FX_DEC_N18_6_MIN_RAW + 50);
    b = fx_dec_n18_6_from_raw(200);
    r = fx_dec_n18_6_sub_sat(a, b);
    TEST(r.raw == FX_DEC_N18_6_MIN_RAW, "sub_sat saturates to MIN");

    /* mul_sat: large values */
    a = fx_dec_n18_6_from_raw(FX_DEC_N18_6_MAX_RAW);
    b = fx_dec_n18_6_from_raw(FX_DEC_N18_6_MAX_RAW);
    r = fx_dec_n18_6_mul_sat(a, b);
    TEST(r.raw == FX_DEC_N18_6_MAX_RAW, "mul_sat saturates large positive values");

    /* mul_sat: large negative */
    a = fx_dec_n18_6_from_raw(FX_DEC_N18_6_MAX_RAW);
    b = fx_dec_n18_6_from_raw(FX_DEC_N18_6_MIN_RAW);
    r = fx_dec_n18_6_mul_sat(a, b);
    TEST(r.raw == FX_DEC_N18_6_MIN_RAW, "mul_sat saturates large negative values");

    /* div_sat by zero: positive dividend */
    a = fx_dec_n18_6_from_raw(100);
    b = fx_dec_n18_6_from_raw(0);
    r = fx_dec_n18_6_div_sat(a, b);
    TEST(r.raw == FX_DEC_N18_6_MAX_RAW, "div_sat(+1, 0) == MAX");

    /* div_sat by zero: negative dividend */
    a = fx_dec_n18_6_from_raw(-100);
    r = fx_dec_n18_6_div_sat(a, b);
    TEST(r.raw == FX_DEC_N18_6_MIN_RAW, "div_sat(-1, 0) == MIN");

    /* div_sat by zero: zero dividend */
    a = fx_dec_n18_6_from_raw(0);
    r = fx_dec_n18_6_div_sat(a, b);
    TEST(r.raw == 0, "div_sat(0, 0) == 0");

    /* neg_sat(MIN) -> MAX */
    r = fx_dec_n18_6_neg_sat(FX_DEC_N18_6_MIN);
    TEST(r.raw == FX_DEC_N18_6_MAX_RAW, "neg_sat(MIN) == MAX");
}

/* ============================================================================
 *  Division Edge Cases
 * ============================================================================ */

static void test_division_edges(void)
{
    printf("=== N18.6 Division Edge Cases ===\n");

    /* positive / 0 -> MAX */
    fx_dec_n18_6 a = fx_dec_n18_6_from_raw(5000000);
    fx_dec_n18_6 b = fx_dec_n18_6_from_raw(0);
    fx_dec_n18_6 r = fx_dec_n18_6_div(a, b);
    TEST(r.raw == FX_DEC_N18_6_MAX_RAW, "5.0 / 0 == MAX");

    /* negative / 0 -> MIN */
    a = fx_dec_n18_6_from_raw(-5000000);
    r = fx_dec_n18_6_div(a, b);
    TEST(r.raw == FX_DEC_N18_6_MIN_RAW, "-5.0 / 0 == MIN");

    /* 0 / 0 -> 0 */
    a = fx_dec_n18_6_from_raw(0);
    r = fx_dec_n18_6_div(a, b);
    TEST(r.raw == 0, "0 / 0 == 0");

    /* division by 1 (raw unit) */
    a = fx_dec_n18_6_from_raw(3141593);
    b = fx_dec_n18_6_from_raw(1);
    r = fx_dec_n18_6_div(a, b);
    /* (3141593 * 1000000) / 1 = 3141593000000 */
    TEST(r.raw == 3141593000000, "3.141593 / 0.000001 = 3141593.0");
}

/* ============================================================================
 *  Comparison
 * ============================================================================ */

static void test_comparison(void)
{
    printf("=== N18.6 Comparison ===\n");

    fx_dec_n18_6 a = fx_dec_n18_6_from_raw(3000000); /* 3.0 */
    fx_dec_n18_6 b = fx_dec_n18_6_from_raw(5000000); /* 5.0 */
    fx_dec_n18_6 c = fx_dec_n18_6_from_raw(3000000); /* 3.0 */

    TEST(fx_dec_n18_6_eq(a, c), "3.0 == 3.0");
    TEST(!fx_dec_n18_6_eq(a, b), "!(3.0 == 5.0)");
    TEST(fx_dec_n18_6_ne(a, b), "3.0 != 5.0");
    TEST(fx_dec_n18_6_lt(a, b), "3.0 < 5.0");
    TEST(fx_dec_n18_6_le(a, b), "3.0 <= 5.0");
    TEST(fx_dec_n18_6_le(a, c), "3.0 <= 3.0");
    TEST(fx_dec_n18_6_gt(b, a), "5.0 > 3.0");
    TEST(fx_dec_n18_6_ge(b, a), "5.0 >= 3.0");
    TEST(fx_dec_n18_6_ge(a, c), "3.0 >= 3.0");

    TEST(fx_dec_n18_6_cmp(a, b) == -1, "cmp(3,5) == -1");
    TEST(fx_dec_n18_6_cmp(a, c) == 0,  "cmp(3,3) == 0");
    TEST(fx_dec_n18_6_cmp(b, a) == 1,  "cmp(5,3) == 1");

    /* negative comparison */
    a = fx_dec_n18_6_from_raw(-3000000);
    b = fx_dec_n18_6_from_raw(-5000000);
    TEST(fx_dec_n18_6_gt(a, b), "-3.0 > -5.0");
    TEST(fx_dec_n18_6_lt(b, a), "-5.0 < -3.0");
}

/* ============================================================================
 *  Query
 * ============================================================================ */

static void test_query(void)
{
    printf("=== N18.6 Query ===\n");

    fx_dec_n18_6 zero = FX_DEC_N18_6_ZERO;
    fx_dec_n18_6 pos = fx_dec_n18_6_from_raw(1000000);
    fx_dec_n18_6 neg = fx_dec_n18_6_from_raw(-1000000);

    TEST(fx_dec_n18_6_is_zero(zero), "is_zero(0)");
    TEST(!fx_dec_n18_6_is_zero(pos), "!is_zero(1)");

    TEST(fx_dec_n18_6_is_negative(neg), "is_negative(-1)");
    TEST(!fx_dec_n18_6_is_negative(pos), "!is_negative(1)");
    TEST(!fx_dec_n18_6_is_negative(zero), "!is_negative(0)");

    TEST(fx_dec_n18_6_is_positive(pos), "is_positive(1)");
    TEST(!fx_dec_n18_6_is_positive(neg), "!is_positive(-1)");
    TEST(!fx_dec_n18_6_is_positive(zero), "!is_positive(0)");
}

/* ============================================================================
 *  Value Operations
 * ============================================================================ */

static void test_value_ops(void)
{
    printf("=== N18.6 Value Operations ===\n");

    fx_dec_n18_6 a = fx_dec_n18_6_from_raw(3000000);
    fx_dec_n18_6 b = fx_dec_n18_6_from_raw(5000000);

    TEST(fx_dec_n18_6_min(a, b).raw == 3000000, "min(3,5) == 3");
    TEST(fx_dec_n18_6_max(a, b).raw == 5000000, "max(3,5) == 5");

    /* clamp */
    fx_dec_n18_6 v = fx_dec_n18_6_from_raw(1000000);
    fx_dec_n18_6 lo = fx_dec_n18_6_from_raw(2000000);
    fx_dec_n18_6 hi = fx_dec_n18_6_from_raw(8000000);
    TEST(fx_dec_n18_6_clamp(v, lo, hi).raw == 2000000, "clamp(1,2,8) == 2");

    v = fx_dec_n18_6_from_raw(5000000);
    TEST(fx_dec_n18_6_clamp(v, lo, hi).raw == 5000000, "clamp(5,2,8) == 5");

    v = fx_dec_n18_6_from_raw(9000000);
    TEST(fx_dec_n18_6_clamp(v, lo, hi).raw == 8000000, "clamp(9,2,8) == 8");
}

/* ============================================================================
 *  Math Functions
 * ============================================================================ */

static void test_math_functions(void)
{
    printf("=== N18.6 Math Functions ===\n");

    /* trunc: toward zero */
    fx_dec_n18_6 x = fx_dec_n18_6_from_raw(3750000); /* 3.750000 */
    fx_dec_n18_6 r = fx_dec_n18_6_trunc(x);
    TEST(r.raw == 3000000, "trunc(3.750000) == 3.000000");

    x = fx_dec_n18_6_from_raw(-3750000); /* -3.750000 */
    r = fx_dec_n18_6_trunc(x);
    TEST(r.raw == -3000000, "trunc(-3.750000) == -3.000000");

    /* round: half away from zero */
    x = fx_dec_n18_6_from_raw(3500000); /* 3.500000 */
    r = fx_dec_n18_6_round(x);
    TEST(r.raw == 4000000, "round(3.500000) == 4.000000");

    x = fx_dec_n18_6_from_raw(3499999); /* 3.499999 */
    r = fx_dec_n18_6_round(x);
    TEST(r.raw == 3000000, "round(3.499999) == 3.000000");

    x = fx_dec_n18_6_from_raw(-3500000); /* -3.500000 */
    r = fx_dec_n18_6_round(x);
    TEST(r.raw == -4000000, "round(-3.500000) == -4.000000");

    /* floor: toward negative infinity */
    x = fx_dec_n18_6_from_raw(3750000); /* 3.750000 */
    r = fx_dec_n18_6_floor(x);
    TEST(r.raw == 3000000, "floor(3.750000) == 3.000000");

    x = fx_dec_n18_6_from_raw(-3750000); /* -3.750000 */
    r = fx_dec_n18_6_floor(x);
    TEST(r.raw == -4000000, "floor(-3.750000) == -4.000000");

    x = fx_dec_n18_6_from_raw(3000000); /* exact integer */
    r = fx_dec_n18_6_floor(x);
    TEST(r.raw == 3000000, "floor(3.000000) == 3.000000");

    /* ceil: toward positive infinity */
    x = fx_dec_n18_6_from_raw(3250000); /* 3.250000 */
    r = fx_dec_n18_6_ceil(x);
    TEST(r.raw == 4000000, "ceil(3.250000) == 4.000000");

    x = fx_dec_n18_6_from_raw(-3250000); /* -3.250000 */
    r = fx_dec_n18_6_ceil(x);
    TEST(r.raw == -3000000, "ceil(-3.250000) == -3.000000");

    x = fx_dec_n18_6_from_raw(3000000); /* exact integer */
    r = fx_dec_n18_6_ceil(x);
    TEST(r.raw == 3000000, "ceil(3.000000) == 3.000000");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== fx_dec_n18_6 C API Tests ===\n\n");

    test_construction();
    test_constants();
    test_arithmetic();
    test_saturating();
    test_division_edges();
    test_comparison();
    test_query();
    test_value_ops();
    test_math_functions();

    printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
