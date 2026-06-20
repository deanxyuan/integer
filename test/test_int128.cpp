/**
 * @file test_int128.cpp
 * @brief fx::fx_int128 全面单元测试
 *
 * 仅在平台没有原生 __int128 时编译（MSVC、旧 GCC 等）。
 */

#include <fx/detail/int128.h>
#include <cstdio>
#include <cstdint>
#include <climits>

#if !defined(FX_HAS_INT128)

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

/* ============================================================================
 *  构造
 * ============================================================================ */

static void test_construct_default()
{
    std::printf("=== Construction: default ===\n");
    fx::fx_int128 a;
    TEST(a.lo == 0, "default lo == 0");
    TEST(a.hi == 0, "default hi == 0");
}

static void test_construct_from_int64()
{
    std::printf("=== Construction: from int64_t ===\n");

    /* 正数 */
    fx::fx_int128 pos(42);
    TEST(pos.lo == 42, "positive lo == 42");
    TEST(pos.hi == 0,  "positive hi == 0");

    /* 负数 — 符号扩展到 hi */
    fx::fx_int128 neg(-1);
    TEST(neg.lo == -1, "negative lo == -1");
    TEST(neg.hi == -1, "negative hi == -1 (sign extend)");

    fx::fx_int128 neg2(-100);
    TEST(neg2.lo == -100, "negative lo == -100");
    TEST(neg2.hi == -1,   "negative hi == -1");

    /* 零 */
    fx::fx_int128 zero(0);
    TEST(zero.lo == 0, "zero lo == 0");
    TEST(zero.hi == 0, "zero hi == 0");

    /* INT64_MAX */
    fx::fx_int128 mx(INT64_MAX);
    TEST(mx.lo == INT64_MAX, "INT64_MAX lo");
    TEST(mx.hi == 0,         "INT64_MAX hi == 0");

    /* INT64_MIN */
    fx::fx_int128 mn(INT64_MIN);
    TEST(mn.lo == INT64_MIN, "INT64_MIN lo");
    TEST(mn.hi == -1,        "INT64_MIN hi == -1");
}

static void test_construct_from_hi_lo()
{
    std::printf("=== Construction: from hi/lo pair ===\n");

    fx::fx_int128 a(5, 10);
    TEST(a.hi == 5,  "hi == 5");
    TEST(a.lo == 10, "lo == 10");

    fx::fx_int128 b(-3, -7);
    TEST(b.hi == -3, "negative hi == -3");
    TEST(b.lo == -7, "negative lo == -7");

    fx::fx_int128 c(INT64_MIN, 0);
    TEST(c.hi == INT64_MIN, "INT64_MIN hi");
    TEST(c.lo == 0,         "lo == 0");
}

/* ============================================================================
 *  算术: 加法
 * ============================================================================ */

static void test_add()
{
    std::printf("=== Arithmetic: addition ===\n");

    /* 正 + 正 */
    fx::fx_int128 a(0, 100);
    fx::fx_int128 b(0, 200);
    fx::fx_int128 r = a + b;
    TEST(r.hi == 0,  "100+200 hi == 0");
    TEST(r.lo == 300, "100+200 lo == 300");

    /* 负 + 负 */
    fx::fx_int128 c(-1, -100);
    fx::fx_int128 d(-1, -200);
    r = c + d;
    TEST(r.hi == -1,  "(-100)+(-200) hi == -1");
    TEST(r.lo == -300, "(-100)+(200) lo == -300");

    /* 进位传播: lo 溢出进位到 hi */
    fx::fx_int128 e(0, -1);   /* lo = 0xFFFFFFFFFFFFFFFF */
    fx::fx_int128 f(0, 1);
    r = e + f;
    TEST(r.hi == 1, "carry: hi == 1");
    TEST(r.lo == 0, "carry: lo == 0");

    /* hi + hi 进位 */
    fx::fx_int128 g(1, 0);
    fx::fx_int128 h(INT64_MAX, 0);
    r = g + h;
    TEST(r.hi == (int64_t)INT64_MIN, "hi overflow wraps");
}

