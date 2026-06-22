/**
 * @file test_decimal_sat.cc
 * @brief decimal template — saturating arithmetic and edge case tests
 */

#include "fx/decimal/decimal.hpp"
#include "testfx.h"

using namespace fx;

// dec9_2: max_raw = 999999999, min_raw = -999999999
// scale_factor = 100

/* ============================================================================
 *  add_sat
 * ============================================================================ */

static void test_add_sat()
{
    std::printf("=== add_sat ===\n");

    // Normal addition
    dec9_2 a = dec9_2::from_raw(300);
    dec9_2 b = dec9_2::from_raw(200);
    dec9_2 r = a.add_sat(b);
    TEST(r.raw() == 500, "add_sat: 3.00 + 2.00 = 5.00");

    // Positive overflow -> max_raw
    dec9_2 c = dec9_2::from_raw(999999900);
    dec9_2 d = dec9_2::from_raw(200);
    r = c.add_sat(d);
    TEST(r.raw() == 999999999, "add_sat: positive overflow -> max_raw");

    // Large overflow
    dec9_2 e = dec9_2::from_raw(999999999);
    dec9_2 f = dec9_2::from_raw(999999999);
    r = e.add_sat(f);
    TEST(r.raw() == 999999999, "add_sat: max + max -> max_raw");

    // Negative overflow -> min_raw
    dec9_2 g = dec9_2::from_raw(-999999900);
    dec9_2 h = dec9_2::from_raw(-200);
    r = g.add_sat(h);
    TEST(r.raw() == -999999999, "add_sat: negative overflow -> min_raw");

    // Mixed sign (no overflow)
    dec9_2 i = dec9_2::from_raw(500);
    dec9_2 j = dec9_2::from_raw(-300);
    r = i.add_sat(j);
    TEST(r.raw() == 200, "add_sat: 5.00 + (-3.00) = 2.00");

    // Zero identity
    dec9_2 zero = dec9_2::from_raw(0);
    r = a.add_sat(zero);
    TEST(r.raw() == 300, "add_sat: 3.00 + 0 = 3.00");

    // dec18_2 overflow
    dec18_2 x = dec18_2::from_raw(999999999999999900LL);
    dec18_2 y = dec18_2::from_raw(200);
    dec18_2 r2 = x.add_sat(y);
    TEST(r2.raw() == 999999999999999999LL, "dec18_2 add_sat: overflow -> max_raw");
}

/* ============================================================================
 *  sub_sat
 * ============================================================================ */

static void test_sub_sat()
{
    std::printf("=== sub_sat ===\n");

    // Normal subtraction
    dec9_2 a = dec9_2::from_raw(500);
    dec9_2 b = dec9_2::from_raw(300);
    dec9_2 r = a.sub_sat(b);
    TEST(r.raw() == 200, "sub_sat: 5.00 - 3.00 = 2.00");

    // Positive overflow: large positive - large negative
    dec9_2 c = dec9_2::from_raw(999999900);
    dec9_2 d = dec9_2::from_raw(-200);
    r = c.sub_sat(d);
    TEST(r.raw() == 999999999, "sub_sat: positive overflow -> max_raw");

    // Negative overflow: large negative - large positive
    dec9_2 e = dec9_2::from_raw(-999999900);
    dec9_2 f = dec9_2::from_raw(200);
    r = e.sub_sat(f);
    TEST(r.raw() == -999999999, "sub_sat: negative overflow -> min_raw");

    // Self-subtraction = 0
    r = a.sub_sat(a);
    TEST(r.raw() == 0, "sub_sat: 5.00 - 5.00 = 0");

    // Subtract zero
    dec9_2 zero = dec9_2::from_raw(0);
    r = a.sub_sat(zero);
    TEST(r.raw() == 500, "sub_sat: 5.00 - 0 = 5.00");

    // Large overflow
    dec9_2 g = dec9_2::from_raw(999999999);
    dec9_2 h = dec9_2::from_raw(-999999999);
    r = g.sub_sat(h);
    TEST(r.raw() == 999999999, "sub_sat: max - (-max) -> max_raw");

    r = h.sub_sat(g);
    TEST(r.raw() == -999999999, "sub_sat: (-max) - max -> min_raw");
}

/* ============================================================================
 *  mul_sat
 * ============================================================================ */

