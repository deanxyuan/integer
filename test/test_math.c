/**
 * @file test_math.c
 * @brief Q16.16 超越函数测试
 *
 * 测试用例：
 *   1. sqrt：[0, 10000] 范围内 20 个值，与 sqrtf 误差 <= 0.01
 *   2. sin：[0, 2π] 均匀采样 20 点，与 sinf 误差 < 0.01
 *   3. cos：同上
 *   4. atan2：10 个测试点，与 atan2f 误差 < 0.01
 *   5. exp：[-5, 5] 范围 20 点，与 expf 相对误差 < 1%
 *   6. log：[0.01, 100] 范围 20 点，与 logf 误差 < 0.02
 *   7. pow：10 个测试点（2^3, 2^0.5, 3^2, 0^5, 5^0 等）
 *   8. lerp：6 个测试点（t=0, t=1, t=0.5, t=0.25, t=0.75, 负值）
 *   9. clamp/min/max：各 5 个测试点
 *  10. 边界：sqrt(负数)、sqrt(0)、sin(0)、sin(π)、cos(0)
 */

#include "fx/fx.h"
#include "fx/math/math.h"
#include "testfx.h"

/* ============================================================================
 *  sqrt 测试
 * ============================================================================ */

static void test_sqrt(void)
{
    printf("=== sqrt ===\n");

    /* 对 [0, 10000] 范围内 20 个值测试 */
    int i;
    for (i = 0; i < 20; i++) {
        float val = (float)i * (10000.0f / 19.0f);
        fx_q16 x = fx_q16_from_float(val);
        fx_q16 r = fx_q16_sqrt(x);
        float result = fx_q16_to_float(r);
        float expected = sqrtf(val);
        TEST_FLOAT_EQ(result, expected, 0.01f);
    }

    /* sqrt(0) == 0 */
    fx_q16 r = fx_q16_sqrt(FX_Q16_ZERO);
    TEST(r.raw == 0, "sqrt(0) == 0");

    /* sqrt(负数) == 0 */
    fx_q16 neg = fx_q16_from_float(-1.0f);
    r = fx_q16_sqrt(neg);
    TEST(r.raw == 0, "sqrt(-1) == 0");

    /* sqrt(1) ≈ 1 */
    fx_q16 one = fx_q16_from_float(1.0f);
    r = fx_q16_sqrt(one);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.0f, 0.001f);

    /* sqrt(4) ≈ 2 */
    fx_q16 four = fx_q16_from_float(4.0f);
    r = fx_q16_sqrt(four);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 2.0f, 0.001f);

    /* sqrt(2) ≈ 1.4142 */
    fx_q16 two = fx_q16_from_float(2.0f);
    r = fx_q16_sqrt(two);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.4142f, 0.001f);
}

/* ============================================================================
 *  sin 测试
 * ============================================================================ */

static void test_sin(void)
{
    printf("=== sin ===\n");

    int i;
    for (i = 0; i < 20; i++) {
        float angle = (float)i * (2.0f * 3.14159265f / 19.0f);
        fx_q16 x = fx_q16_from_float(angle);
        fx_q16 r = fx_q16_sin(x);
        float result = fx_q16_to_float(r);
        float expected = sinf(angle);
        TEST_FLOAT_EQ(result, expected, 0.01f);
    }

    /* sin(0) == 0 */
    fx_q16 r = fx_q16_sin(FX_Q16_ZERO);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 0.0f, 0.001f);

    /* sin(π) ≈ 0 */
    fx_q16 pi = fx_q16_from_float(3.14159265f);
    r = fx_q16_sin(pi);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 0.0f, 0.01f);

    /* sin(π/2) ≈ 1 */
    fx_q16 half_pi = fx_q16_from_float(1.57079632f);
    r = fx_q16_sin(half_pi);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.0f, 0.01f);

    /* sin(-π/2) ≈ -1 */
    fx_q16 neg_half_pi = fx_q16_from_float(-1.57079632f);
    r = fx_q16_sin(neg_half_pi);
    TEST_FLOAT_EQ(fx_q16_to_float(r), -1.0f, 0.01f);
}

/* ============================================================================
 *  cos 测试
 * ============================================================================ */

