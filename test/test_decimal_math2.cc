/**
 * @file test_decimal_math2.cc
 * @brief decimal sqrt 和 lerp 函数测试
 */

#include <cmath>

#include "fx/decimal/decimal.hpp"
#include "fx/decimal/decimal_math.hpp"
#include "fx/decimal/n9_2.h"
#include "fx/decimal/n18_4.h"
#include "testfx.h"

using namespace fx;

/* ============================================================================
 *  sqrt — 基本用例
 * ============================================================================ */

static void test_sqrt_basic()
{
    std::printf("=== sqrt basic ===\n");

    /* sqrt(4.00) = 2.00 */
    dec9_2 a = dec9_2::from_double(4.0);
    dec9_2 sa = a.sqrt();
    TEST_FLOAT_EQ(sa.to_double(), 2.0, 0.01);

    /* sqrt(9.00) = 3.00 */
    dec9_2 b = dec9_2::from_double(9.0);
    dec9_2 sb = b.sqrt();
    TEST_FLOAT_EQ(sb.to_double(), 3.0, 0.01);

    /* sqrt(1.00) = 1.00 */
    dec9_2 c = dec9_2::from_double(1.0);
    dec9_2 sc = c.sqrt();
    TEST_FLOAT_EQ(sc.to_double(), 1.0, 0.01);

    /* sqrt(0.00) = 0.00 */
    dec9_2 d = dec9_2::from_double(0.0);
    dec9_2 sd = d.sqrt();
    TEST_FLOAT_EQ(sd.to_double(), 0.0, 0.01);
    TEST(sd.raw() == 0, "sqrt(0) raw == 0");
}

/* ============================================================================
 *  sqrt — 不同精度
 * ============================================================================ */

static void test_sqrt_precision()
{
    std::printf("=== sqrt precision ===\n");

    /* sqrt(2) ≈ 1.4142 — dec9_2 */
    dec9_2 a = dec9_2::from_double(2.0);
    dec9_2 sa = a.sqrt();
    TEST_FLOAT_EQ(sa.to_double(), std::sqrt(2.0), 0.01);

    /* sqrt(2) ≈ 1.4142 — dec18_4 */
    dec18_4 b = dec18_4::from_double(2.0);
    dec18_4 sb = b.sqrt();
    TEST_FLOAT_EQ(sb.to_double(), std::sqrt(2.0), 0.0001);

    /* sqrt(2) ≈ 1.41421356 — dec18_8 */
    dec18_8 c = dec18_8::from_double(2.0);
    dec18_8 sc = c.sqrt();
    TEST_FLOAT_EQ(sc.to_double(), std::sqrt(2.0), 0.00000001);

    /* sqrt(100) = 10 */
    dec9_2 d = dec9_2::from_double(100.0);
    dec9_2 sd = d.sqrt();
    TEST_FLOAT_EQ(sd.to_double(), 10.0, 0.01);

    /* sqrt(0.25) = 0.5 */
    dec9_2 e = dec9_2::from_double(0.25);
    dec9_2 se = e.sqrt();
    TEST_FLOAT_EQ(se.to_double(), 0.5, 0.01);
}

/* ============================================================================
 *  sqrt — 边界情况
 * ============================================================================ */

static void test_sqrt_edges()
{
    std::printf("=== sqrt edge cases ===\n");

    /* 负数输入返回零 */
    dec9_2 a = dec9_2::from_double(-1.0);
    dec9_2 sa = a.sqrt();
    TEST(sa.raw() == 0, "sqrt(-1) returns zero");

    /* 小正数: 0.01 → sqrt ≈ 0.10, raw ≈ 10 */
    dec9_2 b = dec9_2::from_raw(1); /* 0.01 */
    dec9_2 sb = b.sqrt();
    TEST(sb.raw() >= 8 && sb.raw() <= 12, "sqrt(0.01) ≈ 0.1");

    /* 大值 */
    dec9_2 c = dec9_2::from_double(9999999.0);
    dec9_2 sc = c.sqrt();
    TEST_FLOAT_EQ(sc.to_double(), std::sqrt(9999999.0), 0.01);
}