/* ============================================================================
 *  算术: 减法
 * ============================================================================ */

static void test_sub()
{
    std::printf("=== Arithmetic: subtraction ===\n");

    /* 正 - 正 */
    fx::fx_int128 a(0, 300);
    fx::fx_int128 b(0, 100);
    fx::fx_int128 r = a - b;
    TEST(r.hi == 0,  "300-100 hi == 0");
    TEST(r.lo == 200, "300-100 lo == 200");

    /* 借位传播 */
    fx::fx_int128 c(1, 0);
    fx::fx_int128 d(0, 1);
    r = c - d;
    TEST(r.hi == 0,                 "borrow: hi == 0");
    TEST(r.lo == (int64_t)UINT64_MAX, "borrow: lo == UINT64_MAX");

    /* 负 - 正 */
    fx::fx_int128 e(-1, -50);
    fx::fx_int128 f(0, 50);
    r = e - f;
    TEST(r.hi == -1,  "(-50)-50 hi == -1");
    TEST(r.lo == -100, "(-50)-50 lo == -100");

    /* 自身相减 */
    fx::fx_int128 g(7, 12345);
    r = g - g;
    TEST(r.hi == 0, "self-sub hi == 0");
    TEST(r.lo == 0, "self-sub lo == 0");
}

/* ============================================================================
 *  算术: 乘法
 * ============================================================================ */

static void test_mul()
{
    std::printf("=== Arithmetic: multiplication ===\n");

    /* 正 * 正 */
    fx::fx_int128 a(0, 7);
    fx::fx_int128 b(0, 6);
    fx::fx_int128 r = a * b;
    TEST(r.hi == 0,  "7*6 hi == 0");
    TEST(r.lo == 42, "7*6 lo == 42");

    /* 负 * 负 = 正 */
    fx::fx_int128 c(-1, -3);
    fx::fx_int128 d(-1, -2);
    r = c * d;
    TEST(r.hi == 0, "(-3)*(-2) hi == 0");
    TEST(r.lo == 6, "(-3)*(-2) lo == 6");

    /* 正 * 负 = 负 */
    fx::fx_int128 e(0, 5);
    fx::fx_int128 f(-1, -3);
    r = e * f;
    TEST(r.hi == -1, "5*(-3) hi == -1");
    TEST(r.lo == -15, "5*(-3) lo == -15");

    /* 零 */
    fx::fx_int128 g(0, 100);
    fx::fx_int128 h(0, 0);
    r = g * h;
    TEST(r.hi == 0, "100*0 hi == 0");
    TEST(r.lo == 0, "100*0 lo == 0");

    /* 大数乘法 — 产生进位到 hi */
    /* 2^32 * 2^32 = 2^64 → {1, 0} */
    fx::fx_int128 i(0, (int64_t)0x100000000LL);
    fx::fx_int128 j(0, (int64_t)0x100000000LL);
    r = i * j;
    TEST(r.hi == 1, "2^32 * 2^32 hi == 1");
    TEST(r.lo == 0, "2^32 * 2^32 lo == 0");

    /* 涉及 hi 参与乘法: (2*2^64+3) * (5*2^64+7) = 10*2^128 + 29*2^64 + 21
       截断到 128 位: {29, 21} */
    fx::fx_int128 k(2, 3);
    fx::fx_int128 l(5, 7);
    r = k * l;
    TEST(r.hi == 29, "hi-part mul hi == 29");
    TEST(r.lo == 21, "hi-part mul lo == 21");

    /* INT64_MAX * 2 不溢出 lo 到 hi */
    fx::fx_int128 m(0, INT64_MAX);
    fx::fx_int128 n(0, 2);
    r = m * n;
    TEST(r.hi == 0,                    "INT64_MAX*2 hi == 0");
    TEST(r.lo == (int64_t)0xFFFFFFFFFFFFFFFE, "INT64_MAX*2 lo correct");
}

