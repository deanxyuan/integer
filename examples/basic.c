/**
 * @file basic.c
 * @brief Basic C example for the integer fixed-point library
 *
 * Demonstrates arithmetic, math functions, and type conversions.
 */

#include <stdio.h>

#include "fx/fx.h"

int main(void)
{
    printf("=== integer fixed-point library: C example ===\n\n");

    /* --- Basic arithmetic --- */
    fx_q16 a = fx_q16_from_float(3.14f);
    fx_q16 b = fx_q16_from_float(2.0f);

    fx_q16 sum  = fx_q16_add(a, b);
    fx_q16 diff = fx_q16_sub(a, b);
    fx_q16 prod = fx_q16_mul(a, b);
    fx_q16 quot = fx_q16_div(a, b);

    printf("a = %f, b = %f\n", fx_q16_to_float(a), fx_q16_to_float(b));
    printf("  a + b = %f\n", fx_q16_to_float(sum));
    printf("  a - b = %f\n", fx_q16_to_float(diff));
    printf("  a * b = %f\n", fx_q16_to_float(prod));
    printf("  a / b = %f\n\n", fx_q16_to_float(quot));

    /* --- Math functions --- */
    fx_q16 x = fx_q16_from_float(0.5f);
    printf("x = %f\n", fx_q16_to_float(x));
    printf("  sqrt(x)  = %f\n", fx_q16_to_float(fx_q16_sqrt(x)));
    printf("  sin(x)   = %f\n", fx_q16_to_float(fx_q16_sin(x)));
    printf("  cos(x)   = %f\n", fx_q16_to_float(fx_q16_cos(x)));
    printf("  exp(x)   = %f\n", fx_q16_to_float(fx_q16_exp(x)));
    printf("  log(x)   = %f\n\n", fx_q16_to_float(fx_q16_log(x)));

    /* --- Type conversions --- */
    fx_q16 pi = fx_q16_from_float(3.14159f);
    printf("pi as Q16.16 raw: %d\n", pi.raw);
    printf("pi from raw:      %f\n", fx_q16_to_float(pi));
    printf("pi as int:        %d\n\n", fx_q16_to_int(pi));

    /* --- Saturating arithmetic --- */
    fx_q16 big = fx_q16_from_raw(INT32_MAX - 1000);
    fx_q16 addend = fx_q16_from_float(100.0f);
    fx_q16 normal = fx_q16_add(big, addend);
    fx_q16 sat    = fx_q16_add_sat(big, addend);
    printf("Saturating arithmetic:\n");
    printf("  big + 100 (normal): %f\n", fx_q16_to_float(normal));
    printf("  big + 100 (saturate): %f\n\n", fx_q16_to_float(sat));

    /* --- Multiple Q formats --- */
    fx_q1_15  v1 = fx_q1_15_from_float(0.75f);
    fx_q8_24  v2 = fx_q8_24_from_float(42.5f);
    fx_q32_32 v3 = fx_q32_32_from_double(123456.789);
    printf("Q1.15  0.75       = %f\n", fx_q1_15_to_float(v1));
    printf("Q8.24  42.5       = %f\n", fx_q8_24_to_float(v2));
    printf("Q32.32 123456.789 = %f\n", fx_q32_32_to_double(v3));

    printf("\nDone.\n");
    return 0;
}
