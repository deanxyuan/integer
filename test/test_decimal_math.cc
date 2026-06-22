/**
 * @file test_decimal_math.cc
 * @brief decimal template — trunc/round/floor/ceil rounding method tests
 */

#include "fx/decimal/decimal.hpp"
#include "testfx.h"
#include <cstdint>
#include <limits>

using namespace fx;

/* ============================================================================
 *  trunc()
 * ============================================================================ */

static void test_trunc()
{
    std::printf("=== trunc ===\n");

    // 3.75 -> 3.00 (raw 300)
    dec9_2 a = dec9_2::from_raw(375);
    dec9_2 at = a.trunc();
    TEST(at.raw() == 300, "trunc(3.75) raw == 300");
    TEST_FLOAT_EQ(at.to_double(), 3.00, 1e-10);

    // -3.75 -> -3.00 (raw -300)
    dec9_2 b = dec9_2::from_raw(-375);
    dec9_2 bt = b.trunc();
    TEST(bt.raw() == -300, "trunc(-3.75) raw == -300");
    TEST_FLOAT_EQ(bt.to_double(), -3.00, 1e-10);

    // 3.00 -> 3.00 (no change)
    dec9_2 c = dec9_2::from_raw(300);
    dec9_2 ct = c.trunc();
    TEST(ct.raw() == 300, "trunc(3.00) raw == 300");
    TEST(ct.raw() == c.raw(), "trunc(3.00) unchanged");

    // 0.00 -> 0.00
    dec9_2 d = dec9_2::from_raw(0);
    dec9_2 dt = d.trunc();
    TEST(dt.raw() == 0, "trunc(0.00) raw == 0");

    // 0.99 -> 0.00
    dec9_2 e = dec9_2::from_raw(99);
    dec9_2 et = e.trunc();
    TEST(et.raw() == 0, "trunc(0.99) raw == 0");

    // -0.99 -> 0.00
    dec9_2 f = dec9_2::from_raw(-99);
    dec9_2 ft = f.trunc();
    TEST(ft.raw() == 0, "trunc(-0.99) raw == 0");
}

/* ============================================================================
 *  round()
 * ============================================================================ */

static void test_round()
{
    std::printf("=== round ===\n");

    // 3.50 -> 4.00 (raw 400)
    dec9_2 a = dec9_2::from_raw(350);
    dec9_2 ar = a.round();
    TEST(ar.raw() == 400, "round(3.50) raw == 400");
    TEST_FLOAT_EQ(ar.to_double(), 4.00, 1e-10);

    // -3.50 -> -4.00
    dec9_2 b = dec9_2::from_raw(-350);
    dec9_2 br = b.round();
    TEST(br.raw() == -400, "round(-3.50) raw == -400");
    TEST_FLOAT_EQ(br.to_double(), -4.00, 1e-10);

    // 3.49 -> 3.00
    dec9_2 c = dec9_2::from_raw(349);
    dec9_2 cr = c.round();
    TEST(cr.raw() == 300, "round(3.49) raw == 300");

    // 3.51 -> 4.00
    dec9_2 d = dec9_2::from_raw(351);
    dec9_2 dr = d.round();
    TEST(dr.raw() == 400, "round(3.51) raw == 400");

    // -3.49 -> -3.00
    dec9_2 e = dec9_2::from_raw(-349);
    dec9_2 er = e.round();
    TEST(er.raw() == -300, "round(-3.49) raw == -300");

    // -3.51 -> -4.00
    dec9_2 f = dec9_2::from_raw(-351);
    dec9_2 fr = f.round();
    TEST(fr.raw() == -400, "round(-3.51) raw == -400");

    // 0.50 -> 1.00
    dec9_2 g = dec9_2::from_raw(50);
    dec9_2 gr = g.round();
    TEST(gr.raw() == 100, "round(0.50) raw == 100");
    TEST_FLOAT_EQ(gr.to_double(), 1.00, 1e-10);

    // -0.50 -> -1.00
    dec9_2 h = dec9_2::from_raw(-50);
    dec9_2 hr = h.round();
    TEST(hr.raw() == -100, "round(-0.50) raw == -100");
    TEST_FLOAT_EQ(hr.to_double(), -1.00, 1e-10);

    // 3.00 -> 3.00 (exact, no change)
    dec9_2 i = dec9_2::from_raw(300);
    dec9_2 ir = i.round();
    TEST(ir.raw() == 300, "round(3.00) raw == 300");
    TEST(ir.raw() == i.raw(), "round(3.00) unchanged");
}

/* ============================================================================
 *  floor()
 * ============================================================================ */

