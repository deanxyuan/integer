/**
 * @file test_q64_64.c
 * @brief Q64.64 C API 测试
 *
 * 测试：构造与转换、加减法、乘法、除法、比较、与 Q16.16 互转、精度验证。
 * 乘除法在无 __int128（MSVC）时可用（软件实现）。
 */

#include "fx/fx.h"
#include "testfx.h"

/* ============================================================================
 *  构造与转换
 * ============================================================================ */

static void test_construction(void)
{
    printf("=== Q64.64 Construction & Conversion ===\n");

    /* from_raw */
    fx_q64_64 x = fx_q64_64_from_raw(1, 0);  /* 1.0 */
    TEST(x.hi == 1 && x.lo == 0, "from_raw(1,0) == 1.0");
    TEST_FLOAT_EQ(fx_q64_64_to_double(x), 1.0, 1e-15);

    /* from_int */
    x = fx_q64_64_from_int(5);
    TEST(x.hi == 5 && x.lo == 0, "from_int(5)");
    TEST_FLOAT_EQ(fx_q64_64_to_double(x), 5.0, 1e-15);

    x = fx_q64_64_from_int(-3);
    TEST(x.hi == -3 && x.lo == 0, "from_int(-3)");
    TEST_FLOAT_EQ(fx_q64_64_to_double(x), -3.0, 1e-15);

    /* from_int64 */
    x = fx_q64_64_from_int64(1000000000LL);
    TEST(x.hi == 1000000000LL && x.lo == 0, "from_int64(1e9)");
    TEST_FLOAT_EQ(fx_q64_64_to_double(x), 1e9, 1.0);

    /* from_double positive */
    x = fx_q64_64_from_double(3.75);
    TEST(x.hi == 3, "from_double(3.75).hi == 3");
    /* lo should be 0.75 * 2^64 = 0xC000000000000000 */
    TEST(x.lo == ((uint64_t)3 << 62), "from_double(3.75).lo == 0.75*2^64");
    TEST_FLOAT_EQ(fx_q64_64_to_double(x), 3.75, 1e-12);

    /* from_double negative (floor semantics) */
    x = fx_q64_64_from_double(-3.75);
    TEST(x.hi == -4, "from_double(-3.75).hi == -4");
    TEST_FLOAT_EQ(fx_q64_64_to_double(x), -3.75, 1e-12);

    x = fx_q64_64_from_double(-0.25);
    TEST(x.hi == -1, "from_double(-0.25).hi == -1");
    /* lo = 0.75 * 2^64 */
    TEST(x.lo == ((uint64_t)3 << 62), "from_double(-0.25).lo == 0.75*2^64");
    TEST_FLOAT_EQ(fx_q64_64_to_double(x), -0.25, 1e-12);

    /* from_double exact integer */
    x = fx_q64_64_from_double(7.0);
    TEST(x.hi == 7 && x.lo == 0, "from_double(7.0) exact");

    /* from_float */
    x = fx_q64_64_from_float(2.5f);
    TEST_FLOAT_EQ(fx_q64_64_to_double(x), 2.5, 1e-6);

    /* to_int */
    x = fx_q64_64_from_double(3.75);
    TEST(fx_q64_64_to_int(x) == 3, "to_int(3.75) == 3");

    x = fx_q64_64_from_double(-3.75);
    TEST(fx_q64_64_to_int(x) == -3, "to_int(-3.75) == -3 (truncation)");

    /* to_int64 */
    x = fx_q64_64_from_int64(9999999999LL);
    TEST(fx_q64_64_to_int64(x) == 9999999999LL, "to_int64(9999999999)");

    /* round-trip double */
    x = fx_q64_64_from_double(3.141592653589793);
    TEST_FLOAT_EQ(fx_q64_64_to_double(x), 3.141592653589793, 1e-9);
}

/* ============================================================================
 *  常量
 * ============================================================================ */

