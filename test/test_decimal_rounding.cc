/**
 * @file test_decimal_rounding.cc
 * @brief decimal template — rounding behavior tests for multiplication and division
 */

#include "fx/decimal/decimal.hpp"
#include "testfx.h"

using namespace fx;

/* ============================================================================
 *  HALF_UP (default) — multiplication rounding
 *
 *  round_wide HALF_UP: if |remainder| >= half (den/2), round away from zero.
 *
 *  For Scale=2, scale_factor=100, half=50.
 *  Multiplication: tmp = raw_a * raw_b, then round(tmp / 100).
 * ============================================================================ */

static void test_half_up_mul()
{
    std::printf("=== HALF_UP multiplication (Scale=2) ===\n");

    // 1.05 * 1.05 = 1.1025 -> 1.10
    // raw: 105 * 105 = 11025, /100 = 110.25, r=25 < half=50 -> 110
    {
        dec9_2 a = dec9_2::from_raw(105);
        dec9_2 b = dec9_2::from_raw(105);
        dec9_2 r = a * b;
        TEST(r.raw() == 110, "HALF_UP: 1.05 * 1.05 = 1.10");
    }

    // 1.06 * 1.06 = 1.1236 -> 1.12
    // raw: 106 * 106 = 11236, /100 = 112.36, r=36 < 50 -> 112
    {
        dec9_2 a = dec9_2::from_raw(106);
        dec9_2 b = dec9_2::from_raw(106);
        dec9_2 r = a * b;
        TEST(r.raw() == 112, "HALF_UP: 1.06 * 1.06 = 1.12");
    }

    // 0.55 * 0.55 = 0.3025 -> 0.30
    // raw: 55 * 55 = 3025, /100 = 30.25, r=25 < 50 -> 30
    {
        dec9_2 a = dec9_2::from_raw(55);
        dec9_2 b = dec9_2::from_raw(55);
        dec9_2 r = a * b;
        TEST(r.raw() == 30, "HALF_UP: 0.55 * 0.55 = 0.30");
    }

    // Exactly at half boundary: 0.10 * 0.05 = 0.005
    // raw: 10 * 5 = 50, /100 = 0, r=50 >= half=50 -> round up to 1
    // Result: 0.01
    {
        dec9_2 a = dec9_2::from_raw(10);
        dec9_2 b = dec9_2::from_raw(5);
        dec9_2 r = a * b;
        TEST(r.raw() == 1, "HALF_UP: 0.10 * 0.05 = 0.01 (exact half rounds up)");
    }

    // Negative: -1.05 * 1.05 = -1.1025 -> -1.10 (away from zero)
    // raw: -105 * 105 = -11025, /100 = -110.25, r=-25, |r|=25 < 50 -> -110
    {
        dec9_2 a = dec9_2::from_raw(-105);
        dec9_2 b = dec9_2::from_raw(105);
        dec9_2 r = a * b;
        TEST(r.raw() == -110, "HALF_UP: -1.05 * 1.05 = -1.10");
    }

    // Negative at half boundary: -0.10 * 0.05 = -0.005
    // raw: -10 * 5 = -50, /100 = 0, r=-50, |r|=50 >= 50 -> round away from zero: -1
    // Result: -0.01
    {
        dec9_2 a = dec9_2::from_raw(-10);
        dec9_2 b = dec9_2::from_raw(5);
        dec9_2 r = a * b;
        TEST(r.raw() == -1, "HALF_UP: -0.10 * 0.05 = -0.01 (half, away from zero)");
    }

    // 1.15 * 1.15 = 1.3225 -> 1.32
    // raw: 115 * 115 = 13225, /100 = 132.25, r=25 < 50 -> 132
    {
        dec9_2 a = dec9_2::from_raw(115);
        dec9_2 b = dec9_2::from_raw(115);
        dec9_2 r = a * b;
        TEST(r.raw() == 132, "HALF_UP: 1.15 * 1.15 = 1.32");
    }
}

