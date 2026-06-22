/**
 * @file test_decimal_rescale.cc
 * @brief decimal template — rescale() tests (scale conversion)
 */

#include "fx/decimal/decimal.hpp"
#include "testfx.h"

using namespace fx;

/* ============================================================================
 *  Up-scale: multiply raw by 10^(NewScale - Scale)
 * ============================================================================ */

static void test_rescale_up()
{
    std::printf("=== rescale up (scale increase) ===\n");

    // decimal<18,2>(123).rescale<4>() -> raw = 12300, value = 1.23
    decimal<18,2> a = decimal<18,2>::from_raw(123);
    auto a4 = a.rescale<4>();
    TEST(a4.raw() == 12300, "rescale<2->4>: raw 123 -> 12300");
    TEST_FLOAT_EQ(a4.to_double(), 1.23, 0.0001);

    // decimal<9,2>(123).rescale<4>() -> raw = 12300 (int32_t storage)
    decimal<9,2> b = decimal<9,2>::from_raw(123);
    auto b4 = b.rescale<4>();
    TEST(b4.raw() == 12300, "dec9 rescale<2->4>: raw 123 -> 12300");
    TEST_FLOAT_EQ(b4.to_double(), 1.23, 0.0001);

    // decimal<18,2>(-123).rescale<4>() -> raw = -12300
    decimal<18,2> c = decimal<18,2>::from_raw(-123);
    auto c4 = c.rescale<4>();
    TEST(c4.raw() == -12300, "rescale<2->4>: raw -123 -> -12300");
    TEST_FLOAT_EQ(c4.to_double(), -1.23, 0.0001);

    // Zero stays zero
    decimal<18,2> zero = decimal<18,2>::from_raw(0);
    auto z4 = zero.rescale<4>();
    TEST(z4.raw() == 0, "rescale<2->4>: 0 -> 0");

    // Large up-scale: decimal<18,0>(99).rescale<6>() -> raw = 99000000
    decimal<18,0> d = decimal<18,0>::from_raw(99);
    auto d6 = d.rescale<6>();
    TEST(d6.raw() == 99000000, "rescale<0->6>: raw 99 -> 99000000");
    TEST_FLOAT_EQ(d6.to_double(), 99.0, 0.000001);
}

/* ============================================================================
 *  Down-scale: divide raw by 10^(Scale - NewScale), with rounding
 * ============================================================================ */

static void test_rescale_down()
{
    std::printf("=== rescale down (scale decrease) ===\n");

    // decimal<18,4>(12300).rescale<2>() -> raw = 123, value = 1.23
    decimal<18,4> a = decimal<18,4>::from_raw(12300);
    auto a2 = a.rescale<2>();
    TEST(a2.raw() == 123, "rescale<4->2>: raw 12300 -> 123");
    TEST_FLOAT_EQ(a2.to_double(), 1.23, 0.01);

    // decimal<18,4>(-12300).rescale<2>() -> raw = -123
    decimal<18,4> b = decimal<18,4>::from_raw(-12300);
    auto b2 = b.rescale<2>();
    TEST(b2.raw() == -123, "rescale<4->2>: raw -12300 -> -123");
    TEST_FLOAT_EQ(b2.to_double(), -1.23, 0.01);

    // Zero stays zero
    decimal<18,4> zero = decimal<18,4>::from_raw(0);
    auto z2 = zero.rescale<2>();
    TEST(z2.raw() == 0, "rescale<4->2>: 0 -> 0");

    // Exact division: 123400 / 100 = 1234
    decimal<18,4> c = decimal<18,4>::from_raw(123400);
    auto c2 = c.rescale<2>();
    TEST(c2.raw() == 1234, "rescale<4->2>: raw 123400 -> 1234 (exact)");
}

/* ============================================================================
 *  Identity: same scale
 * ============================================================================ */

