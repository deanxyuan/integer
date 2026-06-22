/**
 * @file test_formats.c
 * @brief Q1.15 / Q8.24 / Q32.32 C API 验收测试
 *
 * 每种格式测试：构造、算术、比较、除零、饱和。
 * Q32.32 乘除法仅在 FX_HAS_INT128 时测试。
 */

#include "fx/fx.h"
#include "testfx.h"

/* ============================================================================
 *  Q1.15 测试
 * ============================================================================ */

static void test_q1_15_construction(void)
{
    printf("=== Q1.15 Construction & Conversion ===\n");

    fx_q1_15 x = fx_q1_15_from_raw(16384); /* 0.5 */
    TEST_FLOAT_EQ(fx_q1_15_to_float(x), 0.5f, 0.0001f);

    x = fx_q1_15_from_int(0);
    TEST_FLOAT_EQ(fx_q1_15_to_float(x), 0.0f, 0.0001f);

    x = fx_q1_15_from_float(0.75f);
    TEST_FLOAT_EQ(fx_q1_15_to_float(x), 0.75f, 0.0001f);

    x = fx_q1_15_from_double(-0.5);
    TEST_FLOAT_EQ(fx_q1_15_to_double(x), -0.5, 0.0001);

    /* to_int truncation */
    x = fx_q1_15_from_float(0.75f);
    TEST(fx_q1_15_to_int(x) == 0, "to_int(0.75) == 0");

    /* integer_part (floor for negatives) */
    x = fx_q1_15_from_float(-0.25f);
    TEST(fx_q1_15_integer_part(x) == -1, "integer_part(-0.25) == -1");

    /* fractional_part */
    x = fx_q1_15_from_float(0.5f);
    TEST(fx_q1_15_fractional_part(x) == 16384, "fractional_part(0.5) == 16384");
}

static void test_q1_15_constants(void)
{
    printf("=== Q1.15 Constants ===\n");

    TEST_FLOAT_EQ(fx_q1_15_to_float(FX_Q1_15_ZERO), 0.0f, 0.0001f);
    TEST_FLOAT_EQ(fx_q1_15_to_float(FX_Q1_15_HALF), 0.5f, 0.0001f);

    /* MAX ≈ 0.99997 */
    double max_val = fx_q1_15_to_double(FX_Q1_15_MAX);
    TEST(max_val > 0.99 && max_val < 1.0, "Q1.15 MAX in range");

    /* MIN = -1.0 */
    double min_val = fx_q1_15_to_double(FX_Q1_15_MIN);
    TEST_FLOAT_EQ(min_val, -1.0, 0.0001);
}

static void test_q1_15_arithmetic(void)
{
    printf("=== Q1.15 Arithmetic ===\n");

    fx_q1_15 a = fx_q1_15_from_float(0.25f);
    fx_q1_15 b = fx_q1_15_from_float(0.5f);

    fx_q1_15 r = fx_q1_15_add(a, b);
    TEST_FLOAT_EQ(fx_q1_15_to_float(r), 0.75f, 0.0001f);

    r = fx_q1_15_sub(b, a);
    TEST_FLOAT_EQ(fx_q1_15_to_float(r), 0.25f, 0.0001f);

    r = fx_q1_15_mul(b, b);
    TEST_FLOAT_EQ(fx_q1_15_to_float(r), 0.25f, 0.0001f);

    /* Q1.15 range is [-1.0, 0.99997], so use values that stay in range */
    r = fx_q1_15_div(a, b);
    TEST_FLOAT_EQ(fx_q1_15_to_float(r), 0.5f, 0.0001f);

    /* neg */
    r = fx_q1_15_neg(a);
    TEST_FLOAT_EQ(fx_q1_15_to_float(r), -0.25f, 0.0001f);

    /* abs */
    r = fx_q1_15_abs(fx_q1_15_neg(a));
    TEST_FLOAT_EQ(fx_q1_15_to_float(r), 0.25f, 0.0001f);

    /* neg_sat(MIN) saturates to MAX */
    r = fx_q1_15_neg_sat(FX_Q1_15_MIN);
    TEST(r.raw == INT16_MAX, "Q1.15 neg_sat(MIN) saturates to MAX");

    /* abs_sat(MIN) saturates to MAX */
    r = fx_q1_15_abs_sat(FX_Q1_15_MIN);
    TEST(r.raw == INT16_MAX, "Q1.15 abs_sat(MIN) saturates to MAX");

    /* negative * negative */
    a = fx_q1_15_from_float(-0.5f);
    b = fx_q1_15_from_float(-0.25f);
    r = fx_q1_15_mul(a, b);
    TEST_FLOAT_EQ(fx_q1_15_to_float(r), 0.125f, 0.0001f);
}