/* ============================================================================
 *  HALF_EVEN — banker's rounding (multiplication)
 *
 *  If |r| < half: keep q.
 *  If |r| > half: round away from zero.
 *  If |r| == half: round to even quotient.
 * ============================================================================ */

static void test_half_even_mul()
{
    std::printf("=== HALF_EVEN multiplication (Scale=2) ===\n");

    using dec_he = decimal<9, 2, rounding_mode::HALF_EVEN>;

    // 1.05 * 1.05 = 1.1025 -> 1.10
    // raw: 11025, /100 = 110, r=25 < half=50 -> 110
    {
        dec_he a = dec_he::from_raw(105);
        dec_he b = dec_he::from_raw(105);
        dec_he r = a * b;
        TEST(r.raw() == 110, "HALF_EVEN: 1.05 * 1.05 = 1.10");
    }

    // Exactly half, quotient even: 0.10 * 0.05 = 0.005
    // raw: 50, /100 = 0, r=50 == half=50
    // q=0, 0 is even -> keep 0
    // Result: 0.00
    {
        dec_he a = dec_he::from_raw(10);
        dec_he b = dec_he::from_raw(5);
        dec_he r = a * b;
        TEST(r.raw() == 0, "HALF_EVEN: 0.10 * 0.05 = 0.00 (half, even stays)");
    }

    // Exactly half, quotient odd: need q odd at half boundary
    // For Scale=2, we need raw_a * raw_b such that (raw_a * raw_b) / 100 gives
    // an odd quotient and remainder = 50.
    // Try: raw_a = 50, raw_b = 3 -> 150, /100 = 1, r=50
    // q=1 (odd) -> round up to 2. Result: 0.02
    // Value: 0.50 * 0.03 = 0.015 -> rounds to 0.02
    {
        dec_he a = dec_he::from_raw(50);
        dec_he b = dec_he::from_raw(3);
        dec_he r = a * b;
        TEST(r.raw() == 2, "HALF_EVEN: 0.50 * 0.03 = 0.02 (half, odd rounds up)");
    }

    // Negative half, even: -0.10 * 0.05 = -0.005
    // raw: -50, /100 = 0, r=-50, |r|=50 == half
    // q=0, even -> keep 0. Result: 0.00
    {
        dec_he a = dec_he::from_raw(-10);
        dec_he b = dec_he::from_raw(5);
        dec_he r = a * b;
        TEST(r.raw() == 0, "HALF_EVEN: -0.10 * 0.05 = 0.00 (half, even stays)");
    }

    // Negative half, odd: -0.50 * 0.03 = -0.015
    // raw: -150, /100 = -1, r=-50, |r|=50 == half
    // q=-1, |-1| is odd -> round away from zero: -2. Result: -0.02
    {
        dec_he a = dec_he::from_raw(-50);
        dec_he b = dec_he::from_raw(3);
        dec_he r = a * b;
        TEST(r.raw() == -2, "HALF_EVEN: -0.50 * 0.03 = -0.02 (half, odd rounds away)");
    }

    // 1.15 * 1.15 = 1.3225 -> 1.32
    // raw: 13225, /100 = 132, r=25 < 50 -> 132
    {
        dec_he a = dec_he::from_raw(115);
        dec_he b = dec_he::from_raw(115);
        dec_he r = a * b;
        TEST(r.raw() == 132, "HALF_EVEN: 1.15 * 1.15 = 1.32");
    }
}

/* ============================================================================
 *  TRUNCATE — toward zero (multiplication)
 * ============================================================================ */

