/**
 * @file test_align.cpp
 * @brief align.h — Power-of-2 alignment and bit manipulation unit tests
 */

#include "fx/align.h"
#include <cstdio>
#include <cstdint>
#include <limits>

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

/* ============================================================================
 *  fx_is_pow2
 * ============================================================================ */

static void test_is_pow2()
{
    std::printf("=== fx_is_pow2 ===\n");

    /* 0 is not a power of two */
    TEST(!fx::fx_is_pow2(0), "is_pow2(0) == false");

    /* 1 = 2^0 */
    TEST(fx::fx_is_pow2(1), "is_pow2(1) == true");

    /* powers of two */
    TEST(fx::fx_is_pow2(2), "is_pow2(2) == true");
    TEST(fx::fx_is_pow2(4), "is_pow2(4) == true");
    TEST(fx::fx_is_pow2(8), "is_pow2(8) == true");
    TEST(fx::fx_is_pow2(16), "is_pow2(16) == true");

    /* non-powers of two */
    TEST(!fx::fx_is_pow2(3), "is_pow2(3) == false");
    TEST(!fx::fx_is_pow2(5), "is_pow2(5) == false");
    TEST(!fx::fx_is_pow2(7), "is_pow2(7) == false");
    TEST(!fx::fx_is_pow2(15), "is_pow2(15) == false");

    /* 2^31 */
    TEST(fx::fx_is_pow2(0x80000000u), "is_pow2(0x80000000) == true");
}

/* ============================================================================
 *  fx_align_up<uint32_t>
 * ============================================================================ */

static void test_align_up32()
{
    std::printf("=== fx_align_up<uint32_t> ===\n");

    /* already aligned */
    TEST(fx::fx_align_up<uint32_t>(0, 4) == 0, "align_up(0, 4) == 0");
    TEST(fx::fx_align_up<uint32_t>(8, 4) == 8, "align_up(8, 4) == 8");
    TEST(fx::fx_align_up<uint32_t>(16, 8) == 16, "align_up(16, 8) == 16");

    /* off by 1 */
    TEST(fx::fx_align_up<uint32_t>(1, 4) == 4, "align_up(1, 4) == 4");
    TEST(fx::fx_align_up<uint32_t>(5, 4) == 8, "align_up(5, 4) == 8");
    TEST(fx::fx_align_up<uint32_t>(9, 8) == 16, "align_up(9, 8) == 16");

    /* off by 2 */
    TEST(fx::fx_align_up<uint32_t>(2, 4) == 4, "align_up(2, 4) == 4");
    TEST(fx::fx_align_up<uint32_t>(6, 4) == 8, "align_up(6, 4) == 8");

    /* align to 1 (no-op) */
    TEST(fx::fx_align_up<uint32_t>(123, 1) == 123, "align_up(123, 1) == 123");

    /* large value near max */
    TEST(fx::fx_align_up<uint32_t>(0xFFFFFFFEu, 2) == 0xFFFFFFFEu,
         "align_up(0xFFFFFFFE, 2) == 0xFFFFFFFE");
    TEST(fx::fx_align_up<uint32_t>(0xFFFFFFFDu, 2) == 0xFFFFFFFEu,
         "align_up(0xFFFFFFFD, 2) == 0xFFFFFFFE");
}

/* ============================================================================
 *  fx_align_down<uint32_t>
 * ============================================================================ */

static void test_align_down32()
{
    std::printf("=== fx_align_down<uint32_t> ===\n");

    /* already aligned */
    TEST(fx::fx_align_down<uint32_t>(0, 4) == 0, "align_down(0, 4) == 0");
    TEST(fx::fx_align_down<uint32_t>(8, 4) == 8, "align_down(8, 4) == 8");
    TEST(fx::fx_align_down<uint32_t>(16, 8) == 16, "align_down(16, 8) == 16");

    /* off by 1 */
    TEST(fx::fx_align_down<uint32_t>(1, 4) == 0, "align_down(1, 4) == 0");
    TEST(fx::fx_align_down<uint32_t>(5, 4) == 4, "align_down(5, 4) == 4");
    TEST(fx::fx_align_down<uint32_t>(9, 8) == 8, "align_down(9, 8) == 8");

    /* off by 2 */
    TEST(fx::fx_align_down<uint32_t>(2, 4) == 0, "align_down(2, 4) == 0");
    TEST(fx::fx_align_down<uint32_t>(6, 4) == 4, "align_down(6, 4) == 4");

    /* align to 1 (no-op) */
    TEST(fx::fx_align_down<uint32_t>(123, 1) == 123, "align_down(123, 1) == 123");

    /* large values */
    TEST(fx::fx_align_down<uint32_t>(0xFFFFFFFFu, 4) == 0xFFFFFFFCu,
         "align_down(0xFFFFFFFF, 4) == 0xFFFFFFFC");
    TEST(fx::fx_align_down<uint32_t>(0x80000001u, 0x80000000u) == 0x80000000u,
         "align_down(0x80000001, 0x80000000) == 0x80000000");
}