/* ============================================================================
 *  sqrt — 自由函数 ADL
 * ============================================================================ */

static void test_sqrt_free_function()
{
    std::printf("=== sqrt free function ===\n");

    dec18_4 x = dec18_4::from_double(16.0);
    dec18_4 s = fx::sqrt(x);
    TEST_FLOAT_EQ(s.to_double(), 4.0, 0.0001);
}

/* ============================================================================
 *  sqrt — P=19 类型
 * ============================================================================ */

static void test_sqrt_p19()
{
    std::printf("=== sqrt P=19 ===\n");

    dec19_2 a = dec19_2::from_double(4.0);
    dec19_2 sa = a.sqrt();
    TEST_FLOAT_EQ(sa.to_double(), 2.0, 0.01);

    dec19_4 b = dec19_4::from_double(2.0);
    dec19_4 sb = b.sqrt();
    TEST_FLOAT_EQ(sb.to_double(), std::sqrt(2.0), 0.0001);

    /* sqrt(负数) 返回零 */
    dec19_2 c = dec19_2::from_double(-4.0);
    dec19_2 sc = c.sqrt();
    TEST(sc.raw() == 0, "dec19_2 sqrt(-4) returns zero");
}

/* ============================================================================
 *  sqrt — C API
 * ============================================================================ */

static void test_sqrt_c_api()
{
    std::printf("=== sqrt C API ===\n");

    fx_dec_n9_2 x = fx_dec_n9_2_from_double(4.0);
    fx_dec_n9_2 s = fx_dec_n9_2_sqrt(x);
    TEST_FLOAT_EQ(fx_dec_n9_2_to_double(s), 2.0, 0.01);

    fx_dec_n18_4 y = fx_dec_n18_4_from_double(9.0);
    fx_dec_n18_4 sy = fx_dec_n18_4_sqrt(y);
    TEST_FLOAT_EQ(fx_dec_n18_4_to_double(sy), 3.0, 0.0001);

    /* 负数 */
    fx_dec_n9_2 neg = fx_dec_n9_2_from_double(-1.0);
    fx_dec_n9_2 sn = fx_dec_n9_2_sqrt(neg);
    TEST(sn.raw == 0, "C API sqrt(-1) returns zero");
}

/* ============================================================================
 *  lerp — 基本用例
 * ============================================================================ */

static void test_lerp_basic()
{
    std::printf("=== lerp basic ===\n");

    dec9_2 a = dec9_2::from_double(0.0);
    dec9_2 b = dec9_2::from_double(10.0);

    /* lerp(0, 10, 0.0) = 0 */
    dec9_2 t0 = dec9_2::from_double(0.0);
    dec9_2 r0 = a.lerp(b, t0);
    TEST_FLOAT_EQ(r0.to_double(), 0.0, 0.01);

    /* lerp(0, 10, 1.0) = 10 */
    dec9_2 t1 = dec9_2::from_double(1.0);
    dec9_2 r1 = a.lerp(b, t1);
    TEST_FLOAT_EQ(r1.to_double(), 10.0, 0.01);

    /* lerp(0, 10, 0.5) = 5 */
    dec9_2 t5 = dec9_2::from_double(0.5);
    dec9_2 r5 = a.lerp(b, t5);
    TEST_FLOAT_EQ(r5.to_double(), 5.0, 0.01);

    /* lerp(0, 10, 0.25) = 2.5 */
    dec9_2 t25 = dec9_2::from_double(0.25);
    dec9_2 r25 = a.lerp(b, t25);
    TEST_FLOAT_EQ(r25.to_double(), 2.5, 0.01);
}

/* ============================================================================
 *  lerp — 不同精度
 * ============================================================================ */