static void test_truncate_mul()
{
    std::printf("=== TRUNCATE multiplication (Scale=2) ===\n");

    using dec_tr = decimal<9, 2, rounding_mode::TRUNCATE>;

    // 1.05 * 1.05 = 1.1025 -> 1.10 (truncate)
    // raw: 11025, /100 = 110 (truncation)
    {
        dec_tr a = dec_tr::from_raw(105);
        dec_tr b = dec_tr::from_raw(105);
        dec_tr r = a * b;
        TEST(r.raw() == 110, "TRUNCATE: 1.05 * 1.05 = 1.10");
    }

    // 0.10 * 0.05 = 0.005 -> 0.00 (truncate toward zero)
    // raw: 50, /100 = 0
    {
        dec_tr a = dec_tr::from_raw(10);
        dec_tr b = dec_tr::from_raw(5);
        dec_tr r = a * b;
        TEST(r.raw() == 0, "TRUNCATE: 0.10 * 0.05 = 0.00");
    }

    // Negative: -0.10 * 0.05 = -0.005 -> 0.00 (truncate toward zero)
    // raw: -50, /100 = 0
    {
        dec_tr a = dec_tr::from_raw(-10);
        dec_tr b = dec_tr::from_raw(5);
        dec_tr r = a * b;
        TEST(r.raw() == 0, "TRUNCATE: -0.10 * 0.05 = 0.00");
    }

    // Larger truncation: 0.99 * 0.99 = 0.9801 -> 0.98
    // raw: 99 * 99 = 9801, /100 = 98
    {
        dec_tr a = dec_tr::from_raw(99);
        dec_tr b = dec_tr::from_raw(99);
        dec_tr r = a * b;
        TEST(r.raw() == 98, "TRUNCATE: 0.99 * 0.99 = 0.98");
    }
}

/* ============================================================================
 *  FLOOR — toward -infinity (multiplication)
 * ============================================================================ */

static void test_floor_mul()
{
    std::printf("=== FLOOR multiplication (Scale=2) ===\n");

    using dec_fl = decimal<9, 2, rounding_mode::FLOOR>;

    // Positive: 1.05 * 1.05 = 1.1025 -> 1.10 (floor)
    // raw: 11025, /100 = 110, r=25 > 0, no adjustment
    {
        dec_fl a = dec_fl::from_raw(105);
        dec_fl b = dec_fl::from_raw(105);
        dec_fl r = a * b;
        TEST(r.raw() == 110, "FLOOR: 1.05 * 1.05 = 1.10");
    }

    // Positive with remainder: 0.10 * 0.07 = 0.007 -> 0.00
    // raw: 70, /100 = 0, r=70 > 0, no adjustment (floor of positive stays)
    // Wait: floor logic is `if (r < 0) q = q - 1`. For positive r, no change.
    // 0.007 floor is 0.00. Correct.
    {
        dec_fl a = dec_fl::from_raw(10);
        dec_fl b = dec_fl::from_raw(7);
        dec_fl r = a * b;
        TEST(r.raw() == 0, "FLOOR: 0.10 * 0.07 = 0.00");
    }

    // Negative: -1.05 * 1.05 = -1.1025 -> -1.11 (floor toward -inf)
    // raw: -11025, /100 = -110, r=-25 < 0 -> q = -110 - 1 = -111
    {
        dec_fl a = dec_fl::from_raw(-105);
        dec_fl b = dec_fl::from_raw(105);
        dec_fl r = a * b;
        TEST(r.raw() == -111, "FLOOR: -1.05 * 1.05 = -1.11");
    }

    // Negative: -0.10 * 0.05 = -0.005 -> -0.01 (floor)
    // raw: -50, /100 = 0, r=-50 < 0 -> q = 0 - 1 = -1
    {
        dec_fl a = dec_fl::from_raw(-10);
        dec_fl b = dec_fl::from_raw(5);
        dec_fl r = a * b;
        TEST(r.raw() == -1, "FLOOR: -0.10 * 0.05 = -0.01");
    }

    // Positive exact: 2.00 * 3.00 = 6.00 -> 6.00
    {
        dec_fl a = dec_fl::from_raw(200);
        dec_fl b = dec_fl::from_raw(300);
        dec_fl r = a * b;
        TEST(r.raw() == 600, "FLOOR: 2.00 * 3.00 = 6.00");
    }
}

/* ============================================================================
 *  CEILING — toward +infinity (multiplication)
 * ============================================================================ */

