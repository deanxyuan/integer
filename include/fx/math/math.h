/**
 * @file math.h
 * @brief Q16.16 超越函数 C API（聚合头文件）
 *
 * 包含此头文件即可使用全部数学函数。
 * 也可单独包含子头文件以减少编译依赖：
 *   - math_sqrt.h:  sqrt, lerp, min, max, clamp
 *   - math_trig.h:  sin, cos, atan2, sin_fast, cos_fast
 *   - math_explog.h: exp, log, pow
 */

#pragma once

#include "fx/math/math_sqrt.h"
#include "fx/math/math_trig.h"
#include "fx/math/math_explog.h"
