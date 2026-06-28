/**
 * @file test_decimal_string_c.c
 * @brief String conversion tests for decimal C API (n9_2, n18_2, n18_4)
 */

#include <string.h>

#include "fx/decimal/n9_2.h"
#include "fx/decimal/n18_2.h"
#include "fx/decimal/n18_4.h"
#include "testfx.h"

#define TEST_STR_EQ(a, b, msg) do { \
    if (strcmp((a), (b)) == 0) { g_pass++; } \
    else { g_fail++; printf("  FAIL: %s got \"%s\" expected \"%s\" (line %d)\n", msg, (a), (b), __LINE__); } \
} while(0)

/* ============================================================================
 *  N9.2 string tests (scale=100)
 * ============================================================================ */

static void test_n9_2_from_string(void)
{
    printf("=== N9.2 from_string ===\n");

    /* "123.45" -> raw = 12345 */
    fx_dec_n9_2 x = fx_dec_n9_2_from_string("123.45");
    TEST(x.raw == 12345, "n9_2 from_string(\"123.45\") raw == 12345");

    /* "-0.50" -> raw = -50 */
    x = fx_dec_n9_2_from_string("-0.50");
    TEST(x.raw == -50, "n9_2 from_string(\"-0.50\") raw == -50");

    /* "0" -> raw = 0 */
    x = fx_dec_n9_2_from_string("0");
    TEST(x.raw == 0, "n9_2 from_string(\"0\") raw == 0");

    /* "+42" -> raw = 4200 */
    x = fx_dec_n9_2_from_string("+42");
    TEST(x.raw == 4200, "n9_2 from_string(\"+42\") raw == 4200");

    /* "42" -> raw = 4200 */
    x = fx_dec_n9_2_from_string("42");
    TEST(x.raw == 4200, "n9_2 from_string(\"42\") raw == 4200");

    /* "1.5" -> raw = 150 */
    x = fx_dec_n9_2_from_string("1.5");
    TEST(x.raw == 150, "n9_2 from_string(\"1.5\") raw == 150");

    /* "0.01" -> raw = 1 */
    x = fx_dec_n9_2_from_string("0.01");
    TEST(x.raw == 1, "n9_2 from_string(\"0.01\") raw == 1");

    /* Overflow saturates to MAX */
    x = fx_dec_n9_2_from_string("99999999.99");
    TEST(x.raw == FX_DEC_N9_2_MAX_RAW, "n9_2 from_string overflow saturates to MAX");

    /* Negative overflow saturates to MIN */
    x = fx_dec_n9_2_from_string("-99999999.99");
    TEST(x.raw == FX_DEC_N9_2_MIN_RAW, "n9_2 from_string negative overflow saturates to MIN");
}

static void test_n9_2_try_from_string_errors(void)
{
    printf("=== N9.2 try_from_string errors ===\n");

    fx_dec_n9_2 out;
    int rc;

    /* NULL string */
    rc = fx_dec_n9_2_try_from_string(NULL, &out);
    TEST(rc == -1, "n9_2 try_from_string(NULL) == -1");
    TEST(out.raw == 0, "n9_2 try_from_string(NULL) out == 0");

    /* Empty string */
    rc = fx_dec_n9_2_try_from_string("", &out);
    TEST(rc == -1, "n9_2 try_from_string(\"\") == -1");

    /* Just a sign */
    rc = fx_dec_n9_2_try_from_string("-", &out);
    TEST(rc == -1, "n9_2 try_from_string(\"-\") == -1");

    rc = fx_dec_n9_2_try_from_string("+", &out);
    TEST(rc == -1, "n9_2 try_from_string(\"+\") == -1");

    /* Non-numeric */
    rc = fx_dec_n9_2_try_from_string("abc", &out);
    TEST(rc == -1, "n9_2 try_from_string(\"abc\") == -1");

    /* Mixed invalid */
    rc = fx_dec_n9_2_try_from_string("12.3a", &out);
    TEST(rc == -1, "n9_2 try_from_string(\"12.3a\") == -1");

    /* NULL out parameter should not crash */
    rc = fx_dec_n9_2_try_from_string("1.0", NULL);
    TEST(rc == 0, "n9_2 try_from_string(\"1.0\", NULL) == 0");

    /* Exact parse: no saturation */
    rc = fx_dec_n9_2_try_from_string("123.45", &out);
    TEST(rc == 0, "n9_2 try_from_string(\"123.45\") == 0 (exact)");
    TEST(out.raw == 12345, "n9_2 try_from_string(\"123.45\") raw == 12345");

    /* Saturation: positive overflow */
    rc = fx_dec_n9_2_try_from_string("99999999.99", &out);
    TEST(rc == 1, "n9_2 try_from_string(\"99999999.99\") == 1 (saturated)");
    TEST(out.raw == FX_DEC_N9_2_MAX_RAW, "n9_2 try_from_string overflow saturates to MAX");

    /* Saturation: negative overflow */
    rc = fx_dec_n9_2_try_from_string("-99999999.99", &out);
    TEST(rc == 1, "n9_2 try_from_string(\"-99999999.99\") == 1 (saturated)");
    TEST(out.raw == FX_DEC_N9_2_MIN_RAW, "n9_2 try_from_string negative overflow saturates to MIN");
}

