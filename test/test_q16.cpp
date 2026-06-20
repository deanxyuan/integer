/**
 * @file test_q16.cpp
 * @brief fx::fixed_point C++ 模板验收测试
 */

#include "fx/fx.hpp"
#include <cstdio>
#include <cmath>
#include <limits>

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

#define TEST_FLOAT_EQ(a, b, eps) TEST(std::fabs((double)(a) - (double)(b)) < (double)(eps), #a " ≈ " #b)

using Q16 = fx::q16;

/* ============================================================================
 *  构造与转换
 * ============================================================================ */

static void test_construction()
{
    std::printf("=== C++ Construction & Conversion ===\n");

    /* from_raw / to_float */
    Q16 x = Q16::from_raw(65536); /* 1.0 */
    TEST_FLOAT_EQ(x.to_float(), 1.0f, 1e-6f);

    /* explicit int construction */
    Q16 y(5);
    TEST_FLOAT_EQ(y.to_float(), 5.0f, 1e-6f);

    Q16 z(-3);
    TEST_FLOAT_EQ(z.to_float(), -3.0f, 1e-6f);

    /* from_float */
    x = Q16::from_float(3.14f);
    TEST_FLOAT_EQ(x.to_float(), 3.14f, 0.001f);

    /* from_double */
    x = Q16::from_double(2.718281828);
    TEST_FLOAT_EQ(x.to_double(), 2.718281828, 0.0001);

    /* to_int truncation */
    x = Q16::from_float(3.75f);
    TEST(x.to_int() == 3, "to_int(3.75) == 3");

    x = Q16::from_float(-3.75f);
    TEST(x.to_int() == -3, "to_int(-3.75) == -3");

    /* integer_part (floor for negatives) */
    x = Q16::from_float(-3.75f);
    TEST(x.integer_part() == -4, "integer_part(-3.75) == -4");

    /* fractional_part */
    x = Q16::from_float(0.5f);
    TEST(x.fractional_part() == 32768, "fractional_part(0.5) == 32768");

    /* Default constructor should be zero */
    Q16 def;
    TEST(def.raw() == 0, "default construction == 0");

    /* static_assert should prevent wrong bit widths at compile time */
    /* fx::fixed_point<int32_t, 8, 8> bad; -- would fail to compile (8+8 != 32) */
}

/* ============================================================================
 *  算术运算
 * ============================================================================ */

static void test_arithmetic()
{
    std::printf("=== C++ Arithmetic ===\n");

    Q16 a = Q16::from_float(3.0f);
    Q16 b = Q16::from_float(2.0f);

    /* + */
    Q16 r = a + b;
    TEST_FLOAT_EQ(r.to_float(), 5.0f, 1e-6f);

    /* - */
    r = a - b;
    TEST_FLOAT_EQ(r.to_float(), 1.0f, 1e-6f);

    /* * */
    r = a * b;
    TEST_FLOAT_EQ(r.to_float(), 6.0f, 1e-5f);

    /* / */
    r = a / b;
    TEST_FLOAT_EQ(r.to_float(), 1.5f, 1e-5f);

    /* unary - */
    r = -a;
    TEST_FLOAT_EQ(r.to_float(), -3.0f, 1e-6f);

    /* negative × negative */
    a = Q16::from_float(-2.0f);
    b = Q16::from_float(-3.0f);
    r = a * b;
    TEST_FLOAT_EQ(r.to_float(), 6.0f, 1e-5f);

    /* compound assignment */
    Q16 c = Q16::from_float(10.0f);
    c += Q16::from_float(3.0f);
    TEST_FLOAT_EQ(c.to_float(), 13.0f, 1e-6f);

    c -= Q16::from_float(5.0f);
    TEST_FLOAT_EQ(c.to_float(), 8.0f, 1e-6f);

    c *= Q16::from_float(0.5f);
    TEST_FLOAT_EQ(c.to_float(), 4.0f, 1e-5f);

    c /= Q16::from_float(2.0f);
    TEST_FLOAT_EQ(c.to_float(), 2.0f, 1e-5f);
}

/* ============================================================================
 *  比较运算
 * ============================================================================ */

static void test_comparison()
{
    std::printf("=== C++ Comparison ===\n");

    Q16 a = Q16::from_float(3.0f);
    Q16 b = Q16::from_float(5.0f);
    Q16 c = Q16::from_float(3.0f);

    TEST(a == c, "3.0 == 3.0");
    TEST(!(a == b), "!(3.0 == 5.0)");
    TEST(a != b, "3.0 != 5.0");
    TEST(a < b,  "3.0 < 5.0");
    TEST(a <= b, "3.0 <= 5.0");
    TEST(a <= c, "3.0 <= 3.0");
    TEST(b > a,  "5.0 > 3.0");
    TEST(b >= a, "5.0 >= 3.0");
    TEST(a >= c, "3.0 >= 3.0");
}

