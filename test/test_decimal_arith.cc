/**
 * @file test_decimal_arith.cc
 * @brief decimal template — arithmetic operator tests
 */

#include "fx/decimal/decimal.hpp"
#include "testfx.h"

using namespace fx;

/* ============================================================================
 *  Addition
 * ============================================================================ */

static void test_addition()
{
    std::printf("=== Addition ===\n");

    // Basic
    dec9_2 a = dec9_2::from_raw(300);  // 3.00
    dec9_2 b = dec9_2::from_raw(200);  // 2.00
    dec9_2 r = a + b;
    TEST(r.raw() == 500, "3.00 + 2.00 = 5.00");

    // Commutativity
    dec9_2 r2 = b + a;
    TEST(r2.raw() == 500, "2.00 + 3.00 = 5.00 (commutative)");
    TEST(r == r2, "a+b == b+a");

    // Zero identity
    dec9_2 zero = dec9_2::from_raw(0);
    dec9_2 r3 = a + zero;
    TEST(r3.raw() == 300, "3.00 + 0 = 3.00");

    dec9_2 r4 = zero + a;
    TEST(r4.raw() == 300, "0 + 3.00 = 3.00");

    // Negative operands
    dec9_2 c = dec9_2::from_raw(-200); // -2.00
    dec9_2 r5 = a + c;
    TEST(r5.raw() == 100, "3.00 + (-2.00) = 1.00");

    dec9_2 r6 = c + c;
    TEST(r6.raw() == -400, "-2.00 + (-2.00) = -4.00");

    // Large values (dec18_2)
    dec18_2 d = dec18_2::from_raw(100000000000LL); // 1000000000.00
    dec18_2 e = dec18_2::from_raw(200000000000LL); // 2000000000.00
    dec18_2 r7 = d + e;
    TEST(r7.raw() == 300000000000LL, "dec18_2 addition");
}

/* ============================================================================
 *  Subtraction
 * ============================================================================ */

static void test_subtraction()
{
    std::printf("=== Subtraction ===\n");

    // Basic
    dec9_2 a = dec9_2::from_raw(500);  // 5.00
    dec9_2 b = dec9_2::from_raw(300);  // 3.00
    dec9_2 r = a - b;
    TEST(r.raw() == 200, "5.00 - 3.00 = 2.00");

    // Self-subtraction = 0
    dec9_2 r2 = a - a;
    TEST(r2.raw() == 0, "5.00 - 5.00 = 0");

    // Negative result
    dec9_2 r3 = b - a;
    TEST(r3.raw() == -200, "3.00 - 5.00 = -2.00");

    // Subtract negative
    dec9_2 c = dec9_2::from_raw(-300); // -3.00
    dec9_2 r4 = a - c;
    TEST(r4.raw() == 800, "5.00 - (-3.00) = 8.00");

    // Subtract zero
    dec9_2 zero = dec9_2::from_raw(0);
    dec9_2 r5 = a - zero;
    TEST(r5.raw() == 500, "5.00 - 0 = 5.00");

    // dec18_2
    dec18_2 d = dec18_2::from_raw(300000000000LL);
    dec18_2 e = dec18_2::from_raw(100000000000LL);
    dec18_2 r6 = d - e;
    TEST(r6.raw() == 200000000000LL, "dec18_2 subtraction");
}

/* ============================================================================
 *  Multiplication
 * ============================================================================ */