static void test_constants(void)
{
    printf("=== Q64.64 Constants ===\n");

    TEST_FLOAT_EQ(fx_q64_64_to_double(FX_Q64_64_ZERO), 0.0, 1e-20);
    TEST_FLOAT_EQ(fx_q64_64_to_double(FX_Q64_64_ONE), 1.0, 1e-20);
    TEST_FLOAT_EQ(fx_q64_64_to_double(FX_Q64_64_HALF), 0.5, 1e-20);

    TEST(FX_Q64_64_MAX.hi == INT64_MAX, "MAX.hi == INT64_MAX");
    TEST(FX_Q64_64_MAX.lo == UINT64_MAX, "MAX.lo == UINT64_MAX");

    TEST(FX_Q64_64_MIN.hi == INT64_MIN, "MIN.hi == INT64_MIN");
    TEST(FX_Q64_64_MIN.lo == 0, "MIN.lo == 0");
}

/* ============================================================================
 *  加减法
 * ============================================================================ */

static void test_add_sub(void)
{
    printf("=== Q64.64 Add/Sub ===\n");

    fx_q64_64 a = fx_q64_64_from_double(3.5);
    fx_q64_64 b = fx_q64_64_from_double(2.25);

    fx_q64_64 r = fx_q64_64_add(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 5.75, 1e-12);

    r = fx_q64_64_sub(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 1.25, 1e-12);

    /* carry test: lo overflow */
    a = fx_q64_64_from_raw(0, UINT64_MAX);
    b = fx_q64_64_from_raw(0, 1);
    r = fx_q64_64_add(a, b);
    TEST(r.hi == 1 && r.lo == 0, "carry: {0, MAX} + {0, 1} == {1, 0}");

    /* borrow test */
    a = fx_q64_64_from_raw(1, 0);
    b = fx_q64_64_from_raw(0, 1);
    r = fx_q64_64_sub(a, b);
    TEST(r.hi == 0 && r.lo == UINT64_MAX, "borrow: {1,0} - {0,1} == {0,MAX}");

    /* negative addition */
    a = fx_q64_64_from_double(-3.5);
    b = fx_q64_64_from_double(2.25);
    r = fx_q64_64_add(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), -1.25, 1e-12);

    a = fx_q64_64_from_double(-1.5);
    b = fx_q64_64_from_double(-2.5);
    r = fx_q64_64_add(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), -4.0, 1e-12);

    /* neg */
    a = fx_q64_64_from_double(3.5);
    r = fx_q64_64_neg(a);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), -3.5, 1e-12);

    /* abs */
    a = fx_q64_64_from_double(-3.5);
    r = fx_q64_64_abs(a);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 3.5, 1e-12);

    a = fx_q64_64_from_double(3.5);
    r = fx_q64_64_abs(a);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 3.5, 1e-12);
}

/* ============================================================================
 *  乘法
 * ============================================================================ */

static void test_mul(void)
{
    printf("=== Q64.64 Multiply ===\n");

    fx_q64_64 a = fx_q64_64_from_double(3.0);
    fx_q64_64 b = fx_q64_64_from_double(2.0);

    fx_q64_64 r = fx_q64_64_mul(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 6.0, 1e-6);

    /* fractional multiplication */
    a = fx_q64_64_from_double(0.5);
    b = fx_q64_64_from_double(0.25);
    r = fx_q64_64_mul(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 0.125, 1e-10);

    /* negative * positive */
    a = fx_q64_64_from_double(-3.0);
    b = fx_q64_64_from_double(2.0);
    r = fx_q64_64_mul(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), -6.0, 1e-6);

    /* negative * negative */
    a = fx_q64_64_from_double(-2.5);
    b = fx_q64_64_from_double(-4.0);
    r = fx_q64_64_mul(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 10.0, 1e-6);

    /* large values: 1e9 * 1e9 = 1e18 */
    a = fx_q64_64_from_double(1e9);
    b = fx_q64_64_from_double(1e9);
    r = fx_q64_64_mul(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 1e18, 1e6);

    /* identity: x * 1.0 = x */
    a = fx_q64_64_from_double(123.456);
    b = FX_Q64_64_ONE;
    r = fx_q64_64_mul(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 123.456, 1e-6);

    /* zero */
    a = fx_q64_64_from_double(123.456);
    b = FX_Q64_64_ZERO;
    r = fx_q64_64_mul(a, b);
    TEST(r.hi == 0 && r.lo == 0, "x * 0 == 0");
}