static void test_ceiling_mul()
{
    std::printf("=== CEILING multiplication (Scale=2) ===\n");

    using dec_ceil = decimal<9, 2, rounding_mode::CEILING>;

    // Positive with remainder: 1.05 * 1.05 = 1.1025 -> 1.11 (ceil)
    // raw: 11025, /100 = 110, r=25 > 0 -> q = 110 + 1 = 111
    {
        dec_ceil a = dec_ceil::from_raw(105);
        dec_ceil b = dec_ceil::from_raw(105);
        dec_ceil r = a * b;
        TEST(r.raw() == 111, "CEILING: 1.05 * 1.05 = 1.11");
    }

    // Positive: 0.10 * 0.05 = 0.005 -> 0.01 (ceil)
    // raw: 50, /100 = 0, r=50 > 0 -> q = 0 + 1 = 1
    {
        dec_ceil a = dec_ceil::from_raw(10);
        dec_ceil b = dec_ceil::from_raw(5);
        dec_ceil r = a * b;
        TEST(r.raw() == 1, "CEILING: 0.10 * 0.05 = 0.01");
    }

    // Positive: 0.10 * 0.07 = 0.007 -> 0.01 (ceil)
    // raw: 70, /100 = 0, r=70 > 0 -> q = 0 + 1 = 1
    {
        dec_ceil a = dec_ceil::from_raw(10);
        dec_ceil b = dec_ceil::from_raw(7);
        dec_ceil r = a * b;
        TEST(r.raw() == 1, "CEILING: 0.10 * 0.07 = 0.01");
    }

    // Negative: -1.05 * 1.05 = -1.1025 -> -1.10 (ceil toward +inf)
    // raw: -11025, /100 = -110, r=-25 < 0, no adjustment
    {
        dec_ceil a = dec_ceil::from_raw(-105);
        dec_ceil b = dec_ceil::from_raw(105);
        dec_ceil r = a * b;
        TEST(r.raw() == -110, "CEILING: -1.05 * 1.05 = -1.10");
    }

    // Negative: -0.10 * 0.05 = -0.005 -> 0.00 (ceil toward +inf)
    // raw: -50, /100 = 0, r=-50 < 0, no adjustment
    {
        dec_ceil a = dec_ceil::from_raw(-10);
        dec_ceil b = dec_ceil::from_raw(5);
        dec_ceil r = a * b;
        TEST(r.raw() == 0, "CEILING: -0.10 * 0.05 = 0.00");
    }

    // Positive exact: 2.00 * 3.00 = 6.00 -> 6.00
    {
        dec_ceil a = dec_ceil::from_raw(200);
        dec_ceil b = dec_ceil::from_raw(300);
        dec_ceil r = a * b;
        TEST(r.raw() == 600, "CEILING: 2.00 * 3.00 = 6.00");
    }
}

/* ============================================================================
 *  HALF_UP — division rounding
 *
 *  Division: num = raw_ * scale_factor, then round(num / rhs.raw_).
 * ============================================================================ */

