/**
 * @file test_int128_stress.cpp
 * @brief fx::fx_int128 随机压力测试
 *
 * 仅在平台没有原生 __int128 时编译（MSVC 等）。
 * 使用 mt19937_64 生成随机 int128，验证乘除法正确性。
 */

#include <cstdint>
#include <climits>
#include <random>

#include "fx/detail/int128.h"
#include "testfx.h"

#if !defined(FX_HAS_INT128)

/* 生成随机 fx_int128 */
static fx::fx_int128 rand_int128(std::mt19937_64& rng)
{
    uint64_t lo = rng();
    uint64_t hi = rng();
    return fx::fx_int128((int64_t)lo, (int64_t)hi);
}

/* 生成非零随机 fx_int128 */
static fx::fx_int128 rand_nonzero(std::mt19937_64& rng)
{
    fx::fx_int128 v;
    do {
        v = rand_int128(rng);
    } while (v == fx::fx_int128(0));
    return v;
}

/* 生成 64 位范围内的随机 fx_int128（保证乘法不溢出） */
static fx::fx_int128 rand_small(std::mt19937_64& rng)
{
    int64_t v = (int64_t)rng();
    return fx::fx_int128(v);
}

/* 生成 64 位范围内的非零随机 fx_int128 */
static fx::fx_int128 rand_small_nonzero(std::mt19937_64& rng)
{
    fx::fx_int128 v;
    do {
        v = rand_small(rng);
    } while (v == fx::fx_int128(0));
    return v;
}

/* ============================================================================
 *  除法压力测试: (a/b)*b + (a%b) == a
 * ============================================================================ */

static void test_divmod_stress()
{
    std::printf("=== 除法压力测试 (10000 组) ===\n");
    std::mt19937_64 rng(12345);

    int count = 0;
    for (int i = 0; i < 10000; i++) {
        fx::fx_int128 a = rand_int128(rng);
        fx::fx_int128 b = rand_nonzero(rng);

        fx::fx_int128 q = a / b;
        fx::fx_int128 r = a % b;

        /* divmod 恒等式: a == q*b + r */
        fx::fx_int128 reconstructed = q * b + r;
        TEST(reconstructed == a, "divmod identity");

        /* 余数边界: |r| < |b| */
        fx::fx_int128 abs_r = r < fx::fx_int128(0) ? fx::fx_int128(0) - r : r;
        fx::fx_int128 abs_b = b < fx::fx_int128(0) ? fx::fx_int128(0) - b : b;
        TEST(abs_r < abs_b, "|r| < |b|");

        count++;
        if (count % 2500 == 0) {
            std::printf("  %d / 10000 完成\n", count);
        }
    }
}

/* ============================================================================
 *  乘法压力测试: (a*b)/b == a
 * ============================================================================ */

static void test_mul_stress()
{
    std::printf("=== 乘法压力测试 (10000 组) ===\n");
    std::mt19937_64 rng(67890);

    int count = 0;
    for (int i = 0; i < 10000; i++) {
        /* 用 64 位范围的值，保证乘积不溢出 128 位 */
        fx::fx_int128 a = rand_small(rng);
        fx::fx_int128 b = rand_small_nonzero(rng);

        fx::fx_int128 p = a * b;

        /* 验证: p/b == a 且 p%b == 0 */
        fx::fx_int128 q = p / b;
        fx::fx_int128 r = p % b;
        TEST(q == a, "(a*b)/b == a");
        TEST(r == fx::fx_int128(0), "(a*b)%b == 0");

        count++;
        if (count % 2500 == 0) {
            std::printf("  %d / 10000 完成\n", count);
        }
    }
}

/* ============================================================================
 *  边界值组合
 * ============================================================================ */

static void test_boundary_combinations()
{
    std::printf("=== 边界值组合 ===\n");
    std::mt19937_64 rng(11111);

    fx::fx_int128 boundaries[] = {
        fx::fx_int128(0),
        fx::fx_int128(1),
        fx::fx_int128(-1),
        fx::fx_int128(INT64_MAX),
        fx::fx_int128(INT64_MIN),
        fx::fx_int128(INT64_MAX, INT64_MAX),   /* max positive */
        fx::fx_int128(INT64_MIN, 0),            /* min negative */
    };
    int n = sizeof(boundaries) / sizeof(boundaries[0]);

    for (int i = 0; i < n; i++) {
        fx::fx_int128 a = boundaries[i];
        for (int j = 0; j < n; j++) {
            fx::fx_int128 b = boundaries[j];

            if (b == fx::fx_int128(0)) continue; /* skip div by zero */

            /* 除法不崩溃 */
            fx::fx_int128 q = a / b;
            fx::fx_int128 r = a % b;
            fx::fx_int128 check = q * b + r;
            TEST(check == a, "boundary divmod");
        }
    }

    /* 随机值与边界值配对 */
    for (int i = 0; i < n; i++) {
        fx::fx_int128 b = boundaries[i];
        if (b == fx::fx_int128(0)) continue;

        for (int k = 0; k < 100; k++) {
            fx::fx_int128 a = rand_int128(rng);
            fx::fx_int128 q = a / b;
            fx::fx_int128 r = a % b;
            fx::fx_int128 check = q * b + r;
            TEST(check == a, "random-boundary divmod");
        }
    }
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    test_divmod_stress();
    test_mul_stress();
    test_boundary_combinations();

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}

#else /* FX_HAS_INT128 */

int main()
{
    std::printf("SKIP: platform has native __int128, fx_int128 not used\n");
    return 0;
}

#endif /* FX_HAS_INT128 */
