/**
 * @file test_bitops.cpp
 * @brief fx::bit_ops 位操作函数单元测试
 */

#include <fx/bit_ops.h>
#include <cstdio>
#include <cstdint>

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

/* ============================================================================
 *  fx_clz32 — 32 位前导零计数
 * ============================================================================ */

static void test_clz32()
{
    std::printf("=== fx_clz32 ===\n");

    /* 单比特位置 */
    TEST(fx::fx_clz32(1u) == 31, "clz32(1) == 31");
    TEST(fx::fx_clz32(2u) == 30, "clz32(2) == 30");
    TEST(fx::fx_clz32(4u) == 29, "clz32(4) == 29");
    TEST(fx::fx_clz32(8u) == 28, "clz32(8) == 28");
    TEST(fx::fx_clz32(0x80000000u) == 0, "clz32(0x80000000) == 0");
    TEST(fx::fx_clz32(0x40000000u) == 1, "clz32(0x40000000) == 1");
    TEST(fx::fx_clz32(0x00010000u) == 15, "clz32(0x00010000) == 15");

    /* 全 1 */
    TEST(fx::fx_clz32(0xFFFFFFFFu) == 0, "clz32(0xFFFFFFFF) == 0");

    /* 交替模式 */
    TEST(fx::fx_clz32(0xAAAAAAAAu) == 0, "clz32(0xAAAAAAAA) == 0");
    TEST(fx::fx_clz32(0x55555555u) == 1, "clz32(0x55555555) == 1");

    /* 已知值 */
    TEST(fx::fx_clz32(255u) == 24, "clz32(255) == 24");
    TEST(fx::fx_clz32(256u) == 23, "clz32(256) == 23");
}

/* ============================================================================
 *  fx_clz64 — 64 位前导零计数
 * ============================================================================ */

static void test_clz64()
{
    std::printf("=== fx_clz64 ===\n");

    /* 单比特位置 */
    TEST(fx::fx_clz64(1ULL) == 63, "clz64(1) == 63");
    TEST(fx::fx_clz64(2ULL) == 62, "clz64(2) == 62");
    TEST(fx::fx_clz64(4ULL) == 61, "clz64(4) == 61");
    TEST(fx::fx_clz64(0x8000000000000000ULL) == 0, "clz64(0x8000000000000000) == 0");
    TEST(fx::fx_clz64(0x0000000100000000ULL) == 31, "clz64(0x100000000) == 31");

    /* 全 1 */
    TEST(fx::fx_clz64(0xFFFFFFFFFFFFFFFFULL) == 0, "clz64(0xFFFF...FF) == 0");

    /* 交替模式 */
    TEST(fx::fx_clz64(0xAAAAAAAAAAAAAAAAULL) == 0, "clz64(0xAAAA...AA) == 0");
    TEST(fx::fx_clz64(0x5555555555555555ULL) == 1, "clz64(0x5555...55) == 1");

    /* 已知值 */
    TEST(fx::fx_clz64(0x00000000FFFFFFFFULL) == 32, "clz64(0x00000000FFFFFFFF) == 32");
    TEST(fx::fx_clz64(256ULL) == 55, "clz64(256) == 55");
}

/* ============================================================================
 *  fx_ctz32 — 32 位尾随零计数
 * ============================================================================ */

