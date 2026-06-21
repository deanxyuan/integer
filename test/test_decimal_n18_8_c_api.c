/**
 * @file test_decimal_n18_8_c_api.c
 * @brief NUMERIC(18,8) decimal fixed-point C API tests
 */

#include "fx/decimal/n18_8.h"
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
    printf("=== N18.8 Construction & Conversion ===\n");

    /* from_raw / to_double round-trip */
    fx_dec_n18_8 x = fx_dec_n18_8_from_raw(100000000); /* 1.00000000 */
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(x), 1.0, 1e-9);

    x = fx_dec_n18_8_from_raw(314159265); /* 3.14159265 */
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(x), 3.14159265, 1e-9);

    x = fx_dec_n18_8_from_raw(-500000000); /* -5.00000000 */
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(x), -5.0, 1e-9);

    /* from_int */
    x = fx_dec_n18_8_from_int(42);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(x), 42.0, 1e-9);
    TEST(x.raw == INT64_C(4200000000), "from_int(42).raw == 4200000000");

    x = fx_dec_n18_8_from_int(-7);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(x), -7.0, 1e-9);

    /* from_float */
    x = fx_dec_n18_8_from_float(3.14f);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_float(x), 3.14f, 0.001f);

    /* from_double */
    x = fx_dec_n18_8_from_double(2.71828182);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(x), 2.71828182, 1e-6);

    /* to_int truncation toward zero */
    x = fx_dec_n18_8_from_raw(375000000); /* 3.75000000 */
    TEST(fx_dec_n18_8_to_int(x) == 3, "to_int(3.75000000) == 3");

    x = fx_dec_n18_8_from_raw(-375000000); /* -3.75000000 */
    TEST(fx_dec_n18_8_to_int(x) == -3, "to_int(-3.75000000) == -3");

    /* integer_part */
    x = fx_dec_n18_8_from_raw(INT64_C(4275000000)); /* 42.75000000 */
    TEST(fx_dec_n18_8_integer_part(x) == 42, "integer_part(42.75000000) == 42");

    x = fx_dec_n18_8_from_raw(INT64_C(-4275000000));
    TEST(fx_dec_n18_8_integer_part(x) == -42, "integer_part(-42.75000000) == -42");

    /* fractional_part */
    x = fx_dec_n18_8_from_raw(375000000); /* 3.75000000 */
    TEST(fx_dec_n18_8_fractional_part(x) == 75000000, "fractional_part(3.75000000) == 75000000");

    x = fx_dec_n18_8_from_raw(-375000000);
    TEST(fx_dec_n18_8_fractional_part(x) == -75000000, "fractional_part(-3.75000000) == -75000000");

    /* from_int large value within range */
    x = fx_dec_n18_8_from_int(INT64_C(99999999)); /* MAX_RAW / SCALE, safe */
    TEST(x.raw == INT64_C(99999999) * INT64_C(100000000), "from_int large positive");

    x = fx_dec_n18_8_from_int(INT64_C(99999999999)); /* 99999999999 * 10^8 > MAX_RAW, saturates */
    TEST(x.raw == FX_DEC_N18_8_MAX_RAW, "from_int saturates to MAX");
}

/* ============================================================================
 *  Constants
 * ============================================================================ */

static void test_constants(void)
{
    printf("=== N18.8 Constants ===\n");

    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(FX_DEC_N18_8_ZERO), 0.0, 1e-9);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(FX_DEC_N18_8_ONE), 1.0, 1e-9);

    TEST(FX_DEC_N18_8_MAX.raw == INT64_C(999999999999999999), "MAX.raw == 10^18-1");
    TEST(FX_DEC_N18_8_MIN.raw == INT64_C(-999999999999999999), "MIN.raw == -(10^18-1)");

    /* MAX = 9999999999.99999999, to_double should be close */
    double max_val = fx_dec_n18_8_to_double(FX_DEC_N18_8_MAX);
    TEST(max_val > 9999999999.0 && max_val < 10000000001.0, "MAX in range");
}

/* ============================================================================
 *  Arithmetic
 * ============================================================================ */