static void test_q1_15_saturating(void)
{
    printf("=== Q1.15 Saturating ===\n");

    fx_q1_15 a = fx_q1_15_from_raw(INT16_MAX - 100);
    fx_q1_15 b = fx_q1_15_from_raw(200);
    fx_q1_15 r = fx_q1_15_add_sat(a, b);
    TEST(r.raw == INT16_MAX, "Q1.15 add_sat saturates to MAX");

    a = fx_q1_15_from_raw(INT16_MIN + 100);
    b = fx_q1_15_from_raw(200);
    r = fx_q1_15_sub_sat(a, b);
    TEST(r.raw == INT16_MIN, "Q1.15 sub_sat saturates to MIN");

    /* div by zero */
#if !FX_DEBUG
    a = fx_q1_15_from_float(0.5f);
    b = fx_q1_15_from_raw(0);
    r = fx_q1_15_div_sat(a, b);
    TEST(r.raw == INT16_MAX, "Q1.15 div_sat(+0.5, 0) == MAX");

    a = fx_q1_15_from_float(-0.5f);
    r = fx_q1_15_div_sat(a, b);
    TEST(r.raw == INT16_MIN, "Q1.15 div_sat(-0.5, 0) == MIN");

    a = fx_q1_15_from_raw(0);
    r = fx_q1_15_div_sat(a, b);
    TEST(r.raw == 0, "Q1.15 div_sat(0, 0) == 0");
#else
    printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif
}

static void test_q1_15_division_edges(void)
{
    printf("=== Q1.15 Division Edges ===\n");

#if !FX_DEBUG
    fx_q1_15 a = fx_q1_15_from_float(0.5f);
    fx_q1_15 b = fx_q1_15_from_raw(0);
    fx_q1_15 r = fx_q1_15_div(a, b);
    TEST(r.raw == INT16_MAX, "Q1.15 0.5 / 0 == MAX");

    a = fx_q1_15_from_float(-0.5f);
    r = fx_q1_15_div(a, b);
    TEST(r.raw == INT16_MIN, "Q1.15 -0.5 / 0 == MIN");

    a = fx_q1_15_from_raw(0);
    r = fx_q1_15_div(a, b);
    TEST(r.raw == 0, "Q1.15 0 / 0 == 0");
#else
    printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif
}

static void test_q1_15_comparison(void)
{
    printf("=== Q1.15 Comparison ===\n");

    fx_q1_15 a = fx_q1_15_from_float(0.25f);
    fx_q1_15 b = fx_q1_15_from_float(0.5f);
    fx_q1_15 c = fx_q1_15_from_float(0.25f);

    TEST(fx_q1_15_eq(a, c), "0.25 == 0.25");
    TEST(!fx_q1_15_eq(a, b), "!(0.25 == 0.5)");
    TEST(fx_q1_15_ne(a, b), "0.25 != 0.5");
    TEST(fx_q1_15_lt(a, b), "0.25 < 0.5");
    TEST(fx_q1_15_le(a, b), "0.25 <= 0.5");
    TEST(fx_q1_15_le(a, c), "0.25 <= 0.25");
    TEST(fx_q1_15_gt(b, a), "0.5 > 0.25");
    TEST(fx_q1_15_ge(b, a), "0.5 >= 0.25");
    TEST(fx_q1_15_ge(a, c), "0.25 >= 0.25");

    TEST(fx_q1_15_cmp(a, b) == -1, "cmp(0.25, 0.5) == -1");
    TEST(fx_q1_15_cmp(a, c) == 0,  "cmp(0.25, 0.25) == 0");
    TEST(fx_q1_15_cmp(b, a) == 1,  "cmp(0.5, 0.25) == 1");
}

/* ============================================================================
 *  Q8.24 测试
 * ============================================================================ */