static void test_n9_2_to_string(void)
{
    printf("=== N9.2 to_string ===\n");

    char buf[64];
    int len;

    /* raw=12345 -> "123.45" */
    fx_dec_n9_2 x = fx_dec_n9_2_from_raw(12345);
    len = fx_dec_n9_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "123.45", "n9_2 to_string(12345)");
    TEST(len == 6, "n9_2 to_string(12345) len == 6");

    /* raw=-500 -> "-5.00" */
    x = fx_dec_n9_2_from_raw(-500);
    len = fx_dec_n9_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "-5.00", "n9_2 to_string(-500)");
    TEST(len == 5, "n9_2 to_string(-500) len == 5");

    /* raw=0 -> "0.00" */
    x = fx_dec_n9_2_from_raw(0);
    len = fx_dec_n9_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "0.00", "n9_2 to_string(0)");
    TEST(len == 4, "n9_2 to_string(0) len == 4");

    /* raw=1 -> "0.01" */
    x = fx_dec_n9_2_from_raw(1);
    len = fx_dec_n9_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "0.01", "n9_2 to_string(1)");

    /* raw=100 -> "1.00" */
    x = fx_dec_n9_2_from_raw(100);
    len = fx_dec_n9_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "1.00", "n9_2 to_string(100)");

    /* Buffer too small */
    x = fx_dec_n9_2_from_raw(0);
    len = fx_dec_n9_2_to_string(x, buf, 3);
    TEST(len == -1, "n9_2 to_string buffer too small returns -1");

    /* NULL buffer */
    len = fx_dec_n9_2_to_string(x, NULL, 64);
    TEST(len == -1, "n9_2 to_string(NULL) returns -1");
}

static void test_n9_2_roundtrip(void)
{
    printf("=== N9.2 round-trip ===\n");

    char buf[64];

    /* "123.45" -> raw -> to_string -> "123.45" */
    fx_dec_n9_2 x = fx_dec_n9_2_from_string("123.45");
    fx_dec_n9_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "123.45", "n9_2 roundtrip \"123.45\"");

    /* "-5.00" round-trip */
    x = fx_dec_n9_2_from_string("-5.00");
    fx_dec_n9_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "-5.00", "n9_2 roundtrip \"-5.00\"");

    /* "0" -> "0.00" round-trip */
    x = fx_dec_n9_2_from_string("0");
    fx_dec_n9_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "0.00", "n9_2 roundtrip \"0\" -> \"0.00\"");

    /* "42" -> "42.00" round-trip */
    x = fx_dec_n9_2_from_string("42");
    fx_dec_n9_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "42.00", "n9_2 roundtrip \"42\" -> \"42.00\"");

    /* "0.01" round-trip */
    x = fx_dec_n9_2_from_string("0.01");
    fx_dec_n9_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "0.01", "n9_2 roundtrip \"0.01\"");
}

/* ============================================================================
 *  N18.2 string tests (scale=100)
 * ============================================================================ */