static void test_multiplication()
{
    std::printf("=== Multiplication ===\n");

    // Basic: 2.50 * 3.00 = 7.50
    dec9_2 a = dec9_2::from_raw(250);  // 2.50
    dec9_2 b = dec9_2::from_raw(300);  // 3.00
    dec9_2 r = a * b;
    TEST(r.raw() == 750, "2.50 * 3.00 = 7.50");

    // By zero = 0
    dec9_2 zero = dec9_2::from_raw(0);
    dec9_2 r2 = a * zero;
    TEST(r2.raw() == 0, "2.50 * 0 = 0");

    // By one = identity
    dec9_2 one = dec9_2::from_raw(100); // 1.00
    dec9_2 r3 = a * one;
    TEST(r3.raw() == 250, "2.50 * 1.00 = 2.50");

    // Negative * positive
    dec9_2 neg = dec9_2::from_raw(-200); // -2.00
    dec9_2 pos = dec9_2::from_raw(300);  //  3.00
    dec9_2 r4 = neg * pos;
    TEST(r4.raw() == -600, "-2.00 * 3.00 = -6.00");

    // Negative * negative
    dec9_2 r5 = neg * neg;
    TEST(r5.raw() == 400, "-2.00 * -2.00 = 4.00");

    // Multiplication rounding: 1.05 * 1.05 = 1.10 (HALF_UP, Scale=2)
    // raw(105) * raw(105) = 11025, / 100 = 110.25, round HALF_UP -> 110
    dec9_2 c = dec9_2::from_raw(105);  // 1.05
    dec9_2 d = dec9_2::from_raw(105);  // 1.05
    dec9_2 r6 = c * d;
    TEST(r6.raw() == 110, "1.05 * 1.05 = 1.10 (HALF_UP)");

    // dec18_2 multiplication
    dec18_2 e = dec18_2::from_raw(100000); // 1000.00
    dec18_2 f = dec18_2::from_raw(200000); // 2000.00
    dec18_2 r7 = e * f;
    TEST(r7.raw() == 200000000LL, "dec18_2 1000 * 2000 = 2000000");

    // dec9_4: 1.0000 * 1.0000 = 1.0000
    dec9_4 g = dec9_4::from_raw(10000);
    dec9_4 h = dec9_4::from_raw(10000);
    dec9_4 r8 = g * h;
    TEST(r8.raw() == 10000, "dec9_4 1.0000 * 1.0000 = 1.0000");

    // Small multiplication: 0.01 * 0.01 = 0.00 (dec9_2, rounds down)
    dec9_2 i = dec9_2::from_raw(1); // 0.01
    dec9_2 j = dec9_2::from_raw(1); // 0.01
    dec9_2 r9 = i * j;
    TEST(r9.raw() == 0, "0.01 * 0.01 = 0.00 (truncates)");
}

/* ============================================================================
 *  Division
 * ============================================================================ */

static void test_division()
{
    std::printf("=== Division ===\n");

    // Basic: 7.50 / 3.00 = 2.50
    dec9_2 a = dec9_2::from_raw(750);  // 7.50
    dec9_2 b = dec9_2::from_raw(300);  // 3.00
    dec9_2 r = a / b;
    TEST(r.raw() == 250, "7.50 / 3.00 = 2.50");

    // By one = identity
    dec9_2 one = dec9_2::from_raw(100);
    dec9_2 r2 = a / one;
    TEST(r2.raw() == 750, "7.50 / 1.00 = 7.50");

    // Division rounding: 1.00 / 3.00 = 0.33 (HALF_UP)
    // raw(100) * 100 / 300 = 10000/300 = 33.33 -> 33
    dec9_2 c = dec9_2::from_raw(100);  // 1.00
    dec9_2 d = dec9_2::from_raw(300);  // 3.00
    dec9_2 r3 = c / d;
    TEST(r3.raw() == 33, "1.00 / 3.00 = 0.33");

    // Negative division
    dec9_2 neg = dec9_2::from_raw(-750);
    dec9_2 r4 = neg / b;
    TEST(r4.raw() == -250, "-7.50 / 3.00 = -2.50");

    dec9_2 r5 = a / dec9_2::from_raw(-300);
    TEST(r5.raw() == -250, "7.50 / -3.00 = -2.50");

    // Negative / negative = positive
    dec9_2 r6 = neg / dec9_2::from_raw(-300);
    TEST(r6.raw() == 250, "-7.50 / -3.00 = 2.50");

    // Exact division
    dec9_2 e = dec9_2::from_raw(600);  // 6.00
    dec9_2 f = dec9_2::from_raw(200);  // 2.00
    dec9_2 r7 = e / f;
    TEST(r7.raw() == 300, "6.00 / 2.00 = 3.00");

    // dec18_2 division
    dec18_2 g = dec18_2::from_raw(750000000000LL);
    dec18_2 h = dec18_2::from_raw(300000000000LL);
    dec18_2 r8 = g / h;
    TEST(r8.raw() == 250, "dec18_2 7500000000 / 3000000000 = 2.50");
}

/* ============================================================================
 *  Division by zero
 * ============================================================================ */

static void test_division_by_zero()
{
    std::printf("=== Division by zero ===\n");

#if !FX_DEBUG
    dec9_2 zero = dec9_2::from_raw(0);

    // Positive / 0 -> max_raw
    dec9_2 a = dec9_2::from_raw(500);
    dec9_2 r = a / zero;
    TEST(r.raw() == 999999999, "5.00 / 0 = max_raw");

    // Negative / 0 -> min_raw
    dec9_2 b = dec9_2::from_raw(-500);
    dec9_2 r2 = b / zero;
    TEST(r2.raw() == -999999999, "-5.00 / 0 = min_raw");

    // 0 / 0 -> 0
    dec9_2 r3 = zero / zero;
    TEST(r3.raw() == 0, "0 / 0 = 0");
#else
    std::printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif
}