/* ============================================================================
 *  算术: 除法
 * ============================================================================ */

static void test_div()
{
    std::printf("=== Arithmetic: division ===\n");

    /* 正 / 正 */
    fx::fx_int128 a(0, 100);
    fx::fx_int128 b(0, 7);
    fx::fx_int128 r = a / b;
    TEST(r.hi == 0,  "100/7 hi == 0");
    TEST(r.lo == 14, "100/7 lo == 14");

    /* 负 / 正 */
    fx::fx_int128 c(-1, -100);
    fx::fx_int128 d(0, 7);
    r = c / d;
    TEST(r.hi == -1,  "(-100)/7 hi == -1");
    TEST(r.lo == -14, "(-100)/7 lo == -14");

    /* 负 / 负 = 正 */
    fx::fx_int128 e(-1, -100);
    fx::fx_int128 f(-1, -7);
    r = e / f;
    TEST(r.hi == 0,  "(-100)/(-7) hi == 0");
    TEST(r.lo == 14, "(-100)/(-7) lo == 14");

    /* 除零 → 返回 0 */
    fx::fx_int128 g(0, 42);
    fx::fx_int128 h(0, 0);
    r = g / h;
    TEST(r.hi == 0, "div-by-zero hi == 0");
    TEST(r.lo == 0, "div-by-zero lo == 0");

    /* 0 / n = 0 */
    fx::fx_int128 zero(0, 0);
    fx::fx_int128 n(0, 99);
    r = zero / n;
    TEST(r.hi == 0, "0/n hi == 0");
    TEST(r.lo == 0, "0/n lo == 0");

    /* 整除无余数 */
    fx::fx_int128 i(0, 84);
    fx::fx_int128 j(0, 4);
    r = i / j;
    TEST(r.lo == 21, "84/4 == 21");

    /* INT64_MIN / -1 — 绝对值溢出饱和，不应崩溃 */
    fx::fx_int128 k(INT64_MIN, 0);
    fx::fx_int128 m1(-1, -1);
    r = k / m1;
    /* 饱和后 abs(INT64_MIN,0) = (INT64_MAX,INT64_MAX), / 1 = (INT64_MAX,INT64_MAX),
       再取负 = -(2^127 - 2^63 - 1) */
    TEST(r.hi < 0 == false, "INT64_MIN/-1 result is positive");
}

/* ============================================================================
 *  算术: 取模
 * ============================================================================ */

static void test_mod()
{
    std::printf("=== Arithmetic: modulo ===\n");

    /* 基本取模 */
    fx::fx_int128 a(0, 100);
    fx::fx_int128 b(0, 7);
    fx::fx_int128 r = a % b;
    TEST(r.hi == 0, "100%7 hi == 0");
    TEST(r.lo == 2, "100%7 lo == 2");

    /* 整除时余数为 0 */
    fx::fx_int128 c(0, 84);
    fx::fx_int128 d(0, 4);
    r = c % d;
    TEST(r.lo == 0, "84%4 == 0");

    /* 负数取模 */
    fx::fx_int128 e(-1, -100);
    fx::fx_int128 f(0, 7);
    r = e % f;
    TEST(r.lo == -2, "(-100)%7 == -2");
}

/* ============================================================================
 *  一元取负
 * ============================================================================ */