static void test_rescale_identity()
{
    std::printf("=== rescale identity (same scale) ===\n");

    // decimal<18,2>(123).rescale<2>() -> raw = 123
    decimal<18,2> a = decimal<18,2>::from_raw(123);
    auto a2 = a.rescale<2>();
    TEST(a2.raw() == 123, "rescale<2->2>: identity raw = 123");

    // Negative identity
    decimal<18,2> b = decimal<18,2>::from_raw(-456);
    auto b2 = b.rescale<2>();
    TEST(b2.raw() == -456, "rescale<2->2>: identity raw = -456");

    // Zero identity
    decimal<18,2> zero = decimal<18,2>::from_raw(0);
    auto z2 = zero.rescale<2>();
    TEST(z2.raw() == 0, "rescale<2->2>: identity zero");

    // Scale 0 identity
    decimal<18,0> c = decimal<18,0>::from_raw(42);
    auto c0 = c.rescale<0>();
    TEST(c0.raw() == 42, "rescale<0->0>: identity raw = 42");
}

/* ============================================================================
 *  Rounding during down-scale (default HALF_UP)
 * ============================================================================ */

static void test_rescale_rounding()
{
    std::printf("=== rescale rounding (HALF_UP) ===\n");

    // 12345 / 100 = 123 remainder 45. 45 < 50 -> round down -> 123
    decimal<18,4> a = decimal<18,4>::from_raw(12345);
    auto a2 = a.rescale<2>();
    TEST(a2.raw() == 123, "rescale rounding: 12345/100 -> 123 (45<50, round down)");

    // 12350 / 100 = 123 remainder 50. 50 >= 50 -> round up -> 124
    decimal<18,4> b = decimal<18,4>::from_raw(12350);
    auto b2 = b.rescale<2>();
    TEST(b2.raw() == 124, "rescale rounding: 12350/100 -> 124 (50>=50, round up)");

    // 12349 / 100 = 123 remainder 49. 49 < 50 -> round down -> 123
    decimal<18,4> c = decimal<18,4>::from_raw(12349);
    auto c2 = c.rescale<2>();
    TEST(c2.raw() == 123, "rescale rounding: 12349/100 -> 123 (49<50, round down)");

    // 12351 / 100 = 123 remainder 51. 51 > 50 -> round up -> 124
    decimal<18,4> d = decimal<18,4>::from_raw(12351);
    auto d2 = d.rescale<2>();
    TEST(d2.raw() == 124, "rescale rounding: 12351/100 -> 124 (51>50, round up)");

    // Negative: -12345 / 100 = -123 remainder -45. |45| < 50 -> round toward zero -> -123
    decimal<18,4> e = decimal<18,4>::from_raw(-12345);
    auto e2 = e.rescale<2>();
    TEST(e2.raw() == -123, "rescale rounding: -12345/100 -> -123 (|45|<50)");

    // Negative: -12350 / 100 = -123 remainder -50. |50| >= 50 -> round away from zero -> -124
    decimal<18,4> f = decimal<18,4>::from_raw(-12350);
    auto f2 = f.rescale<2>();
    TEST(f2.raw() == -124, "rescale rounding: -12350/100 -> -124 (|50|>=50, away from zero)");

    // Large scale difference: 12345678 / 1000000 = 12 remainder 345678
    // 345678 >= 500000? No -> round down -> 12
    decimal<18,6> g = decimal<18,6>::from_raw(12345678);
    auto g2 = g.rescale<0>();
    TEST(g2.raw() == 12, "rescale<6->0>: 12345678/1000000 -> 12 (345678<500000)");

    // 15000000 / 1000000 = 15 remainder 0 -> exact -> 15
    decimal<18,6> h = decimal<18,6>::from_raw(15000000);
    auto h0 = h.rescale<0>();
    TEST(h0.raw() == 15, "rescale<6->0>: 15000000/1000000 -> 15 (exact)");
}

/* ============================================================================
 *  Rounding with HALF_EVEN
 * ============================================================================ */

