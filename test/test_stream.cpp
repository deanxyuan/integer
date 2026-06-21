/**
 * @file test_stream.cpp
 * @brief operator<< 流输出测试（fx::fixed_point）
 */

#include "fx/fx.hpp"
#include <cstdio>
#include <sstream>
#include <string>
#include <cmath>

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

#define TEST_FLOAT_EQ(a, b, eps) \
    TEST(std::fabs((double)(a) - (double)(b)) < (double)(eps), #a " ≈ " #b)

/* ============================================================================
 *  Q16 流输出
 * ============================================================================ */

static void test_q16_stream()
{
    std::printf("=== Q16 流输出 ===\n");

    std::ostringstream oss;

    /* 正数 */
    fx::q16 a = fx::q16::from_float(3.14f);
    oss.str(""); oss.clear();
    oss << a;
    double val = std::stod(oss.str());
    TEST_FLOAT_EQ(val, 3.14, 0.001);

    /* 负数 */
    fx::q16 b = fx::q16::from_float(-2.5f);
    oss.str(""); oss.clear();
    oss << b;
    val = std::stod(oss.str());
    TEST_FLOAT_EQ(val, -2.5, 0.001);

    /* 零 */
    fx::q16 zero = fx::q16::from_raw(0);
    oss.str(""); oss.clear();
    oss << zero;
    val = std::stod(oss.str());
    TEST_FLOAT_EQ(val, 0.0, 1e-10);
}

/* ============================================================================
 *  Q32_32 流输出
 * ============================================================================ */

static void test_q32_32_stream()
{
    std::printf("=== Q32.32 流输出 ===\n");

    std::ostringstream oss;

    fx::q32_32 a = fx::q32_32::from_double(3.14159265);
    oss.str(""); oss.clear();
    oss << a;
    double val = std::stod(oss.str());
    TEST_FLOAT_EQ(val, 3.14159265, 1e-6);

    /* 大数 */
    fx::q32_32 b = fx::q32_32::from_double(1e9);
    oss.str(""); oss.clear();
    oss << b;
    val = std::stod(oss.str());
    TEST_FLOAT_EQ(val, 1e9, 1.0);
}

/* ============================================================================
 *  Q1_15 流输出
 * ============================================================================ */

static void test_q1_15_stream()
{
    std::printf("=== Q1.15 流输出 ===\n");

    std::ostringstream oss;

    fx::q1_15 a = fx::q1_15::from_double(0.5);
    oss.str(""); oss.clear();
    oss << a;
    double val = std::stod(oss.str());
    TEST_FLOAT_EQ(val, 0.5, 0.001);
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    test_q16_stream();
    test_q32_32_stream();
    test_q1_15_stream();

    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