static void test_q8_24_construction(void)
{
    printf("=== Q8.24 Construction & Conversion ===\n");

    fx_q8_24 x = fx_q8_24_from_raw(16777216); /* 1.0 */
    TEST_FLOAT_EQ(fx_q8_24_to_float(x), 1.0f, 0.0000001f);

    x = fx_q8_24_from_int(5);
    TEST_FLOAT_EQ(fx_q8_24_to_float(x), 5.0f, 0.0000001f);

    x = fx_q8_24_from_int(-3);
    TEST_FLOAT_EQ(fx_q8_24_to_float(x), -3.0f, 0.0000001f);

    x = fx_q8_24_from_float(3.14f);
    TEST_FLOAT_EQ(fx_q8_24_to_float(x), 3.14f, 0.0000001f);

    x = fx_q8_24_from_double(2.718281828);
    TEST_FLOAT_EQ(fx_q8_24_to_double(x), 2.718281828, 0.0000001);

    /* to_int truncation */
    x = fx_q8_24_from_float(3.75f);
    TEST(fx_q8_24_to_int(x) == 3, "to_int(3.75) == 3");

    x = fx_q8_24_from_float(-3.75f);
    TEST(fx_q8_24_to_int(x) == -3, "to_int(-3.75) == -3");

    /* integer_part (floor for negatives) */
    x = fx_q8_24_from_float(-3.75f);
    TEST(fx_q8_24_integer_part(x) == -4, "integer_part(-3.75) == -4");

    /* fractional_part */
    x = fx_q8_24_from_float(0.5f);
    TEST(fx_q8_24_fractional_part(x) == 8388608, "fractional_part(0.5) == 8388608");
}

static void test_q8_24_constants(void)
{
    printf("=== Q8.24 Constants ===\n");

    TEST_FLOAT_EQ(fx_q8_24_to_float(FX_Q8_24_ZERO), 0.0f, 0.0000001f);
    TEST_FLOAT_EQ(fx_q8_24_to_float(FX_Q8_24_ONE), 1.0f, 0.0000001f);
    TEST_FLOAT_EQ(fx_q8_24_to_float(FX_Q8_24_HALF), 0.5f, 0.0000001f);

    /* MAX ≈ 127.9999999 */
    double max_val = fx_q8_24_to_double(FX_Q8_24_MAX);
    TEST(max_val > 127.0 && max_val < 128.0, "Q8.24 MAX in range");

    /* MIN = -128.0 */
    double min_val = fx_q8_24_to_double(FX_Q8_24_MIN);
    TEST_FLOAT_EQ(min_val, -128.0, 0.0000001);
}

static void test_q8_24_arithmetic(void)
{
    printf("=== Q8.24 Arithmetic ===\n");

    fx_q8_24 a = fx_q8_24_from_float(3.0f);
    fx_q8_24 b = fx_q8_24_from_float(2.0f);

    fx_q8_24 r = fx_q8_24_add(a, b);
    TEST_FLOAT_EQ(fx_q8_24_to_float(r), 5.0f, 0.0000001f);

    r = fx_q8_24_sub(a, b);
    TEST_FLOAT_EQ(fx_q8_24_to_float(r), 1.0f, 0.0000001f);

    r = fx_q8_24_mul(a, b);
    TEST_FLOAT_EQ(fx_q8_24_to_float(r), 6.0f, 0.0000001f);

    r = fx_q8_24_div(a, b);
    TEST_FLOAT_EQ(fx_q8_24_to_float(r), 1.5f, 0.0000001f);

    /* neg */
    r = fx_q8_24_neg(a);
    TEST_FLOAT_EQ(fx_q8_24_to_float(r), -3.0f, 0.0000001f);

    /* abs */
    r = fx_q8_24_abs(fx_q8_24_neg(a));
    TEST_FLOAT_EQ(fx_q8_24_to_float(r), 3.0f, 0.0000001f);

    /* neg_sat(MIN) saturates to MAX */
    r = fx_q8_24_neg_sat(FX_Q8_24_MIN);
    TEST(r.raw == INT32_MAX, "Q8.24 neg_sat(MIN) saturates to MAX");

    /* abs_sat(MIN) saturates to MAX */
    r = fx_q8_24_abs_sat(FX_Q8_24_MIN);
    TEST(r.raw == INT32_MAX, "Q8.24 abs_sat(MIN) saturates to MAX");

    /* negative * negative */
    a = fx_q8_24_from_float(-2.0f);
    b = fx_q8_24_from_float(-3.0f);
    r = fx_q8_24_mul(a, b);
    TEST_FLOAT_EQ(fx_q8_24_to_float(r), 6.0f, 0.0000001f);
}

