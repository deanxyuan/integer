/**
 * @file testfx.h
 * @brief Lightweight shared test framework for integer fixed-point library.
 *
 * Usage:
 *   #include "testfx.h"
 *
 *   static void test_something(void) {
 *       TEST(1 + 1 == 2, "basic arithmetic");
 *       TEST_FLOAT_EQ(3.14, 3.14, 1e-6);
 *       TEST_INT_EQ(42, 42);
 *   }
 *
 *   int main(void) {
 *       test_something();
 *       return g_pass > 0 && g_fail == 0 ? 0 : 1;
 *   }
 */

#pragma once

#include <stdio.h>

/* C++ needs <cstdio> for std::printf and <cmath> for std::fabs */
#ifdef __cplusplus
#include <cstdio>
#include <cmath>
#else
#include <math.h>
#endif

/** Global test counters — per-TU (static)。每个测试可执行文件独立计数。
 *  若合并多个翻译单元到同一可执行文件，需改为 extern + 单一实现文件。 */
static int g_pass = 0;
static int g_fail = 0;

/**
 * Core test macro: check a condition and record pass/fail.
 * Failure messages include file and line number.
 */
#define TEST(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { \
        g_fail++; \
        printf("  FAIL [%s:%d] %s\n", __FILE__, __LINE__, msg); \
    } \
} while(0)

/**
 * Floating-point approximate equality test.
 * Uses absolute tolerance (eps).
 */
#ifdef __cplusplus
#define TEST_FLOAT_EQ(a, b, eps) do { \
    double _tf_a = (double)(a); \
    double _tf_b = (double)(b); \
    double _tf_diff = std::fabs(_tf_a - _tf_b); \
    TEST(_tf_diff < (double)(eps), #a " ~= " #b); \
} while(0)
#else
#define TEST_FLOAT_EQ(a, b, eps) do { \
    double _tf_a = (double)(a); \
    double _tf_b = (double)(b); \
    double _tf_diff = fabs(_tf_a - _tf_b); \
    TEST(_tf_diff < (double)(eps), #a " ~= " #b); \
} while(0)
#endif

/** Exact integer equality test */
#define TEST_INT_EQ(a, b) TEST((a) == (b), #a " == " #b)