static void test_ctz32()
{
    std::printf("=== fx_ctz32 ===\n");

    /* 单比特位置 */
    TEST(fx::fx_ctz32(1u) == 0, "ctz32(1) == 0");
    TEST(fx::fx_ctz32(2u) == 1, "ctz32(2) == 1");
    TEST(fx::fx_ctz32(4u) == 2, "ctz32(4) == 2");
    TEST(fx::fx_ctz32(8u) == 3, "ctz32(8) == 3");
    TEST(fx::fx_ctz32(0x80000000u) == 31, "ctz32(0x80000000) == 31");
    TEST(fx::fx_ctz32(0x00010000u) == 16, "ctz32(0x00010000) == 16");

    /* 全 1 */
    TEST(fx::fx_ctz32(0xFFFFFFFFu) == 0, "ctz32(0xFFFFFFFF) == 0");

    /* 交替模式 */
    TEST(fx::fx_ctz32(0xAAAAAAAAu) == 1, "ctz32(0xAAAAAAAA) == 1");
    TEST(fx::fx_ctz32(0x55555555u) == 0, "ctz32(0x55555555) == 0");

    /* 已知值 */
    TEST(fx::fx_ctz32(256u) == 8, "ctz32(256) == 8");
    TEST(fx::fx_ctz32(0x00FF0000u) == 16, "ctz32(0x00FF0000) == 16");
}

/* ============================================================================
 *  fx_ctz64 — 64 位尾随零计数
 * ============================================================================ */

static void test_ctz64()
{
    std::printf("=== fx_ctz64 ===\n");

    /* 单比特位置 */
    TEST(fx::fx_ctz64(1ULL) == 0, "ctz64(1) == 0");
    TEST(fx::fx_ctz64(2ULL) == 1, "ctz64(2) == 1");
    TEST(fx::fx_ctz64(4ULL) == 2, "ctz64(4) == 2");
    TEST(fx::fx_ctz64(0x8000000000000000ULL) == 63, "ctz64(0x8000...0) == 63");
    TEST(fx::fx_ctz64(0x0000000100000000ULL) == 32, "ctz64(0x100000000) == 32");

    /* 全 1 */
    TEST(fx::fx_ctz64(0xFFFFFFFFFFFFFFFFULL) == 0, "ctz64(0xFFFF...FF) == 0");

    /* 交替模式 */
    TEST(fx::fx_ctz64(0xAAAAAAAAAAAAAAAAULL) == 1, "ctz64(0xAAAA...AA) == 1");
    TEST(fx::fx_ctz64(0x5555555555555555ULL) == 0, "ctz64(0x5555...55) == 0");

    /* 已知值 */
    TEST(fx::fx_ctz64(256ULL) == 8, "ctz64(256) == 8");
    TEST(fx::fx_ctz64(0x00FF000000000000ULL) == 48, "ctz64(0x00FF000000000000) == 48");
}

/* ============================================================================
 *  fx_bsr32 — 32 位最高有效位位置
 * ============================================================================ */

static void test_bsr32()
{
    std::printf("=== fx_bsr32 ===\n");

    /* 边界值: 0 返回 -1 */
    TEST(fx::fx_bsr32(0u) == -1, "bsr32(0) == -1");

    /* 单比特位置 */
    TEST(fx::fx_bsr32(1u) == 0, "bsr32(1) == 0");
    TEST(fx::fx_bsr32(2u) == 1, "bsr32(2) == 1");
    TEST(fx::fx_bsr32(4u) == 2, "bsr32(4) == 2");
    TEST(fx::fx_bsr32(8u) == 3, "bsr32(8) == 3");
    TEST(fx::fx_bsr32(0x80000000u) == 31, "bsr32(0x80000000) == 31");
    TEST(fx::fx_bsr32(0x40000000u) == 30, "bsr32(0x40000000) == 30");

    /* 全 1 */
    TEST(fx::fx_bsr32(0xFFFFFFFFu) == 31, "bsr32(0xFFFFFFFF) == 31");

    /* 交替模式 */
    TEST(fx::fx_bsr32(0xAAAAAAAAu) == 31, "bsr32(0xAAAAAAAA) == 31");
    TEST(fx::fx_bsr32(0x55555555u) == 30, "bsr32(0x55555555) == 30");

    /* 已知值 */
    TEST(fx::fx_bsr32(255u) == 7, "bsr32(255) == 7");
    TEST(fx::fx_bsr32(256u) == 8, "bsr32(256) == 8");
    TEST(fx::fx_bsr32(0x00010000u) == 16, "bsr32(0x00010000) == 16");
}