static void test_q8_24_saturating(void)
{
    printf("=== Q8.24 Saturating ===\n");

    fx_q8_24 a = fx_q8_24_from_raw(INT32_MAX - 100);
    fx_q8_24 b = fx_q8_24_from_raw(200);
    fx_q8_24 r = fx_q8_24_add_sat(a, b);
    TEST(r.raw == INT32_MAX, "Q8.24 add_sat saturates to MAX");

    a = fx_q8_24_from_raw(INT32_MIN + 100);
    b = fx_q8_24_from_raw(200);
    r = fx_q8_24_sub_sat(a, b);
    TEST(r.raw == INT32_MIN, "Q8.24 sub_sat saturates to MIN");

    /* mul_sat: large values */
    a = fx_q8_24_from_raw(INT32_MAX / 2);
    b = fx_q8_24_from_raw(INT32_MAX / 2);
    r = fx_q8_24_mul_sat(a, b);
    TEST(r.raw == INT32_MAX, "Q8.24 mul_sat saturates large values");

    /* div by zero */
#if !FX_DEBUG
    a = fx_q8_24_from_float(1.0f);
    b = fx_q8_24_from_raw(0);
    r = fx_q8_24_div_sat(a, b);
    TEST(r.raw == INT32_MAX, "Q8.24 div_sat(+1, 0) == MAX");

    a = fx_q8_24_from_float(-1.0f);
    r = fx_q8_24_div_sat(a, b);
    TEST(r.raw == INT32_MIN, "Q8.24 div_sat(-1, 0) == MIN");

    a = fx_q8_24_from_raw(0);
    r = fx_q8_24_div_sat(a, b);
    TEST(r.raw == 0, "Q8.24 div_sat(0, 0) == 0");
#else
    printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif
}

static void test_q8_24_division_edges(void)
{
    printf("=== Q8.24 Division Edges ===\n");

#if !FX_DEBUG
    fx_q8_24 a = fx_q8_24_from_float(5.0f);
    fx_q8_24 b = fx_q8_24_from_raw(0);
    fx_q8_24 r = fx_q8_24_div(a, b);
    TEST(r.raw == INT32_MAX, "Q8.24 5.0 / 0 == MAX");

    a = fx_q8_24_from_float(-5.0f);
    r = fx_q8_24_div(a, b);
    TEST(r.raw == INT32_MIN, "Q8.24 -5.0 / 0 == MIN");

    a = fx_q8_24_from_raw(0);
    r = fx_q8_24_div(a, b);
    TEST(r.raw == 0, "Q8.24 0 / 0 == 0");
#else
    printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif
}

static void test_q8_24_comparison(void)
{
    printf("=== Q8.24 Comparison ===\n");

    fx_q8_24 a = fx_q8_24_from_float(3.0f);
    fx_q8_24 b = fx_q8_24_from_float(5.0f);
    fx_q8_24 c = fx_q8_24_from_float(3.0f);

    TEST(fx_q8_24_eq(a, c), "3.0 == 3.0");
    TEST(!fx_q8_24_eq(a, b), "!(3.0 == 5.0)");
    TEST(fx_q8_24_ne(a, b), "3.0 != 5.0");
    TEST(fx_q8_24_lt(a, b), "3.0 < 5.0");
    TEST(fx_q8_24_le(a, b), "3.0 <= 5.0");
    TEST(fx_q8_24_le(a, c), "3.0 <= 3.0");
    TEST(fx_q8_24_gt(b, a), "5.0 > 3.0");
    TEST(fx_q8_24_ge(b, a), "5.0 >= 3.0");
    TEST(fx_q8_24_ge(a, c), "3.0 >= 3.0");

    TEST(fx_q8_24_cmp(a, b) == -1, "cmp(3,5) == -1");
    TEST(fx_q8_24_cmp(a, c) == 0,  "cmp(3,3) == 0");
    TEST(fx_q8_24_cmp(b, a) == 1,  "cmp(5,3) == 1");
}

/* ============================================================================
 *  Q32.32 测试
 * ============================================================================ */

