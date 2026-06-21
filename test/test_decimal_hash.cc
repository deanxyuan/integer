/**
 * @file test_decimal_hash.cc
 * @brief std::hash<fx::decimal<>> 特化测试
 */

#include "fx/decimal.hpp"
#include <cstdio>
#include <functional>
#include <cstdint>

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

using namespace fx;

/* ============================================================================
 *  dec9_2 哈希
 * ============================================================================ */

static void test_dec9_2_hash()
{
    std::printf("=== dec9_2 哈希 ===\n");

    dec9_2 a = dec9_2::from_raw(314);   /* 3.14 */
    dec9_2 b = dec9_2::from_raw(314);
    dec9_2 c = dec9_2::from_raw(200);   /* 2.00 */

    std::hash<dec9_2> h;

    TEST(h(a) == h(b), "same value same hash");
    TEST(h(a) != h(c), "different value different hash");
    TEST(h(a) == h(a), "deterministic");

    /* 零 */
    TEST(h(dec9_2::from_raw(0)) == h(dec9_2::from_raw(0)), "zero consistent");

    /* 负数 */
    dec9_2 neg = dec9_2::from_raw(-314);
    TEST(h(a) != h(neg), "positive != negative");
}

/* ============================================================================
 *  dec18_4 哈希
 * ============================================================================ */

static void test_dec18_4_hash()
{
    std::printf("=== dec18_4 哈希 ===\n");

    dec18_4 a = dec18_4::from_raw(31415);  /* 3.1415 */
    dec18_4 b = dec18_4::from_raw(31415);
    dec18_4 c = dec18_4::from_raw(27182);  /* 2.7182 */

    std::hash<dec18_4> h;

    TEST(h(a) == h(b), "dec18_4 same value same hash");
    TEST(h(a) != h(c), "dec18_4 different value different hash");
}

/* ============================================================================
 *  dec19_2 哈希（int128 存储）
 * ============================================================================ */

static void test_dec19_2_hash()
{
    std::printf("=== dec19_2 哈希 ===\n");

    dec19_2 a = dec19_2::from_raw(314);  /* 3.14 */
    dec19_2 b = dec19_2::from_raw(314);

    std::hash<dec19_2> h;

    TEST(h(a) == h(b), "dec19_2 same value same hash");

    dec19_2 zero = dec19_2::from_raw(0);
    TEST(h(zero) == h(dec19_2::from_raw(0)), "dec19_2 zero consistent");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    test_dec9_2_hash();
    test_dec18_4_hash();
    test_dec19_2_hash();

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
