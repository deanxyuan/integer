/**
 * @file test_simd.c
 * @brief SIMD 批量运算测试
 *
 * 测试用例：
 *   - 批量加法：1024 个元素，与逐元素标量结果对比
 *   - 批量乘法：1024 个元素，与逐元素标量结果对比
 *   - 批量 sqrt/sin/cos：256 个元素，与逐元素标量结果对比（允许 <=1 LSB 误差）
 *   - 空数组、单元素数组边界测试
 *   - 性能基准：标量 vs SIMD 时间对比（粗测）
 */

#include "fx/fx.h"
#include "testfx.h"

#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ============================================================================
 *  测试框架（简易 assert 宏）
 * ============================================================================ */

static int g_tests_run = 0;
static int g_tests_passed = 0;

#define TEST_ASSERT(cond, msg)                                          \
    do {                                                                \
        g_tests_run++;                                                  \
        if (!(cond)) {                                                  \
            printf("  FAIL: %s (line %d): %s\n", __func__, __LINE__, msg); \
        } else {                                                        \
            g_tests_passed++;                                           \
        }                                                               \
    } while (0)

#define TEST_ASSERT_EQ(a, b, msg)                                       \
    do {                                                                \
        g_tests_run++;                                                  \
        if ((a) != (b)) {                                               \
            printf("  FAIL: %s (line %d): %s (got %d, expected %d)\n", \
                   __func__, __LINE__, msg, (int)(a), (int)(b));        \
        } else {                                                        \
            g_tests_passed++;                                           \
        }                                                               \
    } while (0)

/* 允许误差的比较（用于超越函数） */
#define TEST_ASSERT_NEAR(a, b, tolerance, msg)                          \
    do {                                                                \
        g_tests_run++;                                                  \
        int _diff = (a) - (b);                                          \
        if (_diff < 0) _diff = -_diff;                                  \
        if (_diff > (tolerance)) {                                      \
            printf("  FAIL: %s (line %d): %s (got %d, expected %d, diff %d, tol %d)\n", \
                   __func__, __LINE__, msg, (int)(a), (int)(b), _diff, (int)(tolerance)); \
        } else {                                                        \
            g_tests_passed++;                                           \
        }                                                               \
    } while (0)

/* ============================================================================
 *  辅助函数：标量参考实现
 * ============================================================================ */

static void scalar_add(const fx_q16* a, const fx_q16* b, fx_q16* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        out[i].raw = a[i].raw + b[i].raw;
    }
}

static void scalar_mul(const fx_q16* a, const fx_q16* b, fx_q16* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        int64_t prod = (int64_t)a[i].raw * b[i].raw;
        out[i].raw = (int32_t)(prod >> 16);
    }
}

static void scalar_sub(const fx_q16* a, const fx_q16* b, fx_q16* out, size_t count)
{
    size_t i;
    for (i = 0; i < count; i++) {
        out[i].raw = a[i].raw - b[i].raw;
    }
}

/* ============================================================================
 *  测试：批量加法 — 1024 元素
 * ============================================================================ */

static void test_add_array_1024(void)
{
    enum { N = 1024 };
    fx_q16 a[N], b[N], out_simd[N], out_scalar[N];
    size_t i;

    /* 生成测试数据 */
    for (i = 0; i < N; i++) {
        a[i].raw = (int32_t)(i * 137 - 50000);  /* 有正有负 */
        b[i].raw = (int32_t)(i * 73 + 20000);
    }

    /* 批量加法 */
    fx_q16_add_array(a, b, out_simd, N);

    /* 标量参考 */
    scalar_add(a, b, out_scalar, N);

    /* 对比 */
    for (i = 0; i < N; i++) {
        TEST_ASSERT_EQ(out_simd[i].raw, out_scalar[i].raw,
                       "add_array: element mismatch");
    }
}

/* ============================================================================
 *  测试：批量乘法 — 1024 元素
 * ============================================================================ */