static void test_q32_32_construction(void)
{
    printf("=== Q32.32 Construction & Conversion ===\n");

    fx_q32_32 x = fx_q32_32_from_raw((int64_t)1 << 32); /* 1.0 */
    TEST_FLOAT_EQ(fx_q32_32_to_float(x), 1.0f, 0.0000000005f);

    x = fx_q32_32_from_int(5);
    TEST_FLOAT_EQ(fx_q32_32_to_float(x), 5.0f, 0.0000000005f);

    x = fx_q32_32_from_int(-3);
    TEST_FLOAT_EQ(fx_q32_32_to_float(x), -3.0f, 0.0000000005f);

    x = fx_q32_32_from_double(3.141592653589793);
    TEST_FLOAT_EQ(fx_q32_32_to_double(x), 3.141592653589793, 0.0000000005);

    /* to_int truncation */
    x = fx_q32_32_from_double(3.75);
    TEST(fx_q32_32_to_int(x) == 3, "to_int(3.75) == 3");

    x = fx_q32_32_from_double(-3.75);
    TEST(fx_q32_32_to_int(x) == -3, "to_int(-3.75) == -3");

    /* integer_part (floor for negatives) */
    x = fx_q32_32_from_double(-3.75);
    TEST(fx_q32_32_integer_part(x) == -4, "integer_part(-3.75) == -4");

    /* fractional_part */
    x = fx_q32_32_from_double(0.5);
    TEST(fx_q32_32_fractional_part(x) == ((int64_t)1 << 31), "fractional_part(0.5) == 2^31");
}

static void test_q32_32_constants(void)
{
    printf("=== Q32.32 Constants ===\n");

    TEST_FLOAT_EQ(fx_q32_32_to_double(FX_Q32_32_ZERO), 0.0, 0.0000000005);
    TEST_FLOAT_EQ(fx_q32_32_to_double(FX_Q32_32_ONE), 1.0, 0.0000000005);
    TEST_FLOAT_EQ(fx_q32_32_to_double(FX_Q32_32_HALF), 0.5, 0.0000000005);

    /* MAX raw == INT64_MAX; verify the raw value is correct */
    TEST(FX_Q32_32_MAX.raw == INT64_MAX, "Q32.32 MAX raw == INT64_MAX");

    /* MIN raw == INT64_MIN */
    TEST(FX_Q32_32_MIN.raw == INT64_MIN, "Q32.32 MIN raw == INT64_MIN");

    /* MIN = -2147483648.0 exactly (low 32 bits all zero) */
    double min_val = fx_q32_32_to_double(FX_Q32_32_MIN);
    TEST_FLOAT_EQ(min_val, -2147483648.0, 0.0000000005);
}

static void test_q32_32_arithmetic(void)
{
    printf("=== Q32.32 Arithmetic ===\n");

    fx_q32_32 a = fx_q32_32_from_double(3.0);
    fx_q32_32 b = fx_q32_32_from_double(2.0);

    /* add */
    fx_q32_32 r = fx_q32_32_add(a, b);
    TEST_FLOAT_EQ(fx_q32_32_to_double(r), 5.0, 0.0000000005);

    /* sub */
    r = fx_q32_32_sub(a, b);
    TEST_FLOAT_EQ(fx_q32_32_to_double(r), 1.0, 0.0000000005);

    /* neg */
    r = fx_q32_32_neg(a);
    TEST_FLOAT_EQ(fx_q32_32_to_double(r), -3.0, 0.0000000005);

    /* abs */
    r = fx_q32_32_abs(fx_q32_32_neg(a));
    TEST_FLOAT_EQ(fx_q32_32_to_double(r), 3.0, 0.0000000005);

    /* neg_sat(MIN) saturates to MAX */
    r = fx_q32_32_neg_sat(FX_Q32_32_MIN);
    TEST(r.raw == INT64_MAX, "Q32.32 neg_sat(MIN) saturates to MAX");

    /* abs_sat(MIN) saturates to MAX */
    r = fx_q32_32_abs_sat(FX_Q32_32_MIN);
    TEST(r.raw == INT64_MAX, "Q32.32 abs_sat(MIN) saturates to MAX");

#if defined(FX_HAS_INT128)
    /* mul */
    r = fx_q32_32_mul(a, b);
    TEST_FLOAT_EQ(fx_q32_32_to_double(r), 6.0, 0.0000000005);

    /* div */
    r = fx_q32_32_div(a, b);
    TEST_FLOAT_EQ(fx_q32_32_to_double(r), 1.5, 0.0000000005);

    /* negative * negative */
    a = fx_q32_32_from_double(-2.0);
    b = fx_q32_32_from_double(-3.0);
    r = fx_q32_32_mul(a, b);
    TEST_FLOAT_EQ(fx_q32_32_to_double(r), 6.0, 0.0000000005);
#else
    printf("  (skipping mul/div: no 128-bit support)\n");
#endif
}

