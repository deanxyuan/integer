/**
 * @file test_debug_assert.cpp
 * @brief FX_DEBUG 溢出断言机制测试
 *
 * 仅在 FX_DEBUG=1 时执行断言验证，Release 模式下 SKIP。
 */

#include "fx/detail/assert.h"
#include "fx/fx.hpp"
#include <cstdio>
#include <cstring>
#include <csignal>

static int g_pass = 0;
static int g_fail = 0;

#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; std::printf("  FAIL: %s (line %d)\n", msg, __LINE__); } \
} while(0)

/* ============================================================================
 *  自定义断言处理器测试
 * ============================================================================ */

#if FX_DEBUG

static int g_assert_count = 0;
static char g_last_assert_msg[256] = {0};

static void test_assert_handler(const char* cond, const char* file,
                                 int line, const char* msg)
{
    g_assert_count++;
    std::snprintf(g_last_assert_msg, sizeof(g_last_assert_msg), "%s", msg);
}

static void test_assert_handler_invoked()
{
    std::printf("=== 断言处理器调用 ===\n");

    g_assert_count = 0;
    memset(g_last_assert_msg, 0, sizeof(g_last_assert_msg));
    fx_set_assert_handler(test_assert_handler);

    /* 触发一个失败的断言 */
    FX_ASSERT(1 == 0, "test overflow message");

    TEST(g_assert_count == 1, "handler called once");
    TEST(std::strcmp(g_last_assert_msg, "test overflow message") == 0, "message captured");

    /* 成功的断言不应触发 */
    g_assert_count = 0;
    FX_ASSERT(1 == 1, "should not fire");
    TEST(g_assert_count == 0, "handler not called on success");

    /* 恢复默认 */
    fx_set_assert_handler(0);
}

static void test_overflow_assert()
{
    std::printf("=== FX_OVERFLOW_ASSERT ===\n");

    g_assert_count = 0;
    fx_set_assert_handler(test_assert_handler);

    FX_OVERFLOW_ASSERT(false);
    TEST(g_assert_count == 1, "overflow assert fires on false");
    TEST(std::strcmp(g_last_assert_msg, "arithmetic overflow") == 0, "overflow message");

    g_assert_count = 0;
    FX_OVERFLOW_ASSERT(true);
    TEST(g_assert_count == 0, "overflow assert silent on true");

    fx_set_assert_handler(0);
}

static void test_sat_arithmetic_no_false_positive()
{
    std::printf("=== 饱和算术无误报 ===\n");

    g_assert_count = 0;
    fx_set_assert_handler(test_assert_handler);

    /* 正常运算不应触发断言 */
    fx::q16 a = fx::q16::from_float(1.5f);
    fx::q16 b = fx::q16::from_float(2.0f);
    fx::q16 c = a + b;
    (void)c;

    TEST(g_assert_count == 0, "normal add no assert");

    /* 正常饱和运算（未溢出） */
    fx::q16 d = a.add_sat(b);
    TEST(g_assert_count == 0, "add_sat no overflow no assert");

    fx_set_assert_handler(0);
}

#endif /* FX_DEBUG */

/* ============================================================================
 *  main
 * ============================================================================ */

int main()
{
#if FX_DEBUG
    test_assert_handler_invoked();
    test_overflow_assert();
    test_sat_arithmetic_no_false_positive();
    std::printf("\n%d passed, %d failed\n", g_pass, g_fail);
    return g_fail > 0 ? 1 : 0;
#else
    std::printf("SKIP: FX_DEBUG not enabled (Release build)\n");
    return 0;
#endif
}
