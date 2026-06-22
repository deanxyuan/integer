/**
 * @file test_decimal_basic.cc
 * @brief decimal template — construction, conversion, comparison, query tests
 */

#include "fx/decimal/decimal.hpp"
#include "testfx.h"
#include <cstdint>
#include <limits>

using namespace fx;

/* ============================================================================
 *  from_raw
 * ============================================================================ */

static void test_from_raw()
{
    std::printf("=== from_raw ===\n");

    // dec9_2: raw=100 -> 1.00
    dec9_2 a = dec9_2::from_raw(100);
    TEST(a.raw() == 100, "dec9_2 from_raw(100).raw() == 100");
    TEST_FLOAT_EQ(a.to_double(), 1.0, 1e-10);

    // dec9_2: raw=0 -> 0.00
    dec9_2 b = dec9_2::from_raw(0);
    TEST(b.raw() == 0, "dec9_2 from_raw(0).raw() == 0");

    // dec9_2: raw=-100 -> -1.00
    dec9_2 c = dec9_2::from_raw(-100);
    TEST(c.raw() == -100, "dec9_2 from_raw(-100).raw() == -100");
    TEST_FLOAT_EQ(c.to_double(), -1.0, 1e-10);

    // dec18_4: raw=10000 -> 1.0000
    dec18_4 d = dec18_4::from_raw(10000);
    TEST(d.raw() == 10000, "dec18_4 from_raw(10000).raw() == 10000");
    TEST_FLOAT_EQ(d.to_double(), 1.0, 1e-10);

    // Large raw value
    dec9_2 e = dec9_2::from_raw(999999999);
    TEST(e.raw() == 999999999, "dec9_2 from_raw(max_raw)");
}

/* ============================================================================
 *  from_int
 * ============================================================================ */

static void test_from_int()
{
    std::printf("=== from_int ===\n");

    // Zero
    dec9_2 z = dec9_2::from_int(0);
    TEST(z.raw() == 0, "from_int(0) == 0");

    // Positive
    dec9_2 a = dec9_2::from_int(42);
    TEST(a.raw() == 4200, "from_int(42).raw() == 4200");
    TEST_FLOAT_EQ(a.to_double(), 42.0, 1e-10);

    // Negative
    dec9_2 b = dec9_2::from_int(-7);
    TEST(b.raw() == -700, "from_int(-7).raw() == -700");
    TEST_FLOAT_EQ(b.to_double(), -7.0, 1e-10);

    // Overflow: from_int saturates to max_raw
    // dec9_2 max_raw = 999999999, scale_factor = 100
    // from_int(100000000) -> 100000000 * 100 = 10000000000 > 999999999
    dec9_2 c = dec9_2::from_int(100000000);
    TEST(c.raw() == 999999999, "from_int(100000000) saturates to max_raw");

    // Negative overflow: saturates to min_raw
    dec9_2 d = dec9_2::from_int(-100000000);
    TEST(d.raw() == -999999999, "from_int(-100000000) saturates to min_raw");

    // Explicit int constructor: decimal<18,2> x(42) should give 42.00
    dec18_2 e(42);
    TEST(e.raw() == 4200, "dec18_2(42).raw() == 4200");
    TEST_FLOAT_EQ(e.to_double(), 42.0, 1e-10);

    // dec18_2 negative constructor
    dec18_2 f(-5);
    TEST(f.raw() == -500, "dec18_2(-5).raw() == -500");
}

/* ============================================================================
 *  from_float / from_double
 * ============================================================================ */

static void test_from_float()
{
    std::printf("=== from_float ===\n");

    // Zero
    dec9_2 z = dec9_2::from_float(0.0f);
    TEST(z.raw() == 0, "from_float(0.0) == 0");

    // Positive
    dec9_2 a = dec9_2::from_float(3.14f);
    TEST(a.raw() == 314, "from_float(3.14).raw() == 314");
    TEST_FLOAT_EQ(a.to_double(), 3.14, 0.005);

    // Negative
    dec9_2 b = dec9_2::from_float(-2.5f);
    TEST(b.raw() == -250, "from_float(-2.5).raw() == -250");

    // NaN -> 0
    dec9_2 c = dec9_2::from_float(std::nanf(""));
    // NaN comparisons are always false; check raw==0
    TEST(c.raw() == 0, "from_float(NaN) == 0");

    // +Inf -> max_raw
    dec9_2 d = dec9_2::from_float(std::numeric_limits<float>::infinity());
    TEST(d.raw() == 999999999, "from_float(+Inf) == max_raw");

    // -Inf -> min_raw
    dec9_2 e = dec9_2::from_float(-std::numeric_limits<float>::infinity());
    TEST(e.raw() == -999999999, "from_float(-Inf) == min_raw");

    // Overflow -> saturation
    dec9_2 f = dec9_2::from_float(99999999.0f);
    TEST(f.raw() == 999999999, "from_float(large) saturates to max_raw");

    dec9_2 g = dec9_2::from_float(-99999999.0f);
    TEST(g.raw() == -999999999, "from_float(-large) saturates to min_raw");
}