static void test_q32_32_saturating(void)
{
    printf("=== Q32.32 Saturating ===\n");

    /* add_sat: same-sign overflow detection */
    fx_q32_32 a = fx_q32_32_from_raw(INT64_MAX - 100);
    fx_q32_32 b = fx_q32_32_from_raw(200);
    fx_q32_32 r = fx_q32_32_add_sat(a, b);
    TEST(r.raw == INT64_MAX, "Q32.32 add_sat saturates to MAX");

    a = fx_q32_32_from_raw(INT64_MIN + 100);
    b = fx_q32_32_from_raw(-200);
    r = fx_q32_32_add_sat(a, b);
    TEST(r.raw == INT64_MIN, "Q32.32 add_sat saturates to MIN");

    /* sub_sat */
    a = fx_q32_32_from_raw(INT64_MAX - 100);
    b = fx_q32_32_from_raw(-200);
    r = fx_q32_32_sub_sat(a, b);
    TEST(r.raw == INT64_MAX, "Q32.32 sub_sat saturates to MAX");

    a = fx_q32_32_from_raw(INT64_MIN + 100);
    b = fx_q32_32_from_raw(200);
    r = fx_q32_32_sub_sat(a, b);
    TEST(r.raw == INT64_MIN, "Q32.32 sub_sat saturates to MIN");

#if defined(FX_HAS_INT128)
    /* mul_sat: large values */
    a = fx_q32_32_from_raw(INT64_MAX / 2);
    b = fx_q32_32_from_raw(INT64_MAX / 2);
    r = fx_q32_32_mul_sat(a, b);
    TEST(r.raw == INT64_MAX, "Q32.32 mul_sat saturates large values");

    /* div by zero */
#if !FX_DEBUG
    a = fx_q32_32_from_double(1.0);
    b = fx_q32_32_from_raw(0);
    r = fx_q32_32_div_sat(a, b);
    TEST(r.raw == INT64_MAX, "Q32.32 div_sat(+1, 0) == MAX");

    a = fx_q32_32_from_double(-1.0);
    r = fx_q32_32_div_sat(a, b);
    TEST(r.raw == INT64_MIN, "Q32.32 div_sat(-1, 0) == MIN");

    a = fx_q32_32_from_raw(0);
    r = fx_q32_32_div_sat(a, b);
    TEST(r.raw == 0, "Q32.32 div_sat(0, 0) == 0");
#else
    printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif
#else
    printf("  (skipping mul_sat/div_sat: no 128-bit support)\n");
#endif
}

static void test_q32_32_division_edges(void)
{
    printf("=== Q32.32 Division Edges ===\n");

#if defined(FX_HAS_INT128)
#if !FX_DEBUG
    fx_q32_32 a = fx_q32_32_from_double(5.0);
    fx_q32_32 b = fx_q32_32_from_raw(0);
    fx_q32_32 r = fx_q32_32_div(a, b);
    TEST(r.raw == INT64_MAX, "Q32.32 5.0 / 0 == MAX");

    a = fx_q32_32_from_double(-5.0);
    r = fx_q32_32_div(a, b);
    TEST(r.raw == INT64_MIN, "Q32.32 -5.0 / 0 == MIN");

    a = fx_q32_32_from_raw(0);
    r = fx_q32_32_div(a, b);
    TEST(r.raw == 0, "Q32.32 0 / 0 == 0");
#else
    printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif
#else
    printf("  (skipping: no 128-bit support)\n");
#endif
}