static void test_arithmetic(void)
{
    printf("=== N18.8 Arithmetic ===\n");

    fx_dec_n18_8 a = fx_dec_n18_8_from_raw(300000000); /* 3.00000000 */
    fx_dec_n18_8 b = fx_dec_n18_8_from_raw(200000000); /* 2.00000000 */

    /* add */
    fx_dec_n18_8 r = fx_dec_n18_8_add(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(r), 5.0, 1e-9);

    /* sub */
    r = fx_dec_n18_8_sub(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(r), 1.0, 1e-9);

    /* mul: 3.0 * 2.0 = 6.0 */
    r = fx_dec_n18_8_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(r), 6.0, 1e-9);

    /* mul: 1.5 * 2.0 = 3.0 */
    a = fx_dec_n18_8_from_raw(150000000);
    r = fx_dec_n18_8_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(r), 3.0, 1e-9);

    /* mul HALF_UP rounding: 1.00000001 * 1.00000001 */
    a = fx_dec_n18_8_from_raw(100000001);
    b = fx_dec_n18_8_from_raw(100000001);
    r = fx_dec_n18_8_mul(a, b);
    /* (100000001 * 100000001) / 100000000 = 10000000200000001 / 100000000
       = 100000002 remainder 1 -> 100000002 */
    TEST(r.raw == INT64_C(100000002), "mul(1.00000001, 1.00000001) = 1.00000002");

    /* mul rounding: 1.00000005 * 1.00000005 = 1.0000001000000025 -> raw 100000010 */
    a = fx_dec_n18_8_from_raw(100000005);
    b = fx_dec_n18_8_from_raw(100000005);
    r = fx_dec_n18_8_mul(a, b);
    /* (100000005 * 100000005) = 10000001000000025
       / 100000000 = 100000010 remainder 25 -> 25 < 50000000 -> 100000010 */
    TEST(r.raw == INT64_C(100000010), "mul(1.00000005, 1.00000005) = 1.00000010");

    /* negative mul: -2.0 * 3.0 = -6.0 */
    a = fx_dec_n18_8_from_raw(-200000000);
    b = fx_dec_n18_8_from_raw(300000000);
    r = fx_dec_n18_8_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(r), -6.0, 1e-9);

    /* negative mul: -2.0 * -3.0 = 6.0 */
    b = fx_dec_n18_8_from_raw(-300000000);
    r = fx_dec_n18_8_mul(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(r), 6.0, 1e-9);

    /* div: 6.0 / 2.0 = 3.0 */
    a = fx_dec_n18_8_from_raw(600000000);
    b = fx_dec_n18_8_from_raw(200000000);
    r = fx_dec_n18_8_div(a, b);
    TEST_FLOAT_EQ(fx_dec_n18_8_to_double(r), 3.0, 1e-9);

    /* div: 1.0 / 3.0 = 0.33333333 (raw 33333333) */
    a = fx_dec_n18_8_from_raw(100000000);
    b = fx_dec_n18_8_from_raw(300000000);
    r = fx_dec_n18_8_div(a, b);
    /* (100000000 * 100000000) / 300000000 = 10000000000000000 / 300000000
       = 33333333 remainder 100000000 -> 100000000 * 2 = 200000000 < 300000000 -> 33333333 */
    TEST(r.raw == INT64_C(33333333), "div(1.0, 3.0) = 0.33333333");

    /* div: 1.0 / 6.0 = 0.16666667 (HALF_UP) */
    a = fx_dec_n18_8_from_raw(100000000);
    b = fx_dec_n18_8_from_raw(600000000);
    r = fx_dec_n18_8_div(a, b);
    /* (100000000 * 100000000) / 600000000 = 10000000000000000 / 600000000
       = 16666666 remainder 400000000 -> 400000000 * 2 = 800000000 >= 600000000 -> 16666667 */
    TEST(r.raw == INT64_C(16666667), "div(1.0, 6.0) = 0.16666667");

    /* neg */
    a = fx_dec_n18_8_from_raw(300000000);
    r = fx_dec_n18_8_neg(a);
    TEST(r.raw == INT64_C(-300000000), "neg(3.0) == -3.0");

    /* neg(MIN) -> MAX */
    r = fx_dec_n18_8_neg(FX_DEC_N18_8_MIN);
    TEST(r.raw == FX_DEC_N18_8_MAX_RAW, "neg(MIN) saturates to MAX");

    /* abs */
    a = fx_dec_n18_8_from_raw(-500000000);
    r = fx_dec_n18_8_abs(a);
    TEST(r.raw == INT64_C(500000000), "abs(-5.0) == 5.0");

    r = fx_dec_n18_8_abs(FX_DEC_N18_8_MIN);
    TEST(r.raw == FX_DEC_N18_8_MAX_RAW, "abs(MIN) saturates to MAX");
}