static void test_half_up_div()
{
    std::printf("=== HALF_UP division (Scale=2) ===\n");

    // 1.00 / 3.00 = 0.33...
    // raw: 100 * 100 / 300 = 10000 / 300 = 33, r=100
    // r=100, half=150, |r| < half -> 33
    {
        dec9_2 a = dec9_2::from_raw(100);
        dec9_2 b = dec9_2::from_raw(300);
        dec9_2 r = a / b;
        TEST(r.raw() == 33, "HALF_UP: 1.00 / 3.00 = 0.33");
    }

    // 10.00 / 3.00 = 3.33...
    // raw: 1000 * 100 / 300 = 100000 / 300 = 333, r=100
    // |r|=100 < half=150 -> 333
    {
        dec9_2 a = dec9_2::from_raw(1000);
        dec9_2 b = dec9_2::from_raw(300);
        dec9_2 r = a / b;
        TEST(r.raw() == 333, "HALF_UP: 10.00 / 3.00 = 3.33");
    }

    // 1.00 / 6.00 = 0.1667
    // raw: 100 * 100 / 600 = 10000 / 600 = 16, r=400
    // |r|=400, half=300, |r| >= half -> round up to 17
    {
        dec9_2 a = dec9_2::from_raw(100);
        dec9_2 b = dec9_2::from_raw(600);
        dec9_2 r = a / b;
        TEST(r.raw() == 17, "HALF_UP: 1.00 / 6.00 = 0.17");
    }

    // 2.00 / 3.00 = 0.6667
    // raw: 200 * 100 / 300 = 20000 / 300 = 66, r=200
    // |r|=200, half=150, |r| >= half -> round up to 67
    {
        dec9_2 a = dec9_2::from_raw(200);
        dec9_2 b = dec9_2::from_raw(300);
        dec9_2 r = a / b;
        TEST(r.raw() == 67, "HALF_UP: 2.00 / 3.00 = 0.67");
    }

    // Exact: 6.00 / 2.00 = 3.00
    {
        dec9_2 a = dec9_2::from_raw(600);
        dec9_2 b = dec9_2::from_raw(200);
        dec9_2 r = a / b;
        TEST(r.raw() == 300, "HALF_UP: 6.00 / 2.00 = 3.00");
    }

    // 1.00 / 7.00 = 0.1429
    // raw: 10000 / 700 = 14, r=200
    // |r|=200, half=350, |r| < half -> 14
    {
        dec9_2 a = dec9_2::from_raw(100);
        dec9_2 b = dec9_2::from_raw(700);
        dec9_2 r = a / b;
        TEST(r.raw() == 14, "HALF_UP: 1.00 / 7.00 = 0.14");
    }

    // Negative: -1.00 / 3.00 = -0.33
    // raw: -100 * 100 / 300 = -10000 / 300 = -33, r=-100
    // |r|=100 < half=150 -> -33
    {
        dec9_2 a = dec9_2::from_raw(-100);
        dec9_2 b = dec9_2::from_raw(300);
        dec9_2 r = a / b;
        TEST(r.raw() == -33, "HALF_UP: -1.00 / 3.00 = -0.33");
    }

    // Negative: -1.00 / 6.00 = -0.1667
    // raw: -10000 / 600 = -16, r=-400
    // |r|=400 >= half=300 -> round away from zero: -17
    {
        dec9_2 a = dec9_2::from_raw(-100);
        dec9_2 b = dec9_2::from_raw(600);
        dec9_2 r = a / b;
        TEST(r.raw() == -17, "HALF_UP: -1.00 / 6.00 = -0.17");
    }
}

/* ============================================================================
 *  HALF_EVEN — division rounding
 * ============================================================================ */

static void test_half_even_div()
{
    std::printf("=== HALF_EVEN division (Scale=2) ===\n");

    using dec_he = decimal<9, 2, rounding_mode::HALF_EVEN>;

    // 1.00 / 3.00 = 0.33 (same as HALF_UP, remainder < half)
    {
        dec_he a = dec_he::from_raw(100);
        dec_he b = dec_he::from_raw(300);
        dec_he r = a / b;
        TEST(r.raw() == 33, "HALF_EVEN: 1.00 / 3.00 = 0.33");
    }

    // For an exact-half case in division with HALF_EVEN:
    // We need num / den where remainder == den/2
    // For Scale=2: num = raw_ * 100, den = rhs.raw_
    // We need (raw_ * 100) % rhs.raw_ == rhs.raw_ / 2
    // Try: raw_a=1, rhs=4: 100 / 4 = 25, r=0 -> exact, no rounding
    // Try: raw_a=1, rhs=8: 100 / 8 = 12, r=4. half=4. r==half.
    // q=12, even -> stay at 12. Result: 0.12
    // 0.01 / 0.08 = 0.125 -> HALF_EVEN rounds to 0.12
    {
        dec_he a = dec_he::from_raw(1);
        dec_he b = dec_he::from_raw(8);
        dec_he r = a / b;
        TEST(r.raw() == 12, "HALF_EVEN: 0.01 / 0.08 = 0.12 (half, even stays)");
    }

    // Odd quotient at half: raw_a=3, rhs=8: 300 / 8 = 37, r=4. half=4. r==half.
    // q=37, odd -> round up to 38. Result: 0.38
    // 0.03 / 0.08 = 0.375 -> HALF_EVEN rounds to 0.38
    {
        dec_he a = dec_he::from_raw(3);
        dec_he b = dec_he::from_raw(8);
        dec_he r = a / b;
        TEST(r.raw() == 38, "HALF_EVEN: 0.03 / 0.08 = 0.38 (half, odd rounds up)");
    }

    // Negative half, even: -0.01 / 0.08 = -0.125
    // -100 / 8 = -12, r=-4, |r|=4 == half=4
    // q=-12, |-12| even -> stay at -12
    {
        dec_he a = dec_he::from_raw(-1);
        dec_he b = dec_he::from_raw(8);
        dec_he r = a / b;
        TEST(r.raw() == -12, "HALF_EVEN: -0.01 / 0.08 = -0.12 (half, even stays)");
    }
}