static void test_lerp_scales()
{
    std::printf("=== lerp different scales ===\n");

    /* dec18_4 */
    dec18_4 a4 = dec18_4::from_double(0.0);
    dec18_4 b4 = dec18_4::from_double(100.0);
    dec18_4 t4 = dec18_4::from_double(0.3);
    dec18_4 r4 = a4.lerp(b4, t4);
    TEST_FLOAT_EQ(r4.to_double(), 30.0, 0.0001);

    /* dec18_8 */
    dec18_8 a8 = dec18_8::from_double(-1.0);
    dec18_8 b8 = dec18_8::from_double(1.0);
    dec18_8 t8 = dec18_8::from_double(0.5);
    dec18_8 r8 = a8.lerp(b8, t8);
    TEST_FLOAT_EQ(r8.to_double(), 0.0, 0.00000001);
}

/* ============================================================================
 *  lerp — 边界情况
 * ============================================================================ */

static void test_lerp_edges()
{
    std::printf("=== lerp edge cases ===\n");

    /* t=0 返回 a */
    dec9_2 a = dec9_2::from_double(42.0);
    dec9_2 b = dec9_2::from_double(99.0);
    dec9_2 t0 = dec9_2::from_raw(0);
    dec9_2 r = a.lerp(b, t0);
    TEST(r.raw() == a.raw(), "lerp t=0 returns a");

    /* t=1 返回 b */
    dec9_2 t1 = dec9_2::from_double(1.0);
    dec9_2 r2 = a.lerp(b, t1);
    TEST_FLOAT_EQ(r2.to_double(), 99.0, 0.01);

    /* a==b */
    dec9_2 c = dec9_2::from_double(5.0);
    dec9_2 t = dec9_2::from_double(0.7);
    dec9_2 r3 = c.lerp(c, t);
    TEST_FLOAT_EQ(r3.to_double(), 5.0, 0.01);
}

/* ============================================================================
 *  lerp — 自由函数
 * ============================================================================ */

static void test_lerp_free_function()
{
    std::printf("=== lerp free function ===\n");

    dec18_4 a = dec18_4::from_double(0.0);
    dec18_4 b = dec18_4::from_double(1.0);
    dec18_4 t = dec18_4::from_double(0.5);
    dec18_4 r = fx::lerp(a, b, t);
    TEST_FLOAT_EQ(r.to_double(), 0.5, 0.0001);
}

/* ============================================================================
 *  lerp — P=19
 * ============================================================================ */

static void test_lerp_p19()
{
    std::printf("=== lerp P=19 ===\n");

    dec19_2 a = dec19_2::from_double(0.0);
    dec19_2 b = dec19_2::from_double(100.0);
    dec19_2 t = dec19_2::from_double(0.5);
    dec19_2 r = a.lerp(b, t);
    TEST_FLOAT_EQ(r.to_double(), 50.0, 0.01);

    dec19_4 a4 = dec19_4::from_double(-10.0);
    dec19_4 b4 = dec19_4::from_double(10.0);
    dec19_4 t4 = dec19_4::from_double(0.25);
    dec19_4 r4 = a4.lerp(b4, t4);
    TEST_FLOAT_EQ(r4.to_double(), -5.0, 0.0001);
}

/* ============================================================================
 *  lerp — C API
 * ============================================================================ */

static void test_lerp_c_api()
{
    std::printf("=== lerp C API ===\n");

    fx_dec_n9_2 a = fx_dec_n9_2_from_double(0.0);
    fx_dec_n9_2 b = fx_dec_n9_2_from_double(10.0);
    fx_dec_n9_2 t = fx_dec_n9_2_from_double(0.5);
    fx_dec_n9_2 r = fx_dec_n9_2_lerp(a, b, t);
    TEST_FLOAT_EQ(fx_dec_n9_2_to_double(r), 5.0, 0.01);
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== test_decimal_math2 ===\n\n");

    test_sqrt_basic();
    test_sqrt_precision();
    test_sqrt_edges();
    test_sqrt_free_function();
    test_sqrt_p19();
    test_sqrt_c_api();
    test_lerp_basic();
    test_lerp_scales();
    test_lerp_edges();
    test_lerp_free_function();
    test_lerp_p19();
    test_lerp_c_api();

    std::printf("\nResults: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
