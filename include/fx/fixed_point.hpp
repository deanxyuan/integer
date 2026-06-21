#pragma once

#include <cstdint>
#include <limits>
#include <cassert>

#include "detail/type_traits.h"

#if __cplusplus >= 201402L
#define FX_CONSTEXPR constexpr
#else
#define FX_CONSTEXPR inline
#endif

namespace fx {

template <typename BaseType, int IntegerBits, int FractionalBits>
class fixed_point {
    BaseType raw_;

    static_assert(IntegerBits + FractionalBits == sizeof(BaseType) * 8,
                  "IntegerBits (including sign bit) + FractionalBits must equal BaseType bit width");

    // Use wider_type trait to select an intermediate type for mul/div
    using WiderType = typename wider_type<BaseType>::type;

public:
    // Default construction (zero-initialized)
    FX_CONSTEXPR fixed_point() : raw_(0) {}

    // Construct from raw value
    FX_CONSTEXPR static fixed_point from_raw(BaseType raw) {
        fixed_point fp;
        fp.raw_ = raw;
        return fp;
    }

    // Explicit integer construction
    explicit FX_CONSTEXPR fixed_point(int n) : raw_((BaseType)n << FractionalBits) {}
    explicit FX_CONSTEXPR fixed_point(long long n) : raw_((BaseType)n << FractionalBits) {}

    // Conversions (use (BaseType)1 << N to avoid int overflow for FractionalBits >= 31)
    FX_CONSTEXPR float to_float() const { return (float)raw_ / (float)((BaseType)1 << FractionalBits); }
    FX_CONSTEXPR double to_double() const { return (double)raw_ / (double)((BaseType)1 << FractionalBits); }
    FX_CONSTEXPR int to_int() const { return (int)(raw_ / (BaseType)((BaseType)1 << FractionalBits)); }

    // 超出定点表示范围的值会被饱和截断到 BaseType::max / BaseType::min
    FX_CONSTEXPR static fixed_point from_float(float f) {
        float scaled = f * (float)((BaseType)1 << FractionalBits);
        if (scaled >= (float)std::numeric_limits<BaseType>::max())
            return from_raw(std::numeric_limits<BaseType>::max());
        if (scaled <= (float)std::numeric_limits<BaseType>::min())
            return from_raw(std::numeric_limits<BaseType>::min());
        return from_raw((BaseType)scaled);
    }
    FX_CONSTEXPR static fixed_point from_double(double d) {
        double scaled = d * (double)((BaseType)1 << FractionalBits);
        if (scaled >= (double)std::numeric_limits<BaseType>::max())
            return from_raw(std::numeric_limits<BaseType>::max());
        if (scaled <= (double)std::numeric_limits<BaseType>::min())
            return from_raw(std::numeric_limits<BaseType>::min());
        return from_raw((BaseType)scaled);
    }

    // Arithmetic operators
    FX_CONSTEXPR fixed_point operator+(fixed_point rhs) const {
        return from_raw(raw_ + rhs.raw_);
    }
    FX_CONSTEXPR fixed_point operator-(fixed_point rhs) const {
        return from_raw(raw_ - rhs.raw_);
    }
    FX_CONSTEXPR fixed_point operator*(fixed_point rhs) const {
        WiderType tmp = (WiderType)raw_ * rhs.raw_;
        return from_raw((BaseType)(tmp >> FractionalBits));
    }
    FX_CONSTEXPR fixed_point operator/(fixed_point rhs) const {
        WiderType tmp = (WiderType)raw_ << FractionalBits;
        if (rhs.raw_ == 0) {
            // Division by zero: return saturation value
            if (raw_ > 0) return from_raw(std::numeric_limits<BaseType>::max());
            if (raw_ < 0) return from_raw(std::numeric_limits<BaseType>::min());
            return from_raw(0);
        }
        return from_raw((BaseType)(tmp / rhs.raw_));
    }
    FX_CONSTEXPR fixed_point operator-() const {
        if (raw_ == std::numeric_limits<BaseType>::min())
            return from_raw(std::numeric_limits<BaseType>::max());
        return from_raw(-raw_);
    }

    // Compound assignment
    FX_CONSTEXPR fixed_point& operator+=(fixed_point rhs) { raw_ += rhs.raw_; return *this; }
    FX_CONSTEXPR fixed_point& operator-=(fixed_point rhs) { raw_ -= rhs.raw_; return *this; }
    FX_CONSTEXPR fixed_point& operator*=(fixed_point rhs) { *this = *this * rhs; return *this; }
    FX_CONSTEXPR fixed_point& operator/=(fixed_point rhs) { *this = *this / rhs; return *this; }