static void test_rescale_rounding_half_even()
{
    std::printf("=== rescale rounding (HALF_EVEN) ===\n");

    // 12350 / 100 = 123.50 -> exactly half -> round to even -> 124 (124 is even)
    decimal<18, 4, rounding_mode::HALF_EVEN> a =
        decimal<18, 4, rounding_mode::HALF_EVEN>::from_raw(12350);
    auto a2 = a.rescale<2>();
    TEST(a2.raw() == 124, "HALF_EVEN: 12350/100 -> 124 (round to even)");

    // 12450 / 100 = 124.50 -> exactly half -> round to even -> 124 (124 is already even)
    decimal<18, 4, rounding_mode::HALF_EVEN> b =
        decimal<18, 4, rounding_mode::HALF_EVEN>::from_raw(12450);
    auto b2 = b.rescale<2>();
    TEST(b2.raw() == 124, "HALF_EVEN: 12450/100 -> 124 (124 is even, stay)");

    // 12550 / 100 = 125.50 -> exactly half -> round to even -> 126 (126 is even)
    decimal<18, 4, rounding_mode::HALF_EVEN> c =
        decimal<18, 4, rounding_mode::HALF_EVEN>::from_raw(12550);
    auto c2 = c.rescale<2>();
    TEST(c2.raw() == 126, "HALF_EVEN: 12550/100 -> 126 (round to even)");

    // Not exactly half: 12351 / 100 = 123.51 -> round up -> 124
    decimal<18, 4, rounding_mode::HALF_EVEN> d =
        decimal<18, 4, rounding_mode::HALF_EVEN>::from_raw(12351);
    auto d2 = d.rescale<2>();
    TEST(d2.raw() == 124, "HALF_EVEN: 12351/100 -> 124 (>half, round up)");
}

/* ============================================================================
 *  Rounding with TRUNCATE
 * ============================================================================ */

static void test_rescale_rounding_truncate()
{
    std::printf("=== rescale rounding (TRUNCATE) ===\n");

    // 12399 / 100 = 123.99 -> truncate -> 123
    decimal<18, 4, rounding_mode::TRUNCATE> a =
        decimal<18, 4, rounding_mode::TRUNCATE>::from_raw(12399);
    auto a2 = a.rescale<2>();
    TEST(a2.raw() == 123, "TRUNCATE: 12399/100 -> 123");

    // -12399 / 100 = -123.99 -> truncate toward zero -> -123
    decimal<18, 4, rounding_mode::TRUNCATE> b =
        decimal<18, 4, rounding_mode::TRUNCATE>::from_raw(-12399);
    auto b2 = b.rescale<2>();
    TEST(b2.raw() == -123, "TRUNCATE: -12399/100 -> -123");
}

/* ============================================================================
 *  Saturation on up-scale (overflow)
 * ============================================================================ */

static void test_rescale_saturation()
{
    std::printf("=== rescale saturation ===\n");

    // dec9_2 max_raw = 999999999. Rescale to scale 4: raw * 100 = 99999999900
    // But max_raw for dec9_4 is also 999999999, so 99999999900 > max_raw -> saturate
    decimal<9,2> a = decimal<9,2>::from_raw(999999999);
    auto a4 = a.rescale<4>();
    TEST(a4.raw() == 999999999, "rescale saturation: dec9_2 max -> dec9_4 max_raw");

    // Negative saturation
    decimal<9,2> b = decimal<9,2>::from_raw(-999999999);
    auto b4 = b.rescale<4>();
    TEST(b4.raw() == -999999999, "rescale saturation: dec9_2 min -> dec9_4 min_raw");

    // Near-overflow: raw=99999999, rescale<4> -> 99999999 * 100 = 9999999900
    // For dec9: max_raw = 999999999, so 9999999900 > 999999999 -> saturate
    decimal<9,2> c = decimal<9,2>::from_raw(99999999);
    auto c4 = c.rescale<4>();
    TEST(c4.raw() == 999999999, "rescale saturation: 99999999 * 100 -> max_raw");

    // dec18_2 -> dec18_6: raw * 10000
    // dec18_2 raw=999999999999999 -> 999999999999999 * 10000 overflows int64_t * int64_t
    // Result clamped to dec18_6 max_raw = 999999999999999999
    decimal<18,2> d = decimal<18,2>::from_raw(999999999999999LL);
    auto d6 = d.rescale<6>();
    TEST(d6.raw() == 999999999999999999LL, "rescale saturation: dec18_2 near-max -> dec18_6 max_raw");

    // Negative dec18 saturation
    decimal<18,2> e = decimal<18,2>::from_raw(-999999999999999LL);
    auto e6 = e.rescale<6>();
    TEST(e6.raw() == -999999999999999999LL, "rescale saturation: dec18_2 near-min -> dec18_6 min_raw");
}

