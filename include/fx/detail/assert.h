#pragma once

/**
 * @file assert.h
 * @brief 可配置的调试断言宏
 *
 * FX_ASSERT(cond, msg) — Debug 模式下触发断言，Release 模式下为空操作。
 * 支持自定义断言处理器 fx_assert_handler。
 */

#include <assert.h>
#include "fx/detail/platform.h"

/* 自定义断言处理器类型 */
typedef void (*fx_assert_handler_t)(const char* cond, const char* file,
                                     int line, const char* msg);

#ifdef __cplusplus
extern "C" {
#endif

/* 断言处理器（per-TU：每个翻译单元独立）。
 * fx_set_assert_handler() 仅影响当前 .c/.cpp 文件内的 FX_ASSERT 宏。
 * 多文件项目需在每个需要自定义断言行为的翻译单元中分别设置。 */
static fx_assert_handler_t fx_assert_handler = 0;

static inline void fx_set_assert_handler(fx_assert_handler_t handler) {
    fx_assert_handler = handler;
}

#ifdef __cplusplus
}
#endif

#if FX_DEBUG
#  define FX_ASSERT(cond, msg) \
    do { \
        if (!(cond)) { \
            if (fx_assert_handler) { \
                fx_assert_handler(#cond, __FILE__, __LINE__, msg); \
            } else { \
                assert(0 && msg); \
            } \
        } \
    } while(0)
#else
#  define FX_ASSERT(cond, msg) ((void)0)
#endif

/* 溢出专用断言 */
#define FX_OVERFLOW_ASSERT(cond) FX_ASSERT(cond, "arithmetic overflow")
