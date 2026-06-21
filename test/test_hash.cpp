/**
 * @file test_hash.cpp
 * @brief std::hash<fx::fixed_point<>> 特化测试
 */

#include "fx/fx.hpp"
#include <cstdio>
#include <functional>
#include <cstdint>
#include <cmath>

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

/* ============================================================================
 *  基本哈希行为
 * ============================================================================ */

static void test_q16_hash()
{
    std::printf("=== Q16 哈希 ===\n");

    fx::q16 a = fx::q16::from_float(3.14f);
    fx::q16 b = fx::q16::from_float(3.14f);
    fx::q16 c = fx::q16::from_float(2.0f);

    std::hash<fx::q16> h;

    /* 相同值 → 相同哈希 */
    TEST(h(a) == h(b), "same value same hash");

    /* 不同值 → 不同哈希（大概率） */
    TEST(h(a) != h(c), "different value different hash");

    /* 确定性 */
    TEST(h(a) == h(a), "deterministic");

    /* 零 */
    fx::q16 zero = fx::q16::from_raw(0);
    TEST(h(zero) == h(fx::q16::from_raw(0)), "zero hash consistent");
}

static void test_q32_32_hash()
{
    std::printf("=== Q32.32 哈希 ===\n");

    fx::q32_32 a = fx::q32_32::from_double(3.14159265);
    fx::q32_32 b = fx::q32_32::from_double(3.14159265);
    fx::q32_32 c = fx::q32_32::from_double(2.71828182);

    std::hash<fx::q32_32> h;

    TEST(h(a) == h(b), "q32_32 same value same hash");
    TEST(h(a) != h(c), "q32_32 different value different hash");
}

static void test_q1_15_boundary()
{
    std::printf("=== Q1.15 边界哈希 ===\n");

    std::hash<fx::q1_15> h;

    fx::q1_15 zero = fx::q1_15::from_raw(0);
    fx::q1_15 one  = fx::q1_15::from_raw(0x7FFF);   /* max ≈ 0.9999 */
    fx::q1_15 neg  = fx::q1_15::from_raw((int16_t)0x8000); /* min = -1.0 */

    /* 边界值应有不同哈希 */
    TEST(h(zero) != h(one), "zero != max hash");
    TEST(h(zero) != h(neg), "zero != min hash");
    TEST(h(one)  != h(neg), "max != min hash");
}

static void test_q16_raw_mapping()
{
    std::printf("=== Q16 raw 映射 ===\n");

    std::hash<fx::q16> h;

    /* from_raw(0) 和 from_raw(1) 必须不同 */
    TEST(h(fx::q16::from_raw(0)) != h(fx::q16::from_raw(1)), "raw 0 != 1");

    /* from_raw(42) 的哈希等于 std::hash<int32_t>(42) */
    size_t expected = std::hash<int32_t>()(42);
    TEST(h(fx::q16::from_raw(42)) == expected, "raw 42 == hash(42)");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    test_q16_hash();
    test_q32_32_hash();
    test_q1_15_boundary();
    test_q16_raw_mapping();

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