static void test_mul_sat()
{
    std::printf("=== mul_sat ===\n");

    // Normal multiplication
    dec9_2 a = dec9_2::from_raw(250);  // 2.50
    dec9_2 b = dec9_2::from_raw(300);  // 3.00
    dec9_2 r = a.mul_sat(b);
    TEST(r.raw() == 750, "mul_sat: 2.50 * 3.00 = 7.50");

    // By zero = 0
    dec9_2 zero = dec9_2::from_raw(0);
    r = a.mul_sat(zero);
    TEST(r.raw() == 0, "mul_sat: 2.50 * 0 = 0");

    // By one = identity
    dec9_2 one = dec9_2::from_raw(100);
    r = a.mul_sat(one);
    TEST(r.raw() == 250, "mul_sat: 2.50 * 1.00 = 2.50");

    // Overflow -> saturation
    // Large raw values that would overflow when multiplied
    dec9_2 c = dec9_2::from_raw(999999999);
    dec9_2 d = dec9_2::from_raw(999999999);
    r = c.mul_sat(d);
    // The result should saturate
    TEST(r.raw() == 999999999, "mul_sat: max * max -> max_raw");

    // Negative overflow
    dec9_2 e = dec9_2::from_raw(-999999999);
    r = e.mul_sat(d);
    TEST(r.raw() == -999999999, "mul_sat: -max * max -> min_raw");

    // Negative * negative = positive overflow
    r = e.mul_sat(e);
    TEST(r.raw() == 999999999, "mul_sat: -max * -max -> max_raw");

    // Normal negative
    dec9_2 f = dec9_2::from_raw(-200);
    dec9_2 g = dec9_2::from_raw(300);
    r = f.mul_sat(g);
    TEST(r.raw() == -600, "mul_sat: -2.00 * 3.00 = -6.00");

    // Rounding: 1.05 * 1.05 = 1.10 (same as non-saturating)
    dec9_2 h = dec9_2::from_raw(105);
    dec9_2 i = dec9_2::from_raw(105);
    r = h.mul_sat(i);
    TEST(r.raw() == 110, "mul_sat: 1.05 * 1.05 = 1.10");
}

/* ============================================================================
 *  div_sat
 * ============================================================================ */

static void test_div_sat()
{
    std::printf("=== div_sat ===\n");

    // Normal division
    dec9_2 a = dec9_2::from_raw(750);  // 7.50
    dec9_2 b = dec9_2::from_raw(300);  // 3.00
    dec9_2 r = a.div_sat(b);
    TEST(r.raw() == 250, "div_sat: 7.50 / 3.00 = 2.50");

    // By one = identity
    dec9_2 one = dec9_2::from_raw(100);
    r = a.div_sat(one);
    TEST(r.raw() == 750, "div_sat: 7.50 / 1.00 = 7.50");

    // Division by zero: positive -> max_raw
#if !FX_DEBUG
    dec9_2 zero = dec9_2::from_raw(0);
    dec9_2 pos = dec9_2::from_raw(500);
    r = pos.div_sat(zero);
    TEST(r.raw() == 999999999, "div_sat: 5.00 / 0 -> max_raw");

    // Division by zero: negative -> min_raw
    dec9_2 neg = dec9_2::from_raw(-500);
    r = neg.div_sat(zero);
    TEST(r.raw() == -999999999, "div_sat: -5.00 / 0 -> min_raw");

    // Division by zero: zero -> 0
    r = zero.div_sat(zero);
    TEST(r.raw() == 0, "div_sat: 0 / 0 -> 0");
#else
    std::printf("  (skipping div-by-zero: assert fires in Debug mode)\n");
#endif

    // Negative / positive
    dec9_2 c = dec9_2::from_raw(-750);
    r = c.div_sat(b);
    TEST(r.raw() == -250, "div_sat: -7.50 / 3.00 = -2.50");

    // Negative / negative = positive
    dec9_2 d = dec9_2::from_raw(-300);
    r = c.div_sat(d);
    TEST(r.raw() == 250, "div_sat: -7.50 / -3.00 = 2.50");

    // Rounding: 1.00 / 3.00 = 0.33
    dec9_2 e = dec9_2::from_raw(100);
    dec9_2 f = dec9_2::from_raw(300);
    r = e.div_sat(f);
    TEST(r.raw() == 33, "div_sat: 1.00 / 3.00 = 0.33");
}