static void test_n18_2_from_string(void)
{
    printf("=== N18.2 from_string ===\n");

    /* "123.45" -> raw = 12345 */
    fx_dec_n18_2 x = fx_dec_n18_2_from_string("123.45");
    TEST(x.raw == 12345, "n18_2 from_string(\"123.45\") raw == 12345");

    /* "-0.50" -> raw = -50 */
    x = fx_dec_n18_2_from_string("-0.50");
    TEST(x.raw == -50, "n18_2 from_string(\"-0.50\") raw == -50");

    /* "0" -> raw = 0 */
    x = fx_dec_n18_2_from_string("0");
    TEST(x.raw == 0, "n18_2 from_string(\"0\") raw == 0");

    /* "+42" -> raw = 4200 */
    x = fx_dec_n18_2_from_string("+42");
    TEST(x.raw == 4200, "n18_2 from_string(\"+42\") raw == 4200");

    /* Large value */
    x = fx_dec_n18_2_from_string("12345678901234.56");
    TEST(x.raw == INT64_C(1234567890123456), "n18_2 from_string large value");

    /* Overflow saturates to MAX */
    x = fx_dec_n18_2_from_string("99999999999999999.99");
    TEST(x.raw == FX_DEC_N18_2_MAX_RAW, "n18_2 from_string overflow saturates to MAX");

    /* Negative overflow saturates to MIN */
    x = fx_dec_n18_2_from_string("-99999999999999999.99");
    TEST(x.raw == FX_DEC_N18_2_MIN_RAW, "n18_2 from_string negative overflow saturates to MIN");
}

static void test_n18_2_try_from_string_errors(void)
{
    printf("=== N18.2 try_from_string errors ===\n");

    fx_dec_n18_2 out;
    int rc;

    rc = fx_dec_n18_2_try_from_string(NULL, &out);
    TEST(rc == -1, "n18_2 try_from_string(NULL) == -1");

    rc = fx_dec_n18_2_try_from_string("", &out);
    TEST(rc == -1, "n18_2 try_from_string(\"\") == -1");

    rc = fx_dec_n18_2_try_from_string("abc", &out);
    TEST(rc == -1, "n18_2 try_from_string(\"abc\") == -1");

    rc = fx_dec_n18_2_try_from_string("-", &out);
    TEST(rc == -1, "n18_2 try_from_string(\"-\") == -1");

    rc = fx_dec_n18_2_try_from_string("12.3a", &out);
    TEST(rc == -1, "n18_2 try_from_string(\"12.3a\") == -1");

    /* Exact parse: no saturation */
    rc = fx_dec_n18_2_try_from_string("123.45", &out);
    TEST(rc == 0, "n18_2 try_from_string(\"123.45\") == 0 (exact)");
    TEST(out.raw == 12345, "n18_2 try_from_string(\"123.45\") raw == 12345");

    /* Saturation: positive overflow */
    rc = fx_dec_n18_2_try_from_string("99999999999999999.99", &out);
    TEST(rc == 1, "n18_2 try_from_string overflow == 1 (saturated)");
    TEST(out.raw == FX_DEC_N18_2_MAX_RAW, "n18_2 try_from_string overflow saturates to MAX");

    /* Saturation: negative overflow */
    rc = fx_dec_n18_2_try_from_string("-99999999999999999.99", &out);
    TEST(rc == 1, "n18_2 try_from_string negative overflow == 1 (saturated)");
    TEST(out.raw == FX_DEC_N18_2_MIN_RAW, "n18_2 try_from_string negative overflow saturates to MIN");
}

static void test_n18_2_to_string(void)
{
    printf("=== N18.2 to_string ===\n");

    char buf[64];
    int len;

    /* raw=12345 -> "123.45" */
    fx_dec_n18_2 x = fx_dec_n18_2_from_raw(12345);
    len = fx_dec_n18_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "123.45", "n18_2 to_string(12345)");
    TEST(len == 6, "n18_2 to_string(12345) len == 6");

    /* raw=-500 -> "-5.00" */
    x = fx_dec_n18_2_from_raw(-500);
    len = fx_dec_n18_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "-5.00", "n18_2 to_string(-500)");

    /* raw=0 -> "0.00" */
    x = fx_dec_n18_2_from_raw(0);
    len = fx_dec_n18_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "0.00", "n18_2 to_string(0)");

    /* Large value */
    x = fx_dec_n18_2_from_raw(INT64_C(1234567890123456));
    len = fx_dec_n18_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "12345678901234.56", "n18_2 to_string large value");
    TEST(len == 17, "n18_2 to_string large value len == 17");

    /* Buffer too small */
    x = fx_dec_n18_2_from_raw(0);
    len = fx_dec_n18_2_to_string(x, buf, 3);
    TEST(len == -1, "n18_2 to_string buffer too small returns -1");
}