static void test_cos(void)
{
    printf("=== cos ===\n");

    int i;
    for (i = 0; i < 20; i++) {
        float angle = (float)i * (2.0f * 3.14159265f / 19.0f);
        fx_q16 x = fx_q16_from_float(angle);
        fx_q16 r = fx_q16_cos(x);
        float result = fx_q16_to_float(r);
        float expected = cosf(angle);
        TEST_FLOAT_EQ(result, expected, 0.01f);
    }

    /* cos(0) ≈ 1 */
    fx_q16 r = fx_q16_cos(FX_Q16_ZERO);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.0f, 0.01f);

    /* cos(π) ≈ -1 */
    fx_q16 pi = fx_q16_from_float(3.14159265f);
    r = fx_q16_cos(pi);
    TEST_FLOAT_EQ(fx_q16_to_float(r), -1.0f, 0.01f);

    /* cos(π/2) ≈ 0 */
    fx_q16 half_pi = fx_q16_from_float(1.57079632f);
    r = fx_q16_cos(half_pi);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 0.0f, 0.01f);
}

/* ============================================================================
 *  atan2 测试
 * ============================================================================ */

static void test_atan2(void)
{
    printf("=== atan2 ===\n");

    /* 10 个测试点 */
    struct { float y; float x; } points[] = {
        {  0.0f,  1.0f },  /*   0     */
        {  1.0f,  1.0f },  /*  π/4   */
        {  1.0f,  0.0f },  /*  π/2   */
        {  1.0f, -1.0f },  /*  3π/4  */
        {  0.0f, -1.0f },  /*  π     */
        { -1.0f, -1.0f },  /* -3π/4  */
        { -1.0f,  0.0f },  /* -π/2   */
        { -1.0f,  1.0f },  /* -π/4   */
        {  0.5f,  0.866f },/*  π/6   */
        {  3.0f,  4.0f },  /* ~0.6435 */
    };
    int n = (int)(sizeof(points) / sizeof(points[0]));

    int i;
    for (i = 0; i < n; i++) {
        fx_q16 fy = fx_q16_from_float(points[i].y);
        fx_q16 fx = fx_q16_from_float(points[i].x);
        fx_q16 r = fx_q16_atan2(fy, fx);
        float result = fx_q16_to_float(r);
        float expected = atan2f(points[i].y, points[i].x);
        TEST_FLOAT_EQ(result, expected, 0.01f);
    }

    /* atan2(0, 0) == 0 */
    fx_q16 r = fx_q16_atan2(FX_Q16_ZERO, FX_Q16_ZERO);
    TEST(r.raw == 0, "atan2(0,0) == 0");
}

/* ============================================================================
 *  exp 测试
 * ============================================================================ */

static void test_exp(void)
{
    printf("=== exp ===\n");

    /* 对 [-5, 5] 范围 20 个点测试 */
    int i;
    for (i = 0; i < 20; i++) {
        float val = -5.0f + (float)i * (10.0f / 19.0f);
        fx_q16 x = fx_q16_from_float(val);
        fx_q16 r = fx_q16_exp(x);
        float result = fx_q16_to_float(r);
        float expected = expf(val);
        /* 使用相对误差，但对接近 0 的值用绝对误差 */
        if (expected > 0.01f) {
            float rel_err = (result - expected) / expected;
            if (rel_err < 0) rel_err = -rel_err;
            TEST(rel_err < 0.01f, "exp relative error < 1%");
        } else {
            TEST_FLOAT_EQ(result, expected, 0.01f);
        }
    }

    /* exp(0) == 1.0 精确 */
    fx_q16 r = fx_q16_exp(FX_Q16_ZERO);
    TEST(r.raw == 65536, "exp(0) == 1.0 exact");

    /* exp(1) ≈ e ≈ 2.71828 */
    fx_q16 one = fx_q16_from_float(1.0f);
    r = fx_q16_exp(one);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 2.71828f, 0.01f);

    /* exp(12) 不溢出，接近 e^12 */
    fx_q16 twelve = fx_q16_from_float(12.0f);
    r = fx_q16_exp(twelve);
    TEST(r.raw > 0, "exp(12) > 0 (no overflow)");
    /* e^12 ≈ 162754.79，但 Q16.16 最大约 32768，所以会饱和 */
    TEST_FLOAT_EQ(fx_q16_to_float(r), 32767.99f, 1.0f);

    /* exp(-12) 接近 0 */
    fx_q16 neg_twelve = fx_q16_from_float(-12.0f);
    r = fx_q16_exp(neg_twelve);
    TEST(fx_q16_to_float(r) < 0.01f, "exp(-12) < 0.01");

    /* exp(13) → 饱和 */
    fx_q16 thirteen = fx_q16_from_float(13.0f);
    r = fx_q16_exp(thirteen);
    TEST(r.raw == INT32_MAX, "exp(13) saturates to MAX");

    /* exp(-13) → 0 */
    fx_q16 neg_thirteen = fx_q16_from_float(-13.0f);
    r = fx_q16_exp(neg_thirteen);
    TEST(r.raw == 0, "exp(-13) returns 0");
}