/* ============================================================================
 *  neg_sat
 * ============================================================================ */

static void test_neg_sat()
{
    std::printf("=== neg_sat ===\n");

    // Normal: positive -> negative
    dec9_2 a = dec9_2::from_raw(300);
    dec9_2 r = a.neg_sat();
    TEST(r.raw() == -300, "neg_sat: 3.00 -> -3.00");

    // Normal: negative -> positive
    dec9_2 b = dec9_2::from_raw(-300);
    r = b.neg_sat();
    TEST(r.raw() == 300, "neg_sat: -3.00 -> 3.00");

    // Zero -> zero
    dec9_2 zero = dec9_2::from_raw(0);
    r = zero.neg_sat();
    TEST(r.raw() == 0, "neg_sat: 0 -> 0");

    // -MIN -> MAX (saturation)
    dec9_2 min_val = dec9_2::from_raw(-999999999);
    r = min_val.neg_sat();
    TEST(r.raw() == 999999999, "neg_sat: -min_raw -> max_raw");

    // MAX -> -MAX
    dec9_2 max_val = dec9_2::from_raw(999999999);
    r = max_val.neg_sat();
    TEST(r.raw() == -999999999, "neg_sat: max_raw -> -max_raw");

    // Small values
    dec9_2 c = dec9_2::from_raw(1);
    r = c.neg_sat();
    TEST(r.raw() == -1, "neg_sat: 0.01 -> -0.01");

    dec9_2 d = dec9_2::from_raw(-1);
    r = d.neg_sat();
    TEST(r.raw() == 1, "neg_sat: -0.01 -> 0.01");

    // dec18_2
    dec18_2 e = dec18_2::from_raw(-999999999999999999LL);
    dec18_2 r2 = e.neg_sat();
    TEST(r2.raw() == 999999999999999999LL, "dec18_2 neg_sat: -min -> max");
}

/* ============================================================================
 *  abs
 * ============================================================================ */

static void test_abs()
{
    std::printf("=== abs ===\n");

    // Positive
    dec9_2 a = dec9_2::from_raw(300);
    dec9_2 r = a.abs();
    TEST(r.raw() == 300, "abs(3.00) = 3.00");

    // Negative
    dec9_2 b = dec9_2::from_raw(-300);
    r = b.abs();
    TEST(r.raw() == 300, "abs(-3.00) = 3.00");

    // Zero
    dec9_2 zero = dec9_2::from_raw(0);
    r = zero.abs();
    TEST(r.raw() == 0, "abs(0) = 0");

    // abs(MIN) -> MAX (saturation)
    dec9_2 min_val = dec9_2::from_raw(-999999999);
    r = min_val.abs();
    TEST(r.raw() == 999999999, "abs(min_raw) = max_raw (saturation)");

    // abs(MAX) -> MAX
    dec9_2 max_val = dec9_2::from_raw(999999999);
    r = max_val.abs();
    TEST(r.raw() == 999999999, "abs(max_raw) = max_raw");

    // Small values
    dec9_2 c = dec9_2::from_raw(1);
    r = c.abs();
    TEST(r.raw() == 1, "abs(0.01) = 0.01");

    dec9_2 d = dec9_2::from_raw(-1);
    r = d.abs();
    TEST(r.raw() == 1, "abs(-0.01) = 0.01");

    // dec18_2
    dec18_2 e = dec18_2::from_raw(-999999999999999999LL);
    dec18_2 r2 = e.abs();
    TEST(r2.raw() == 999999999999999999LL, "dec18_2 abs(min) = max (saturation)");
}

/* ============================================================================
 *  min / max
 * ============================================================================ */