/* ============================================================================
 *  Unary negation
 * ============================================================================ */

static void test_unary_negation()
{
    std::printf("=== Unary negation ===\n");

    // Positive -> negative
    dec9_2 a = dec9_2::from_raw(300);
    dec9_2 r = -a;
    TEST(r.raw() == -300, "-3.00 = -3.00");

    // Negative -> positive
    dec9_2 b = dec9_2::from_raw(-300);
    dec9_2 r2 = -b;
    TEST(r2.raw() == 300, "-(-3.00) = 3.00");

    // Zero -> zero
    dec9_2 zero = dec9_2::from_raw(0);
    dec9_2 r3 = -zero;
    TEST(r3.raw() == 0, "-0 = 0");

    // Double negation
    dec9_2 r4 = -(-a);
    TEST(r4.raw() == 300, "-(-3.00) = 3.00");

#if !FX_DEBUG
    // -min_raw saturates to max_raw
    dec9_2 min_val = dec9_2::from_raw(-999999999);
    dec9_2 r5 = -min_val;
    TEST(r5.raw() == 999999999, "-min_raw = max_raw (saturation)");
#else
    std::printf("  (skipping -min_raw: assert fires in Debug mode)\n");
#endif
}

/* ============================================================================
 *  Compound assignment operators
 * ============================================================================ */

static void test_compound_assignment()
{
    std::printf("=== Compound assignment ===\n");

    // +=
    dec9_2 a = dec9_2::from_raw(300);  // 3.00
    a += dec9_2::from_raw(200);         // + 2.00
    TEST(a.raw() == 500, "3.00 += 2.00 = 5.00");

    // -=
    dec9_2 b = dec9_2::from_raw(500);
    b -= dec9_2::from_raw(200);
    TEST(b.raw() == 300, "5.00 -= 2.00 = 3.00");

    // *=
    dec9_2 c = dec9_2::from_raw(250);  // 2.50
    c *= dec9_2::from_raw(300);         // * 3.00
    TEST(c.raw() == 750, "2.50 *= 3.00 = 7.50");

    // /=
    dec9_2 d = dec9_2::from_raw(750);  // 7.50
    d /= dec9_2::from_raw(300);         // / 3.00
    TEST(d.raw() == 250, "7.50 /= 3.00 = 2.50");

    // Verify compound produces same as non-compound
    dec9_2 x = dec9_2::from_raw(100);
    dec9_2 y = dec9_2::from_raw(200);

    dec9_2 r1 = x + y;
    dec9_2 r2 = x; r2 += y;
    TEST(r1 == r2, "x + y == x += y");

    r1 = x - y;
    r2 = x; r2 -= y;
    TEST(r1 == r2, "x - y == x -= y");

    r1 = x * y;
    r2 = x; r2 *= y;
    TEST(r1 == r2, "x * y == x *= y");

    r1 = x / y;
    r2 = x; r2 /= y;
    TEST(r1 == r2, "x / y == x /= y");
}

/* ============================================================================
 *  dec9_2 vs dec18_2 arithmetic (int32 vs int64 storage)
 * ============================================================================ */

static void test_dec9_2_arithmetic()
{
    std::printf("=== dec9_2 arithmetic (int32 storage) ===\n");

    dec9_2 a = dec9_2::from_int(12);
    dec9_2 b = dec9_2::from_int(5);

    dec9_2 sum = a + b;
    TEST_FLOAT_EQ(sum.to_double(), 17.0, 1e-10);

    dec9_2 diff = a - b;
    TEST_FLOAT_EQ(diff.to_double(), 7.0, 1e-10);

    dec9_2 prod = a * b;
    TEST_FLOAT_EQ(prod.to_double(), 60.0, 1e-10);

    dec9_2 quot = a / b;
    TEST_FLOAT_EQ(quot.to_double(), 2.4, 0.005);
}

static void test_dec18_2_arithmetic()
{
    std::printf("=== dec18_2 arithmetic (int64 storage) ===\n");

    dec18_2 a = dec18_2::from_int(1234567890LL);
    dec18_2 b = dec18_2::from_int(2);

    dec18_2 sum = a + b;
    TEST_FLOAT_EQ(sum.to_double(), 1234567892.0, 1e-10);

    dec18_2 diff = a - b;
    TEST_FLOAT_EQ(diff.to_double(), 1234567888.0, 1e-10);

    dec18_2 prod = a * b;
    TEST_FLOAT_EQ(prod.to_double(), 2469135780.0, 1e-10);

    dec18_2 quot = a / b;
    TEST_FLOAT_EQ(quot.to_double(), 617283945.0, 1e-10);
}

