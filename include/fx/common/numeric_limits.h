#pragma once

/**
 * @file numeric_limits.h
 * @brief std::numeric_limits specializations for fx_int128 and fixed_point.
 *
 * Only included when the types are not already provided by the compiler
 * (fx_int128) or for all fixed_point instantiations.
 */

#include <limits>
#include <cstdint>
#include <type_traits>

#include "fx/detail/type_traits.h"
#include "fx/q/fixed_point.hpp"

namespace std {

// ============================================================================
//  numeric_limits<fx::fx_int128>
//
//  Only specialized when the platform lacks native __int128 (i.e. MSVC).
//  GCC/Clang provide __int128 with a built-in numeric_limits; specializing
//  for the software fallback keeps the API consistent.
// ============================================================================

#if !defined(FX_HAS_INT128)

template<>
class numeric_limits<fx::fx_int128> {
public:
    // --- Type traits ---
    static constexpr bool is_specialized = true;       // specialization exists
    static constexpr bool is_signed = true;            // signed 128-bit
    static constexpr bool is_integer = true;           // integer type
    static constexpr bool is_exact = true;             // exact representation
    static constexpr bool has_infinity = false;        // no IEEE 754 infinity
    static constexpr bool has_quiet_NaN = false;       // no quiet NaN
    static constexpr bool has_signaling_NaN = false;   // no signaling NaN
    static constexpr float_denorm_style has_denorm = denorm_absent;  // no subnormals
    static constexpr bool has_denorm_loss = false;     // no denorm loss
    static constexpr float_round_style round_style = round_toward_zero;  // truncation
    static constexpr bool is_iec559 = false;           // not IEEE 754
    static constexpr bool is_bounded = true;           // finite range
    static constexpr bool is_modulo = true;            // two's complement wrap

    // --- Digit counts ---
    static constexpr int digits = 127;                 // 128 bits - 1 sign bit
    static constexpr int digits10 = 38;                // floor(127 * log10(2))
    static constexpr int max_digits10 = 0;             // not a floating type

    // --- Radix and exponent (integers: no meaningful exponent) ---
    static constexpr int radix = 2;
    static constexpr int min_exponent = 0;
    static constexpr int min_exponent10 = 0;
    static constexpr int max_exponent = 0;
    static constexpr int max_exponent10 = 0;

    // --- Rounding and traps ---
    static constexpr bool traps = false;
    static constexpr bool tinyness_before = false;

    // --- Extreme values ---
    // min / lowest: most negative value = -(2^127)
    //   repr: hi = 0x8000000000000000, lo = 0x0000000000000000
    static constexpr fx::fx_int128 min() noexcept {
        return fx::fx_int128(INT64_MIN, 0);
    }
    static constexpr fx::fx_int128 lowest() noexcept {
        return fx::fx_int128(INT64_MIN, 0);
    }
    // max: most positive value = 2^127 - 1
    //   repr: hi = 0x7FFFFFFFFFFFFFFF, lo = 0xFFFFFFFFFFFFFFFF
    static constexpr fx::fx_int128 max() noexcept {
        return fx::fx_int128(INT64_MAX, UINT64_MAX);
    }

    // --- Not-applicable values (return zero) ---
    static constexpr fx::fx_int128 epsilon() noexcept {        // smallest increment
        return fx::fx_int128(0, 1);
    }
    static constexpr fx::fx_int128 round_error() noexcept {    // not meaningful for int
        return fx::fx_int128(0);
    }
    static constexpr fx::fx_int128 infinity() noexcept {       // no infinity
        return fx::fx_int128(0);
    }
    static constexpr fx::fx_int128 quiet_NaN() noexcept {      // no NaN
        return fx::fx_int128(0);
    }
    static constexpr fx::fx_int128 signaling_NaN() noexcept {  // no NaN
        return fx::fx_int128(0);
    }
    static constexpr fx::fx_int128 denorm_min() noexcept {     // no denorms
        return fx::fx_int128(0);
    }
};

#endif // !FX_HAS_INT128

// ============================================================================
//  numeric_limits<fx::fixed_point<BaseType, IntegerBits, FractionalBits>>
//
//  Template partial specialization for all fixed_point instantiations.
//  IntegerBits includes the sign bit; the constraint enforced by fixed_point
//  is: IntegerBits + FractionalBits == sizeof(BaseType) * 8.
// ============================================================================

template<typename BaseType, int IntegerBits, int FractionalBits>
class numeric_limits<fx::fixed_point<BaseType, IntegerBits, FractionalBits>> {
    using Fp = fx::fixed_point<BaseType, IntegerBits, FractionalBits>;