/* ============================================================================
 *  除法
 * ============================================================================ */

static void test_div(void)
{
    printf("=== Q64.64 Divide ===\n");

    fx_q64_64 a = fx_q64_64_from_double(6.0);
    fx_q64_64 b = fx_q64_64_from_double(2.0);

    fx_q64_64 r = fx_q64_64_div(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 3.0, 1e-6);

    /* fractional result */
    a = fx_q64_64_from_double(1.0);
    b = fx_q64_64_from_double(3.0);
    r = fx_q64_64_div(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 1.0 / 3.0, 1e-6);

    /* negative division */
    a = fx_q64_64_from_double(-6.0);
    b = fx_q64_64_from_double(2.0);
    r = fx_q64_64_div(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), -3.0, 1e-6);

    a = fx_q64_64_from_double(6.0);
    b = fx_q64_64_from_double(-2.0);
    r = fx_q64_64_div(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), -3.0, 1e-6);

    a = fx_q64_64_from_double(-6.0);
    b = fx_q64_64_from_double(-2.0);
    r = fx_q64_64_div(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 3.0, 1e-6);

    /* division by 1 */
    a = fx_q64_64_from_double(42.5);
    b = FX_Q64_64_ONE;
    r = fx_q64_64_div(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 42.5, 1e-6);

    /* divide by zero edges (only test in Release mode; assert fires in Debug) */
#if !FX_DEBUG
    a = fx_q64_64_from_double(5.0);
    b = FX_Q64_64_ZERO;
    r = fx_q64_64_div(a, b);
    TEST(r.hi == INT64_MAX && r.lo == UINT64_MAX, "5.0 / 0 == MAX");

    a = fx_q64_64_from_double(-5.0);
    r = fx_q64_64_div(a, b);
    TEST(r.hi == INT64_MIN && r.lo == 0, "-5.0 / 0 == MIN");

    a = FX_Q64_64_ZERO;
    r = fx_q64_64_div(a, b);
    TEST(r.hi == 0 && r.lo == 0, "0 / 0 == 0");
#else
    printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif

    /* small / large → 0 */
    a = fx_q64_64_from_double(1.0);
    b = fx_q64_64_from_double(1e18);
    r = fx_q64_64_div(a, b);
    TEST(fx_q64_64_to_double(r) < 1e-15, "1.0 / 1e18 ≈ 0");
}

/* ============================================================================
 *  比较运算
 * ============================================================================ */

static void test_comparison(void)
{
    printf("=== Q64.64 Comparison ===\n");

    fx_q64_64 a = fx_q64_64_from_double(3.0);
    fx_q64_64 b = fx_q64_64_from_double(5.0);
    fx_q64_64 c = fx_q64_64_from_double(3.0);

    TEST(fx_q64_64_eq(a, c), "3.0 == 3.0");
    TEST(!fx_q64_64_eq(a, b), "!(3.0 == 5.0)");
    TEST(fx_q64_64_ne(a, b), "3.0 != 5.0");
    TEST(fx_q64_64_lt(a, b), "3.0 < 5.0");
    TEST(fx_q64_64_le(a, b), "3.0 <= 5.0");
    TEST(fx_q64_64_le(a, c), "3.0 <= 3.0");
    TEST(fx_q64_64_gt(b, a), "5.0 > 3.0");
    TEST(fx_q64_64_ge(b, a), "5.0 >= 3.0");
    TEST(fx_q64_64_ge(a, c), "3.0 >= 3.0");

    TEST(fx_q64_64_cmp(a, b) == -1, "cmp(3,5) == -1");
    TEST(fx_q64_64_cmp(a, c) == 0,  "cmp(3,3) == 0");
    TEST(fx_q64_64_cmp(b, a) == 1,  "cmp(5,3) == 1");

    /* negative comparison */
    a = fx_q64_64_from_double(-3.0);
    b = fx_q64_64_from_double(-5.0);
    TEST(fx_q64_64_gt(a, b), "-3 > -5");
    TEST(fx_q64_64_lt(b, a), "-5 < -3");

    /* cross-zero */
    a = fx_q64_64_from_double(-1.0);
    b = fx_q64_64_from_double(1.0);
    TEST(fx_q64_64_lt(a, b), "-1 < 1");

    /* fractional comparison */
    a = fx_q64_64_from_double(3.25);
    b = fx_q64_64_from_double(3.75);
    TEST(fx_q64_64_lt(a, b), "3.25 < 3.75");
}

