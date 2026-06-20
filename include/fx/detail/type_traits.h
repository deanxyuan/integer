#pragma once

#include "platform.h"
#include "int128.h"

#include <cstdint>

namespace fx {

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