/* ============================================================================
 *  log 测试
 * ============================================================================ */

static void test_log(void)
{
    printf("=== log ===\n");

    /* 对 [0.01, 100] 范围 20 个点测试 */
    int i;
    for (i = 0; i < 20; i++) {
        /* 几何分布：log-spaced from 0.01 to 100 */
        float t = (float)i / 19.0f;
        float val = 0.01f * powf(100.0f / 0.01f, t);  /* 0.01 to 100 */
        fx_q16 x = fx_q16_from_float(val);
        fx_q16 r = fx_q16_log(x);
        float result = fx_q16_to_float(r);
        float expected = logf(val);
        TEST_FLOAT_EQ(result, expected, 0.02f);
    }

    /* log(1) == 0 精确 */
    fx_q16 r = fx_q16_log(FX_Q16_ONE);
    TEST(r.raw == 0, "log(1) == 0 exact");

    /* log(e) ≈ 1.0 */
    fx_q16 e_val = fx_q16_from_float(2.71828f);
    r = fx_q16_log(e_val);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.0f, 0.01f);

    /* log(0) → FX_Q16_MIN */
    r = fx_q16_log(FX_Q16_ZERO);
    TEST(r.raw == INT32_MIN, "log(0) returns MIN");

    /* log(负数) → FX_Q16_MIN */
    fx_q16 neg = fx_q16_from_float(-1.0f);
    r = fx_q16_log(neg);
    TEST(r.raw == INT32_MIN, "log(-1) returns MIN");

    /* log(2) ≈ 0.6931 */
    fx_q16 two = fx_q16_from_float(2.0f);
    r = fx_q16_log(two);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 0.6931f, 0.001f);

    /* log(0.5) ≈ -0.6931 */
    fx_q16 half = fx_q16_from_float(0.5f);
    r = fx_q16_log(half);
    TEST_FLOAT_EQ(fx_q16_to_float(r), -0.6931f, 0.001f);
}

/* ============================================================================
 *  pow 测试
 * ============================================================================ */

static void test_pow(void)
{
    printf("=== pow ===\n");

    /* 2^3 = 8 */
    fx_q16 base2 = fx_q16_from_float(2.0f);
    fx_q16 exp3  = fx_q16_from_float(3.0f);
    fx_q16 r = fx_q16_pow(base2, exp3);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 8.0f, 0.01f);

    /* 3^2 = 9 */
    fx_q16 base3 = fx_q16_from_float(3.0f);
    fx_q16 exp2  = fx_q16_from_float(2.0f);
    r = fx_q16_pow(base3, exp2);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 9.0f, 0.01f);

    /* 2^0.5 ≈ 1.4142 */
    fx_q16 exp05 = fx_q16_from_float(0.5f);
    r = fx_q16_pow(base2, exp05);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.4142f, 0.01f);

    /* 5^0 = 1 */
    fx_q16 base5 = fx_q16_from_float(5.0f);
    fx_q16 exp0  = FX_Q16_ZERO;
    r = fx_q16_pow(base5, exp0);
    TEST(r.raw == 65536, "5^0 == 1");

    /* 0^5 = 0 */
    fx_q16 base0 = FX_Q16_ZERO;
    r = fx_q16_pow(base0, exp3);
    TEST(r.raw == 0, "0^3 == 0");

    /* 1^100 = 1 */
    fx_q16 base1 = FX_Q16_ONE;
    fx_q16 exp100 = fx_q16_from_float(100.0f);
    r = fx_q16_pow(base1, exp100);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.0f, 0.001f);

    /* 0.5^2 = 0.25 */
    r = fx_q16_pow(fx_q16_from_float(0.5f), exp2);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 0.25f, 0.001f);

    /* 10^2 = 100 */
    fx_q16 base10 = fx_q16_from_float(10.0f);
    r = fx_q16_pow(base10, exp2);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 100.0f, 0.1f);

    /* 2^10 = 1024 */
    fx_q16 exp10 = fx_q16_from_float(10.0f);
    r = fx_q16_pow(base2, exp10);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1024.0f, 1.0f);

    /* 0^0 = 1 (by convention) */
    r = fx_q16_pow(FX_Q16_ZERO, FX_Q16_ZERO);
    TEST(r.raw == 65536, "0^0 == 1 by convention");
}