/* ============================================================================
 *  fx_align_up / fx_align_down — roundtrip invariant
 * ============================================================================ */

static void test_align_roundtrip()
{
    std::printf("=== align_up / align_down roundtrip ===\n");

    /* align_up(x) >= x */
    TEST(fx::fx_align_up<uint32_t>(3, 4) >= 3, "align_up(3,4) >= 3");
    TEST(fx::fx_align_up<uint32_t>(4, 4) >= 4, "align_up(4,4) >= 4");

    /* align_down(x) <= x */
    TEST(fx::fx_align_down<uint32_t>(3, 4) <= 3, "align_down(3,4) <= 3");
    TEST(fx::fx_align_down<uint32_t>(4, 4) <= 4, "align_down(4,4) <= 4");

    /* align_down(align_up(x, a), a) == align_up(x, a) */
    uint32_t au = fx::fx_align_up<uint32_t>(5, 4);
    TEST(fx::fx_align_down<uint32_t>(au, 4) == au,
         "align_down(align_up(5,4), 4) == align_up(5,4)");
}

/* ============================================================================
 *  fx_align_up / fx_align_down — 64-bit
 * ============================================================================ */

static void test_align64()
{
    std::printf("=== fx_align_up/down<uint64_t> ===\n");

    TEST(fx::fx_align_up<uint64_t>(0ull, 4) == 0, "align_up64(0, 4) == 0");
    TEST(fx::fx_align_up<uint64_t>(5ull, 4) == 8, "align_up64(5, 4) == 8");
    TEST(fx::fx_align_down<uint64_t>(5ull, 4) == 4, "align_down64(5, 4) == 4");

    /* large 64-bit values */
    uint64_t big = 0xFFFFFFFFFFFFFFFEull;
    TEST(fx::fx_align_up<uint64_t>(big, 2) == big,
         "align_up64(0xFFFFFFFFFFFFFFFE, 2) == same");
    TEST(fx::fx_align_down<uint64_t>(big + 1, 2) == big,
         "align_down64(0xFFFFFFFFFFFFFFFF, 2) == 0xFFFFFFFFFFFFFFFE");
}

/* ============================================================================
 *  fx_bit_ceil32
 * ============================================================================ */

static void test_bit_ceil32()
{
    std::printf("=== fx_bit_ceil32 ===\n");

    TEST(fx::fx_bit_ceil32(0) == 1, "bit_ceil32(0) == 1");
    TEST(fx::fx_bit_ceil32(1) == 1, "bit_ceil32(1) == 1");
    TEST(fx::fx_bit_ceil32(2) == 2, "bit_ceil32(2) == 2");
    TEST(fx::fx_bit_ceil32(3) == 4, "bit_ceil32(3) == 4");
    TEST(fx::fx_bit_ceil32(4) == 4, "bit_ceil32(4) == 4");
    TEST(fx::fx_bit_ceil32(5) == 8, "bit_ceil32(5) == 8");

    /* 2^30 */
    TEST(fx::fx_bit_ceil32(0x40000000u) == 0x40000000u,
         "bit_ceil32(0x40000000) == 0x40000000");

    /* 2^31 */
    TEST(fx::fx_bit_ceil32(0x80000000u) == 0x80000000u,
         "bit_ceil32(0x80000000) == 0x80000000");

    /* overflow: > 2^31 returns 0 */
    TEST(fx::fx_bit_ceil32(0x80000001u) == 0,
         "bit_ceil32(0x80000001) == 0 (overflow)");
}

/* ============================================================================
 *  fx_bit_ceil64
 * ============================================================================ */