static void test_floor()
{
    std::printf("=== floor ===\n");

    // 3.75 -> 3.00
    dec9_2 a = dec9_2::from_raw(375);
    dec9_2 af = a.floor();
    TEST(af.raw() == 300, "floor(3.75) raw == 300");
    TEST_FLOAT_EQ(af.to_double(), 3.00, 1e-10);

    // -3.75 -> -4.00
    dec9_2 b = dec9_2::from_raw(-375);
    dec9_2 bf = b.floor();
    TEST(bf.raw() == -400, "floor(-3.75) raw == -400");
    TEST_FLOAT_EQ(bf.to_double(), -4.00, 1e-10);

    // 3.00 -> 3.00
    dec9_2 c = dec9_2::from_raw(300);
    dec9_2 cf = c.floor();
    TEST(cf.raw() == 300, "floor(3.00) raw == 300");
    TEST(cf.raw() == c.raw(), "floor(3.00) unchanged");

    // -3.00 -> -3.00
    dec9_2 d = dec9_2::from_raw(-300);
    dec9_2 df = d.floor();
    TEST(df.raw() == -300, "floor(-3.00) raw == -300");
    TEST(df.raw() == d.raw(), "floor(-3.00) unchanged");

    // 0.01 -> 0.00
    dec9_2 e = dec9_2::from_raw(1);
    dec9_2 ef = e.floor();
    TEST(ef.raw() == 0, "floor(0.01) raw == 0");

    // -0.01 -> -1.00
    dec9_2 f = dec9_2::from_raw(-1);
    dec9_2 ff = f.floor();
    TEST(ff.raw() == -100, "floor(-0.01) raw == -100");
    TEST_FLOAT_EQ(ff.to_double(), -1.00, 1e-10);
}

/* ============================================================================
 *  ceil()
 * ============================================================================ */

static void test_ceil()
{
    std::printf("=== ceil ===\n");

    // 3.25 -> 4.00
    dec9_2 a = dec9_2::from_raw(325);
    dec9_2 ac = a.ceil();
    TEST(ac.raw() == 400, "ceil(3.25) raw == 400");
    TEST_FLOAT_EQ(ac.to_double(), 4.00, 1e-10);

    // -3.25 -> -3.00
    dec9_2 b = dec9_2::from_raw(-325);
    dec9_2 bc = b.ceil();
    TEST(bc.raw() == -300, "ceil(-3.25) raw == -300");
    TEST_FLOAT_EQ(bc.to_double(), -3.00, 1e-10);

    // 3.00 -> 3.00
    dec9_2 c = dec9_2::from_raw(300);
    dec9_2 cc = c.ceil();
    TEST(cc.raw() == 300, "ceil(3.00) raw == 300");
    TEST(cc.raw() == c.raw(), "ceil(3.00) unchanged");

    // -3.00 -> -3.00
    dec9_2 d = dec9_2::from_raw(-300);
    dec9_2 dc = d.ceil();
    TEST(dc.raw() == -300, "ceil(-3.00) raw == -300");
    TEST(dc.raw() == d.raw(), "ceil(-3.00) unchanged");

    // 0.01 -> 1.00
    dec9_2 e = dec9_2::from_raw(1);
    dec9_2 ec = e.ceil();
    TEST(ec.raw() == 100, "ceil(0.01) raw == 100");
    TEST_FLOAT_EQ(ec.to_double(), 1.00, 1e-10);

    // -0.01 -> 0.00
    dec9_2 f = dec9_2::from_raw(-1);
    dec9_2 fc = f.ceil();
    TEST(fc.raw() == 0, "ceil(-0.01) raw == 0");
}

/* ============================================================================
 *  Scale=0 no-op
 * ============================================================================ */

static void test_scale_zero_noop()
{
    std::printf("=== Scale=0 no-op ===\n");

    using dec_int = decimal<9, 0>;

    // Positive value
    dec_int a = dec_int::from_raw(42);
    TEST(a.trunc().raw() == 42, "scale=0 trunc(42) == 42");
    TEST(a.round().raw() == 42, "scale=0 round(42) == 42");
    TEST(a.floor().raw() == 42, "scale=0 floor(42) == 42");
    TEST(a.ceil().raw()  == 42, "scale=0 ceil(42) == 42");

    // Negative value
    dec_int b = dec_int::from_raw(-42);
    TEST(b.trunc().raw() == -42, "scale=0 trunc(-42) == -42");
    TEST(b.round().raw() == -42, "scale=0 round(-42) == -42");
    TEST(b.floor().raw() == -42, "scale=0 floor(-42) == -42");
    TEST(b.ceil().raw()  == -42, "scale=0 ceil(-42) == -42");

    // Zero
    dec_int z = dec_int::from_raw(0);
    TEST(z.trunc().raw() == 0, "scale=0 trunc(0) == 0");
    TEST(z.round().raw() == 0, "scale=0 round(0) == 0");
    TEST(z.floor().raw() == 0, "scale=0 floor(0) == 0");
    TEST(z.ceil().raw()  == 0, "scale=0 ceil(0) == 0");
}