/* ============================================================================
 *  fx_bsr64 — 64 位最高有效位位置
 * ============================================================================ */

static void test_bsr64()
{
    std::printf("=== fx_bsr64 ===\n");

    /* 边界值: 0 返回 -1 */
    TEST(fx::fx_bsr64(0ULL) == -1, "bsr64(0) == -1");

    /* 单比特位置 */
    TEST(fx::fx_bsr64(1ULL) == 0, "bsr64(1) == 0");
    TEST(fx::fx_bsr64(2ULL) == 1, "bsr64(2) == 1");
    TEST(fx::fx_bsr64(4ULL) == 2, "bsr64(4) == 2");
    TEST(fx::fx_bsr64(0x8000000000000000ULL) == 63, "bsr64(0x8000...0) == 63");
    TEST(fx::fx_bsr64(0x0000000100000000ULL) == 32, "bsr64(0x100000000) == 32");

    /* 全 1 */
    TEST(fx::fx_bsr64(0xFFFFFFFFFFFFFFFFULL) == 63, "bsr64(0xFFFF...FF) == 63");

    /* 交替模式 */
    TEST(fx::fx_bsr64(0xAAAAAAAAAAAAAAAAULL) == 63, "bsr64(0xAAAA...AA) == 63");
    TEST(fx::fx_bsr64(0x5555555555555555ULL) == 62, "bsr64(0x5555...55) == 62");

    /* 已知值 */
    TEST(fx::fx_bsr64(255ULL) == 7, "bsr64(255) == 7");
    TEST(fx::fx_bsr64(256ULL) == 8, "bsr64(256) == 8");
}

/* ============================================================================
 *  fx_popcount32 — 32 位置位计数
 * ============================================================================ */

static void test_popcount32()
{
    std::printf("=== fx_popcount32 ===\n");

    /* 边界值: 0 */
    TEST(fx::fx_popcount32(0u) == 0, "popcount32(0) == 0");

    /* 单比特位置 */
    TEST(fx::fx_popcount32(1u) == 1, "popcount32(1) == 1");
    TEST(fx::fx_popcount32(2u) == 1, "popcount32(2) == 1");
    TEST(fx::fx_popcount32(0x80000000u) == 1, "popcount32(0x80000000) == 1");

    /* 全 1 */
    TEST(fx::fx_popcount32(0xFFFFFFFFu) == 32, "popcount32(0xFFFFFFFF) == 32");

    /* 交替模式 */
    TEST(fx::fx_popcount32(0xAAAAAAAAu) == 16, "popcount32(0xAAAAAAAA) == 16");
    TEST(fx::fx_popcount32(0x55555555u) == 16, "popcount32(0x55555555) == 16");

    /* 已知值 */
    TEST(fx::fx_popcount32(255u) == 8, "popcount32(255) == 8");
    TEST(fx::fx_popcount32(256u) == 1, "popcount32(256) == 1");
    TEST(fx::fx_popcount32(0x0F0F0F0Fu) == 16, "popcount32(0x0F0F0F0F) == 16");
    TEST(fx::fx_popcount32(0x00FF00FFu) == 16, "popcount32(0x00FF00FF) == 16");
    TEST(fx::fx_popcount32(7u) == 3, "popcount32(7) == 3");
}

/* ============================================================================
 *  fx_popcount64 — 64 位置位计数
 * ============================================================================ */