/* ============================================================================
 *  TRUNCATE — division rounding
 * ============================================================================ */

static void test_truncate_div()
{
    std::printf("=== TRUNCATE division (Scale=2) ===\n");

    using dec_tr = decimal<9, 2, rounding_mode::TRUNCATE>;

    // 1.00 / 3.00 = 0.33... -> 0.33 (truncate)
    {
        dec_tr a = dec_tr::from_raw(100);
        dec_tr b = dec_tr::from_raw(300);
        dec_tr r = a / b;
        TEST(r.raw() == 33, "TRUNCATE: 1.00 / 3.00 = 0.33");
    }

    // 1.00 / 6.00 = 0.1667 -> 0.16 (truncate)
    {
        dec_tr a = dec_tr::from_raw(100);
        dec_tr b = dec_tr::from_raw(600);
        dec_tr r = a / b;
        TEST(r.raw() == 16, "TRUNCATE: 1.00 / 6.00 = 0.16");
    }

    // Negative: -1.00 / 6.00 = -0.1667 -> -0.16 (truncate toward zero)
    {
        dec_tr a = dec_tr::from_raw(-100);
        dec_tr b = dec_tr::from_raw(600);
        dec_tr r = a / b;
        TEST(r.raw() == -16, "TRUNCATE: -1.00 / 6.00 = -0.16");
    }
}

/* ============================================================================
 *  FLOOR — division rounding
 * ============================================================================ */

static void test_floor_div()
{
    std::printf("=== FLOOR division (Scale=2) ===\n");

    using dec_fl = decimal<9, 2, rounding_mode::FLOOR>;

    // Positive: 1.00 / 3.00 = 0.33... -> 0.33 (floor)
    // r=100 > 0, no adjustment
    {
        dec_fl a = dec_fl::from_raw(100);
        dec_fl b = dec_fl::from_raw(300);
        dec_fl r = a / b;
        TEST(r.raw() == 33, "FLOOR: 1.00 / 3.00 = 0.33");
    }

    // Positive: 1.00 / 6.00 = 0.1667 -> 0.16 (floor)
    // r=400 > 0, no adjustment
    {
        dec_fl a = dec_fl::from_raw(100);
        dec_fl b = dec_fl::from_raw(600);
        dec_fl r = a / b;
        TEST(r.raw() == 16, "FLOOR: 1.00 / 6.00 = 0.16");
    }

    // Negative: -1.00 / 6.00 = -0.1667 -> -0.17 (floor toward -inf)
    // raw: -10000 / 600 = -16, r=-400 < 0 -> q = -16 - 1 = -17
    {
        dec_fl a = dec_fl::from_raw(-100);
        dec_fl b = dec_fl::from_raw(600);
        dec_fl r = a / b;
        TEST(r.raw() == -17, "FLOOR: -1.00 / 6.00 = -0.17");
    }

    // Exact: 6.00 / 2.00 = 3.00
    {
        dec_fl a = dec_fl::from_raw(600);
        dec_fl b = dec_fl::from_raw(200);
        dec_fl r = a / b;
        TEST(r.raw() == 300, "FLOOR: 6.00 / 2.00 = 3.00");
    }
}