static void test_unary_neg()
{
    std::printf("=== Unary negation ===\n");

    /* 正常值取负 */
    fx::fx_int128 a(0, 42);
    fx::fx_int128 r = -a;
    TEST(r.hi == -1,  "-(42) hi == -1");
    TEST(r.lo == -42, "-(42) lo == -42");

    /* 负值取负 */
    fx::fx_int128 b(-1, -99);
    r = -b;
    TEST(r.hi == 0,  "-(-99) hi == 0");
    TEST(r.lo == 99, "-(-99) lo == 99");

    /* 零取负 */
    fx::fx_int128 c(0, 0);
    r = -c;
    TEST(r.hi == 0, "-(0) hi == 0");
    TEST(r.lo == 0, "-(0) lo == 0");

    /* 最小值饱和: -(INT64_MIN, 0) = (INT64_MAX, INT64_MAX) */
    fx::fx_int128 d(INT64_MIN, 0);
    r = -d;
    TEST(r.hi == INT64_MAX, "neg-min hi saturated to INT64_MAX");
    TEST(r.lo == INT64_MAX, "neg-min lo saturated to INT64_MAX");
}

/* ============================================================================
 *  位运算: & | ^ ~
 * ============================================================================ */

static void test_bitwise()
{
    std::printf("=== Bitwise: AND / OR / XOR / NOT ===\n");

    fx::fx_int128 a(0x00FF00FF, 0xFF00FF00);
    fx::fx_int128 b(0x0F0F0F0F, 0x0F0F0F0F);

    /* AND */
    fx::fx_int128 r = a & b;
    TEST(r.hi == (int64_t)0x000F000F, "AND hi");
    TEST(r.lo == (int64_t)0x0F000F00, "AND lo");

    /* OR */
    r = a | b;
    TEST(r.hi == (int64_t)(0x00FF00FFULL | 0x0F0F0F0FULL), "OR hi");
    TEST(r.lo == (int64_t)(0xFF00FF00ULL | 0x0F0F0F0FULL), "OR lo");

    /* XOR */
    r = a ^ b;
    TEST(r.hi == (int64_t)(0x00FF00FFULL ^ 0x0F0F0F0FULL), "XOR hi");
    TEST(r.lo == (int64_t)(0xFF00FF00ULL ^ 0x0F0F0F0FULL), "XOR lo");

    /* NOT */
    fx::fx_int128 c(0, 0);
    r = ~c;
    TEST(r.hi == -1, "~(0) hi == -1");
    TEST(r.lo == -1, "~(0) lo == -1");

    fx::fx_int128 d(-1, -1);
    r = ~d;
    TEST(r.hi == 0, "~(-1) hi == 0");
    TEST(r.lo == 0, "~(-1) lo == 0");
}

/* ============================================================================
 *  位运算: 移位
 * ============================================================================ */

static void test_shift_left()
{
    std::printf("=== Bitwise: left shift ===\n");

    /* 0 位移位 — 不变 */
    fx::fx_int128 a(1, 1);
    fx::fx_int128 r = a << 0;
    TEST(r.hi == 1, "shl 0 hi unchanged");
    TEST(r.lo == 1, "shl 0 lo unchanged");

    /* 基本左移 */
    fx::fx_int128 b(0, 1);
    r = b << 1;
    TEST(r.hi == 0, "1<<1 hi == 0");
    TEST(r.lo == 2, "1<<1 lo == 2");

    /* 跨越 lo/hi 边界: 1 << 63 溢出到 hi 的 bit 0 */
    fx::fx_int128 c(0, 1);
    r = c << 63;
    TEST(r.hi == 0, "1<<63 hi == 0");
    TEST(r.lo == (int64_t)INT64_MIN, "1<<63 lo == INT64_MIN");

    /* 64 位移位: lo 移到 hi */
    fx::fx_int128 d(0, 1);
    r = d << 64;
    TEST(r.hi == 1, "1<<64 hi == 1");
    TEST(r.lo == 0, "1<<64 lo == 0");

    /* 128 位移位 → 清零 */
    fx::fx_int128 e(1, 1);
    r = e << 128;
    TEST(r.hi == 0, "shl 128 hi == 0");
    TEST(r.lo == 0, "shl 128 lo == 0");

    /* >128 位移位 → 清零 */
    r = e << 200;
    TEST(r.hi == 0, "shl 200 hi == 0");
    TEST(r.lo == 0, "shl 200 lo == 0");

    /* 中间移位: 带 hi 和 lo */
    fx::fx_int128 f(0x0000000000000001, 0x0000000000000000);
    r = f << 4;
    TEST(r.hi == 0x10, "hi<<4");
    TEST(r.lo == 0,    "lo<<4");
}