static void test_n18_2_roundtrip(void)
{
    printf("=== N18.2 round-trip ===\n");

    char buf[64];

    fx_dec_n18_2 x = fx_dec_n18_2_from_string("123.45");
    fx_dec_n18_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "123.45", "n18_2 roundtrip \"123.45\"");

    x = fx_dec_n18_2_from_string("-5.00");
    fx_dec_n18_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "-5.00", "n18_2 roundtrip \"-5.00\"");

    x = fx_dec_n18_2_from_string("0");
    fx_dec_n18_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "0.00", "n18_2 roundtrip \"0\" -> \"0.00\"");

    x = fx_dec_n18_2_from_string("12345678901234.56");
    fx_dec_n18_2_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "12345678901234.56", "n18_2 roundtrip large value");
}

/* ============================================================================
 *  N18.4 string tests (scale=10000)
 * ============================================================================ */

static void test_n18_4_from_string(void)
{
    printf("=== N18.4 from_string ===\n");

    /* "123.45" -> raw = 1234500 */
    fx_dec_n18_4 x = fx_dec_n18_4_from_string("123.45");
    TEST(x.raw == 1234500, "n18_4 from_string(\"123.45\") raw == 1234500");

    /* "-0.50" -> raw = -5000 */
    x = fx_dec_n18_4_from_string("-0.50");
    TEST(x.raw == -5000, "n18_4 from_string(\"-0.50\") raw == -5000");

    /* "0" -> raw = 0 */
    x = fx_dec_n18_4_from_string("0");
    TEST(x.raw == 0, "n18_4 from_string(\"0\") raw == 0");

    /* "+42" -> raw = 420000 */
    x = fx_dec_n18_4_from_string("+42");
    TEST(x.raw == 420000, "n18_4 from_string(\"+42\") raw == 420000");

    /* "1.2345" -> raw = 12345 */
    x = fx_dec_n18_4_from_string("1.2345");
    TEST(x.raw == 12345, "n18_4 from_string(\"1.2345\") raw == 12345");

    /* "0.0001" -> raw = 1 */
    x = fx_dec_n18_4_from_string("0.0001");
    TEST(x.raw == 1, "n18_4 from_string(\"0.0001\") raw == 1");

    /* Extra fractional digits are truncated */
    x = fx_dec_n18_4_from_string("1.12345");
    TEST(x.raw == 11234, "n18_4 from_string(\"1.12345\") truncates to 4 digits");

    /* Exact max value: 14 integer + 4 fractional = 18 digits = 10^18-1 */
    x = fx_dec_n18_4_from_string("99999999999999.9999");
    TEST(x.raw == FX_DEC_N18_4_MAX_RAW, "n18_4 from_string exact max value");

    /* Overflow saturates to MAX (15 integer + 4 frac = 19 digits > P=18) */
    x = fx_dec_n18_4_from_string("999999999999999.9999");
    TEST(x.raw == FX_DEC_N18_4_MAX_RAW, "n18_4 from_string overflow saturates to MAX");

    /* Negative overflow saturates to MIN */
    x = fx_dec_n18_4_from_string("-999999999999999.9999");
    TEST(x.raw == FX_DEC_N18_4_MIN_RAW, "n18_4 from_string negative overflow saturates to MIN");
}

static void test_n18_4_try_from_string_errors(void)
{
    printf("=== N18.4 try_from_string errors ===\n");

    fx_dec_n18_4 out;
    int rc;

    rc = fx_dec_n18_4_try_from_string(NULL, &out);
    TEST(rc == -1, "n18_4 try_from_string(NULL) == -1");

    rc = fx_dec_n18_4_try_from_string("", &out);
    TEST(rc == -1, "n18_4 try_from_string(\"\") == -1");

    rc = fx_dec_n18_4_try_from_string("abc", &out);
    TEST(rc == -1, "n18_4 try_from_string(\"abc\") == -1");

    rc = fx_dec_n18_4_try_from_string("-", &out);
    TEST(rc == -1, "n18_4 try_from_string(\"-\") == -1");

    rc = fx_dec_n18_4_try_from_string("12.3a", &out);
    TEST(rc == -1, "n18_4 try_from_string(\"12.3a\") == -1");

    /* Exact parse: no saturation */
    rc = fx_dec_n18_4_try_from_string("123.45", &out);
    TEST(rc == 0, "n18_4 try_from_string(\"123.45\") == 0 (exact)");
    TEST(out.raw == 1234500, "n18_4 try_from_string(\"123.45\") raw == 1234500");

    /* Saturation: positive overflow (15 int + 4 frac = 19 digits > P=18) */
    rc = fx_dec_n18_4_try_from_string("999999999999999.9999", &out);
    TEST(rc == 1, "n18_4 try_from_string overflow == 1 (saturated)");
    TEST(out.raw == FX_DEC_N18_4_MAX_RAW, "n18_4 try_from_string overflow saturates to MAX");

    /* Saturation: negative overflow */
    rc = fx_dec_n18_4_try_from_string("-999999999999999.9999", &out);
    TEST(rc == 1, "n18_4 try_from_string negative overflow == 1 (saturated)");
    TEST(out.raw == FX_DEC_N18_4_MIN_RAW, "n18_4 try_from_string negative overflow saturates to MIN");
}