/* ============================================================================
 *  CEILING — division rounding
 * ============================================================================ */

static void test_ceiling_div()
{
    std::printf("=== CEILING division (Scale=2) ===\n");

    using dec_ceil = decimal<9, 2, rounding_mode::CEILING>;

    // Positive: 1.00 / 6.00 = 0.1667 -> 0.17 (ceil)
    // raw: 10000 / 600 = 16, r=400 > 0 -> q = 16 + 1 = 17
    {
        dec_ceil a = dec_ceil::from_raw(100);
        dec_ceil b = dec_ceil::from_raw(600);
        dec_ceil r = a / b;
        TEST(r.raw() == 17, "CEILING: 1.00 / 6.00 = 0.17");
    }

    // Positive: 1.00 / 3.00 = 0.33... -> 0.34 (ceil)
    // raw: 10000 / 300 = 33, r=100 > 0 -> q = 33 + 1 = 34
    {
        dec_ceil a = dec_ceil::from_raw(100);
        dec_ceil b = dec_ceil::from_raw(300);
        dec_ceil r = a / b;
        TEST(r.raw() == 34, "CEILING: 1.00 / 3.00 = 0.34");
    }

    // Negative: -1.00 / 3.00 = -0.33... -> -0.33 (ceil toward +inf)
    // raw: -10000 / 300 = -33, r=-100 < 0, no adjustment
    {
        dec_ceil a = dec_ceil::from_raw(-100);
        dec_ceil b = dec_ceil::from_raw(300);
        dec_ceil r = a / b;
        TEST(r.raw() == -33, "CEILING: -1.00 / 3.00 = -0.33");
    }

    // Exact: 6.00 / 2.00 = 3.00
    {
        dec_ceil a = dec_ceil::from_raw(600);
        dec_ceil b = dec_ceil::from_raw(200);
        dec_ceil r = a / b;
        TEST(r.raw() == 300, "CEILING: 6.00 / 2.00 = 3.00");
    }
}

/* ============================================================================
 *  Scale=4 rounding (finer precision)
 * ============================================================================ */

static void test_scale4_rounding()
{
    std::printf("=== Scale=4 rounding ===\n");

    using dec4 = decimal<9, 4>; // HALF_UP

    // 1.0005 * 1.0000 = 1.0005 -> no rounding needed
    // raw: 10005 * 10000 = 100050000, / 10000 = 10005, r=0
    {
        dec4 a = dec4::from_raw(10005);
        dec4 b = dec4::from_raw(10000);
        dec4 r = a * b;
        TEST(r.raw() == 10005, "Scale=4: 1.0005 * 1.0000 = 1.0005");
    }

    // 1.0001 * 1.0001 = 1.00020001 -> 1.0002
    // raw: 10001 * 10001 = 100020001, / 10000 = 10002, r=1
    // r=1 < half=5000 -> 10002
    {
        dec4 a = dec4::from_raw(10001);
        dec4 b = dec4::from_raw(10001);
        dec4 r = a * b;
        TEST(r.raw() == 10002, "Scale=4: 1.0001 * 1.0001 = 1.0002");
    }

    // Division: 1.0000 / 3.0000 = 0.3333...
    // raw: 10000 * 10000 / 30000 = 100000000 / 30000 = 3333, r=10000
    // half = 15000, |r|=10000 < half -> 3333
    {
        dec4 a = dec4::from_raw(10000);
        dec4 b = dec4::from_raw(30000);
        dec4 r = a / b;
        TEST(r.raw() == 3333, "Scale=4: 1.0000 / 3.0000 = 0.3333");
    }
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== test_decimal_rounding ===\n\n");

    test_half_up_mul();
    test_half_even_mul();
    test_truncate_mul();
    test_floor_mul();
    test_ceiling_mul();
    test_half_up_div();
    test_half_even_div();
    test_truncate_div();
    test_floor_div();
    test_ceiling_div();
    test_scale4_rounding();

    std::printf("\nResults: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