static void test_min_max()
{
    std::printf("=== min / max ===\n");

    dec9_2 a = dec9_2::from_raw(300);
    dec9_2 b = dec9_2::from_raw(500);

    // min
    dec9_2 r = dec9_2::min(a, b);
    TEST(r.raw() == 300, "min(3.00, 5.00) = 3.00");

    r = dec9_2::min(b, a);
    TEST(r.raw() == 300, "min(5.00, 3.00) = 3.00");

    // max
    r = dec9_2::max(a, b);
    TEST(r.raw() == 500, "max(3.00, 5.00) = 5.00");

    r = dec9_2::max(b, a);
    TEST(r.raw() == 500, "max(5.00, 3.00) = 5.00");

    // Equal values
    r = dec9_2::min(a, a);
    TEST(r.raw() == 300, "min(3.00, 3.00) = 3.00");

    r = dec9_2::max(a, a);
    TEST(r.raw() == 300, "max(3.00, 3.00) = 3.00");

    // Negative values
    dec9_2 c = dec9_2::from_raw(-500);
    dec9_2 d = dec9_2::from_raw(-300);

    r = dec9_2::min(c, d);
    TEST(r.raw() == -500, "min(-5.00, -3.00) = -5.00");

    r = dec9_2::max(c, d);
    TEST(r.raw() == -300, "max(-5.00, -3.00) = -3.00");

    // Cross zero
    r = dec9_2::min(a, c);
    TEST(r.raw() == -500, "min(3.00, -5.00) = -5.00");

    r = dec9_2::max(a, c);
    TEST(r.raw() == 300, "max(3.00, -5.00) = 3.00");

    // Zero
    dec9_2 zero = dec9_2::from_raw(0);
    r = dec9_2::min(a, zero);
    TEST(r.raw() == 0, "min(3.00, 0) = 0");

    r = dec9_2::max(a, zero);
    TEST(r.raw() == 300, "max(3.00, 0) = 3.00");

    // Boundary values
    dec9_2 max_val = dec9_2::from_raw(999999999);
    dec9_2 min_val = dec9_2::from_raw(-999999999);
    r = dec9_2::min(max_val, min_val);
    TEST(r.raw() == -999999999, "min(max, min) = min");

    r = dec9_2::max(max_val, min_val);
    TEST(r.raw() == 999999999, "max(max, min) = max");
}

/* ============================================================================
 *  clamp
 * ============================================================================ */

static void test_clamp()
{
    std::printf("=== clamp ===\n");

    dec9_2 lo = dec9_2::from_raw(100);  // 1.00
    dec9_2 hi = dec9_2::from_raw(500);  // 5.00

    // In range -> value
    dec9_2 mid = dec9_2::from_raw(300); // 3.00
    dec9_2 r = dec9_2::clamp(mid, lo, hi);
    TEST(r.raw() == 300, "clamp(3.00, 1.00, 5.00) = 3.00");

    // Below lo -> lo
    dec9_2 below = dec9_2::from_raw(50); // 0.50
    r = dec9_2::clamp(below, lo, hi);
    TEST(r.raw() == 100, "clamp(0.50, 1.00, 5.00) = 1.00");

    // Above hi -> hi
    dec9_2 above = dec9_2::from_raw(600); // 6.00
    r = dec9_2::clamp(above, lo, hi);
    TEST(r.raw() == 500, "clamp(6.00, 1.00, 5.00) = 5.00");

    // At boundaries -> value
    r = dec9_2::clamp(lo, lo, hi);
    TEST(r.raw() == 100, "clamp(1.00, 1.00, 5.00) = 1.00");

    r = dec9_2::clamp(hi, lo, hi);
    TEST(r.raw() == 500, "clamp(5.00, 1.00, 5.00) = 5.00");

    // Negative range
    dec9_2 neg_lo = dec9_2::from_raw(-500);
    dec9_2 neg_hi = dec9_2::from_raw(-100);

    dec9_2 neg_mid = dec9_2::from_raw(-300);
    r = dec9_2::clamp(neg_mid, neg_lo, neg_hi);
    TEST(r.raw() == -300, "clamp(-3.00, -5.00, -1.00) = -3.00");

    dec9_2 below_neg = dec9_2::from_raw(-600);
    r = dec9_2::clamp(below_neg, neg_lo, neg_hi);
    TEST(r.raw() == -500, "clamp(-6.00, -5.00, -1.00) = -5.00");

    dec9_2 above_neg = dec9_2::from_raw(0);
    r = dec9_2::clamp(above_neg, neg_lo, neg_hi);
    TEST(r.raw() == -100, "clamp(0, -5.00, -1.00) = -1.00");

    // Cross-zero range
    dec9_2 cz_lo = dec9_2::from_raw(-100);
    dec9_2 cz_hi = dec9_2::from_raw(100);

    r = dec9_2::clamp(mid, cz_lo, cz_hi);
    TEST(r.raw() == 100, "clamp(3.00, -1.00, 1.00) = 1.00");

    r = dec9_2::clamp(below_neg, cz_lo, cz_hi);
    TEST(r.raw() == -100, "clamp(-6.00, -1.00, 1.00) = -1.00");

    // lo == hi
    dec9_2 same = dec9_2::from_raw(200);
    r = dec9_2::clamp(mid, same, same);
    TEST(r.raw() == 200, "clamp(3.00, 2.00, 2.00) = 2.00");

    r = dec9_2::clamp(below, same, same);
    TEST(r.raw() == 200, "clamp(0.50, 2.00, 2.00) = 2.00");
}