/* ============================================================================
 *  Round-trip: up then down should recover the original (if no rounding loss)
 * ============================================================================ */

static void test_rescale_roundtrip()
{
    std::printf("=== rescale round-trip ===\n");

    // 1.23 -> scale 4 -> scale 2: 123 -> 12300 -> 123
    decimal<18,2> a = decimal<18,2>::from_raw(123);
    auto a4 = a.rescale<4>();
    auto a2 = a4.rescale<2>();
    TEST(a2.raw() == 123, "round-trip: 123 -> 12300 -> 123");

    // 45.67 -> scale 6 -> scale 2: 4567 -> 45670000 -> 4567
    decimal<18,2> b = decimal<18,2>::from_raw(4567);
    auto b6 = b.rescale<6>();
    auto b2 = b6.rescale<2>();
    TEST(b2.raw() == 4567, "round-trip: 4567 -> 45670000 -> 4567");

    // Negative round-trip
    decimal<18,2> c = decimal<18,2>::from_raw(-123);
    auto c4 = c.rescale<4>();
    auto c2 = c4.rescale<2>();
    TEST(c2.raw() == -123, "round-trip: -123 -> -12300 -> -123");

    // Round-trip with rounding loss: 12345 -> scale 2 -> 123 -> scale 4 -> 12300
    decimal<18,4> d = decimal<18,4>::from_raw(12345);
    auto d2 = d.rescale<2>();   // 12345 / 100 = 123 (rounded)
    auto d4 = d2.rescale<4>();  // 123 * 100 = 12300
    TEST(d4.raw() == 12300, "round-trip lossy: 12345 -> 123 -> 12300");
}

/* ============================================================================
 *  Cross-precision: same precision, different scale
 * ============================================================================ */

static void test_rescale_cross_scale()
{
    std::printf("=== rescale cross-scale ===\n");

    // scale 0 -> scale 8
    decimal<18,0> a = decimal<18,0>::from_raw(42);
    auto a8 = a.rescale<8>();
    TEST(a8.raw() == 4200000000LL, "rescale<0->8>: 42 -> 4200000000");
    TEST_FLOAT_EQ(a8.to_double(), 42.0, 0.00000001);

    // scale 8 -> scale 0
    decimal<18,8> b = decimal<18,8>::from_raw(4200000000LL);
    auto b0 = b.rescale<0>();
    TEST(b0.raw() == 42, "rescale<8->0>: 4200000000 -> 42");
    TEST_FLOAT_EQ(b0.to_double(), 42.0, 0.01);

    // dec9 scale 0 -> scale 6
    decimal<9,0> c = decimal<9,0>::from_raw(999);
    auto c6 = c.rescale<6>();
    TEST(c6.raw() == 999000000, "dec9 rescale<0->6>: 999 -> 999000000");

    // dec9 scale 6 -> scale 0
    decimal<9,6> d = decimal<9,6>::from_raw(999000000);
    auto d0 = d.rescale<0>();
    TEST(d0.raw() == 999, "dec9 rescale<6->0>: 999000000 -> 999");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== test_decimal_rescale ===\n\n");

    test_rescale_up();
    test_rescale_down();
    test_rescale_identity();
    test_rescale_rounding();
    test_rescale_rounding_half_even();
    test_rescale_rounding_truncate();
    test_rescale_saturation();
    test_rescale_roundtrip();
    test_rescale_cross_scale();

    std::printf("\nResults: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