static void test_shift_right()
{
    std::printf("=== Bitwise: right shift ===\n");

    /* 0 位移位 — 不变 */
    fx::fx_int128 a(2, 3);
    fx::fx_int128 r = a >> 0;
    TEST(r.hi == 2, "shr 0 hi unchanged");
    TEST(r.lo == 3, "shr 0 lo unchanged");

    /* 基本右移 */
    fx::fx_int128 b(0, 64);
    r = b >> 3;
    TEST(r.hi == 0, "64>>3 hi == 0");
    TEST(r.lo == 8, "64>>3 lo == 8");

    /* hi 移入 lo */
    fx::fx_int128 c(1, 0);
    r = c >> 64;
    TEST(r.hi == 0, "hi>>64 hi == 0");
    TEST(r.lo == 1, "hi>>64 lo == 1");

    /* 128 位移位 → 0（正数） */
    fx::fx_int128 d(1, 1);
    r = d >> 128;
    TEST(r.hi == 0, "shr 128 pos hi == 0");
    TEST(r.lo == 0, "shr 128 pos lo == 0");

    /* 128 位移位 → -1（负数） */
    fx::fx_int128 e(-1, -1);
    r = e >> 128;
    TEST(r.hi == -1, "shr 128 neg hi == -1");
    TEST(r.lo == -1, "shr 128 neg lo == -1");

    /* 算术右移: 负数高位补 1 */
    fx::fx_int128 f(INT64_MIN, 0);  /* -2^127 */
    r = f >> 1;
    TEST(r.hi == (int64_t)0xC000000000000000ULL, "arith shr: hi fill 1");
    TEST(r.lo == 0,                               "arith shr: lo");

    /* 跨越 hi/lo 边界 */
    fx::fx_int128 g(0, 0x8000000000000000LL);  /* 2^63 */
    r = g >> 63;
    TEST(r.hi == 0, "2^63>>63 hi == 0");
    TEST(r.lo == 1, "2^63>>63 lo == 1");
}

/* ============================================================================
 *  比较运算
 * ============================================================================ */

static void test_comparison()
{
    std::printf("=== Comparison ===\n");

    fx::fx_int128 a(5, 10);
    fx::fx_int128 b(5, 10);
    fx::fx_int128 c(5, 20);
    fx::fx_int128 d(6, 10);

    /* == */
    TEST(a == b, "5,10 == 5,10");
    TEST(!(a == c), "!(5,10 == 5,20)");

    /* != */
    TEST(a != c, "5,10 != 5,20");
    TEST(a != d, "5,10 != 6,10");
    TEST(!(a != b), "!(5,10 != 5,10)");

    /* < : hi 不同 */
    TEST(a < d, "5,10 < 6,10 (hi differs)");
    TEST(!(d < a), "!(6,10 < 5,10)");

    /* < : hi 相同, lo 不同 */
    TEST(a < c, "5,10 < 5,20 (same hi)");
    TEST(!(c < a), "!(5,20 < 5,10)");

    /* > */
    TEST(d > a, "6,10 > 5,10");
    TEST(c > a, "5,20 > 5,10");
    TEST(!(a > d), "!(5,10 > 6,10)");

    /* <= */
    TEST(a <= b, "5,10 <= 5,10");
    TEST(a <= c, "5,10 <= 5,20");
    TEST(!(c <= a), "!(5,20 <= 5,10)");

    /* >= */
    TEST(a >= b, "5,10 >= 5,10");
    TEST(c >= a, "5,20 >= 5,10");
    TEST(!(a >= c), "!(5,10 >= 5,20)");

    /* 跨越 hi 边界: lo 很大但 hi 小 */
    fx::fx_int128 e(0, -1);  /* lo = UINT64_MAX, hi = 0 */
    fx::fx_int128 f(1, 0);
    TEST(e < f, "0,UINT64_MAX < 1,0 (hi priority)");

    /* 负数比较 */
    fx::fx_int128 g(-1, -1);
    fx::fx_int128 h(0, 0);
    TEST(g < h, "-1,-1 < 0,0 (negative < non-negative)");
    TEST(h > g, "0,0 > -1,-1");

    /* 同 hi 负数比较 lo */
    fx::fx_int128 i(-1, -100);
    fx::fx_int128 j(-1, -50);
    /* lo 为负时，(uint64_t)(-100) = 0x...9C < (uint64_t)(-50) = 0x...CE，所以 i < j */
    TEST(i < j, "(-1,-100) < (-1,-50) unsigned lo compare");
    TEST(j > i, "(-1,-50) > (-1,-100)");
}

