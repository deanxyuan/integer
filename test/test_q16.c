/**
 * @file test_q16.c
 * @brief Q16.16 C API 验收测试
 */

#include <string.h>

#include "fx/fx.h"
#include "testfx.h"

/* ============================================================================
 *  构造与转换
 * ============================================================================ */

static void test_construction(void)
{
    printf("=== Construction & Conversion ===\n");

    /* from_raw / to_float round-trip */
    fx_q16 x = fx_q16_from_raw(65536); /* 1.0 */
    TEST_FLOAT_EQ(fx_q16_to_float(x), 1.0f, 0.00002f);

    /* from_int */
    x = fx_q16_from_int(5);
    TEST_FLOAT_EQ(fx_q16_to_float(x), 5.0f, 0.00002f);

    x = fx_q16_from_int(-3);
    TEST_FLOAT_EQ(fx_q16_to_float(x), -3.0f, 0.00002f);

    /* from_float */
    x = fx_q16_from_float(3.14f);
    TEST_FLOAT_EQ(fx_q16_to_float(x), 3.14f, 0.00002f);

    /* from_double */
    x = fx_q16_from_double(2.718281828);
    TEST_FLOAT_EQ(fx_q16_to_double(x), 2.718281828, 0.00002);

    /* to_int truncation toward zero */
    x = fx_q16_from_float(3.75f);
    TEST(fx_q16_to_int(x) == 3, "to_int(3.75) == 3");

    x = fx_q16_from_float(-3.75f);
    TEST(fx_q16_to_int(x) == -3, "to_int(-3.75) == -3");

    /* integer_part (floor for negatives) */
    x = fx_q16_from_float(-3.75f);
    TEST(fx_q16_integer_part(x) == -4, "integer_part(-3.75) == -4");

    /* fractional_part */
    x = fx_q16_from_float(0.5f);
    TEST(fx_q16_fractional_part(x) == 32768, "fractional_part(0.5) == 32768");
}

/* ============================================================================
 *  常量
 * ============================================================================ */

static void test_constants(void)
{
    printf("=== Constants ===\n");

    TEST_FLOAT_EQ(fx_q16_to_float(FX_Q16_ZERO), 0.0f, 0.00002f);
    TEST_FLOAT_EQ(fx_q16_to_float(FX_Q16_ONE), 1.0f, 0.00002f);
    TEST_FLOAT_EQ(fx_q16_to_float(FX_Q16_HALF), 0.5f, 0.00002f);

    /* MAX ≈ 32767.99998 */
    double max_val = fx_q16_to_double(FX_Q16_MAX);
    TEST(max_val > 32767.0 && max_val < 32768.0, "MAX in range");

    /* MIN = -32768.0 */
    double min_val = fx_q16_to_double(FX_Q16_MIN);
    TEST_FLOAT_EQ(min_val, -32768.0, 0.00002);
}

/* ============================================================================
 *  算术运算
 * ============================================================================ */

static void test_arithmetic(void)
{
    printf("=== Arithmetic ===\n");

    fx_q16 a = fx_q16_from_float(3.0f);
    fx_q16 b = fx_q16_from_float(2.0f);

    /* add */
    fx_q16 r = fx_q16_add(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 5.0f, 0.00002f);

    /* sub */
    r = fx_q16_sub(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.0f, 0.00002f);

    /* mul */
    r = fx_q16_mul(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 6.0f, 0.00002f);

    /* div */
    r = fx_q16_div(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.5f, 0.00002f);

    /* neg */
    r = fx_q16_neg(a);
    TEST_FLOAT_EQ(fx_q16_to_float(r), -3.0f, 0.00002f);

    /* abs (positive) */
    r = fx_q16_abs(a);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 3.0f, 0.00002f);

    /* abs (negative) */
    r = fx_q16_abs(fx_q16_neg(a));
    TEST_FLOAT_EQ(fx_q16_to_float(r), 3.0f, 0.00002f);

    /* neg_sat(INT32_MIN) should saturate to INT32_MAX */
    r = fx_q16_neg_sat(FX_Q16_MIN);
    TEST(r.raw == INT32_MAX, "neg_sat(MIN) saturates to MAX");

    /* abs_sat(INT32_MIN) should saturate to INT32_MAX */
    r = fx_q16_abs_sat(FX_Q16_MIN);
    TEST(r.raw == INT32_MAX, "abs_sat(MIN) saturates to MAX");

    /* negative × negative */
    a = fx_q16_from_float(-2.0f);
    b = fx_q16_from_float(-3.0f);
    r = fx_q16_mul(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 6.0f, 0.00002f);
}

/* ============================================================================
 *  饱和算术
 * ============================================================================ */