static void test_q32_32_comparison(void)
{
    printf("=== Q32.32 Comparison ===\n");

    fx_q32_32 a = fx_q32_32_from_double(3.0);
    fx_q32_32 b = fx_q32_32_from_double(5.0);
    fx_q32_32 c = fx_q32_32_from_double(3.0);

    TEST(fx_q32_32_eq(a, c), "3.0 == 3.0");
    TEST(!fx_q32_32_eq(a, b), "!(3.0 == 5.0)");
    TEST(fx_q32_32_ne(a, b), "3.0 != 5.0");
    TEST(fx_q32_32_lt(a, b), "3.0 < 5.0");
    TEST(fx_q32_32_le(a, b), "3.0 <= 5.0");
    TEST(fx_q32_32_le(a, c), "3.0 <= 3.0");
    TEST(fx_q32_32_gt(b, a), "5.0 > 3.0");
    TEST(fx_q32_32_ge(b, a), "5.0 >= 3.0");
    TEST(fx_q32_32_ge(a, c), "3.0 >= 3.0");

    TEST(fx_q32_32_cmp(a, b) == -1, "cmp(3,5) == -1");
    TEST(fx_q32_32_cmp(a, c) == 0,  "cmp(3,3) == 0");
    TEST(fx_q32_32_cmp(b, a) == 1,  "cmp(5,3) == 1");
}

/* ============================================================================
 *  补充关键测试（来自 review 文档）
 * ============================================================================ */

static void test_q1_15_to_int_edge_cases(void)
{
    printf("=== Q1.15 to_int Edge Cases ===\n");

    /* to_int(-1.0) should return -1 (was a bug) */
    fx_q1_15 x = fx_q1_15_from_float(-1.0f);
    TEST(fx_q1_15_to_int(x) == -1, "to_int(-1.0) == -1");

    /* to_int(0.0) should return 0 */
    x = fx_q1_15_from_float(0.0f);
    TEST(fx_q1_15_to_int(x) == 0, "to_int(0.0) == 0");

    /* to_int(0.75) should return 0 (truncation toward zero) */
    x = fx_q1_15_from_float(0.75f);
    TEST(fx_q1_15_to_int(x) == 0, "to_int(0.75) == 0");

    /* to_int(-0.75) should return 0 (truncation toward zero) */
    x = fx_q1_15_from_float(-0.75f);
    TEST(fx_q1_15_to_int(x) == 0, "to_int(-0.75) == 0");
}

static void test_q1_15_mul_sat_boundary(void)
{
    printf("=== Q1.15 mul_sat Boundary ===\n");

    /* mul_sat(MAX, MAX) — HALF_UP rounds to 32766, no saturation needed */
    fx_q1_15 r = fx_q1_15_mul_sat(FX_Q1_15_MAX, FX_Q1_15_MAX);
    TEST(r.raw == 32766, "mul_sat(MAX, MAX) == 32766");

    /* mul_sat(MIN, MIN) — product overflows, saturates to MAX */
    r = fx_q1_15_mul_sat(FX_Q1_15_MIN, FX_Q1_15_MIN);
    TEST(r.raw == INT16_MAX, "mul_sat(MIN, MIN) == MAX");

    /* mul_sat(MAX, MIN) — HALF_UP rounds to -32767, no saturation needed */
    r = fx_q1_15_mul_sat(FX_Q1_15_MAX, FX_Q1_15_MIN);
    TEST(r.raw == -32767, "mul_sat(MAX, MIN) == -32767");
}

static void test_q1_15_from_float_nan(void)
{
    printf("=== Q1.15 NaN/Inf Handling ===\n");

    /* from_float(NaN) should return zero */
    fx_q1_15 x = fx_q1_15_from_float(NAN);
    TEST(x.raw == 0, "from_float(NaN) == 0");

    /* from_float(INFINITY) should return MAX */
    x = fx_q1_15_from_float(INFINITY);
    TEST(x.raw == INT16_MAX, "from_float(INFINITY) == MAX");

    /* from_float(-INFINITY) should return MIN */
    x = fx_q1_15_from_float(-INFINITY);
    TEST(x.raw == INT16_MIN, "from_float(-INFINITY) == MIN");

    /* from_double(NaN) should return zero */
    x = fx_q1_15_from_double(NAN);
    TEST(x.raw == 0, "from_double(NaN) == 0");
}

static void test_q16_round_overflow(void)
{
    printf("=== Q16 Round Overflow ===\n");

    /* round(MAX - 0.4) — close to MAX, rounds to nearest integer */
    fx_q16 a = fx_q16_from_float(32767.4f);
    fx_q16 r = fx_q16_round(a);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 32767.0f, 0.00002f);

    /* round(32767.6) — adding 0.5 bias overflows int32, should saturate */
    a = fx_q16_from_float(32767.6f);
    r = fx_q16_round(a);
    TEST(r.raw == (INT32_MAX & (int32_t)~0xFFFF), "round(32767.6) saturates");

    /* round(-100.7) — should round to -101 */
    a = fx_q16_from_double(-100.7);
    r = fx_q16_round(a);
    TEST_FLOAT_EQ(fx_q16_to_float(r), -101.0f, 0.00002f);
}