/* ============================================================================
 *  边界值
 * ============================================================================ */

static void test_boundary()
{
    std::printf("=== Boundary values ===\n");

    /* INT64_MIN 作为 hi */
    fx::fx_int128 a(INT64_MIN, 0);
    TEST(a.hi == INT64_MIN, "INT64_MIN hi preserved");
    TEST(a.lo == 0,         "lo == 0");

    /* INT64_MAX 作为 hi */
    fx::fx_int128 b(INT64_MAX, 0);
    TEST(b.hi == INT64_MAX, "INT64_MAX hi preserved");
    TEST(b.lo == 0,         "lo == 0");

    /* -2^127（最小值）*/
    fx::fx_int128 c(INT64_MIN, 0);
    /* 左移 1 不改变表示，但我们可以验证加减 */
    fx::fx_int128 d = c + fx::fx_int128(0, 1);
    TEST(d.hi == INT64_MIN, "min+1 hi unchanged");
    TEST(d.lo == 1,         "min+1 lo == 1");

    /* 2^127 - 1（最大正数）= {INT64_MAX, -1} 因为 lo = UINT64_MAX */
    fx::fx_int128 e(INT64_MAX, -1);
    TEST(e.hi == INT64_MAX, "max pos hi == INT64_MAX");
    TEST(e.lo == -1,        "max pos lo == -1 (UINT64_MAX)");

    /* INT64_MAX 边界加法溢出 */
    fx::fx_int128 f(INT64_MAX, -1);
    fx::fx_int128 g(0, 1);
    fx::fx_int128 r = f + g;
    /* INT64_MAX * 2^64 + UINT64_MAX + 1 = INT64_MAX * 2^64 + 2^64 = (INT64_MAX+1) * 2^64 */
    /* 但 INT64_MAX + 1 溢出为 INT64_MIN */
    TEST(r.hi == INT64_MIN, "max+1 wraps hi to INT64_MIN");
    TEST(r.lo == 0,         "max+1 lo == 0");

    /* INT64_MIN 边界减法下溢: -2^127 - 1 wraps to 2^127 - 1 = {INT64_MAX, UINT64_MAX} */
    fx::fx_int128 h(INT64_MIN, 0);
    fx::fx_int128 i(0, 1);
    r = h - i;
    TEST(r.hi == INT64_MAX, "min-1 hi wraps to INT64_MAX");
    TEST(r.lo == -1,        "min-1 lo == -1 (UINT64_MAX)");
}

/* ============================================================================
 *  转换
 * ============================================================================ */