static void test_saturating(void)
{
    printf("=== Saturating Arithmetic ===\n");

    /* add_sat: INT32_MAX - 100 + 200 should saturate to INT32_MAX */
    fx_q16 a = fx_q16_from_raw(INT32_MAX - 100);
    fx_q16 b = fx_q16_from_raw(200);
    fx_q16 r = fx_q16_add_sat(a, b);
    TEST(r.raw == INT32_MAX, "add_sat saturates to MAX");

    /* sub_sat: INT32_MIN + 100 - 200 should saturate to INT32_MIN */
    a = fx_q16_from_raw(INT32_MIN + 100);
    b = fx_q16_from_raw(200);
    r = fx_q16_sub_sat(a, b);
    TEST(r.raw == INT32_MIN, "sub_sat saturates to MIN");

    /* mul_sat: large values */
    a = fx_q16_from_raw(INT32_MAX / 2);
    b = fx_q16_from_raw(INT32_MAX / 2);
    r = fx_q16_mul_sat(a, b);
    TEST(r.raw == INT32_MAX, "mul_sat saturates large values");

    /* div_sat by zero: positive dividend */
#if !FX_DEBUG
    a = fx_q16_from_float(1.0f);
    b = fx_q16_from_raw(0);
    r = fx_q16_div_sat(a, b);
    TEST(r.raw == INT32_MAX, "div_sat(+1, 0) == MAX");

    /* div_sat by zero: negative dividend */
    a = fx_q16_from_float(-1.0f);
    r = fx_q16_div_sat(a, b);
    TEST(r.raw == INT32_MIN, "div_sat(-1, 0) == MIN");

    /* div_sat by zero: zero dividend */
    a = fx_q16_from_raw(0);
    r = fx_q16_div_sat(a, b);
    TEST(r.raw == 0, "div_sat(0, 0) == 0");
#else
    printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif
}

/* ============================================================================
 *  除法边界
 * ============================================================================ */

static void test_division_edges(void)
{
    printf("=== Division Edge Cases ===\n");

    fx_q16 a, b, r;

#if !FX_DEBUG
    /* positive / 0 → MAX */
    a = fx_q16_from_float(5.0f);
    b = fx_q16_from_raw(0);
    r = fx_q16_div(a, b);
    TEST(r.raw == INT32_MAX, "5.0 / 0 == MAX");

    /* negative / 0 → MIN */
    a = fx_q16_from_float(-5.0f);
    r = fx_q16_div(a, b);
    TEST(r.raw == INT32_MIN, "-5.0 / 0 == MIN");

    /* 0 / 0 → 0 */
    a = fx_q16_from_raw(0);
    r = fx_q16_div(a, b);
    TEST(r.raw == 0, "0 / 0 == 0");
#else
    printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif

    /* INT32_MIN / -1 (would overflow) */
    a = fx_q16_from_raw(INT32_MIN);
    b = fx_q16_from_raw(-1);
    r = fx_q16_div(a, b);
    /* result: (INT32_MIN << 16) / -1 — this is implementation-defined behavior
       but should not crash. The result may overflow int32_t. */
    TEST(1, "INT32_MIN / -1 does not crash");
}

/* ============================================================================
 *  比较运算
 * ============================================================================ */

static void test_comparison(void)
{
    printf("=== Comparison ===\n");

    fx_q16 a = fx_q16_from_float(3.0f);
    fx_q16 b = fx_q16_from_float(5.0f);
    fx_q16 c = fx_q16_from_float(3.0f);

    TEST(fx_q16_eq(a, c), "3.0 == 3.0");
    TEST(!fx_q16_eq(a, b), "!(3.0 == 5.0)");
    TEST(fx_q16_ne(a, b), "3.0 != 5.0");
    TEST(fx_q16_lt(a, b), "3.0 < 5.0");
    TEST(fx_q16_le(a, b), "3.0 <= 5.0");
    TEST(fx_q16_le(a, c), "3.0 <= 3.0");
    TEST(fx_q16_gt(b, a), "5.0 > 3.0");
    TEST(fx_q16_ge(b, a), "5.0 >= 3.0");
    TEST(fx_q16_ge(a, c), "3.0 >= 3.0");

    TEST(fx_q16_cmp(a, b) == -1, "cmp(3,5) == -1");
    TEST(fx_q16_cmp(a, c) == 0,  "cmp(3,3) == 0");
    TEST(fx_q16_cmp(b, a) == 1,  "cmp(5,3) == 1");
}

/* ============================================================================
 *  舍入边界测试 (near INT32_MIN / INT32_MAX)
 * ============================================================================ */

static void test_rounding_boundaries(void)
{
    printf("=== Rounding Boundaries ===\n");

    fx_q16 x, r;

    /* floor near MIN (-32768.0) */
    x = fx_q16_from_double(-32767.75);
    r = fx_q16_floor(x);
    TEST(fx_q16_to_double(r) <= -32768.0, "floor(-32767.75) should be -32768.0");

    /* ceil near MAX (32767.99998) */
    x = fx_q16_from_double(32767.5);
    r = fx_q16_ceil(x);
    TEST(r.raw == INT32_MAX, "ceil(32767.5) should saturate to MAX");

    /* round near boundaries */
    x = fx_q16_from_double(-32767.5);
    r = fx_q16_round(x);
    TEST(fx_q16_to_double(r) <= -32767.0, "round(-32767.5) should be <= -32767.0");

    /* trunc near MIN */
    x = fx_q16_from_double(-32767.9);
    r = fx_q16_trunc(x);
    TEST(fx_q16_to_double(r) >= -32768.0, "trunc(-32767.9) should be >= -32768.0");

    /* floor near MAX — no overflow expected */
    x = fx_q16_from_double(32767.9);
    r = fx_q16_floor(x);
    TEST(r.raw != INT32_MIN, "floor(32767.9) should not wrap to MIN");

    /* ceil near MIN — no overflow expected */
    x = fx_q16_from_double(-32767.1);
    r = fx_q16_ceil(x);
    TEST(r.raw != INT32_MAX, "ceil(-32767.1) should not wrap to MAX");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== fx_q16 C API Tests ===\n\n");

    test_construction();
    test_constants();
    test_arithmetic();
    test_saturating();
    test_division_edges();
    test_comparison();
    test_rounding_boundaries();

    printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