static void test_q1_15_rounding_consistency(void)
{
    printf("=== Q1.15 Rounding Consistency ===\n");

    /* Verify mul and div give consistent results:
     * div(a, b) * b should approximately equal a.
     * Only use pairs where |a| < |b| so the quotient stays in Q1.15 range [-1, 0.99997]. */
    struct { float a; float b; } pairs[] = {
        {  0.25f,  0.5f },
        { -0.25f,  0.5f },
        {  0.125f, 0.25f },
        { -0.125f, 0.5f },
        {  0.375f, 0.75f },
    };

    int n = (int)(sizeof(pairs) / sizeof(pairs[0]));
    for (int i = 0; i < n; i++) {
        fx_q1_15 a = fx_q1_15_from_float(pairs[i].a);
        fx_q1_15 b = fx_q1_15_from_float(pairs[i].b);
        fx_q1_15 quot = fx_q1_15_div(a, b);
        fx_q1_15 back = fx_q1_15_mul(quot, b);
        double diff = fabs(fx_q1_15_to_double(a) - fx_q1_15_to_double(back));
        TEST(diff < 0.04, "div(a,b)*b ~ a");
    }
}

static void test_q16_floor_ceil_round_trunc(void)
{
    printf("=== Q16 floor/ceil/round/trunc ===\n");

    fx_q16 x;

    /* floor(3.75) == 3.0 */
    x = fx_q16_floor(fx_q16_from_float(3.75f));
    TEST_FLOAT_EQ(fx_q16_to_float(x), 3.0f, 0.00002f);

    /* floor(-3.75) == -4.0 */
    x = fx_q16_floor(fx_q16_from_float(-3.75f));
    TEST_FLOAT_EQ(fx_q16_to_float(x), -4.0f, 0.00002f);

    /* ceil(3.25) == 4.0 */
    x = fx_q16_ceil(fx_q16_from_float(3.25f));
    TEST_FLOAT_EQ(fx_q16_to_float(x), 4.0f, 0.00002f);

    /* ceil(-3.25) == -3.0 */
    x = fx_q16_ceil(fx_q16_from_float(-3.25f));
    TEST_FLOAT_EQ(fx_q16_to_float(x), -3.0f, 0.00002f);

    /* round(3.5) == 4.0 */
    x = fx_q16_round(fx_q16_from_float(3.5f));
    TEST_FLOAT_EQ(fx_q16_to_float(x), 4.0f, 0.00002f);

    /* round(-3.5) == -4.0 */
    x = fx_q16_round(fx_q16_from_float(-3.5f));
    TEST_FLOAT_EQ(fx_q16_to_float(x), -4.0f, 0.00002f);

    /* trunc(3.75) == 3.0 */
    x = fx_q16_trunc(fx_q16_from_float(3.75f));
    TEST_FLOAT_EQ(fx_q16_to_float(x), 3.0f, 0.00002f);

    /* trunc(-3.75) == -3.0 */
    x = fx_q16_trunc(fx_q16_from_float(-3.75f));
    TEST_FLOAT_EQ(fx_q16_to_float(x), -3.0f, 0.00002f);
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== Multi-Format C API Tests ===\n\n");

    /* Q1.15 */
    test_q1_15_construction();
    test_q1_15_constants();
    test_q1_15_arithmetic();
    test_q1_15_saturating();
    test_q1_15_division_edges();
    test_q1_15_comparison();
    test_q1_15_to_int_edge_cases();
    test_q1_15_mul_sat_boundary();
    test_q1_15_from_float_nan();
    test_q1_15_rounding_consistency();

    printf("\n");

    /* Q8.24 */
    test_q8_24_construction();
    test_q8_24_constants();
    test_q8_24_arithmetic();
    test_q8_24_saturating();
    test_q8_24_division_edges();
    test_q8_24_comparison();

    printf("\n");

    /* Q16 */
    test_q16_round_overflow();
    test_q16_floor_ceil_round_trunc();

    printf("\n");

    /* Q32.32 */
    test_q32_32_construction();
    test_q32_32_constants();
    test_q32_32_arithmetic();
    test_q32_32_saturating();
    test_q32_32_division_edges();
    test_q32_32_comparison();

    printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