static void test_bit_ceil64()
{
    std::printf("=== fx_bit_ceil64 ===\n");

    TEST(fx::fx_bit_ceil64(0) == 1, "bit_ceil64(0) == 1");
    TEST(fx::fx_bit_ceil64(1) == 1, "bit_ceil64(1) == 1");
    TEST(fx::fx_bit_ceil64(2) == 2, "bit_ceil64(2) == 2");
    TEST(fx::fx_bit_ceil64(3) == 4, "bit_ceil64(3) == 4");
    TEST(fx::fx_bit_ceil64(5) == 8, "bit_ceil64(5) == 8");

    /* 2^62 */
    TEST(fx::fx_bit_ceil64(0x4000000000000000ull) == 0x4000000000000000ull,
         "bit_ceil64(2^62) == 2^62");

    /* 2^63 */
    TEST(fx::fx_bit_ceil64(0x8000000000000000ull) == 0x8000000000000000ull,
         "bit_ceil64(2^63) == 2^63");

    /* overflow: > 2^63 returns 0 */
    TEST(fx::fx_bit_ceil64(0x8000000000000001ull) == 0,
         "bit_ceil64(2^63+1) == 0 (overflow)");
}

/* ============================================================================
 *  fx_bit_floor32
 * ============================================================================ */

static void test_bit_floor32()
{
    std::printf("=== fx_bit_floor32 ===\n");

    TEST(fx::fx_bit_floor32(0) == 0, "bit_floor32(0) == 0");
    TEST(fx::fx_bit_floor32(1) == 1, "bit_floor32(1) == 1");
    TEST(fx::fx_bit_floor32(2) == 2, "bit_floor32(2) == 2");
    TEST(fx::fx_bit_floor32(3) == 2, "bit_floor32(3) == 2");
    TEST(fx::fx_bit_floor32(4) == 4, "bit_floor32(4) == 4");
    TEST(fx::fx_bit_floor32(7) == 4, "bit_floor32(7) == 4");
    TEST(fx::fx_bit_floor32(8) == 8, "bit_floor32(8) == 8");

    /* 2^31 */
    TEST(fx::fx_bit_floor32(0x80000000u) == 0x80000000u,
         "bit_floor32(0x80000000) == 0x80000000");

    /* 0xFFFFFFFF => floor is 2^31 */
    TEST(fx::fx_bit_floor32(0xFFFFFFFFu) == 0x80000000u,
         "bit_floor32(0xFFFFFFFF) == 0x80000000");
}

/* ============================================================================
 *  fx_bit_floor64
 * ============================================================================ */

static void test_bit_floor64()
{
    std::printf("=== fx_bit_floor64 ===\n");

    TEST(fx::fx_bit_floor64(0) == 0, "bit_floor64(0) == 0");
    TEST(fx::fx_bit_floor64(1) == 1, "bit_floor64(1) == 1");
    TEST(fx::fx_bit_floor64(2) == 2, "bit_floor64(2) == 2");
    TEST(fx::fx_bit_floor64(3) == 2, "bit_floor64(3) == 2");
    TEST(fx::fx_bit_floor64(7) == 4, "bit_floor64(7) == 4");
    TEST(fx::fx_bit_floor64(8) == 8, "bit_floor64(8) == 8");

    /* 2^63 */
    TEST(fx::fx_bit_floor64(0x8000000000000000ull) == 0x8000000000000000ull,
         "bit_floor64(2^63) == 2^63");

    /* max uint64 */
    TEST(fx::fx_bit_floor64(0xFFFFFFFFFFFFFFFFull) == 0x8000000000000000ull,
         "bit_floor64(UINT64_MAX) == 2^63");
}

/* ============================================================================
 *  fx_bit_width32
 * ============================================================================ */

static void test_bit_width32()
{
    std::printf("=== fx_bit_width32 ===\n");

    TEST(fx::fx_bit_width32(0) == 0, "bit_width32(0) == 0");
    TEST(fx::fx_bit_width32(1) == 1, "bit_width32(1) == 1");
    TEST(fx::fx_bit_width32(2) == 2, "bit_width32(2) == 2");
    TEST(fx::fx_bit_width32(3) == 2, "bit_width32(3) == 2");
    TEST(fx::fx_bit_width32(7) == 3, "bit_width32(7) == 3");
    TEST(fx::fx_bit_width32(8) == 4, "bit_width32(8) == 4");
    TEST(fx::fx_bit_width32(255) == 8, "bit_width32(255) == 8");
    TEST(fx::fx_bit_width32(256) == 9, "bit_width32(256) == 9");

    /* 2^31 */
    TEST(fx::fx_bit_width32(0x80000000u) == 32, "bit_width32(0x80000000) == 32");
}

/* ============================================================================
 *  fx_bit_width64
 * ============================================================================ */