/* ============================================================================
 *  Saturating Arithmetic
 * ============================================================================ */

static void test_saturating(void)
{
    printf("=== N18.8 Saturating Arithmetic ===\n");

    /* add_sat: near MAX + small -> clamp */
    fx_dec_n18_8 a = fx_dec_n18_8_from_raw(FX_DEC_N18_8_MAX_RAW - 50);
    fx_dec_n18_8 b = fx_dec_n18_8_from_raw(200);
    fx_dec_n18_8 r = fx_dec_n18_8_add_sat(a, b);
    TEST(r.raw == FX_DEC_N18_8_MAX_RAW, "add_sat saturates to MAX");

    /* add_sat: near MIN - small -> clamp */
    a = fx_dec_n18_8_from_raw(FX_DEC_N18_8_MIN_RAW + 50);
    b = fx_dec_n18_8_from_raw(-200);
    r = fx_dec_n18_8_add_sat(a, b);
    TEST(r.raw == FX_DEC_N18_8_MIN_RAW, "add_sat saturates to MIN");

    /* sub_sat: near MIN - positive -> clamp */
    a = fx_dec_n18_8_from_raw(FX_DEC_N18_8_MIN_RAW + 50);
    b = fx_dec_n18_8_from_raw(200);
    r = fx_dec_n18_8_sub_sat(a, b);
    TEST(r.raw == FX_DEC_N18_8_MIN_RAW, "sub_sat saturates to MIN");

    /* mul_sat: large values */
    a = fx_dec_n18_8_from_raw(FX_DEC_N18_8_MAX_RAW);
    b = fx_dec_n18_8_from_raw(FX_DEC_N18_8_MAX_RAW);
    r = fx_dec_n18_8_mul_sat(a, b);
    TEST(r.raw == FX_DEC_N18_8_MAX_RAW, "mul_sat saturates large positive values");

    /* mul_sat: large negative */
    a = fx_dec_n18_8_from_raw(FX_DEC_N18_8_MAX_RAW);
    b = fx_dec_n18_8_from_raw(FX_DEC_N18_8_MIN_RAW);
    r = fx_dec_n18_8_mul_sat(a, b);
    TEST(r.raw == FX_DEC_N18_8_MIN_RAW, "mul_sat saturates large negative values");

    /* div_sat by zero: positive dividend */
    a = fx_dec_n18_8_from_raw(100000000);
    b = fx_dec_n18_8_from_raw(0);
    r = fx_dec_n18_8_div_sat(a, b);
    TEST(r.raw == FX_DEC_N18_8_MAX_RAW, "div_sat(+1, 0) == MAX");

    /* div_sat by zero: negative dividend */
    a = fx_dec_n18_8_from_raw(-100000000);
    r = fx_dec_n18_8_div_sat(a, b);
    TEST(r.raw == FX_DEC_N18_8_MIN_RAW, "div_sat(-1, 0) == MIN");

    /* div_sat by zero: zero dividend */
    a = fx_dec_n18_8_from_raw(0);
    r = fx_dec_n18_8_div_sat(a, b);
    TEST(r.raw == 0, "div_sat(0, 0) == 0");

    /* neg_sat(MIN) -> MAX */
    r = fx_dec_n18_8_neg_sat(FX_DEC_N18_8_MIN);
    TEST(r.raw == FX_DEC_N18_8_MAX_RAW, "neg_sat(MIN) == MAX");
}

/* ============================================================================
 *  Division Edge Cases
 * ============================================================================ */