/* ============================================================================
 *  lerp 测试
 * ============================================================================ */

static void test_lerp(void)
{
    printf("=== lerp ===\n");

    fx_q16 a = fx_q16_from_float(0.0f);
    fx_q16 b = fx_q16_from_float(10.0f);

    /* t=0 → a */
    fx_q16 t0 = FX_Q16_ZERO;
    fx_q16 r = fx_q16_lerp(a, b, t0);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 0.0f, 0.001f);

    /* t=1 → b */
    fx_q16 t1 = FX_Q16_ONE;
    r = fx_q16_lerp(a, b, t1);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 10.0f, 0.001f);

    /* t=0.5 → 5.0 */
    fx_q16 t05 = FX_Q16_HALF;
    r = fx_q16_lerp(a, b, t05);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 5.0f, 0.001f);

    /* t=0.25 → 2.5 */
    fx_q16 t025 = fx_q16_from_float(0.25f);
    r = fx_q16_lerp(a, b, t025);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 2.5f, 0.001f);

    /* t=0.75 → 7.5 */
    fx_q16 t075 = fx_q16_from_float(0.75f);
    r = fx_q16_lerp(a, b, t075);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 7.5f, 0.001f);

    /* lerp with negative values: lerp(-5, 5, 0.5) = 0 */
    fx_q16 neg5 = fx_q16_from_float(-5.0f);
    fx_q16 pos5 = fx_q16_from_float(5.0f);
    r = fx_q16_lerp(neg5, pos5, t05);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 0.0f, 0.001f);
}

/* ============================================================================
 *  clamp / min / max 测试
 * ============================================================================ */

static void test_clamp_min_max(void)
{
    printf("=== min / max / clamp ===\n");

    fx_q16 a, b, r;
    fx_q16 x, lo, hi;

    /* --- min --- */
    a = fx_q16_from_float(3.0f); b = fx_q16_from_float(7.0f);
    r = fx_q16_min(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 3.0f, 0.001f);

    a = fx_q16_from_float(-2.0f); b = fx_q16_from_float(5.0f);
    r = fx_q16_min(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), -2.0f, 0.001f);

    a = fx_q16_from_float(1.0f); b = fx_q16_from_float(1.0f);
    r = fx_q16_min(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.0f, 0.001f);

    a = fx_q16_from_float(-10.0f); b = fx_q16_from_float(-20.0f);
    r = fx_q16_min(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), -20.0f, 0.001f);

    a = fx_q16_from_float(0.0f); b = fx_q16_from_float(100.0f);
    r = fx_q16_min(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 0.0f, 0.001f);

    /* --- max --- */
    a = fx_q16_from_float(3.0f); b = fx_q16_from_float(7.0f);
    r = fx_q16_max(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 7.0f, 0.001f);

    a = fx_q16_from_float(-2.0f); b = fx_q16_from_float(5.0f);
    r = fx_q16_max(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 5.0f, 0.001f);

    a = fx_q16_from_float(1.0f); b = fx_q16_from_float(1.0f);
    r = fx_q16_max(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 1.0f, 0.001f);

    a = fx_q16_from_float(-10.0f); b = fx_q16_from_float(-20.0f);
    r = fx_q16_max(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), -10.0f, 0.001f);

    a = fx_q16_from_float(0.0f); b = fx_q16_from_float(100.0f);
    r = fx_q16_max(a, b);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 100.0f, 0.001f);

    /* --- clamp --- */
    lo = fx_q16_from_float(0.0f); hi = fx_q16_from_float(10.0f);

    x = fx_q16_from_float(5.0f);
    r = fx_q16_clamp(x, lo, hi);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 5.0f, 0.001f);

    x = fx_q16_from_float(-1.0f);
    r = fx_q16_clamp(x, lo, hi);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 0.0f, 0.001f);

    x = fx_q16_from_float(15.0f);
    r = fx_q16_clamp(x, lo, hi);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 10.0f, 0.001f);

    x = fx_q16_from_float(0.0f);
    r = fx_q16_clamp(x, lo, hi);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 0.0f, 0.001f);

    x = fx_q16_from_float(10.0f);
    r = fx_q16_clamp(x, lo, hi);
    TEST_FLOAT_EQ(fx_q16_to_float(r), 10.0f, 0.001f);
}

