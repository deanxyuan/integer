/**
 * @file test_decimal_simd.cc
 * @brief 十进制 SIMD 批量运算测试
 */

#include "fx/decimal/decimal.hpp"
#include "fx/simd/simd_dec_ops.h"
#include "fx/detail/platform.h"
#include "testfx.h"

/* ============================================================================
 *  dec9_2 批量加法
 * ============================================================================ */

static void test_dec9_2_add_array()
{
    std::printf("=== dec9_2 add_array ===\n");

    fx_dec_n9_2 a[4] = {
        fx_dec_n9_2_from_raw(100),   /* 1.00 */
        fx_dec_n9_2_from_raw(200),   /* 2.00 */
        fx_dec_n9_2_from_raw(-50),   /* -0.50 */
        fx_dec_n9_2_from_raw(0)
    };
    fx_dec_n9_2 b[4] = {
        fx_dec_n9_2_from_raw(300),   /* 3.00 */
        fx_dec_n9_2_from_raw(-100),  /* -1.00 */
        fx_dec_n9_2_from_raw(50),    /* 0.50 */
        fx_dec_n9_2_from_raw(1000)
    };
    fx_dec_n9_2 out[4];

    fx_dec_n9_2_add_array(a, b, out, 4);

    TEST(out[0].raw == 400,  "1.00 + 3.00 = 4.00");
    TEST(out[1].raw == 100,  "2.00 + (-1.00) = 1.00");
    TEST(out[2].raw == 0,    "-0.50 + 0.50 = 0.00");
    TEST(out[3].raw == 1000, "0.00 + 10.00 = 10.00");
}

/* ============================================================================
 *  dec9_2 批量减法
 * ============================================================================ */

static void test_dec9_2_sub_array()
{
    std::printf("=== dec9_2 sub_array ===\n");

    fx_dec_n9_2 a[3] = {
        fx_dec_n9_2_from_raw(500),
        fx_dec_n9_2_from_raw(100),
        fx_dec_n9_2_from_raw(-200)
    };
    fx_dec_n9_2 b[3] = {
        fx_dec_n9_2_from_raw(300),
        fx_dec_n9_2_from_raw(200),
        fx_dec_n9_2_from_raw(-100)
    };
    fx_dec_n9_2 out[3];

    fx_dec_n9_2_sub_array(a, b, out, 3);

    TEST(out[0].raw == 200,  "5.00 - 3.00 = 2.00");
    TEST(out[1].raw == -100, "1.00 - 2.00 = -1.00");
    TEST(out[2].raw == -100, "-2.00 - (-1.00) = -1.00");
}

/* ============================================================================
 *  dec18_4 批量加法
 * ============================================================================ */

static void test_dec18_4_add_array()
{
    std::printf("=== dec18_4 add_array ===\n");

    fx_dec_n18_4 a[3] = {
        fx_dec_n18_4_from_raw(10000),   /* 1.0000 */
        fx_dec_n18_4_from_raw(12345),   /* 1.2345 */
        fx_dec_n18_4_from_raw(-50000)   /* -5.0000 */
    };
    fx_dec_n18_4 b[3] = {
        fx_dec_n18_4_from_raw(20000),   /* 2.0000 */
        fx_dec_n18_4_from_raw(7655),    /* 0.7655 */
        fx_dec_n18_4_from_raw(30000)    /* 3.0000 */
    };
    fx_dec_n18_4 out[3];

    fx_dec_n18_4_add_array(a, b, out, 3);

    TEST(out[0].raw == 30000, "1.0000 + 2.0000 = 3.0000");
    TEST(out[1].raw == 20000, "1.2345 + 0.7655 = 2.0000");
    TEST(out[2].raw == -20000, "-5.0000 + 3.0000 = -2.0000");
}

/* ============================================================================
 *  边界情况：count=0 和 count=1
 * ============================================================================ */

static void test_edge_counts()
{
    std::printf("=== edge counts ===\n");

    fx_dec_n9_2 a = fx_dec_n9_2_from_raw(100);
    fx_dec_n9_2 b = fx_dec_n9_2_from_raw(200);
    fx_dec_n9_2 out;

    /* count=0: 不应崩溃 */
    fx_dec_n9_2_add_array(&a, &b, &out, 0);
    TEST(1, "count=0 no crash");

    /* count=1 */
    fx_dec_n9_2_add_array(&a, &b, &out, 1);
    TEST(out.raw == 300, "count=1 add works");
}

/* ============================================================================
 *  奇数 count（测试 SIMD 尾部标量处理）
 * ============================================================================ */

static void test_odd_count()
{
    std::printf("=== odd count (SIMD tail) ===\n");

    fx_dec_n9_2 a[5] = {
        fx_dec_n9_2_from_raw(100),
        fx_dec_n9_2_from_raw(200),
        fx_dec_n9_2_from_raw(300),
        fx_dec_n9_2_from_raw(400),
        fx_dec_n9_2_from_raw(500)
    };
    fx_dec_n9_2 b[5] = {
        fx_dec_n9_2_from_raw(10),
        fx_dec_n9_2_from_raw(20),
        fx_dec_n9_2_from_raw(30),
        fx_dec_n9_2_from_raw(40),
        fx_dec_n9_2_from_raw(50)
    };
    fx_dec_n9_2 out[5];

    fx_dec_n9_2_add_array(a, b, out, 5);

    TEST(out[0].raw == 110, "a[0]+b[0]=110");
    TEST(out[1].raw == 220, "a[1]+b[1]=220");
    TEST(out[2].raw == 330, "a[2]+b[2]=330");
    TEST(out[3].raw == 440, "a[3]+b[3]=440");
    TEST(out[4].raw == 550, "a[4]+b[4]=550");
}

/* ============================================================================
 *  P=19 批量运算（标量回退，仅 __int128 平台可用）
 * ============================================================================ */

#if defined(FX_HAS_INT128)

static void test_p19_batch()
{
    std::printf("=== P=19 batch ops ===\n");

    fx_dec_n19_2 a[2] = {
        fx_dec_n19_2_from_raw(100),
        fx_dec_n19_2_from_raw(-50)
    };
    fx_dec_n19_2 b[2] = {
        fx_dec_n19_2_from_raw(200),
        fx_dec_n19_2_from_raw(30)
    };
    fx_dec_n19_2 out[2];

    fx_dec_n19_2_add_array(a, b, out, 2);

    TEST(out[0].raw == 300, "n19_2 add: 1.00 + 2.00 = 3.00");
    TEST(out[1].raw == -20, "n19_2 add: -0.50 + 0.30 = -0.20");
}

#endif /* FX_HAS_INT128 */

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== test_decimal_simd ===\n\n");

    test_dec9_2_add_array();
    test_dec9_2_sub_array();
    test_dec18_4_add_array();
    test_edge_counts();
    test_odd_count();
#if defined(FX_HAS_INT128)
    test_p19_batch();
#endif

    std::printf("\nResults: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