static void test_bit_width64()
{
    std::printf("=== fx_bit_width64 ===\n");

    TEST(fx::fx_bit_width64(0) == 0, "bit_width64(0) == 0");
    TEST(fx::fx_bit_width64(1) == 1, "bit_width64(1) == 1");
    TEST(fx::fx_bit_width64(2) == 2, "bit_width64(2) == 2");
    TEST(fx::fx_bit_width64(3) == 2, "bit_width64(3) == 2");
    TEST(fx::fx_bit_width64(7) == 3, "bit_width64(7) == 3");
    TEST(fx::fx_bit_width64(8) == 4, "bit_width64(8) == 4");
    TEST(fx::fx_bit_width64(255) == 8, "bit_width64(255) == 8");
    TEST(fx::fx_bit_width64(256) == 9, "bit_width64(256) == 9");

    /* 2^31 */
    TEST(fx::fx_bit_width64(0x80000000u) == 32, "bit_width64(0x80000000) == 32");

    /* 2^63 */
    TEST(fx::fx_bit_width64(0x8000000000000000ull) == 64,
         "bit_width64(2^63) == 64");
}

/* ============================================================================
 *  cross-function consistency checks
 * ============================================================================ */

static void test_consistency()
{
    std::printf("=== Cross-function consistency ===\n");

    /* bit_ceil is always a power of two (when no overflow) */
    for (uint32_t i = 0; i <= 64; i++) {
        uint32_t v = (i == 0) ? 0 : (1u << (i - 1));  /* 0, 1, 2, 4, ..., 2^63 won't work for 32 */
        if (i < 32) {
            v = (i == 0) ? 0 : (1u << (i - 1));
            uint32_t ce = fx::fx_bit_ceil32(v);
            if (ce != 0) {
                TEST(fx::fx_is_pow2(ce), "bit_ceil32 result is pow2");
            }
        }
    }

    /* bit_floor is always a power of two */
    for (uint32_t v = 1; v <= 256; v++) {
        uint32_t fl = fx::fx_bit_floor32(v);
        TEST(fx::fx_is_pow2(fl), "bit_floor32 result is pow2");
    }

    /* bit_ceil(x) >= x */
    for (uint32_t v = 0; v <= 100; v++) {
        uint32_t ce = fx::fx_bit_ceil32(v);
        TEST(ce >= v, "bit_ceil32(x) >= x");
    }

    /* bit_floor(x) <= x */
    for (uint32_t v = 1; v <= 100; v++) {
        uint32_t fl = fx::fx_bit_floor32(v);
        TEST(fl <= v, "bit_floor32(x) <= x");
    }

    /* bit_width(x) == bit_floor(x) == number of bits in bit_floor */
    for (uint32_t v = 1; v <= 256; v++) {
        uint32_t w = fx::fx_bit_width32(v);
        uint32_t fl = fx::fx_bit_floor32(v);
        /* fl should have w bits */
        uint32_t fl_width = fx::fx_bit_width32(fl);
        TEST(fl_width == w, "bit_width(x) == bit_width(bit_floor(x))");
    }
}

/* ============================================================================
 *  constexpr smoke test (compile-time evaluation)
 * ============================================================================ */

static void test_constexpr()
{
    std::printf("=== constexpr smoke ===\n");

    constexpr bool p2 = fx::fx_is_pow2(16);
    static_assert(p2, "constexpr is_pow2(16)");
    TEST(p2, "constexpr is_pow2(16)");

    constexpr uint32_t au = fx::fx_align_up<uint32_t>(5, 4);
    static_assert(au == 8, "constexpr align_up");
    TEST(au == 8, "constexpr align_up(5,4) == 8");

    constexpr uint32_t ad = fx::fx_align_down<uint32_t>(5, 4);
    static_assert(ad == 4, "constexpr align_down");
    TEST(ad == 4, "constexpr align_down(5,4) == 4");

    constexpr uint32_t bc = fx::fx_bit_ceil32(5);
    static_assert(bc == 8, "constexpr bit_ceil");
    TEST(bc == 8, "constexpr bit_ceil32(5) == 8");

    constexpr uint32_t bf = fx::fx_bit_floor32(5);
    static_assert(bf == 4, "constexpr bit_floor");
    TEST(bf == 4, "constexpr bit_floor32(5) == 4");

    constexpr uint32_t bw = fx::fx_bit_width32(255);
    static_assert(bw == 8, "constexpr bit_width");
    TEST(bw == 8, "constexpr bit_width32(255) == 8");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== fx::align Unit Tests ===\n\n");

    test_is_pow2();
    test_align_up32();
    test_align_down32();
    test_align_roundtrip();
    test_align64();
    test_bit_ceil32();
    test_bit_ceil64();
    test_bit_floor32();
    test_bit_floor64();
    test_bit_width32();
    test_bit_width64();
    test_consistency();
    test_constexpr();

    std::printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