/* ============================================================================
 *  Q16.16 互转
 * ============================================================================ */

static void test_q16_conversion(void)
{
    printf("=== Q64.64 <-> Q16.16 Conversion ===\n");

    /* Q16.16 → Q64.64 → Q16.16 round-trip */
    fx_q16 q16_orig = fx_q16_from_double(3.75);
    fx_q64_64 q64 = fx_q16_to_q64_64(q16_orig);
    TEST_FLOAT_EQ(fx_q64_64_to_double(q64), 3.75, 1e-10);

    fx_q16 q16_back = fx_q64_64_to_q16(q64);
    TEST_FLOAT_EQ(fx_q16_to_double(q16_back), 3.75, 1e-3);

    /* negative round-trip */
    q16_orig = fx_q16_from_double(-2.5);
    q64 = fx_q16_to_q64_64(q16_orig);
    TEST_FLOAT_EQ(fx_q64_64_to_double(q64), -2.5, 1e-10);

    q16_back = fx_q64_64_to_q16(q64);
    TEST_FLOAT_EQ(fx_q16_to_double(q16_back), -2.5, 1e-3);

    /* zero */
    q64 = fx_q16_to_q64_64(FX_Q16_ZERO);
    TEST(q64.hi == 0 && q64.lo == 0, "Q16_ZERO -> Q64.64 zero");

    /* Q64.64 → Q16.16 for values within Q16 range */
    q64 = fx_q64_64_from_double(100.5);
    q16_back = fx_q64_64_to_q16(q64);
    TEST_FLOAT_EQ(fx_q16_to_double(q16_back), 100.5, 0.01);

    /* fractional precision preserved (16 bits from 64-bit fraction) */
    q64 = fx_q64_64_from_double(0.125);
    q16_back = fx_q64_64_to_q16(q64);
    TEST_FLOAT_EQ(fx_q16_to_double(q16_back), 0.125, 1e-3);
}

/* ============================================================================
 *  位操作
 * ============================================================================ */

static void test_bitops(void)
{
    printf("=== Q64.64 Bit Operations ===\n");

    /* integer_part (floor for negatives) */
    fx_q64_64 x = fx_q64_64_from_double(3.75);
    TEST(fx_q64_64_integer_part(x) == 3, "integer_part(3.75) == 3");

    x = fx_q64_64_from_double(-3.75);
    TEST(fx_q64_64_integer_part(x) == -4, "integer_part(-3.75) == -4");

    x = fx_q64_64_from_double(-3.0);
    TEST(fx_q64_64_integer_part(x) == -3, "integer_part(-3.0) == -3");

    /* fractional_part */
    x = fx_q64_64_from_double(0.5);
    TEST(fx_q64_64_fractional_part(x) == ((uint64_t)1 << 63), "fractional_part(0.5) == 2^63");

    x = fx_q64_64_from_double(0.75);
    TEST(fx_q64_64_fractional_part(x) == ((uint64_t)3 << 62), "fractional_part(0.75) == 3*2^62");
}

/* ============================================================================
 *  精度验证
 * ============================================================================ */