    // Total bit width of the underlying storage
    static constexpr int kTotalBits = IntegerBits + FractionalBits;

public:
    // --- Type traits ---
    static constexpr bool is_specialized = true;       // specialization exists
    static constexpr bool is_signed = std::is_signed<BaseType>::value;
    static constexpr bool is_integer = false;          // has fractional part
    static constexpr bool is_exact = true;             // exact binary representation
    static constexpr bool has_infinity = false;
    static constexpr bool has_quiet_NaN = false;
    static constexpr bool has_signaling_NaN = false;
    static constexpr float_denorm_style has_denorm = denorm_absent;
    static constexpr bool has_denorm_loss = false;
    static constexpr float_round_style round_style = round_toward_zero;
    static constexpr bool is_iec559 = false;
    static constexpr bool is_bounded = true;
    static constexpr bool is_modulo = false;

    // --- Digit counts ---
    // digits: number of integer-significant bits (excluding sign bit)
    //   For signed: IntegerBits - 1 (sign bit not counted)
    //   For unsigned: IntegerBits
    static constexpr int digits = std::is_signed<BaseType>::value
                                  ? IntegerBits - 1
                                  : IntegerBits;
    // digits10: maximum number of decimal digits that can be represented
    //   floor(digits * log10(2))
    static constexpr int digits10 = static_cast<int>(digits * 30103LL / 100000);
    static constexpr int max_digits10 = 0;             // not a floating type

    // --- Radix and exponent ---
    static constexpr int radix = 2;
    static constexpr int min_exponent = -FractionalBits;       // smallest value = 2^(-FractionalBits)
    static constexpr int min_exponent10 = 0;                   // approximate
    static constexpr int max_exponent = IntegerBits - 1;       // largest power-of-two integer part
    static constexpr int max_exponent10 = 0;                   // approximate

    // --- Rounding and traps ---
    static constexpr bool traps = false;
    static constexpr bool tinyness_before = false;

    // --- Extreme values ---
    // min(): smallest positive normalized value = 1 in raw = 2^(-FractionalBits)
    static FX_CONSTEXPR Fp min() noexcept {
        return Fp::from_raw(1);
    }
    // lowest(): most negative value = BaseType::min() in raw
    //   For signed: -(2^(IntegerBits-1))
    static FX_CONSTEXPR Fp lowest() noexcept {
        return Fp::from_raw(std::numeric_limits<BaseType>::min());
    }
    // max(): largest positive value = (BaseType::max()) in raw
    //   For signed: 2^(IntegerBits-1) - 2^(-FractionalBits)
    static FX_CONSTEXPR Fp max() noexcept {
        return Fp::from_raw(std::numeric_limits<BaseType>::max());
    }
    // epsilon(): smallest increment = 1 step in raw = 2^(-FractionalBits)
    static FX_CONSTEXPR Fp epsilon() noexcept {
        return Fp::from_raw(1);
    }
    // round_error(): not meaningful for fixed-point, return half epsilon
    static FX_CONSTEXPR Fp round_error() noexcept {
        return Fp::from_raw(1);
    }
    // --- Not-applicable values ---
    static FX_CONSTEXPR Fp infinity() noexcept {
        return Fp::from_raw(0);
    }
    static FX_CONSTEXPR Fp quiet_NaN() noexcept {
        return Fp::from_raw(0);
    }
    static FX_CONSTEXPR Fp signaling_NaN() noexcept {
        return Fp::from_raw(0);
    }
    static FX_CONSTEXPR Fp denorm_min() noexcept {
        return Fp::from_raw(0);
    }
};

} // namespace std
