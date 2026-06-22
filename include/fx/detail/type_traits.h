#pragma once

#include "fx/detail/platform.h"
#include "fx/detail/int128.h"

#include <cstdint>
#include <type_traits>

namespace fx {

// Forward-declare rounding_mode (defined in decimal_rounding.h)
// Must specify underlying type for forward declaration of enum class.
enum class rounding_mode : int;

// Forward-declare decimal template (defined in decimal.hpp)
template <int Precision, int Scale, rounding_mode Round>
class decimal;

// ============================================================================
//  is_decimal<T> — true if T is an instantiation of decimal<P,S,R>
// ============================================================================

template <typename T>
struct is_decimal : std::false_type {};

template <int P, int S, rounding_mode R>
struct is_decimal<decimal<P, S, R>> : std::true_type {};

// ============================================================================
//  wider_type trait — maps T to its 2x-width type
// ============================================================================

template <typename T>
struct wider_type;

template <>
struct wider_type<int16_t> {
    using type = int32_t;
};

template <>
struct wider_type<int32_t> {
    using type = int64_t;
};

template <>
struct wider_type<int64_t> {
#if defined(FX_HAS_INT128)
    using type = __int128;
#else
    using type = fx_int128;
#endif
};

template <typename T>
using wider_type_t = typename wider_type<T>::type;

} // namespace fx