/* ============================================================================
 *  快速近似测试
 * ============================================================================ */

static void test_sin_fast(void)
{
    printf("=== sin_fast ===\n");

    int i;
    for (i = 0; i < 20; i++) {
        float angle = (float)i * (2.0f * 3.14159265f / 19.0f);
        fx_q16 x = fx_q16_from_float(angle);
        fx_q16 r = fx_q16_sin_fast(x);
        float result = fx_q16_to_float(r);
        float expected = sinf(angle);
        TEST_FLOAT_EQ(result, expected, 0.02f);
    }
}

static void test_cos_fast(void)
{
    printf("=== cos_fast ===\n");

    int i;
    for (i = 0; i < 20; i++) {
        float angle = (float)i * (2.0f * 3.14159265f / 19.0f);
        fx_q16 x = fx_q16_from_float(angle);
        fx_q16 r = fx_q16_cos_fast(x);
        float result = fx_q16_to_float(r);
        float expected = cosf(angle);
        TEST_FLOAT_EQ(result, expected, 0.02f);
    }
}

/* ============================================================================
 *  pow 负底数测试
 * ============================================================================ */

static void test_pow_negative_base(void)
{
    printf("=== pow negative base ===\n");

    /* pow(-2, 3) should be approximately -8 */
    fx_q16 base = fx_q16_from_double(-2.0);
    fx_q16 exp = fx_q16_from_double(3.0);
    fx_q16 r = fx_q16_pow(base, exp);
    double expected = -8.0;
    double actual = fx_q16_to_double(r);
    TEST(actual > expected - 0.1 && actual < expected + 0.1,
         "pow(-2, 3) should be approximately -8");

    /* pow(-3, 2) should be approximately 9 */
    base = fx_q16_from_double(-3.0);
    exp = fx_q16_from_double(2.0);
    r = fx_q16_pow(base, exp);
    TEST_FLOAT_EQ(fx_q16_to_double(r), 9.0, 0.1);

    /* pow(-2, -1) should be approximately -0.5 */
    base = fx_q16_from_double(-2.0);
    exp = fx_q16_from_double(-1.0);
    r = fx_q16_pow(base, exp);
    TEST_FLOAT_EQ(fx_q16_to_double(r), -0.5, 0.01);
}

/* ============================================================================
 *  sqrt(MAX) 测试
 * ============================================================================ */

static void test_sqrt_max(void)
{
    printf("=== sqrt(MAX) ===\n");

    /* sqrt(MAX) should not overflow or return garbage */
    fx_q16 max_val = FX_Q16_MAX;
    fx_q16 sr = fx_q16_sqrt(max_val);
    TEST(fx_q16_to_double(sr) > 0.0, "sqrt(MAX) should be positive");
    TEST(fx_q16_to_double(sr) < fx_q16_to_double(max_val),
         "sqrt(MAX) should be less than MAX");

    /* sqrt(MAX) ≈ 181.019 (sqrt(32767.99998)) */
    TEST_FLOAT_EQ(fx_q16_to_double(sr), 181.019, 0.1);
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== fx_q16 Transcendental Function Tests ===\n\n");

    test_sqrt();
    test_sin();
    test_cos();
    test_atan2();
    test_exp();
    test_log();
    test_pow();
    test_lerp();
    test_clamp_min_max();
    test_sin_fast();
    test_cos_fast();
    test_pow_negative_base();
    test_sqrt_max();

    printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