/* ============================================================================
 *  Edge cases: boundary raw values
 * ============================================================================ */

static void test_boundary_values()
{
    std::printf("=== Boundary values ===\n");

    // max_raw
    dec9_2 max_val = dec9_2::from_raw(999999999);
    TEST(max_val.raw() == 999999999, "max_raw = 999999999");
    TEST_FLOAT_EQ(max_val.to_double(), 9999999.99, 0.01);
    TEST(max_val.is_positive(), "max_raw is positive");

    // min_raw
    dec9_2 min_val = dec9_2::from_raw(-999999999);
    TEST(min_val.raw() == -999999999, "min_raw = -999999999");
    TEST_FLOAT_EQ(min_val.to_double(), -9999999.99, 0.01);
    TEST(min_val.is_negative(), "min_raw is negative");

    // max_raw + 1 via add_sat -> stays at max
    dec9_2 one = dec9_2::from_raw(1);
    dec9_2 r = max_val.add_sat(one);
    TEST(r.raw() == 999999999, "max_raw + 1 -> max_raw (sat)");

    // min_raw - 1 via sub_sat -> stays at min
    r = min_val.sub_sat(one);
    TEST(r.raw() == -999999999, "min_raw - 1 -> min_raw (sat)");

    // -max_raw
    dec9_2 neg_max = -max_val;
    TEST(neg_max.raw() == -999999999, "-max_raw = min_raw");

#if !FX_DEBUG
    // -min_raw saturates to max_raw
    dec9_2 neg_min = -min_val;
    TEST(neg_min.raw() == 999999999, "-min_raw = max_raw (saturation)");
#else
    std::printf("  (skipping -min_raw: assert fires in Debug mode)\n");
#endif

    // dec18_2 boundaries
    dec18_2 max18 = dec18_2::from_raw(999999999999999999LL);
    TEST(max18.raw() == 999999999999999999LL, "dec18_2 max_raw");
    TEST(max18.is_positive(), "dec18_2 max_raw is positive");

    dec18_2 min18 = dec18_2::from_raw(-999999999999999999LL);
    TEST(min18.raw() == -999999999999999999LL, "dec18_2 min_raw");
    TEST(min18.is_negative(), "dec18_2 min_raw is negative");
}

/* ============================================================================
 *  Saturating with different Scale values
 * ============================================================================ */

static void test_different_scales()
{
    std::printf("=== Saturating with different scales ===\n");

    // dec9_6: scale_factor = 1000000, max_raw = 999999999
    // max value = 999.999999
    dec9_6 a = dec9_6::from_raw(999999999);
    TEST(a.raw() == 999999999, "dec9_6 max_raw");
    TEST_FLOAT_EQ(a.to_double(), 999.999999, 0.000001);

    // Overflow: 999.999999 + 0.000001
    dec9_6 b = dec9_6::from_raw(1);
    dec9_6 r = a.add_sat(b);
    TEST(r.raw() == 999999999, "dec9_6 add_sat overflow");

    // dec18_8: scale_factor = 100000000, max_raw = 999999999999999999
    dec18_8 c = dec18_8::from_raw(999999999999999999LL);
    TEST(c.raw() == 999999999999999999LL, "dec18_8 max_raw");

    dec18_8 d = dec18_8::from_raw(1);
    dec18_8 r2 = c.add_sat(d);
    TEST(r2.raw() == 999999999999999999LL, "dec18_8 add_sat overflow");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== test_decimal_sat ===\n\n");

    test_add_sat();
    test_sub_sat();
    test_mul_sat();
    test_div_sat();
    test_neg_sat();
    test_abs();
    test_min_max();
    test_clamp();
    test_boundary_values();
    test_different_scales();

    std::printf("\nResults: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
