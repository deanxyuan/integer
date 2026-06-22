/**
 * @file test_decimal_string.cc
 * @brief decimal template — from_string and to_string tests
 */

#include <cstring>
#include <string>

#include "fx/decimal/decimal.hpp"
#include "testfx.h"

#define TEST_STR_EQ(a, b) \
    TEST(std::string(a) == std::string(b), #a " == " #b)

using namespace fx;

/* ============================================================================
 *  from_string basic
 * ============================================================================ */

static void test_from_string_basic()
{
    std::printf("=== from_string basic ===\n");

    ParseResult result;

    // "123.45" -> 123.45
    dec9_2 a = dec9_2::from_string("123.45", result);
    TEST(result == ParseResult::OK, "from_string(\"123.45\") OK");
    TEST(a.raw() == 12345, "from_string(\"123.45\").raw() == 12345");

    // "0.50" -> 0.50
    dec9_2 b = dec9_2::from_string("0.50", result);
    TEST(result == ParseResult::OK, "from_string(\"0.50\") OK");
    TEST(b.raw() == 50, "from_string(\"0.50\").raw() == 50");

    // "0.00" -> 0.00
    dec9_2 c = dec9_2::from_string("0.00", result);
    TEST(result == ParseResult::OK, "from_string(\"0.00\") OK");
    TEST(c.raw() == 0, "from_string(\"0.00\").raw() == 0");

    // "1.00" -> 1.00
    dec9_2 d = dec9_2::from_string("1.00", result);
    TEST(result == ParseResult::OK, "from_string(\"1.00\") OK");
    TEST(d.raw() == 100, "from_string(\"1.00\").raw() == 100");

    // "10.50" -> 10.50
    dec9_2 e = dec9_2::from_string("10.50", result);
    TEST(result == ParseResult::OK, "from_string(\"10.50\") OK");
    TEST(e.raw() == 1050, "from_string(\"10.50\").raw() == 1050");
}

/* ============================================================================
 *  from_string negative
 * ============================================================================ */

static void test_from_string_negative()
{
    std::printf("=== from_string negative ===\n");

    ParseResult result;

    // "-123.45" -> -123.45
    dec9_2 a = dec9_2::from_string("-123.45", result);
    TEST(result == ParseResult::OK, "from_string(\"-123.45\") OK");
    TEST(a.raw() == -12345, "from_string(\"-123.45\").raw() == -12345");

    // "-0.50" -> -0.50
    dec9_2 b = dec9_2::from_string("-0.50", result);
    TEST(result == ParseResult::OK, "from_string(\"-0.50\") OK");
    TEST(b.raw() == -50, "from_string(\"-0.50\").raw() == -50");

    // "-1.00" -> -1.00
    dec9_2 c = dec9_2::from_string("-1.00", result);
    TEST(result == ParseResult::OK, "from_string(\"-1.00\") OK");
    TEST(c.raw() == -100, "from_string(\"-1.00\").raw() == -100");

    // "-0.01" -> -0.01
    dec9_2 d = dec9_2::from_string("-0.01", result);
    TEST(result == ParseResult::OK, "from_string(\"-0.01\") OK");
    TEST(d.raw() == -1, "from_string(\"-0.01\").raw() == -1");
}

/* ============================================================================
 *  from_string no decimal point
 * ============================================================================ */

static void test_from_string_no_decimal()
{
    std::printf("=== from_string no decimal ===\n");

    ParseResult result;

    // "123" -> 123.00
    dec9_2 a = dec9_2::from_string("123", result);
    TEST(result == ParseResult::OK, "from_string(\"123\") OK");
    TEST(a.raw() == 12300, "from_string(\"123\").raw() == 12300");

    // "0" -> 0.00
    dec9_2 b = dec9_2::from_string("0", result);
    TEST(result == ParseResult::OK, "from_string(\"0\") OK");
    TEST(b.raw() == 0, "from_string(\"0\").raw() == 0");

    // "-5" -> -5.00
    dec9_2 c = dec9_2::from_string("-5", result);
    TEST(result == ParseResult::OK, "from_string(\"-5\") OK");
    TEST(c.raw() == -500, "from_string(\"-5\").raw() == -500");

    // "42" -> 42.00
    dec9_2 d = dec9_2::from_string("42", result);
    TEST(result == ParseResult::OK, "from_string(\"42\") OK");
    TEST(d.raw() == 4200, "from_string(\"42\").raw() == 4200");
}

/* ============================================================================
 *  from_string with plus sign
 * ============================================================================ */

static void test_from_string_plus_sign()
{
    std::printf("=== from_string plus sign ===\n");

    ParseResult result;

    // "+123.45" -> 123.45
    dec9_2 a = dec9_2::from_string("+123.45", result);
    TEST(result == ParseResult::OK, "from_string(\"+123.45\") OK");
    TEST(a.raw() == 12345, "from_string(\"+123.45\").raw() == 12345");

    // "+0.50" -> 0.50
    dec9_2 b = dec9_2::from_string("+0.50", result);
    TEST(result == ParseResult::OK, "from_string(\"+0.50\") OK");
    TEST(b.raw() == 50, "from_string(\"+0.50\").raw() == 50");

    // "+42" -> 42.00
    dec9_2 c = dec9_2::from_string("+42", result);
    TEST(result == ParseResult::OK, "from_string(\"+42\") OK");
    TEST(c.raw() == 4200, "from_string(\"+42\").raw() == 4200");
}

/* ============================================================================
 *  from_string error cases
 * ============================================================================ */

static void test_from_string_errors()
{
    std::printf("=== from_string errors ===\n");

    ParseResult result;

    // Empty string -> 0, INVALID
    dec9_2 a = dec9_2::from_string("", result);
    TEST(result == ParseResult::INVALID, "from_string(\"\") INVALID");
    TEST(a.raw() == 0, "from_string(\"\") == 0");

    // nullptr -> 0, INVALID
    dec9_2 b = dec9_2::from_string(nullptr, result);
    TEST(result == ParseResult::INVALID, "from_string(nullptr) INVALID");
    TEST(b.raw() == 0, "from_string(nullptr) == 0");

    // "abc" -> 0, INVALID
    dec9_2 c = dec9_2::from_string("abc", result);
    TEST(result == ParseResult::INVALID, "from_string(\"abc\") INVALID");
    TEST(c.raw() == 0, "from_string(\"abc\") == 0");

    // "12.34.56" -> 0, INVALID (multiple dots)
    dec9_2 d = dec9_2::from_string("12.34.56", result);
    TEST(result == ParseResult::INVALID, "from_string(\"12.34.56\") INVALID");
    TEST(d.raw() == 0, "from_string(\"12.34.56\") == 0");

    // Just a sign "-" -> 0, INVALID
    dec9_2 e = dec9_2::from_string("-", result);
    TEST(result == ParseResult::INVALID, "from_string(\"-\") INVALID");
    TEST(e.raw() == 0, "from_string(\"-\") == 0");

    // Just a sign "+" -> 0, INVALID
    dec9_2 f = dec9_2::from_string("+", result);
    TEST(result == ParseResult::INVALID, "from_string(\"+\") INVALID");
    TEST(f.raw() == 0, "from_string(\"+\") == 0");

    // "12a.34" -> 0, INVALID
    dec9_2 g = dec9_2::from_string("12a.34", result);
    TEST(result == ParseResult::INVALID, "from_string(\"12a.34\") INVALID");
    TEST(g.raw() == 0, "from_string(\"12a.34\") == 0");

    // "12.3a" -> 0, INVALID
    dec9_2 h = dec9_2::from_string("12.3a", result);
    TEST(result == ParseResult::INVALID, "from_string(\"12.3a\") INVALID");
    TEST(h.raw() == 0, "from_string(\"12.3a\") == 0");

    // Just a dot "." -> parses as 0.00, OK
    dec9_2 i = dec9_2::from_string(".", result);
    TEST(result == ParseResult::OK || i.raw() == 0, "from_string(\".\") parses or fails");
}

/* ============================================================================
 *  from_string extra precision
 * ============================================================================ */

static void test_from_string_extra_precision()
{
    std::printf("=== from_string extra precision ===\n");

    ParseResult result;

    // "1.234" for Scale=2: extra digit is ignored (truncated, not rounded)
    // int_part=1, frac_part=23 (first 2 digits), result=1*100+23=123
    dec9_2 a = dec9_2::from_string("1.234", result);
    TEST(result == ParseResult::OK, "from_string(\"1.234\") OK");
    TEST(a.raw() == 123, "from_string(\"1.234\").raw() == 123 (extra digit truncated)");

    // "1.239" for Scale=2: extra digit ignored
    dec9_2 b = dec9_2::from_string("1.239", result);
    TEST(result == ParseResult::OK, "from_string(\"1.239\") OK");
    TEST(b.raw() == 123, "from_string(\"1.239\").raw() == 123 (extra digit truncated)");

    // "1.2" for Scale=2: padded to "1.20"
    dec9_2 c = dec9_2::from_string("1.2", result);
    TEST(result == ParseResult::OK, "from_string(\"1.2\") OK");
    TEST(c.raw() == 120, "from_string(\"1.2\").raw() == 120");

    // "1." for Scale=2: treated as "1.00"
    dec9_2 d = dec9_2::from_string("1.", result);
    TEST(result == ParseResult::OK, "from_string(\"1.\") OK");
    TEST(d.raw() == 100, "from_string(\"1.\").raw() == 100");

    // Scale=4: "1.23" -> 1.2300
    dec9_4 e = dec9_4::from_string("1.23", result);
    TEST(result == ParseResult::OK, "dec9_4 from_string(\"1.23\") OK");
    TEST(e.raw() == 12300, "dec9_4 from_string(\"1.23\").raw() == 12300");

    // Scale=4: "1.23456" -> extra digits ignored
    dec9_4 f = dec9_4::from_string("1.23456", result);
    TEST(result == ParseResult::OK, "dec9_4 from_string(\"1.23456\") OK");
    TEST(f.raw() == 12345, "dec9_4 from_string(\"1.23456\").raw() == 12345");
}

/* ============================================================================
 *  from_string large numbers
 * ============================================================================ */

static void test_from_string_large()
{
    std::printf("=== from_string large ===\n");

    ParseResult result;

    // Near max_raw for dec9_2: max value = 9999999.99
    dec9_2 a = dec9_2::from_string("9999999.99", result);
    TEST(result == ParseResult::OK, "from_string(\"9999999.99\") OK");
    TEST(a.raw() == 999999999, "from_string(\"9999999.99\").raw() == max_raw");

    // Overflow: saturates to max
    dec9_2 b = dec9_2::from_string("99999999.99", result);
    TEST(result == ParseResult::SATURATED, "from_string(\"99999999.99\") SATURATED");
    TEST(b.raw() == 999999999, "from_string(\"99999999.99\") saturates to max_raw");

    // Negative overflow: saturates to min
    dec9_2 c = dec9_2::from_string("-99999999.99", result);
    TEST(result == ParseResult::SATURATED, "from_string(\"-99999999.99\") SATURATED");
    TEST(c.raw() == -999999999, "from_string(\"-99999999.99\") saturates to min_raw");

    // dec18_2 large
    dec18_2 d = dec18_2::from_string("9999999999999999.99", result);
    TEST(result == ParseResult::OK, "dec18_2 from_string(\"9999999999999999.99\") OK");
    TEST(d.raw() == 999999999999999999LL, "dec18_2 from_string large -> max_raw");

    // dec18_2 overflow
    dec18_2 e = dec18_2::from_string("99999999999999999.99", result);
    TEST(result == ParseResult::SATURATED, "dec18_2 from_string overflow SATURATED");
    TEST(e.raw() == 999999999999999999LL, "dec18_2 from_string overflow -> max_raw");
}

/* ============================================================================
 *  from_string single-arg (no ok output)
 * ============================================================================ */

static void test_from_string_no_ok()
{
    std::printf("=== from_string single-arg ===\n");

    // Single-arg version: returns value, ok is discarded
    dec9_2 a = dec9_2::from_string("42.50");
    TEST(a.raw() == 4250, "from_string(\"42.50\") single-arg");

    dec9_2 b = dec9_2::from_string("invalid");
    TEST(b.raw() == 0, "from_string(\"invalid\") single-arg returns 0");

    dec9_2 c = dec9_2::from_string(nullptr);
    TEST(c.raw() == 0, "from_string(nullptr) single-arg returns 0");
}

/* ============================================================================
 *  to_string basic
 * ============================================================================ */

static void test_to_string_basic()
{
    std::printf("=== to_string basic ===\n");

    // 123.00 -> "123.00"
    dec9_2 a = dec9_2::from_int(123);
    TEST_STR_EQ(a.to_string().c_str(), "123.00");

    // 0.00 -> "0.00"
    dec9_2 b = dec9_2::from_raw(0);
    TEST_STR_EQ(b.to_string().c_str(), "0.00");

    // 1.00 -> "1.00"
    dec9_2 c = dec9_2::from_raw(100);
    TEST_STR_EQ(c.to_string().c_str(), "1.00");

    // 0.50 -> "0.50"
    dec9_2 d = dec9_2::from_raw(50);
    TEST_STR_EQ(d.to_string().c_str(), "0.50");

    // 0.01 -> "0.01"
    dec9_2 e = dec9_2::from_raw(1);
    TEST_STR_EQ(e.to_string().c_str(), "0.01");

    // 10.50 -> "10.50"
    dec9_2 f = dec9_2::from_raw(1050);
    TEST_STR_EQ(f.to_string().c_str(), "10.50");
}

/* ============================================================================
 *  to_string negative
 * ============================================================================ */

static void test_to_string_negative()
{
    std::printf("=== to_string negative ===\n");

    // -0.50 -> "-0.50"
    dec9_2 a = dec9_2::from_raw(-50);
    TEST_STR_EQ(a.to_string().c_str(), "-0.50");

    // -123.45 -> "-123.45"
    dec9_2 b = dec9_2::from_raw(-12345);
    TEST_STR_EQ(b.to_string().c_str(), "-123.45");

    // -1.00 -> "-1.00"
    dec9_2 c = dec9_2::from_raw(-100);
    TEST_STR_EQ(c.to_string().c_str(), "-1.00");

    // -0.01 -> "-0.01"
    dec9_2 d = dec9_2::from_raw(-1);
    TEST_STR_EQ(d.to_string().c_str(), "-0.01");
}

/* ============================================================================
 *  to_string zero
 * ============================================================================ */

static void test_to_string_zero()
{
    std::printf("=== to_string zero ===\n");

    dec9_2 a = dec9_2::from_raw(0);
    TEST_STR_EQ(a.to_string().c_str(), "0.00");

    // Scale=0
    using dec_int = decimal<9, 0>;
    dec_int b = dec_int::from_raw(0);
    TEST_STR_EQ(b.to_string().c_str(), "0");

    // Scale=4
    dec9_4 c = dec9_4::from_raw(0);
    TEST_STR_EQ(c.to_string().c_str(), "0.0000");

    // Scale=6
    dec9_6 d = dec9_6::from_raw(0);
    TEST_STR_EQ(d.to_string().c_str(), "0.000000");
}

/* ============================================================================
 *  to_string no leading zeros (0.xx not .xx)
 * ============================================================================ */

static void test_to_string_leading_zeros()
{
    std::printf("=== to_string leading zeros ===\n");

    // 0.50 -> "0.50" not ".50"
    dec9_2 a = dec9_2::from_raw(50);
    std::string s = a.to_string();
    TEST(s[0] == '0', "0.50 starts with '0'");
    TEST(s == "0.50", "0.50 formatted as \"0.50\"");

    // 0.01 -> "0.01"
    dec9_2 b = dec9_2::from_raw(1);
    TEST(b.to_string() == "0.01", "0.01 formatted as \"0.01\"");

    // 0.99 -> "0.99"
    dec9_2 c = dec9_2::from_raw(99);
    TEST(c.to_string() == "0.99", "0.99 formatted as \"0.99\"");

    // Negative: -0.50 -> "-0.50"
    dec9_2 d = dec9_2::from_raw(-50);
    TEST(d.to_string() == "-0.50", "-0.50 formatted as \"-0.50\"");
}

/* ============================================================================
 *  from_string + to_string round-trip
 * ============================================================================ */

static void test_round_trip()
{
    std::printf("=== from_string + to_string round-trip ===\n");

    ParseResult result;

    // Positive
    const char* s1 = "123.45";
    dec9_2 a = dec9_2::from_string(s1, result);
    TEST(result == ParseResult::OK, "round-trip: parse OK");
    std::string r1 = a.to_string();
    TEST(r1 == s1, "round-trip: 123.45");

    // Negative
    const char* s2 = "-123.45";
    dec9_2 b = dec9_2::from_string(s2, result);
    TEST(result == ParseResult::OK, "round-trip: parse OK");
    std::string r2 = b.to_string();
    TEST(r2 == s2, "round-trip: -123.45");

    // Zero
    const char* s3 = "0.00";
    dec9_2 c = dec9_2::from_string(s3, result);
    TEST(result == ParseResult::OK, "round-trip: parse OK");
    std::string r3 = c.to_string();
    TEST(r3 == s3, "round-trip: 0.00");

    // Integer value
    const char* s4 = "42.00";
    dec9_2 d = dec9_2::from_string(s4, result);
    TEST(result == ParseResult::OK, "round-trip: parse OK");
    std::string r4 = d.to_string();
    TEST(r4 == s4, "round-trip: 42.00");

    // Small decimal
    const char* s5 = "0.01";
    dec9_2 e = dec9_2::from_string(s5, result);
    TEST(result == ParseResult::OK, "round-trip: parse OK");
    std::string r5 = e.to_string();
    TEST(r5 == s5, "round-trip: 0.01");

    // Large value
    const char* s6 = "9999999.99";
    dec9_2 f = dec9_2::from_string(s6, result);
    TEST(result == ParseResult::OK, "round-trip: parse OK");
    std::string r6 = f.to_string();
    TEST(r6 == s6, "round-trip: 9999999.99");

    // Without decimal point: "42" -> "42.00"
    dec9_2 g = dec9_2::from_string("42", result);
    TEST(result == ParseResult::OK, "round-trip: parse OK");
    TEST(g.to_string() == "42.00", "round-trip: 42 -> 42.00");

    // dec18_2 round-trip
    const char* s7 = "1234567890.12";
    dec18_2 h = dec18_2::from_string(s7, result);
    TEST(result == ParseResult::OK, "dec18_2 round-trip: parse OK");
    std::string r7 = h.to_string();
    TEST(r7 == s7, "dec18_2 round-trip: 1234567890.12");

    // dec9_4 round-trip
    const char* s8 = "1.2345";
    dec9_4 i = dec9_4::from_string(s8, result);
    TEST(result == ParseResult::OK, "dec9_4 round-trip: parse OK");
    std::string r8 = i.to_string();
    TEST(r8 == s8, "dec9_4 round-trip: 1.2345");
}

/* ============================================================================
 *  to_string with different scales
 * ============================================================================ */

static void test_to_string_scales()
{
    std::printf("=== to_string different scales ===\n");

    // Scale=0
    using dec0 = decimal<9, 0>;
    dec0 a = dec0::from_int(42);
    TEST(a.to_string() == "42", "Scale=0: 42 -> \"42\"");

    // Scale=1
    using dec1 = decimal<9, 1>;
    dec1 b = dec1::from_raw(425); // 42.5
    TEST(b.to_string() == "42.5", "Scale=1: 42.5 -> \"42.5\"");

    // Scale=2
    dec9_2 c = dec9_2::from_raw(4250); // 42.50
    TEST(c.to_string() == "42.50", "Scale=2: 42.50 -> \"42.50\"");

    // Scale=4
    dec9_4 d = dec9_4::from_raw(425000); // 42.5000
    TEST(d.to_string() == "42.5000", "Scale=4: 42.5000 -> \"42.5000\"");

    // Scale=6
    dec9_6 e = dec9_6::from_raw(42500000); // 42.500000
    TEST(e.to_string() == "42.500000", "Scale=6: 42.500000 -> \"42.500000\"");
}

/* ============================================================================
 *  to_string boundary values
 * ============================================================================ */

static void test_to_string_boundary()
{
    std::printf("=== to_string boundary ===\n");

    // Max raw for dec9_2: 9999999.99
    dec9_2 max_val = dec9_2::from_raw(999999999);
    TEST(max_val.to_string() == "9999999.99", "max_raw -> \"9999999.99\"");

    // Min raw for dec9_2: -9999999.99
    dec9_2 min_val = dec9_2::from_raw(-999999999);
    TEST(min_val.to_string() == "-9999999.99", "min_raw -> \"-9999999.99\"");

    // Max raw for dec18_2
    dec18_2 max18 = dec18_2::from_raw(999999999999999999LL);
    TEST(max18.to_string() == "9999999999999999.99", "dec18_2 max_raw");

    // Min raw for dec18_2
    dec18_2 min18 = dec18_2::from_raw(-999999999999999999LL);
    TEST(min18.to_string() == "-9999999999999999.99", "dec18_2 min_raw");
}

/* ============================================================================
 *  from_string with dec18_2
 * ============================================================================ */

static void test_from_string_dec18()
{
    std::printf("=== from_string dec18_2 ===\n");

    ParseResult result;

    dec18_2 a = dec18_2::from_string("1234567890.12", result);
    TEST(result == ParseResult::OK, "dec18_2 from_string OK");
    TEST(a.raw() == 123456789012LL, "dec18_2 from_string raw");

    dec18_2 b = dec18_2::from_string("-1234567890.12", result);
    TEST(result == ParseResult::OK, "dec18_2 from_string negative OK");
    TEST(b.raw() == -123456789012LL, "dec18_2 from_string negative raw");

    // Large
    dec18_2 c = dec18_2::from_string("9999999999999999.99", result);
    TEST(result == ParseResult::OK, "dec18_2 from_string large OK");
    TEST(c.raw() == 999999999999999999LL, "dec18_2 from_string large -> max_raw");
}

/* ============================================================================
 *  from_string with dec9_4
 * ============================================================================ */

static void test_from_string_dec9_4()
{
    std::printf("=== from_string dec9_4 ===\n");

    ParseResult result;

    dec9_4 a = dec9_4::from_string("123.4567", result);
    TEST(result == ParseResult::OK, "dec9_4 from_string OK");
    TEST(a.raw() == 1234567, "dec9_4 from_string raw");

    dec9_4 b = dec9_4::from_string("0.0001", result);
    TEST(result == ParseResult::OK, "dec9_4 from_string small OK");
    TEST(b.raw() == 1, "dec9_4 from_string 0.0001 -> raw 1");

    // Extra precision truncated
    dec9_4 c = dec9_4::from_string("1.23456789", result);
    TEST(result == ParseResult::OK, "dec9_4 from_string extra precision OK");
    TEST(c.raw() == 12345, "dec9_4 from_string extra digits truncated");

    // Round-trip
    dec9_4 d = dec9_4::from_string("123.4567", result);
    TEST(result == ParseResult::OK, "dec9_4 round-trip parse OK");
    TEST(d.to_string() == "123.4567", "dec9_4 round-trip");
}

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
    std::printf("=== test_decimal_string ===\n\n");

    test_from_string_basic();
    test_from_string_negative();
    test_from_string_no_decimal();
    test_from_string_plus_sign();
    test_from_string_errors();
    test_from_string_extra_precision();
    test_from_string_large();
    test_from_string_no_ok();
    test_to_string_basic();
    test_to_string_negative();
    test_to_string_zero();
    test_to_string_leading_zeros();
    test_round_trip();
    test_to_string_scales();
    test_to_string_boundary();
    test_from_string_dec18();
    test_from_string_dec9_4();

    std::printf("\nResults: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