static void test_popcount64()
{
    std::printf("=== fx_popcount64 ===\n");

    /* 边界值: 0 */
    TEST(fx::fx_popcount64(0ULL) == 0, "popcount64(0) == 0");

    /* 单比特位置 */
    TEST(fx::fx_popcount64(1ULL) == 1, "popcount64(1) == 1");
    TEST(fx::fx_popcount64(0x8000000000000000ULL) == 1, "popcount64(0x8000...0) == 1");

    /* 全 1 */
    TEST(fx::fx_popcount64(0xFFFFFFFFFFFFFFFFULL) == 64, "popcount64(0xFFFF...FF) == 64");

    /* 交替模式 */
    TEST(fx::fx_popcount64(0xAAAAAAAAAAAAAAAAULL) == 32, "popcount64(0xAAAA...AA) == 32");
    TEST(fx::fx_popcount64(0x5555555555555555ULL) == 32, "popcount64(0x5555...55) == 32");

    /* 已知值 */
    TEST(fx::fx_popcount64(255ULL) == 8, "popcount64(255) == 8");
    TEST(fx::fx_popcount64(0x00FF00FF00FF00FFULL) == 32, "popcount64(0x00FF00FF00FF00FF) == 32");
    TEST(fx::fx_popcount64(0x0F0F0F0F0F0F0F0FULL) == 32, "popcount64(0x0F0F...0F) == 32");
    TEST(fx::fx_popcount64(0x00000000FFFFFFFFULL) == 32, "popcount64(0x00000000FFFFFFFF) == 32");
}

/* ============================================================================
 *  fx_ffs32 — 32 位第一个置位（1-based）
 * ============================================================================ */

static void test_ffs32()
{
    std::printf("=== fx_ffs32 ===\n");

    /* 边界值: 0 返回 0 */
    TEST(fx::fx_ffs32(0u) == 0, "ffs32(0) == 0");

    /* 单比特位置 */
    TEST(fx::fx_ffs32(1u) == 1, "ffs32(1) == 1");
    TEST(fx::fx_ffs32(2u) == 2, "ffs32(2) == 2");
    TEST(fx::fx_ffs32(4u) == 3, "ffs32(4) == 3");
    TEST(fx::fx_ffs32(8u) == 4, "ffs32(8) == 4");
    TEST(fx::fx_ffs32(0x80000000u) == 32, "ffs32(0x80000000) == 32");
    TEST(fx::fx_ffs32(0x40000000u) == 31, "ffs32(0x40000000) == 31");

    /* 全 1 */
    TEST(fx::fx_ffs32(0xFFFFFFFFu) == 1, "ffs32(0xFFFFFFFF) == 1");

    /* 交替模式 */
    TEST(fx::fx_ffs32(0xAAAAAAAAu) == 2, "ffs32(0xAAAAAAAA) == 2");
    TEST(fx::fx_ffs32(0x55555555u) == 1, "ffs32(0x55555555) == 1");

    /* 已知值 */
    TEST(fx::fx_ffs32(256u) == 9, "ffs32(256) == 9");
    TEST(fx::fx_ffs32(0x00FF0000u) == 17, "ffs32(0x00FF0000) == 17");
}

/* ============================================================================
 *  fx_ffs64 — 64 位第一个置位（1-based）
 * ============================================================================ */

static void test_ffs64()
{
    std::printf("=== fx_ffs64 ===\n");

    /* 边界值: 0 返回 0 */
    TEST(fx::fx_ffs64(0ULL) == 0, "ffs64(0) == 0");

    /* 单比特位置 */
    TEST(fx::fx_ffs64(1ULL) == 1, "ffs64(1) == 1");
    TEST(fx::fx_ffs64(2ULL) == 2, "ffs64(2) == 2");
    TEST(fx::fx_ffs64(4ULL) == 3, "ffs64(4) == 3");
    TEST(fx::fx_ffs64(0x8000000000000000ULL) == 64, "ffs64(0x8000...0) == 64");
    TEST(fx::fx_ffs64(0x0000000100000000ULL) == 33, "ffs64(0x100000000) == 33");

    /* 全 1 */
    TEST(fx::fx_ffs64(0xFFFFFFFFFFFFFFFFULL) == 1, "ffs64(0xFFFF...FF) == 1");

    /* 交替模式 */
    TEST(fx::fx_ffs64(0xAAAAAAAAAAAAAAAAULL) == 2, "ffs64(0xAAAA...AA) == 2");
    TEST(fx::fx_ffs64(0x5555555555555555ULL) == 1, "ffs64(0x5555...55) == 1");

    /* 已知值 */
    TEST(fx::fx_ffs64(256ULL) == 9, "ffs64(256) == 9");
    TEST(fx::fx_ffs64(0x00FF000000000000ULL) == 49, "ffs64(0x00FF000000000000) == 49");
}

