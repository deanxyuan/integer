#pragma once

#include "fx/detail/platform.h"
#include "fx/detail/int128.h"
#include "fx/detail/type_traits.h"

#include <cstdint>

namespace fx {

// ============================================================================
//  decimal_storage<Precision> — smallest signed integer holding [-10^P+1, 10^P-1]
// ============================================================================

template <int Precision>
struct decimal_storage;

template <> struct decimal_storage<1>  { using type = int32_t; };
template <> struct decimal_storage<2>  { using type = int32_t; };
template <> struct decimal_storage<3>  { using type = int32_t; };
template <> struct decimal_storage<4>  { using type = int32_t; };
template <> struct decimal_storage<5>  { using type = int32_t; };
template <> struct decimal_storage<6>  { using type = int32_t; };
template <> struct decimal_storage<7>  { using type = int32_t; };
template <> struct decimal_storage<8>  { using type = int32_t; };
template <> struct decimal_storage<9>  { using type = int32_t; };
template <> struct decimal_storage<10> { using type = int64_t; };
template <> struct decimal_storage<11> { using type = int64_t; };
template <> struct decimal_storage<12> { using type = int64_t; };
template <> struct decimal_storage<13> { using type = int64_t; };
template <> struct decimal_storage<14> { using type = int64_t; };
template <> struct decimal_storage<15> { using type = int64_t; };
template <> struct decimal_storage<16> { using type = int64_t; };
template <> struct decimal_storage<17> { using type = int64_t; };
template <> struct decimal_storage<18> { using type = int64_t; };
template <> struct decimal_storage<19> { using type = typename wider_type<int64_t>::type; }; // int128

// ============================================================================
//  decimal_wider<Storage> — 2x-width type for mul/div intermediates
// ============================================================================

template <typename Storage>
struct decimal_wider {
    using type = typename wider_type<Storage>::type;
};

// When Storage is already int128, there is no wider type — use int128 itself.
// (128-bit intermediate is sufficient: P=19 mul gives ~10^38, fits in int128.)
#if defined(FX_HAS_INT128)
template <>
struct decimal_wider<__int128> {
    using type = __int128;
};
#else
template <>
struct decimal_wider<fx_int128> {
    using type = fx_int128;
};
#endif

template <typename T>
using decimal_wider_t = typename decimal_wider<T>::type;

} // namespace fx