static void test_from_double()
{
    std::printf("=== from_double ===\n");

    // Zero
    dec9_2 z = dec9_2::from_double(0.0);
    TEST(z.raw() == 0, "from_double(0.0) == 0");

    // Positive
    dec9_2 a = dec9_2::from_double(3.14);
    TEST(a.raw() == 314, "from_double(3.14).raw() == 314");

    // Negative
    dec9_2 b = dec9_2::from_double(-2.5);
    TEST(b.raw() == -250, "from_double(-2.5).raw() == -250");

    // NaN -> 0
    dec9_2 c = dec9_2::from_double(std::nan(""));
    TEST(c.raw() == 0, "from_double(NaN) == 0");

    // +Inf -> max_raw
    dec9_2 d = dec9_2::from_double(std::numeric_limits<double>::infinity());
    TEST(d.raw() == 999999999, "from_double(+Inf) == max_raw");

    // -Inf -> min_raw
    dec9_2 e = dec9_2::from_double(-std::numeric_limits<double>::infinity());
    TEST(e.raw() == -999999999, "from_double(-Inf) == min_raw");

    // Overflow -> saturation
    dec9_2 f = dec9_2::from_double(99999999.0);
    TEST(f.raw() == 999999999, "from_double(large) saturates to max_raw");

    // dec18_2 from_double (use .25 which is exact in binary)
    dec18_2 g = dec18_2::from_double(1234567890.25);
    TEST(g.raw() == 123456789025LL, "dec18_2 from_double(1234567890.25)");
}

/* ============================================================================
 *  to_float / to_double
 * ============================================================================ */

static void test_to_float()
{
    std::printf("=== to_float ===\n");

    dec9_2 a = dec9_2::from_raw(314);
    TEST_FLOAT_EQ(a.to_float(), 3.14f, 0.005f);

    dec9_2 b = dec9_2::from_raw(0);
    TEST_FLOAT_EQ(b.to_float(), 0.0f, 1e-10f);

    dec9_2 c = dec9_2::from_raw(-250);
    TEST_FLOAT_EQ(c.to_float(), -2.5f, 1e-6f);

    // Large value
    dec9_2 d = dec9_2::from_raw(999999999);
    TEST_FLOAT_EQ(d.to_float(), 9999999.99f, 1.0f);
}

static void test_to_double()
{
    std::printf("=== to_double ===\n");

    dec9_2 a = dec9_2::from_raw(314);
    TEST_FLOAT_EQ(a.to_double(), 3.14, 1e-10);

    dec9_2 b = dec9_2::from_raw(0);
    TEST_FLOAT_EQ(b.to_double(), 0.0, 1e-10);

    dec9_2 c = dec9_2::from_raw(-250);
    TEST_FLOAT_EQ(c.to_double(), -2.5, 1e-10);

    dec18_4 d = dec18_4::from_raw(12345678);
    TEST_FLOAT_EQ(d.to_double(), 1234.5678, 1e-6);
}

/* ============================================================================
 *  to_int
 * ============================================================================ */

static void test_to_int()
{
    std::printf("=== to_int ===\n");

    // Truncation toward zero: positive
    dec9_2 a = dec9_2::from_raw(375);  // 3.75
    TEST(a.to_int() == 3, "to_int(3.75) == 3");

    // Truncation toward zero: negative
    dec9_2 b = dec9_2::from_raw(-375); // -3.75
    TEST(b.to_int() == -3, "to_int(-3.75) == -3");

    // Exact integer
    dec9_2 c = dec9_2::from_raw(500);  // 5.00
    TEST(c.to_int() == 5, "to_int(5.00) == 5");

    // Zero
    dec9_2 d = dec9_2::from_raw(0);
    TEST(d.to_int() == 0, "to_int(0) == 0");

    // Just below integer boundary
    dec9_2 e = dec9_2::from_raw(99);   // 0.99
    TEST(e.to_int() == 0, "to_int(0.99) == 0");

    // Just below negative integer boundary
    dec9_2 f = dec9_2::from_raw(-99);  // -0.99
    TEST(f.to_int() == 0, "to_int(-0.99) == 0");

    // Large positive
    dec9_2 g = dec9_2::from_raw(123456789); // 1234567.89
    TEST(g.to_int() == 1234567, "to_int(1234567.89) == 1234567");

    // dec18_2
    dec18_2 h = dec18_2::from_raw(123456789012LL); // 1234567890.12
    TEST(h.to_int() == 1234567890LL, "dec18_2 to_int(1234567890.12) == 1234567890");
}