/* ============================================================================
 *  Multiplication rounding (HALF_UP, Scale=2)
 * ============================================================================ */

static void test_multiplication_rounding()
{
    std::printf("=== Multiplication rounding ===\n");

    // 1.05 * 1.05 = 1.10 (raw: 105*105=11025, /100=110.25, round to 110)
    dec9_2 a = dec9_2::from_raw(105);
    dec9_2 b = dec9_2::from_raw(105);
    dec9_2 r = a * b;
    TEST(r.raw() == 110, "1.05 * 1.05 = 1.10");

    // 1.15 * 1.15 = 1.32 (raw: 115*115=13225, /100=132.25, round to 132)
    dec9_2 c = dec9_2::from_raw(115);
    dec9_2 d = dec9_2::from_raw(115);
    dec9_2 r2 = c * d;
    TEST(r2.raw() == 132, "1.15 * 1.15 = 1.32");

    // Exact: 2.00 * 3.00 = 6.00
    dec9_2 e = dec9_2::from_raw(200);
    dec9_2 f = dec9_2::from_raw(300);
    dec9_2 r3 = e * f;
    TEST(r3.raw() == 600, "2.00 * 3.00 = 6.00");

    // Rounding up: 1.45 * 1.00 = 1.45 (exact, no rounding)
    dec9_2 g = dec9_2::from_raw(145);
    dec9_2 h = dec9_2::from_raw(100);
    dec9_2 r4 = g * h;
    TEST(r4.raw() == 145, "1.45 * 1.00 = 1.45");

    // 0.55 * 0.55 = 0.30 (raw: 55*55=3025, /100=30.25, round to 30)
    dec9_2 i = dec9_2::from_raw(55);
    dec9_2 j = dec9_2::from_raw(55);
    dec9_2 r5 = i * j;
    TEST(r5.raw() == 30, "0.55 * 0.55 = 0.30");
}

/* ============================================================================
 *  Division rounding (HALF_UP, Scale=2)
 * ============================================================================ */

static void test_division_rounding()
{
    std::printf("=== Division rounding ===\n");

    // 1.00 / 3.00 = 0.33 (raw: 100*100/300=33.33, round to 33)
    dec9_2 a = dec9_2::from_raw(100);
    dec9_2 b = dec9_2::from_raw(300);
    dec9_2 r = a / b;
    TEST(r.raw() == 33, "1.00 / 3.00 = 0.33");

    // 10.00 / 3.00 = 3.33 (raw: 1000*100/300=333.33, round to 333)
    dec9_2 c = dec9_2::from_raw(1000);
    dec9_2 r2 = c / b;
    TEST(r2.raw() == 333, "10.00 / 3.00 = 3.33");

    // 1.00 / 6.00 = 0.17 (raw: 100*100/600=16.67, round to 17)
    dec9_2 d = dec9_2::from_raw(600);
    dec9_2 r3 = a / d;
    TEST(r3.raw() == 17, "1.00 / 6.00 = 0.17");

    // Exact: 6.00 / 2.00 = 3.00
    dec9_2 e = dec9_2::from_raw(600);
    dec9_2 f = dec9_2::from_raw(200);
    dec9_2 r4 = e / f;
    TEST(r4.raw() == 300, "6.00 / 2.00 = 3.00");

    // 1.00 / 7.00 = 0.14 (raw: 100*100/700=14.28, round to 14)
    dec9_2 g = dec9_2::from_raw(700);
    dec9_2 r5 = a / g;
    TEST(r5.raw() == 14, "1.00 / 7.00 = 0.14");

    // 2.00 / 3.00 = 0.67 (raw: 200*100/300=66.67, round to 67)
    dec9_2 h = dec9_2::from_raw(200);
    dec9_2 r6 = h / b;
    TEST(r6.raw() == 67, "2.00 / 3.00 = 0.67");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== test_decimal_arith ===\n\n");

    test_addition();
    test_subtraction();
    test_multiplication();
    test_division();
    test_division_by_zero();
    test_unary_negation();
    test_compound_assignment();
    test_dec9_2_arithmetic();
    test_dec18_2_arithmetic();
    test_multiplication_rounding();
    test_division_rounding();

    std::printf("\nResults: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