static void test_mul_array_1024(void)
{
    enum { N = 1024 };
    fx_q16 a[N], b[N], out_simd[N], out_scalar[N];
    size_t i;

    /* 生成测试数据：避免溢出，使用较小的值 */
    for (i = 0; i < N; i++) {
        /* a: [-100.0, 100.0] 范围 */
        a[i].raw = (int32_t)((i % 200 - 100) * 65536 / 100);
        /* b: [-10.0, 10.0] 范围 */
        b[i].raw = (int32_t)((i % 20 - 10) * 65536 / 10);
    }

    /* 批量乘法 */
    fx_q16_mul_array(a, b, out_simd, N);

    /* 标量参考 */
    scalar_mul(a, b, out_scalar, N);

    /* 对比 */
    for (i = 0; i < N; i++) {
        TEST_ASSERT_EQ(out_simd[i].raw, out_scalar[i].raw,
                       "mul_array: element mismatch");
    }
}

/* ============================================================================
 *  测试：批量 sqrt — 256 元素（允许 <=1 LSB 误差）
 * ============================================================================ */

static void test_sqrt_array_256(void)
{
    enum { N = 256 };
    fx_q16 in[N], out_batch[N], out_scalar[N];
    size_t i;

    /* 生成正数测试数据 */
    for (i = 0; i < N; i++) {
        in[i].raw = (int32_t)(i * 1000 + 1);  /* 正数 */
    }

    /* 批量 sqrt */
    fx_q16_sqrt_array(in, out_batch, N);

    /* 标量参考 */
    for (i = 0; i < N; i++) {
        out_scalar[i] = fx_q16_sqrt(in[i]);
    }

    /* 对比（允许 <=1 LSB 误差，sqrt 使用相同的标量实现，理论上完全一致） */
    for (i = 0; i < N; i++) {
        TEST_ASSERT_NEAR(out_batch[i].raw, out_scalar[i].raw, 1,
                         "sqrt_array: element mismatch");
    }
}

/* ============================================================================
 *  测试：批量 sin — 256 元素（允许 <=1 LSB 误差）
 * ============================================================================ */

static void test_sin_array_256(void)
{
    enum { N = 256 };
    fx_q16 in[N], out_batch[N], out_scalar[N];
    size_t i;

    /* 生成 [0, 2*pi] 范围的测试数据 */
    for (i = 0; i < N; i++) {
        /* 0 到 2*pi (411775) 均匀分布 */
        in[i].raw = (int32_t)((int64_t)i * 411775 / N);
    }

    /* 批量 sin */
    fx_q16_sin_array(in, out_batch, N);

    /* 标量参考 */
    for (i = 0; i < N; i++) {
        out_scalar[i] = fx_q16_sin(in[i]);
    }

    /* 对比 */
    for (i = 0; i < N; i++) {
        TEST_ASSERT_NEAR(out_batch[i].raw, out_scalar[i].raw, 1,
                         "sin_array: element mismatch");
    }
}

/* ============================================================================
 *  测试：批量 cos — 256 元素（允许 <=1 LSB 误差）
 * ============================================================================ */

static void test_cos_array_256(void)
{
    enum { N = 256 };
    fx_q16 in[N], out_batch[N], out_scalar[N];
    size_t i;

    /* 生成 [0, 2*pi] 范围的测试数据 */
    for (i = 0; i < N; i++) {
        in[i].raw = (int32_t)((int64_t)i * 411775 / N);
    }

    /* 批量 cos */
    fx_q16_cos_array(in, out_batch, N);

    /* 标量参考 */
    for (i = 0; i < N; i++) {
        out_scalar[i] = fx_q16_cos(in[i]);
    }

    /* 对比 */
    for (i = 0; i < N; i++) {
        TEST_ASSERT_NEAR(out_batch[i].raw, out_scalar[i].raw, 1,
                         "cos_array: element mismatch");
    }
}

/* ============================================================================
 *  测试：批量减法 — 1024 元素
 * ============================================================================ */

static void test_sub_array_1024(void)
{
    enum { N = 1024 };
    fx_q16 a[N], b[N], out_simd[N], out_scalar[N];
    size_t i;

    /* 生成测试数据 */
    for (i = 0; i < N; i++) {
        a[i].raw = (int32_t)(i * 137 - 50000);  /* 有正有负 */
        b[i].raw = (int32_t)(i * 73 + 20000);
    }

    /* 批量减法 */
    fx_q16_sub_array(a, b, out_simd, N);

    /* 标量参考 */
    scalar_sub(a, b, out_scalar, N);

    /* 对比 */
    for (i = 0; i < N; i++) {
        TEST_ASSERT_EQ(out_simd[i].raw, out_scalar[i].raw,
                       "sub_array: element mismatch");
    }
}

/* ============================================================================
 *  边界测试：空数组
 * ============================================================================ */