/* ============================================================================
 *  integer_part / fractional_part
 * ============================================================================ */

static void test_integer_part()
{
    std::printf("=== integer_part ===\n");

    // Positive
    dec9_2 a = dec9_2::from_raw(12345); // 123.45
    TEST(a.integer_part() == 123, "integer_part(123.45) == 123");

    // Negative: truncates toward zero (not floor)
    dec9_2 b = dec9_2::from_raw(-12345); // -123.45
    TEST(b.integer_part() == -123, "integer_part(-123.45) == -123");

    // Zero
    dec9_2 c = dec9_2::from_raw(0);
    TEST(c.integer_part() == 0, "integer_part(0) == 0");

    // Exact integer
    dec9_2 d = dec9_2::from_raw(500); // 5.00
    TEST(d.integer_part() == 5, "integer_part(5.00) == 5");

    // Sub-integer
    dec9_2 e = dec9_2::from_raw(42); // 0.42
    TEST(e.integer_part() == 0, "integer_part(0.42) == 0");
}

static void test_fractional_part()
{
    std::printf("=== fractional_part ===\n");

    // Positive
    dec9_2 a = dec9_2::from_raw(12345); // 123.45
    TEST(a.fractional_part() == 45, "fractional_part(123.45) == 45");

    // Negative: keeps sign
    dec9_2 b = dec9_2::from_raw(-12345); // -123.45
    TEST(b.fractional_part() == -45, "fractional_part(-123.45) == -45");

    // Zero
    dec9_2 c = dec9_2::from_raw(0);
    TEST(c.fractional_part() == 0, "fractional_part(0) == 0");

    // Exact integer
    dec9_2 d = dec9_2::from_raw(500); // 5.00
    TEST(d.fractional_part() == 0, "fractional_part(5.00) == 0");

    // Sub-integer
    dec9_2 e = dec9_2::from_raw(42); // 0.42
    TEST(e.fractional_part() == 42, "fractional_part(0.42) == 42");

    // dec9_4: scale=4
    dec9_4 f = dec9_4::from_raw(1234567); // 123.4567
    TEST(f.fractional_part() == 4567, "dec9_4 fractional_part(123.4567) == 4567");
}

/* ============================================================================
 *  raw()
 * ============================================================================ */

static void test_raw_accessor()
{
    std::printf("=== raw() ===\n");

    dec9_2 a = dec9_2::from_raw(12345);
    TEST(a.raw() == 12345, "raw() returns stored value");

    dec9_2 b = dec9_2::from_raw(-9999);
    TEST(b.raw() == -9999, "raw() returns negative stored value");

    dec9_2 c = dec9_2::from_raw(0);
    TEST(c.raw() == 0, "raw() returns 0 for zero");

    // Different precision/scale types
    dec18_8 d = dec18_8::from_raw(100000000);
    TEST(d.raw() == 100000000, "dec18_8 raw()");
}

/* ============================================================================
 *  Comparison operators
 * ============================================================================ */

