#pragma once

#include <cstdint>
#include <limits>
#include <cassert>
#include <string>
#include <cstdlib>

#include "fx/detail/platform.h"
#include "fx/detail/type_traits.h"

#if __cplusplus >= 201402L || (defined(_MSVC_LANG) && _MSVC_LANG >= 201402L)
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
        if (FX_UNLIKELY(rhs.raw_ == 0)) {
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
        if (FX_UNLIKELY(rhs.raw_ == 0)) {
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

    // === Query functions ===
    FX_CONSTEXPR bool is_zero() const { return raw_ == 0; }
    FX_CONSTEXPR bool is_negative() const { return raw_ < 0; }
    FX_CONSTEXPR bool is_positive() const { return raw_ > 0; }

    // === Value operations ===
    FX_CONSTEXPR fixed_point abs() const {
        if (raw_ == std::numeric_limits<BaseType>::min())
            return from_raw(std::numeric_limits<BaseType>::max());
        return (raw_ < 0) ? from_raw(-raw_) : *this;
    }

    FX_CONSTEXPR static fixed_point min(fixed_point a, fixed_point b) {
        return (a.raw_ <= b.raw_) ? a : b;
    }

    FX_CONSTEXPR static fixed_point max(fixed_point a, fixed_point b) {
        return (a.raw_ >= b.raw_) ? a : b;
    }

    FX_CONSTEXPR static fixed_point clamp(fixed_point v, fixed_point lo, fixed_point hi) {
        if (v.raw_ < lo.raw_) return lo;
        if (v.raw_ > hi.raw_) return hi;
        return v;
    }

    // === Rounding to integer (returns same type with fractional part zeroed) ===

    /** Truncate toward zero: 3.7 -> 3, -3.7 -> -3 */
    FX_CONSTEXPR fixed_point trunc() const {
        BaseType int_raw = raw_ & ~(((BaseType)1 << FractionalBits) - 1);
        /* Negative with fractional: round toward zero (add 1 integer unit) */
        if (raw_ < 0 && (raw_ & (((BaseType)1 << FractionalBits) - 1)) != 0) {
            /* Use WiderType to avoid overflow near min */
            WiderType adjusted = (WiderType)int_raw + ((WiderType)1 << FractionalBits);
            return from_raw((BaseType)adjusted);
        }
        return from_raw(int_raw);
    }

    /** Floor (toward negative infinity): 3.7 -> 3, -3.7 -> -4 */
    FX_CONSTEXPR fixed_point floor() const {
        return from_raw(raw_ & ~(((BaseType)1 << FractionalBits) - 1));
    }

    /** Ceil (toward positive infinity): 3.2 -> 4, -3.2 -> -3 */
    FX_CONSTEXPR fixed_point ceil() const {
        BaseType frac_mask = ((BaseType)1 << FractionalBits) - 1;
        BaseType base = raw_ & ~frac_mask;
        if ((raw_ & frac_mask) != 0 && raw_ > 0) {
            /* Use WiderType to avoid overflow near max */
            WiderType adjusted = (WiderType)base + ((WiderType)1 << FractionalBits);
            return from_raw((BaseType)adjusted);
        }
        return from_raw(base);
    }

    /** Round half away from zero: 3.5 -> 4, -3.5 -> -4, 3.4 -> 3 */
    FX_CONSTEXPR fixed_point round() const {
        BaseType frac_mask = ((BaseType)1 << FractionalBits) - 1;
        BaseType half = (BaseType)1 << (FractionalBits - 1);
        BaseType frac = raw_ & frac_mask;

        if (raw_ >= 0) {
            /* Use WiderType to avoid overflow when adding half */
            WiderType biased = (WiderType)raw_ + half;
            BaseType result = (BaseType)(biased & ~frac_mask);
            /* Overflow check: if biased exceeded BaseType range */
            if (biased > std::numeric_limits<BaseType>::max())
                return from_raw(std::numeric_limits<BaseType>::max() & ~frac_mask);
            return from_raw(result);
        } else {
            /* Exact integer */
            if (frac == 0) return *this;
            /* Use WiderType to avoid overflow when subtracting half */
            WiderType biased = (WiderType)raw_ - half;
            BaseType result = (BaseType)(biased & ~frac_mask);
            /* Round toward zero: if fractional remains, add 1 integer unit */
            if ((BaseType)(biased & frac_mask) != 0) {
                result = (BaseType)((WiderType)result + ((WiderType)1 << FractionalBits));
            }
            return from_raw(result);
        }
    }

    // === String conversion ===

    std::string to_string() const {
        return std::to_string(to_double());
    }

    static fixed_point from_string(const char* str) {
        if (!str || !*str) return from_raw(0);
        bool negative = false;
        const char* p = str;
        if (*p == '-') { negative = true; p++; }
        else if (*p == '+') { p++; }
        if (*p == '\0') return from_raw(0);

        char* end = nullptr;
        double val = std::strtod(str, &end);
        if (end == str) return from_raw(0); /* no digits parsed */
        return negative ? from_double(-val) : from_double(val);
    }

    // Raw access
    FX_CONSTEXPR BaseType raw() const { return raw_; }
    FX_CONSTEXPR BaseType integer_part() const { return raw_ >> FractionalBits; }
    FX_CONSTEXPR BaseType fractional_part() const { return raw_ & (((BaseType)1 << FractionalBits) - 1); }
};

// Predefined type aliases (underscore-separated integer.fractional style)
using q1_15  = fixed_point<int16_t, 1, 15>;
using q16_16 = fixed_point<int32_t, 16, 16>;
using q8_24  = fixed_point<int32_t, 8, 24>;
using q32_32 = fixed_point<int64_t, 32, 32>;

// Backward-compatible alias (prefer q16_16 in new code)
using q16 = q16_16;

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
    // Set enough precision to round-trip through double without loss.
    // FractionalBits bits ≈ ceil(FractionalBits * log10(2)) decimal digits,
    // plus 1 digit for the integer part.
    constexpr int digits = (int)(FractionalBits * 0.30103) + 2;
    auto old = os.precision(digits);
    os << v.to_double();
    os.precision(old);
    return os;
}