static void test_empty_array(void)
{
    fx_q16 a[1] = { {0} };
    fx_q16 b[1] = { {0} };
    fx_q16 out[1] = { {999} };

    /* 空数组不应写入任何数据，也不应崩溃 */
    fx_q16_add_array(a, b, out, 0);
    TEST_ASSERT(out[0].raw == 999, "add empty: should not modify output");

    fx_q16_mul_array(a, b, out, 0);
    TEST_ASSERT(out[0].raw == 999, "mul empty: should not modify output");

    fx_q16_sqrt_array(a, out, 0);
    TEST_ASSERT(out[0].raw == 999, "sqrt empty: should not modify output");

    fx_q16_sin_array(a, out, 0);
    TEST_ASSERT(out[0].raw == 999, "sin empty: should not modify output");

    fx_q16_cos_array(a, out, 0);
    TEST_ASSERT(out[0].raw == 999, "cos empty: should not modify output");
}

/* ============================================================================
 *  边界测试：单元素数组
 * ============================================================================ */

static void test_single_element(void)
{
    fx_q16 a[1] = { {65536} };  /* 1.0 */
    fx_q16 b[1] = { {131072} }; /* 2.0 */
    fx_q16 out[1];

    /* 加法：1.0 + 2.0 = 3.0 */
    fx_q16_add_array(a, b, out, 1);
    TEST_ASSERT_EQ(out[0].raw, 196608, "add single: 1.0 + 2.0 = 3.0");

    /* 乘法：1.0 * 2.0 = 2.0 */
    fx_q16_mul_array(a, b, out, 1);
    TEST_ASSERT_EQ(out[0].raw, 131072, "mul single: 1.0 * 2.0 = 2.0");

    /* sqrt(2.0) ≈ 1.41421 */
    fx_q16_sqrt_array(b, out, 1);
    TEST_ASSERT_NEAR(out[0].raw, 92682, 2, "sqrt single: sqrt(2.0) ≈ 1.41421");

    /* sin(1.0) ≈ 0.84147 → Q16.16 ≈ 55145 */
    fx_q16_sin_array(a, out, 1);
    TEST_ASSERT_NEAR(out[0].raw, 55145, 2, "sin single: sin(1.0) ≈ 0.84147");

    /* cos(1.0) ≈ 0.54030 */
    fx_q16_cos_array(a, out, 1);
    TEST_ASSERT_NEAR(out[0].raw, 35410, 2, "cos single: cos(1.0) ≈ 0.54030");
}

/* ============================================================================
 *  边界测试：非 4 对齐的元素数量（测试 SIMD 尾部处理）
 * ============================================================================ */

static void test_non_aligned_count(void)
{
    /* 测试 count 不是 4 的倍数的情况 */
    int counts[] = { 1, 2, 3, 5, 7, 13, 100, 1023 };
    int ci;

    for (ci = 0; ci < (int)(sizeof(counts) / sizeof(counts[0])); ci++) {
        int N = counts[ci];
        fx_q16* a = (fx_q16*)malloc(sizeof(fx_q16) * (size_t)N);
        fx_q16* b = (fx_q16*)malloc(sizeof(fx_q16) * (size_t)N);
        fx_q16* out_simd = (fx_q16*)malloc(sizeof(fx_q16) * (size_t)N);
        fx_q16* out_scalar = (fx_q16*)malloc(sizeof(fx_q16) * (size_t)N);
        int i;

        for (i = 0; i < N; i++) {
            a[i].raw = i * 100 - 30000;
            b[i].raw = i * 50 + 10000;
        }

        /* 加法 */
        fx_q16_add_array(a, b, out_simd, (size_t)N);
        scalar_add(a, b, out_scalar, (size_t)N);
        for (i = 0; i < N; i++) {
            TEST_ASSERT_EQ(out_simd[i].raw, out_scalar[i].raw,
                           "non-aligned add: mismatch");
        }

        /* 乘法 */
        fx_q16_mul_array(a, b, out_simd, (size_t)N);
        scalar_mul(a, b, out_scalar, (size_t)N);
        for (i = 0; i < N; i++) {
            TEST_ASSERT_EQ(out_simd[i].raw, out_scalar[i].raw,
                           "non-aligned mul: mismatch");
        }

        /* 减法 */
        fx_q16_sub_array(a, b, out_simd, (size_t)N);
        scalar_sub(a, b, out_scalar, (size_t)N);
        for (i = 0; i < N; i++) {
            TEST_ASSERT_EQ(out_simd[i].raw, out_scalar[i].raw,
                           "non-aligned sub: mismatch");
        }

        free(a);
        free(b);
        free(out_simd);
        free(out_scalar);
    }
}