static void test_comparison()
{
    std::printf("=== Comparison ===\n");

    dec9_2 a = dec9_2::from_raw(300);  // 3.00
    dec9_2 b = dec9_2::from_raw(500);  // 5.00
    dec9_2 c = dec9_2::from_raw(300);  // 3.00

    // ==
    TEST(a == c, "3.00 == 3.00");
    TEST(!(a == b), "!(3.00 == 5.00)");

    // !=
    TEST(a != b, "3.00 != 5.00");
    TEST(!(a != c), "!(3.00 != 3.00)");

    // <
    TEST(a < b, "3.00 < 5.00");
    TEST(!(b < a), "!(5.00 < 3.00)");
    TEST(!(a < c), "!(3.00 < 3.00)");

    // <=
    TEST(a <= b, "3.00 <= 5.00");
    TEST(a <= c, "3.00 <= 3.00");
    TEST(!(b <= a), "!(5.00 <= 3.00)");

    // >
    TEST(b > a, "5.00 > 3.00");
    TEST(!(a > b), "!(3.00 > 5.00)");
    TEST(!(a > c), "!(3.00 > 3.00)");

    // >=
    TEST(b >= a, "5.00 >= 3.00");
    TEST(a >= c, "3.00 >= 3.00");
    TEST(!(a >= b), "!(3.00 >= 5.00)");

    // Negative comparisons
    dec9_2 d = dec9_2::from_raw(-500); // -5.00
    dec9_2 e = dec9_2::from_raw(-300); // -3.00
    TEST(d < e, "-5.00 < -3.00");
    TEST(e > d, "-3.00 > -5.00");

    // Cross zero
    dec9_2 zero = dec9_2::from_raw(0);
    TEST(d < zero, "-5.00 < 0");
    TEST(zero < a, "0 < 3.00");
}

/* ============================================================================
 *  Query methods
 * ============================================================================ */

static void test_is_zero()
{
    std::printf("=== is_zero ===\n");

    dec9_2 z = dec9_2::from_raw(0);
    TEST(z.is_zero(), "0 is_zero");

    dec9_2 p = dec9_2::from_raw(1);
    TEST(!p.is_zero(), "1 is not zero");

    dec9_2 n = dec9_2::from_raw(-1);
    TEST(!n.is_zero(), "-1 is not zero");
}

static void test_is_positive()
{
    std::printf("=== is_positive ===\n");

    dec9_2 z = dec9_2::from_raw(0);
    TEST(!z.is_positive(), "0 is not positive");

    dec9_2 p = dec9_2::from_raw(1);
    TEST(p.is_positive(), "1 is positive");

    dec9_2 n = dec9_2::from_raw(-1);
    TEST(!n.is_positive(), "-1 is not positive");
}

static void test_is_negative()
{
    std::printf("=== is_negative ===\n");

    dec9_2 z = dec9_2::from_raw(0);
    TEST(!z.is_negative(), "0 is not negative");

    dec9_2 p = dec9_2::from_raw(1);
    TEST(!p.is_negative(), "1 is not negative");

    dec9_2 n = dec9_2::from_raw(-1);
    TEST(n.is_negative(), "-1 is negative");
}

/* ============================================================================
 *  Default constructor and explicit int constructor
 * ============================================================================ */

static void test_constructors()
{
    std::printf("=== Constructors ===\n");

    // Default constructor: zero
    dec9_2 a;
    TEST(a.raw() == 0, "default dec9_2 is zero");
    TEST(a.is_zero(), "default dec9_2 is_zero");

    dec18_4 b;
    TEST(b.raw() == 0, "default dec18_4 is zero");

    // Explicit int constructor
    dec9_2 c(42);
    TEST(c.raw() == 4200, "dec9_2(42).raw() == 4200");
    TEST_FLOAT_EQ(c.to_double(), 42.0, 1e-10);

    dec18_2 d(42);
    TEST(d.raw() == 4200, "dec18_2(42).raw() == 4200");
    TEST_FLOAT_EQ(d.to_double(), 42.0, 1e-10);

    // Negative int constructor
    dec9_2 e(-10);
    TEST(e.raw() == -1000, "dec9_2(-10).raw() == -1000");

    // Zero int constructor
    dec9_2 f(0);
    TEST(f.raw() == 0, "dec9_2(0).raw() == 0");
}

/* ============================================================================
 *  Scale=0 test
 * ============================================================================ */

static void test_scale_zero()
{
    std::printf("=== Scale=0 ===\n");

    using dec_int = decimal<9, 0>;
    dec_int a = dec_int::from_int(42);
    TEST(a.raw() == 42, "scale=0 from_int(42).raw() == 42");
    TEST(a.to_int() == 42, "scale=0 to_int(42) == 42");
    TEST(a.integer_part() == 42, "scale=0 integer_part(42) == 42");
    TEST(a.fractional_part() == 0, "scale=0 fractional_part(42) == 0");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== test_decimal_basic ===\n\n");

    test_from_raw();
    test_from_int();
    test_from_float();
    test_from_double();
    test_to_float();
    test_to_double();
    test_to_int();
    test_integer_part();
    test_fractional_part();
    test_raw_accessor();
    test_comparison();
    test_is_zero();
    test_is_positive();
    test_is_negative();
    test_constructors();
    test_scale_zero();

    std::printf("\nResults: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