    // Comparison
    FX_CONSTEXPR bool operator==(fixed_point rhs) const { return raw_ == rhs.raw_; }
    FX_CONSTEXPR bool operator!=(fixed_point rhs) const { return raw_ != rhs.raw_; }
    FX_CONSTEXPR bool operator<(fixed_point rhs) const { return raw_ < rhs.raw_; }
    FX_CONSTEXPR bool operator<=(fixed_point rhs) const { return raw_ <= rhs.raw_; }
    FX_CONSTEXPR bool operator>(fixed_point rhs) const { return raw_ > rhs.raw_; }
    FX_CONSTEXPR bool operator>=(fixed_point rhs) const { return raw_ >= rhs.raw_; }

    // === 饱和算术 ===
    // 使用 WiderType 中间结果，钳位到 BaseType 范围

    FX_CONSTEXPR fixed_point add_sat(fixed_point rhs) const {
        WiderType result = (WiderType)raw_ + rhs.raw_;
        if (result > std::numeric_limits<BaseType>::max())
            return from_raw(std::numeric_limits<BaseType>::max());
        if (result < std::numeric_limits<BaseType>::min())
            return from_raw(std::numeric_limits<BaseType>::min());
        return from_raw((BaseType)result);
    }

    FX_CONSTEXPR fixed_point sub_sat(fixed_point rhs) const {
        WiderType result = (WiderType)raw_ - rhs.raw_;
        if (result > std::numeric_limits<BaseType>::max())
            return from_raw(std::numeric_limits<BaseType>::max());
        if (result < std::numeric_limits<BaseType>::min())
            return from_raw(std::numeric_limits<BaseType>::min());
        return from_raw((BaseType)result);
    }

    FX_CONSTEXPR fixed_point mul_sat(fixed_point rhs) const {
        WiderType result = ((WiderType)raw_ * rhs.raw_) >> FractionalBits;
        if (result > std::numeric_limits<BaseType>::max())
            return from_raw(std::numeric_limits<BaseType>::max());
        if (result < std::numeric_limits<BaseType>::min())
            return from_raw(std::numeric_limits<BaseType>::min());
        return from_raw((BaseType)result);
    }

    FX_CONSTEXPR fixed_point div_sat(fixed_point rhs) const {
        if (rhs.raw_ == 0) {
            if (raw_ > 0) return from_raw(std::numeric_limits<BaseType>::max());
            if (raw_ < 0) return from_raw(std::numeric_limits<BaseType>::min());
            return from_raw(0);
        }
        WiderType result = ((WiderType)raw_ << FractionalBits) / rhs.raw_;
        if (result > std::numeric_limits<BaseType>::max())
            return from_raw(std::numeric_limits<BaseType>::max());
        if (result < std::numeric_limits<BaseType>::min())
            return from_raw(std::numeric_limits<BaseType>::min());
        return from_raw((BaseType)result);
    }

    // Raw access
    FX_CONSTEXPR BaseType raw() const { return raw_; }
    FX_CONSTEXPR BaseType integer_part() const { return raw_ >> FractionalBits; }
    FX_CONSTEXPR BaseType fractional_part() const { return raw_ & (((BaseType)1 << FractionalBits) - 1); }
};

// Predefined type aliases
using q1_15 = fixed_point<int16_t, 1, 15>;
using q16   = fixed_point<int32_t, 16, 16>;
using q8_24 = fixed_point<int32_t, 8, 24>;
using q32_32 = fixed_point<int64_t, 32, 32>;

} // namespace fx

#include <functional>
#include <ostream>

namespace std {

template <typename BaseType, int IntegerBits, int FractionalBits>
struct hash<fx::fixed_point<BaseType, IntegerBits, FractionalBits>> {
    size_t operator()(const fx::fixed_point<BaseType, IntegerBits, FractionalBits>& v) const noexcept {
        return std::hash<BaseType>()(v.raw());
    }
};

} // namespace std

template <typename BaseType, int IntegerBits, int FractionalBits>
std::ostream& operator<<(std::ostream& os, const fx::fixed_point<BaseType, IntegerBits, FractionalBits>& v) {
    os << v.to_double();
    return os;
}