static void test_conversion()
{
    std::printf("=== Conversions ===\n");

    /* explicit operator int64_t — 返回 lo */
    fx::fx_int128 a(5, 42);
    TEST((int64_t)a == 42, "cast int64_t returns lo");

    fx::fx_int128 b(-1, -99);
    TEST((int64_t)b == -99, "cast int64_t negative lo");

    /* explicit operator bool */
    fx::fx_int128 c(0, 0);
    TEST(!(bool)c, "bool(0,0) == false");

    fx::fx_int128 d(0, 1);
    TEST((bool)d, "bool(0,1) == true");

    fx::fx_int128 e(1, 0);
    TEST((bool)e, "bool(1,0) == true");

    fx::fx_int128 f(-1, 0);
    TEST((bool)f, "bool(-1,0) == true");
}

/* ============================================================================
 *  复合赋值
 * ============================================================================ */

static void test_compound()
{
    std::printf("=== Compound assignment ===\n");

    /* += */
    fx::fx_int128 a(0, 10);
    a += fx::fx_int128(0, 20);
    TEST(a.lo == 30, "+= result");

    /* -= */
    a -= fx::fx_int128(0, 10);
    TEST(a.lo == 20, "-= result");

    /* *= */
    fx::fx_int128 b(0, 5);
    b *= fx::fx_int128(0, 6);
    TEST(b.lo == 30, "*= result");

    /* /= */
    b /= fx::fx_int128(0, 5);
    TEST(b.lo == 6, "/= result");

    /* %= */
    fx::fx_int128 c(0, 17);
    c %= fx::fx_int128(0, 5);
    TEST(c.lo == 2, "%= result");
}

/* ============================================================================
 *  复杂组合场景
 * ============================================================================ */

static void test_combined()
{
    std::printf("=== Combined scenarios ===\n");

    /* (a + b) * c */
    fx::fx_int128 a(0, 10);
    fx::fx_int128 b(0, 20);
    fx::fx_int128 c(0, 3);
    fx::fx_int128 r = (a + b) * c;
    TEST(r.lo == 90, "(10+20)*3 == 90");

    /* 移位后加法 */
    fx::fx_int128 d(0, 1);
    r = (d << 32) + fx::fx_int128(0, 100);
    TEST(r.hi == 0,                   "(1<<32)+100 hi");
    TEST(r.lo == (int64_t)(0x100000000LL + 100), "(1<<32)+100 lo");

    /* 位运算后取负 */
    fx::fx_int128 e(0, 0xFF);
    fx::fx_int128 f(0, 0x0F);
    r = -(e & f);
    TEST(r.hi == -1, "-(0xFF & 0x0F) hi");
    TEST(r.lo == -15, "-(0xFF & 0x0F) lo == -15");

    /* 乘法后取模 (验证乘法正确性通过除法/取模) */
    fx::fx_int128 g(0, 123456789);
    fx::fx_int128 h(0, 987654321);
    r = g * h;
    fx::fx_int128 q = r / g;
    TEST(q.hi == h.hi, "(a*b)/a == b hi");
    TEST(q.lo == h.lo, "(a*b)/a == b lo");

    /* 取模恒等式: (a/b)*b + (a%b) == a */
    fx::fx_int128 m(0, 1000000);
    fx::fx_int128 n(0, 777);
    fx::fx_int128 quot = m / n;
    fx::fx_int128 rem = m % n;
    fx::fx_int128 check = quot * n + rem;
    TEST(check.hi == m.hi, "divmod identity hi");
    TEST(check.lo == m.lo, "divmod identity lo");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== fx_int128 Unit Tests ===\n\n");

    test_construct_default();
    test_construct_from_int64();
    test_construct_from_hi_lo();

    test_add();
    test_sub();
    test_mul();
    test_div();
    test_mod();

    test_unary_neg();

    test_bitwise();
    test_shift_left();
    test_shift_right();

    test_comparison();

    test_boundary();
    test_conversion();
    test_compound();
    test_combined();

    std::printf("\n--- Results: %d passed, %d failed ---\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}

#else /* FX_HAS_INT128 */

int main()
{
    std::printf("SKIP: fx_int128 tests (native __int128 available)\n");
    return 0;
}

#endif /* FX_HAS_INT128 */