/* ============================================================================
 *  Different scales: dec18_4 (scale=4)
 * ============================================================================ */

static void test_different_scales()
{
    std::printf("=== Different scales (dec18_4) ===\n");

    // 3.7500 -> trunc -> 3.0000
    dec18_4 a = dec18_4::from_raw(37500);
    dec18_4 at = a.trunc();
    TEST(at.raw() == 30000, "dec18_4 trunc(3.7500) raw == 30000");
    TEST_FLOAT_EQ(at.to_double(), 3.0000, 1e-10);

    // 3.5000 -> round -> 4.0000
    dec18_4 b = dec18_4::from_raw(35000);
    dec18_4 br = b.round();
    TEST(br.raw() == 40000, "dec18_4 round(3.5000) raw == 40000");
    TEST_FLOAT_EQ(br.to_double(), 4.0000, 1e-10);

    // -3.7500 -> floor -> -4.0000
    dec18_4 c = dec18_4::from_raw(-37500);
    dec18_4 cf = c.floor();
    TEST(cf.raw() == -40000, "dec18_4 floor(-3.7500) raw == -40000");
    TEST_FLOAT_EQ(cf.to_double(), -4.0000, 1e-10);

    // 3.2500 -> ceil -> 4.0000
    dec18_4 d = dec18_4::from_raw(32500);
    dec18_4 dc = d.ceil();
    TEST(dc.raw() == 40000, "dec18_4 ceil(3.2500) raw == 40000");
    TEST_FLOAT_EQ(dc.to_double(), 4.0000, 1e-10);

    // -0.0001 -> floor -> -1.0000
    dec18_4 e = dec18_4::from_raw(-1);
    dec18_4 ef = e.floor();
    TEST(ef.raw() == -10000, "dec18_4 floor(-0.0001) raw == -10000");

    // 0.0001 -> ceil -> 1.0000
    dec18_4 f = dec18_4::from_raw(1);
    dec18_4 fc = f.ceil();
    TEST(fc.raw() == 10000, "dec18_4 ceil(0.0001) raw == 10000");
}

/* ============================================================================
 *  Edge cases: saturation near min/max boundary
 * ============================================================================ */

static void test_edge_saturation()
{
    std::printf("=== Edge saturation ===\n");

    // dec9_2: max_raw = 999999999, which represents 9999999.99
    // ceil(9999999.99): q = 9999999, r = 99 (>0), q -> 10000000
    //   result = 10000000 * 100 = 1000000000 > max_raw => saturate
    dec9_2 a = dec9_2::from_raw(999999999);
    dec9_2 ac = a.ceil();
    TEST(ac.raw() == 999999999, "ceil(max) saturates to max_raw");

    // floor(-9999999.99): q = -9999999, r = -99 (<0), q -> -10000000
    //   result = -10000000 * 100 = -1000000000 < min_raw => saturate
    dec9_2 b = dec9_2::from_raw(-999999999);
    dec9_2 bf = b.floor();
    TEST(bf.raw() == -999999999, "floor(min) saturates to min_raw");

    // round(9999999.49): q = 9999999, r = 49, abs_r(49) < half(50) -> q stays 9999999
    //   result = 9999999 * 100 = 999999900
    dec9_2 c = dec9_2::from_raw(999999949);
    dec9_2 cr = c.round();
    TEST(cr.raw() == 999999900, "round(9999999.49) raw == 999999900");

    // round(9999999.50): q = 9999999, r = 50, abs_r(50) >= half(50) -> q -> 10000000
    //   result = 10000000 * 100 = 1000000000 > max_raw => saturate
    dec9_2 d = dec9_2::from_raw(999999950);
    dec9_2 dr = d.round();
    TEST(dr.raw() == 999999999, "round(9999999.50) saturates to max_raw");

    // round(-9999999.50): q = -9999999, r = -50, abs_r(50) >= half(50) -> q -> -10000000
    //   result = -10000000 * 100 = -1000000000 < min_raw => saturate
    dec9_2 e = dec9_2::from_raw(-999999950);
    dec9_2 er = e.round();
    TEST(er.raw() == -999999999, "round(-9999999.50) saturates to min_raw");

    // trunc: always in range (removes fractional part, |result| <= |original|)
    dec9_2 f = dec9_2::from_raw(999999999);
    dec9_2 ft = f.trunc();
    TEST(ft.raw() == 999999900, "trunc(max) raw == 999999900");

    dec9_2 g = dec9_2::from_raw(-999999999);
    dec9_2 gt = g.trunc();
    TEST(gt.raw() == -999999900, "trunc(min) raw == -999999900");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== test_decimal_math ===\n\n");

    test_trunc();
    test_round();
    test_floor();
    test_ceil();
    test_scale_zero_noop();
    test_different_scales();
    test_edge_saturation();

    std::printf("\nResults: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