static void test_precision(void)
{
    printf("=== Q64.64 Precision ===\n");

    /* 1e9 * 1e9 via Q64.64 vs double */
    fx_q64_64 a = fx_q64_64_from_double(1e9);
    fx_q64_64 b = fx_q64_64_from_double(1e9);
    fx_q64_64 r = fx_q64_64_mul(a, b);

    double fx_result = fx_q64_64_to_double(r);
    double dbl_result = 1e9 * 1e9;  /* = 1e18 */

    /* Both should be close to 1e18 */
    TEST_FLOAT_EQ(fx_result, dbl_result, 1e6);

    /* Small fractional values */
    a = fx_q64_64_from_double(0.1);
    b = fx_q64_64_from_double(0.2);
    r = fx_q64_64_add(a, b);
    /* 0.1 + 0.2 in fixed-point should be very close to 0.3 */
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 0.3, 1e-15);

    /* Multiplication of small fractions */
    a = fx_q64_64_from_double(0.001);
    b = fx_q64_64_from_double(0.002);
    r = fx_q64_64_mul(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 0.000002, 1e-12);

    /* Division precision */
    a = fx_q64_64_from_double(1.0);
    b = fx_q64_64_from_double(7.0);
    r = fx_q64_64_div(a, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(r), 1.0 / 7.0, 1e-6);

    /* Chain: (a * b) / b ≈ a */
    a = fx_q64_64_from_double(123.456789);
    b = fx_q64_64_from_double(3.14159);
    fx_q64_64 product = fx_q64_64_mul(a, b);
    fx_q64_64 quotient = fx_q64_64_div(product, b);
    TEST_FLOAT_EQ(fx_q64_64_to_double(quotient), 123.456789, 1e-3);
}

/* ============================================================================
 *  饱和运算
 * ============================================================================ */

static void test_saturating(void)
{
    printf("=== Q64.64 Saturating ===\n");

    /* div_sat by zero (only test in Release mode; assert fires in Debug) */
#if !FX_DEBUG
    fx_q64_64 a = fx_q64_64_from_double(1.0);
    fx_q64_64 b = FX_Q64_64_ZERO;
    fx_q64_64 r = fx_q64_64_div_sat(a, b);
    TEST(r.hi == INT64_MAX && r.lo == UINT64_MAX, "div_sat(+1, 0) == MAX");

    a = fx_q64_64_from_double(-1.0);
    r = fx_q64_64_div_sat(a, b);
    TEST(r.hi == INT64_MIN && r.lo == 0, "div_sat(-1, 0) == MIN");

    a = FX_Q64_64_ZERO;
    r = fx_q64_64_div_sat(a, b);
    TEST(r.hi == 0 && r.lo == 0, "div_sat(0, 0) == 0");
#else
    fx_q64_64 a, b, r;
    printf("  (skipping div_sat-by-zero: assert fires in Debug mode)\n");
#endif

    /* mul_sat: overflow detection */
    a = fx_q64_64_from_raw(INT64_MAX / 2, 0);
    b = fx_q64_64_from_raw(3, 0);
    r = fx_q64_64_mul_sat(a, b);
    TEST(r.hi == INT64_MAX, "mul_sat overflows to MAX");

    a = fx_q64_64_from_raw(INT64_MIN / 2, 0);
    b = fx_q64_64_from_raw(3, 0);
    r = fx_q64_64_mul_sat(a, b);
    TEST(r.hi == INT64_MIN, "mul_sat underflows to MIN");
}

/* ============================================================================
 *  neg_sat 边界测试
 * ============================================================================ */

static void test_neg_sat_boundary(void)
{
    printf("=== Q64.64 neg_sat Boundary ===\n");

    /* neg_sat(MIN) should return MAX (not wrap around) */
    fx_q64_64 min_val = FX_Q64_64_MIN;
    fx_q64_64 r = fx_q64_64_neg_sat(min_val);
    TEST(r.hi == INT64_MAX && r.lo == UINT64_MAX,
         "neg_sat(MIN) should return MAX");

    /* neg_sat(MAX) should return -MAX = {INT64_MIN, 1} */
    fx_q64_64 max_val = FX_Q64_64_MAX;
    r = fx_q64_64_neg_sat(max_val);
    TEST(r.hi == INT64_MIN && r.lo == 1,
         "neg_sat(MAX) should return -MAX");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main(void)
{
    printf("=== Q64.64 C API Tests ===\n\n");

    test_construction();
    test_constants();
    test_add_sub();
    test_mul();
    test_div();
    test_comparison();
    test_q16_conversion();
    test_bitops();
    test_precision();
    test_saturating();
    test_neg_sat_boundary();

    printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