/* ============================================================================
 *  性能基准（可选，用 clock() 粗测）
 * ============================================================================ */

static void bench_add(size_t N, int iterations)
{
    fx_q16* a = (fx_q16*)malloc(sizeof(fx_q16) * N);
    fx_q16* b = (fx_q16*)malloc(sizeof(fx_q16) * N);
    fx_q16* out = (fx_q16*)malloc(sizeof(fx_q16) * N);
    size_t i;
    int iter;

    for (i = 0; i < N; i++) {
        a[i].raw = (int32_t)i;
        b[i].raw = (int32_t)(N - i);
    }

    /* 标量基准 */
    clock_t t0 = clock();
    for (iter = 0; iter < iterations; iter++) {
        scalar_add(a, b, out, N);
    }
    clock_t t1 = clock();
    double scalar_ms = (double)(t1 - t0) / CLOCKS_PER_SEC * 1000.0;

    /* 批量基准 */
    t0 = clock();
    for (iter = 0; iter < iterations; iter++) {
        fx_q16_add_array(a, b, out, N);
    }
    t1 = clock();
    double batch_ms = (double)(t1 - t0) / CLOCKS_PER_SEC * 1000.0;

    printf("  add  N=%5zu x %d: scalar=%.2fms, batch=%.2fms, speedup=%.2fx\n",
           N, iterations, scalar_ms, batch_ms,
           scalar_ms > 0 ? scalar_ms / batch_ms : 0.0);

    free(a);
    free(b);
    free(out);
}

static void bench_mul(size_t N, int iterations)
{
    fx_q16* a = (fx_q16*)malloc(sizeof(fx_q16) * N);
    fx_q16* b = (fx_q16*)malloc(sizeof(fx_q16) * N);
    fx_q16* out = (fx_q16*)malloc(sizeof(fx_q16) * N);
    size_t i;
    int iter;

    for (i = 0; i < N; i++) {
        a[i].raw = (int32_t)(i % 1000);
        b[i].raw = (int32_t)((N - i) % 1000);
    }

    /* 标量基准 */
    clock_t t0 = clock();
    for (iter = 0; iter < iterations; iter++) {
        scalar_mul(a, b, out, N);
    }
    clock_t t1 = clock();
    double scalar_ms = (double)(t1 - t0) / CLOCKS_PER_SEC * 1000.0;

    /* 批量基准 */
    t0 = clock();
    for (iter = 0; iter < iterations; iter++) {
        fx_q16_mul_array(a, b, out, N);
    }
    t1 = clock();
    double batch_ms = (double)(t1 - t0) / CLOCKS_PER_SEC * 1000.0;

    printf("  mul  N=%5zu x %d: scalar=%.2fms, batch=%.2fms, speedup=%.2fx\n",
           N, iterations, scalar_ms, batch_ms,
           scalar_ms > 0 ? scalar_ms / batch_ms : 0.0);

    free(a);
    free(b);
    free(out);
}

static void run_benchmarks(void)
{
    printf("\n--- Performance Benchmarks ---\n");
    bench_add(1024, 100000);
    bench_add(64, 1000000);
    bench_mul(1024, 100000);
    bench_mul(64, 1000000);
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== SIMD Batch Operations Tests ===\n\n");

    /* 正确性测试 */
    test_add_array_1024();
    test_mul_array_1024();
    test_sub_array_1024();
    test_sqrt_array_256();
    test_sin_array_256();
    test_cos_array_256();
    test_empty_array();
    test_single_element();
    test_non_aligned_count();

    printf("\n--- Results ---\n");
    printf("Tests run:    %d\n", g_tests_run);
    printf("Tests passed: %d\n", g_tests_passed);
    printf("Tests failed: %d\n", g_tests_run - g_tests_passed);

    if (g_tests_run == g_tests_passed) {
        printf("\nAll tests PASSED.\n");
    } else {
        printf("\nSome tests FAILED.\n");
    }

    /* 性能基准 */
    run_benchmarks();

    return (g_tests_run == g_tests_passed) ? 0 : 1;
}
