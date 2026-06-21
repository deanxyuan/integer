/**
 * @file test_decimal_numeric_limits.cc
 * @brief std::numeric_limits<fx::decimal<P,S,R>> specialization tests
 */

#include "fx/decimal.hpp"
#include <cstdio>
#include <limits>

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

using namespace fx;

static void test_numeric_limits_18_2()
{
    std::printf("=== numeric_limits<dec18_2> ===\n");

    using NL = std::numeric_limits<dec18_2>;

    TEST(NL::is_specialized == true,  "dec18_2 is_specialized");
    TEST(NL::is_signed == true,      "dec18_2 is_signed");
    TEST(NL::is_integer == false,    "dec18_2 is_integer");
    TEST(NL::is_exact == true,       "dec18_2 is_exact");
    TEST(NL::has_infinity == false,  "dec18_2 has_infinity");
    TEST(NL::has_quiet_NaN == false, "dec18_2 has_quiet_NaN");
    TEST(NL::has_signaling_NaN == false, "dec18_2 has_signaling_NaN");
    TEST(NL::is_iec559 == false,     "dec18_2 is_iec559");
    TEST(NL::is_bounded == true,     "dec18_2 is_bounded");
    TEST(NL::is_modulo == false,     "dec18_2 is_modulo");
    TEST(NL::digits == 18,           "dec18_2 digits");
    TEST(NL::digits10 == 18,         "dec18_2 digits10");
    TEST(NL::max_digits10 == 19,     "dec18_2 max_digits10");
    TEST(NL::radix == 10,            "dec18_2 radix");
    TEST(NL::traps == false,         "dec18_2 traps");

    // max().raw() == 10^18 - 1 = 999999999999999999
    TEST(NL::max().raw() == 999999999999999999LL, "dec18_2 max().raw()");

    // lowest().raw() == -(10^18 - 1) = -999999999999999999
    TEST(NL::lowest().raw() == -999999999999999999LL, "dec18_2 lowest().raw()");

    // min().raw() == 1
    TEST(NL::min().raw() == 1, "dec18_2 min().raw()");

    // epsilon().raw() == 1
    TEST(NL::epsilon().raw() == 1, "dec18_2 epsilon().raw()");

    // round_error().raw() == 1
    TEST(NL::round_error().raw() == 1, "dec18_2 round_error().raw()");
}

static void test_numeric_limits_9_2()
{
    std::printf("=== numeric_limits<dec9_2> ===\n");

    using NL = std::numeric_limits<dec9_2>;

    TEST(NL::is_specialized == true,  "dec9_2 is_specialized");
    TEST(NL::is_signed == true,      "dec9_2 is_signed");
    TEST(NL::is_exact == true,       "dec9_2 is_exact");
    TEST(NL::digits == 9,            "dec9_2 digits");
    TEST(NL::digits10 == 9,          "dec9_2 digits10");
    TEST(NL::max_digits10 == 10,     "dec9_2 max_digits10");
    TEST(NL::radix == 10,            "dec9_2 radix");

    // max().raw() == 10^9 - 1 = 999999999
    TEST(NL::max().raw() == 999999999, "dec9_2 max().raw()");

    // lowest().raw() == -(10^9 - 1) = -999999999
    TEST(NL::lowest().raw() == -999999999, "dec9_2 lowest().raw()");

    // min().raw() == 1
    TEST(NL::min().raw() == 1, "dec9_2 min().raw()");

    // epsilon().raw() == 1
    TEST(NL::epsilon().raw() == 1, "dec9_2 epsilon().raw()");
}

static void test_numeric_limits_different_rounding()
{
    std::printf("=== numeric_limits with different rounding modes ===\n");

    using D1 = decimal<9, 2, rounding_mode::HALF_EVEN>;
    using NL1 = std::numeric_limits<D1>;
    TEST(NL1::is_specialized == true, "HALF_EVEN is_specialized");
    TEST(NL1::max().raw() == 999999999, "HALF_EVEN max().raw()");

    using D2 = decimal<18, 4, rounding_mode::FLOOR>;
    using NL2 = std::numeric_limits<D2>;
    TEST(NL2::digits == 18, "FLOOR digits");
    TEST(NL2::max().raw() == 999999999999999999LL, "FLOOR max().raw()");
}

int main()
{
    std::printf("=== test_decimal_numeric_limits ===\n\n");

    test_numeric_limits_18_2();
    test_numeric_limits_9_2();
    test_numeric_limits_different_rounding();

    std::printf("\nResults: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
}