static void test_n18_4_to_string(void)
{
    printf("=== N18.4 to_string ===\n");

    char buf[64];
    int len;

    /* raw=1234500 -> "123.4500" */
    fx_dec_n18_4 x = fx_dec_n18_4_from_raw(1234500);
    len = fx_dec_n18_4_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "123.4500", "n18_4 to_string(1234500)");
    TEST(len == 8, "n18_4 to_string(1234500) len == 8");

    /* raw=-500000 -> "-50.0000" */
    x = fx_dec_n18_4_from_raw(-500000);
    len = fx_dec_n18_4_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "-50.0000", "n18_4 to_string(-500000)");

    /* raw=0 -> "0.0000" */
    x = fx_dec_n18_4_from_raw(0);
    len = fx_dec_n18_4_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "0.0000", "n18_4 to_string(0)");
    TEST(len == 6, "n18_4 to_string(0) len == 6");

    /* raw=1 -> "0.0001" */
    x = fx_dec_n18_4_from_raw(1);
    len = fx_dec_n18_4_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "0.0001", "n18_4 to_string(1)");

    /* raw=12345 -> "1.2345" */
    x = fx_dec_n18_4_from_raw(12345);
    len = fx_dec_n18_4_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "1.2345", "n18_4 to_string(12345)");

    /* Buffer too small */
    x = fx_dec_n18_4_from_raw(0);
    len = fx_dec_n18_4_to_string(x, buf, 5);
    TEST(len == -1, "n18_4 to_string buffer too small returns -1");

    /* NULL buffer */
    len = fx_dec_n18_4_to_string(x, NULL, 64);
    TEST(len == -1, "n18_4 to_string(NULL) returns -1");
}

static void test_n18_4_roundtrip(void)
{
    printf("=== N18.4 round-trip ===\n");

    char buf[64];

    fx_dec_n18_4 x = fx_dec_n18_4_from_string("123.45");
    fx_dec_n18_4_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "123.4500", "n18_4 roundtrip \"123.45\" -> \"123.4500\"");

    x = fx_dec_n18_4_from_string("-5.00");
    fx_dec_n18_4_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "-5.0000", "n18_4 roundtrip \"-5.00\" -> \"-5.0000\"");

    x = fx_dec_n18_4_from_string("0");
    fx_dec_n18_4_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "0.0000", "n18_4 roundtrip \"0\" -> \"0.0000\"");

    x = fx_dec_n18_4_from_string("1.2345");
    fx_dec_n18_4_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "1.2345", "n18_4 roundtrip \"1.2345\"");

    x = fx_dec_n18_4_from_string("42");
    fx_dec_n18_4_to_string(x, buf, sizeof(buf));
    TEST_STR_EQ(buf, "42.0000", "n18_4 roundtrip \"42\" -> \"42.0000\"");
}

/* ============================================================================
 *  Main
 * ============================================================================ */

int main(void)
{
    test_n9_2_from_string();
    test_n9_2_try_from_string_errors();
    test_n9_2_to_string();
    test_n9_2_roundtrip();

    test_n18_2_from_string();
    test_n18_2_try_from_string_errors();
    test_n18_2_to_string();
    test_n18_2_roundtrip();

    test_n18_4_from_string();
    test_n18_4_try_from_string_errors();
    test_n18_4_to_string();
    test_n18_4_roundtrip();

    printf("\n=== Results: %d passed, %d failed ===\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
