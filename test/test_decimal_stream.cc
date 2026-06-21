/**
 * @file test_decimal_stream.cc
 * @brief operator<< 流输出测试（fx::decimal）
 */

#include "fx/decimal.hpp"
#include <cstdio>
#include <sstream>
#include <string>

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

using namespace fx;

/* ============================================================================
 *  dec9_2 流输出
 * ============================================================================ */

static void test_dec9_2_stream()
{
    std::printf("=== dec9_2 流输出 ===\n");

    std::ostringstream oss;

    /* 正数: raw 314 → "3.14" */
    dec9_2 a = dec9_2::from_raw(314);
    oss.str(""); oss.clear();
    oss << a;
    TEST(oss.str() == "3.14", "dec9_2 3.14 output");

    /* 负数 */
    dec9_2 b = dec9_2::from_raw(-314);
    oss.str(""); oss.clear();
    oss << b;
    TEST(oss.str() == "-3.14", "dec9_2 -3.14 output");

    /* 零 */
    dec9_2 zero = dec9_2::from_raw(0);
    oss.str(""); oss.clear();
    oss << zero;
    TEST(oss.str() == "0.00", "dec9_2 0.00 output");

    /* 整数 */
    dec9_2 c = dec9_2::from_raw(1000);
    oss.str(""); oss.clear();
    oss << c;
    TEST(oss.str() == "10.00", "dec9_2 10.00 output");
}

/* ============================================================================
 *  dec18_4 流输出
 * ============================================================================ */

static void test_dec18_4_stream()
{
    std::printf("=== dec18_4 流输出 ===\n");

    std::ostringstream oss;

    dec18_4 a = dec18_4::from_raw(31415);  /* 3.1415 */
    oss.str(""); oss.clear();
    oss << a;
    TEST(oss.str() == "3.1415", "dec18_4 3.1415 output");

    /* 小数 */
    dec18_4 b = dec18_4::from_raw(1);  /* 0.0001 */
    oss.str(""); oss.clear();
    oss << b;
    TEST(oss.str() == "0.0001", "dec18_4 0.0001 output");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    test_dec9_2_stream();
    test_dec18_4_stream();

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
