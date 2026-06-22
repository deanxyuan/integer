/**
 * @file decimal_math.h
 * @brief 十进制定点数数学函数（聚合头文件）
 *
 * sqrt 和 lerp 函数已内嵌在各十进制类型头文件中（通过 decimal_template.h X-macro 生成）。
 * 此文件作为文档标记和未来扩展点。
 *
 * 每种十进制类型当前提供：
 *   fx_dec_*_sqrt(x)        — 平方根（Newton-Raphson 迭代）
 *   fx_dec_*_lerp(a, b, t)  — 线性插值：a + (b - a) * t
 */

#pragma once