static void test_division_edges(void)
{
    printf("=== N18.8 Division Edge Cases ===\n");

    /* positive / 0 -> MAX */
    fx_dec_n18_8 a = fx_dec_n18_8_from_raw(500000000);
    fx_dec_n18_8 b = fx_dec_n18_8_from_raw(0);
    fx_dec_n18_8 r = fx_dec_n18_8_div(a, b);
    TEST(r.raw == FX_DEC_N18_8_MAX_RAW, "5.0 / 0 == MAX");

    /* negative / 0 -> MIN */
    a = fx_dec_n18_8_from_raw(-500000000);
    r = fx_dec_n18_8_div(a, b);
    TEST(r.raw == FX_DEC_N18_8_MIN_RAW, "-5.0 / 0 == MIN");

    /* 0 / 0 -> 0 */
    a = fx_dec_n18_8_from_raw(0);
    r = fx_dec_n18_8_div(a, b);
    TEST(r.raw == 0, "0 / 0 == 0");

    /* division by 1 raw unit (0.00000001) */
    a = fx_dec_n18_8_from_raw(314159265); /* 3.14159265 */
    b = fx_dec_n18_8_from_raw(1);
    r = fx_dec_n18_8_div(a, b);
    /* (314159265 * 100000000) / 1 = 31415926500000000 */
    TEST(r.raw == INT64_C(31415926500000000), "3.14159265 / 0.00000001 = 314159265.0");
}

/* ============================================================================
 *  Comparison
 * ============================================================================ */

static void test_comparison(void)
{
    printf("=== N18.8 Comparison ===\n");

    fx_dec_n18_8 a = fx_dec_n18_8_from_raw(300000000); /* 3.0 */
    fx_dec_n18_8 b = fx_dec_n18_8_from_raw(500000000); /* 5.0 */
    fx_dec_n18_8 c = fx_dec_n18_8_from_raw(300000000); /* 3.0 */

    TEST(fx_dec_n18_8_eq(a, c), "3.0 == 3.0");
    TEST(!fx_dec_n18_8_eq(a, b), "!(3.0 == 5.0)");
    TEST(fx_dec_n18_8_ne(a, b), "3.0 != 5.0");
    TEST(fx_dec_n18_8_lt(a, b), "3.0 < 5.0");
    TEST(fx_dec_n18_8_le(a, b), "3.0 <= 5.0");
    TEST(fx_dec_n18_8_le(a, c), "3.0 <= 3.0");
    TEST(fx_dec_n18_8_gt(b, a), "5.0 > 3.0");
    TEST(fx_dec_n18_8_ge(b, a), "5.0 >= 3.0");
    TEST(fx_dec_n18_8_ge(a, c), "3.0 >= 3.0");

    TEST(fx_dec_n18_8_cmp(a, b) == -1, "cmp(3,5) == -1");
    TEST(fx_dec_n18_8_cmp(a, c) == 0,  "cmp(3,3) == 0");
    TEST(fx_dec_n18_8_cmp(b, a) == 1,  "cmp(5,3) == 1");

    /* negative comparison */
    a = fx_dec_n18_8_from_raw(-300000000);
    b = fx_dec_n18_8_from_raw(-500000000);
    TEST(fx_dec_n18_8_gt(a, b), "-3.0 > -5.0");
    TEST(fx_dec_n18_8_lt(b, a), "-5.0 < -3.0");
}

/* ============================================================================
 *  Query
 * ============================================================================ */

static void test_query(void)
{
    printf("=== N18.8 Query ===\n");

    fx_dec_n18_8 zero = FX_DEC_N18_8_ZERO;
    fx_dec_n18_8 pos = fx_dec_n18_8_from_raw(100000000);
    fx_dec_n18_8 neg = fx_dec_n18_8_from_raw(-100000000);

    TEST(fx_dec_n18_8_is_zero(zero), "is_zero(0)");
    TEST(!fx_dec_n18_8_is_zero(pos), "!is_zero(1)");

    TEST(fx_dec_n18_8_is_negative(neg), "is_negative(-1)");
    TEST(!fx_dec_n18_8_is_negative(pos), "!is_negative(1)");
    TEST(!fx_dec_n18_8_is_negative(zero), "!is_negative(0)");

    TEST(fx_dec_n18_8_is_positive(pos), "is_positive(1)");
    TEST(!fx_dec_n18_8_is_positive(neg), "!is_positive(-1)");
    TEST(!fx_dec_n18_8_is_positive(zero), "!is_positive(0)");
}

/* ============================================================================
 *  Math Functions (round, trunc, floor, ceil)
 * ============================================================================ */