/* ============================================================================
 *  除法边界
 * ============================================================================ */

static void test_division_edges()
{
    std::printf("=== C++ Division Edge Cases ===\n");

    /* positive / 0 → MAX */
    Q16 a = Q16::from_float(5.0f);
    Q16 b = Q16::from_raw(0);
    Q16 r = a / b;
    TEST(r.raw() == std::numeric_limits<int32_t>::max(), "5.0 / 0 == MAX");

    /* negative / 0 → MIN */
    a = Q16::from_float(-5.0f);
    r = a / b;
    TEST(r.raw() == std::numeric_limits<int32_t>::min(), "-5.0 / 0 == MIN");

    /* 0 / 0 → 0 */
    a = Q16::from_raw(0);
    r = a / b;
    TEST(r.raw() == 0, "0 / 0 == 0");
}

/* ============================================================================
 *  constexpr 验证 (C++14+)
 * ============================================================================ */

#if __cplusplus >= 201402L
static void test_constexpr()
{
    std::printf("=== C++14+ constexpr ===\n");

    constexpr Q16 a = Q16::from_float(1.5f);
    constexpr Q16 b = Q16::from_float(2.0f);
    constexpr Q16 c = a * b;
    static_assert(c.raw() == 3 * 65536, "constexpr 1.5 * 2.0 == 3.0");
    TEST(c.raw() == 3 * 65536, "constexpr compile-time mul");

    constexpr Q16 d = a + b;
    static_assert(d.raw() == 3.5f * 65536, "constexpr 1.5 + 2.0 == 3.5");
    TEST(d.raw() == (int32_t)(3.5f * 65536), "constexpr compile-time add");

    constexpr bool eq = (a == Q16::from_float(1.5f));
    static_assert(eq, "constexpr comparison");
    TEST(eq, "constexpr ==");
}
#endif

/* ============================================================================
 *  饱和算术
 * ============================================================================ */

static void test_saturating()
{
    std::printf("=== C++ Saturating Arithmetic ===\n");

    // add_sat: large + large should saturate
    Q16 a = Q16::from_raw(INT32_MAX - 100);
    Q16 b = Q16::from_raw(200);
    Q16 r = a.add_sat(b);
    TEST(r.raw() == INT32_MAX, "add_sat saturates to MAX");

    // sub_sat: small - large should saturate to MIN
    a = Q16::from_raw(INT32_MIN + 100);
    b = Q16::from_raw(200);
    r = a.sub_sat(b);
    TEST(r.raw() == INT32_MIN, "sub_sat saturates to MIN");

    // mul_sat: large * large
    a = Q16::from_raw(INT32_MAX / 2);
    b = Q16::from_raw(INT32_MAX / 2);
    r = a.mul_sat(b);
    TEST(r.raw() == INT32_MAX, "mul_sat saturates");

    // div_sat by zero
    a = Q16::from_float(1.0f);
    b = Q16::from_raw(0);
    r = a.div_sat(b);
    TEST(r.raw() == INT32_MAX, "div_sat(+1,0)==MAX");

    a = Q16::from_float(-1.0f);
    r = a.div_sat(b);
    TEST(r.raw() == INT32_MIN, "div_sat(-1,0)==MIN");
}

/* ============================================================================
 *  自定义 Q 格式验证
 * ============================================================================ */

static void test_custom_format()
{
    std::printf("=== Custom Q Format ===\n");

    /* Q4.28: 4 integer bits (including sign) + 28 fractional bits */
    using Q4_28 = fx::fixed_point<int32_t, 4, 28>;
    Q4_28 x = Q4_28::from_double(3.14);
    Q4_28 y = Q4_28::from_double(2.0);
    Q4_28 z = x * y;
    TEST_FLOAT_EQ(z.to_double(), 6.28, 0.001);

    /* Q8.24 */
    using Q8_24 = fx::fixed_point<int32_t, 8, 24>;
    Q8_24 a = Q8_24::from_double(100.5);
    Q8_24 b = Q8_24::from_double(2.0);
    Q8_24 c = a / b;
    TEST_FLOAT_EQ(c.to_double(), 50.25, 0.001);
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== fx::fixed_point C++ Tests ===\n\n");

    test_construction();
    test_arithmetic();
    test_comparison();
    test_division_edges();
    test_saturating();
#if __cplusplus >= 201402L
    test_constexpr();
#endif
    test_custom_format();

    std::printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