/* ============================================================================
 *  一致性验证: bsr = 31/63 - clz, ffs = ctz + 1
 * ============================================================================ */

static void test_consistency()
{
    std::printf("=== Consistency Checks ===\n");

    /* bsr32 = 31 - clz32 */
    TEST(fx::fx_bsr32(1u) == 31 - fx::fx_clz32(1u), "bsr32(1) == 31 - clz32(1)");
    TEST(fx::fx_bsr32(0x80000000u) == 31 - fx::fx_clz32(0x80000000u), "bsr32(0x80000000) consistent");
    TEST(fx::fx_bsr32(12345u) == 31 - fx::fx_clz32(12345u), "bsr32(12345) consistent");

    /* bsr64 = 63 - clz64 */
    TEST(fx::fx_bsr64(1ULL) == 63 - fx::fx_clz64(1ULL), "bsr64(1) == 63 - clz64(1)");
    TEST(fx::fx_bsr64(0x8000000000000000ULL) == 63 - fx::fx_clz64(0x8000000000000000ULL), "bsr64(0x8000...0) consistent");

    /* ffs32 = ctz32 + 1 (for x != 0) */
    TEST(fx::fx_ffs32(1u) == fx::fx_ctz32(1u) + 1, "ffs32(1) == ctz32(1) + 1");
    TEST(fx::fx_ffs32(0xAAAAAAAAu) == fx::fx_ctz32(0xAAAAAAAAu) + 1, "ffs32(0xAAAAAAAA) consistent");
    TEST(fx::fx_ffs32(0x80000000u) == fx::fx_ctz32(0x80000000u) + 1, "ffs32(0x80000000) consistent");

    /* ffs64 = ctz64 + 1 (for x != 0) */
    TEST(fx::fx_ffs64(1ULL) == fx::fx_ctz64(1ULL) + 1, "ffs64(1) == ctz64(1) + 1");
    TEST(fx::fx_ffs64(0xAAAAAAAAAAAAAAAAULL) == fx::fx_ctz64(0xAAAAAAAAAAAAAAAAULL) + 1, "ffs64(0xAAAA...AA) consistent");

    /* clz32 + bsr32 + 1 = 32 for non-zero */
    TEST(fx::fx_clz32(1u) + fx::fx_bsr32(1u) + 1 == 32, "clz32(1) + bsr32(1) + 1 == 32");
    TEST(fx::fx_clz32(0x12345678u) + fx::fx_bsr32(0x12345678u) + 1 == 32, "clz+bsr+1 == 32 for 0x12345678");

    /* clz64 + bsr64 + 1 = 64 for non-zero */
    TEST(fx::fx_clz64(1ULL) + fx::fx_bsr64(1ULL) + 1 == 64, "clz64(1) + bsr64(1) + 1 == 64");
    TEST(fx::fx_clz64(0x123456789ABCDEF0ULL) + fx::fx_bsr64(0x123456789ABCDEF0ULL) + 1 == 64,
         "clz+bsr+1 == 64 for 0x123456789ABCDEF0");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== fx::bit_ops Tests ===\n\n");

    test_clz32();
    test_clz64();
    test_ctz32();
    test_ctz64();
    test_bsr32();
    test_bsr64();
    test_popcount32();
    test_popcount64();
    test_ffs32();
    test_ffs64();
    test_consistency();

    std::printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