static void test_math_functions(void)
{
    printf("=== N18.8 Math Functions ===\n");

    fx_dec_n18_8 x, r;

    /* trunc(3.75000000) -> 3.00000000 (raw 300000000) */
    x = fx_dec_n18_8_from_raw(375000000);
    r = fx_dec_n18_8_trunc(x);
    TEST(r.raw == INT64_C(300000000), "trunc(3.75000000) == 3.00000000");

    /* trunc(-3.75000000) -> -3.00000000 */
    x = fx_dec_n18_8_from_raw(-375000000);
    r = fx_dec_n18_8_trunc(x);
    TEST(r.raw == INT64_C(-300000000), "trunc(-3.75000000) == -3.00000000");

    /* round(3.50000000) -> 4.00000000 */
    x = fx_dec_n18_8_from_raw(350000000);
    r = fx_dec_n18_8_round(x);
    TEST(r.raw == INT64_C(400000000), "round(3.50000000) == 4.00000000");

    /* round(3.49999999) -> 3.00000000 */
    x = fx_dec_n18_8_from_raw(349999999);
    r = fx_dec_n18_8_round(x);
    TEST(r.raw == INT64_C(300000000), "round(3.49999999) == 3.00000000");

    /* round(-3.50000000) -> -4.00000000 */
    x = fx_dec_n18_8_from_raw(-350000000);
    r = fx_dec_n18_8_round(x);
    TEST(r.raw == INT64_C(-400000000), "round(-3.50000000) == -4.00000000");

    /* round(-3.49999999) -> -3.00000000 */
    x = fx_dec_n18_8_from_raw(-349999999);
    r = fx_dec_n18_8_round(x);
    TEST(r.raw == INT64_C(-300000000), "round(-3.49999999) == -3.00000000");

    /* floor(3.75000000) -> 3.00000000 */
    x = fx_dec_n18_8_from_raw(375000000);
    r = fx_dec_n18_8_floor(x);
    TEST(r.raw == INT64_C(300000000), "floor(3.75000000) == 3.00000000");

    /* floor(-3.75000000) -> -4.00000000 */
    x = fx_dec_n18_8_from_raw(-375000000);
    r = fx_dec_n18_8_floor(x);
    TEST(r.raw == INT64_C(-400000000), "floor(-3.75000000) == -4.00000000");

    /* floor(3.00000000) -> 3.00000000 (no-op) */
    x = fx_dec_n18_8_from_raw(300000000);
    r = fx_dec_n18_8_floor(x);
    TEST(r.raw == INT64_C(300000000), "floor(3.00000000) == 3.00000000");

    /* ceil(3.25000000) -> 4.00000000 */
    x = fx_dec_n18_8_from_raw(325000000);
    r = fx_dec_n18_8_ceil(x);
    TEST(r.raw == INT64_C(400000000), "ceil(3.25000000) == 4.00000000");

    /* ceil(-3.25000000) -> -3.00000000 */
    x = fx_dec_n18_8_from_raw(-325000000);
    r = fx_dec_n18_8_ceil(x);
    TEST(r.raw == INT64_C(-300000000), "ceil(-3.25000000) == -3.00000000");

    /* ceil(3.00000000) -> 3.00000000 (no-op) */
    x = fx_dec_n18_8_from_raw(300000000);
    r = fx_dec_n18_8_ceil(x);
    TEST(r.raw == INT64_C(300000000), "ceil(3.00000000) == 3.00000000");

    /* trunc(0.99999999) -> 0.00000000 */
    x = fx_dec_n18_8_from_raw(99999999);
    r = fx_dec_n18_8_trunc(x);
    TEST(r.raw == 0, "trunc(0.99999999) == 0.00000000");

    /* round(0.50000000) -> 1.00000000 */
    x = fx_dec_n18_8_from_raw(50000000);
    r = fx_dec_n18_8_round(x);
    TEST(r.raw == INT64_C(100000000), "round(0.50000000) == 1.00000000");

    /* floor(0.00000001) -> 0.00000000 */
    x = fx_dec_n18_8_from_raw(1);
    r = fx_dec_n18_8_floor(x);
    TEST(r.raw == 0, "floor(0.00000001) == 0.00000000");

    /* ceil(0.00000001) -> 1.00000000 */
    x = fx_dec_n18_8_from_raw(1);
    r = fx_dec_n18_8_ceil(x);
    TEST(r.raw == INT64_C(100000000), "ceil(0.00000001) == 1.00000000");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== fx_dec_n18_8 C API Tests ===\n\n");

    test_construction();
    test_constants();
    test_arithmetic();
    test_saturating();
    test_division_edges();
    test_comparison();
    test_query();
    test_math_functions();

    printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
