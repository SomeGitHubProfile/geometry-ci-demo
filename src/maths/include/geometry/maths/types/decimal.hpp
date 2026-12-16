#pragma once

#include <algorithm>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <ostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

template <std::size_t MaxPrecision = 1024>
class Decimal {
    using digit_type = std::uint8_t;
    using digits_type = std::vector<digit_type>;

    bool negative_{};
    digits_type digits_{0}; // Little-endian decimal digits of abs(value) * 10^MaxPrecision.

public:
    static constexpr std::size_t precision = MaxPrecision;

    Decimal() = default;

    explicit Decimal(std::string_view text) {
        parse(text);
    }

    explicit Decimal(const std::string& text)
        : Decimal(std::string_view{text}) {}

    explicit Decimal(const char* text)
        : Decimal(std::string_view{text}) {}

    template <std::integral Integer>
        requires (!std::same_as<std::remove_cv_t<Integer>, bool>)
    Decimal(Integer value)
        : Decimal(std::to_string(value)) {}

    Decimal& operator+=(const Decimal& rhs) {
        if (negative_ == rhs.negative_) {
            digits_ = add_magnitudes(digits_, rhs.digits_);
        } else {
            const int comparison = compare_magnitudes(digits_, rhs.digits_);
            if (comparison == 0) {
                digits_ = {0};
                negative_ = false;
                return *this;
            }

            if (comparison > 0) {
                digits_ = subtract_magnitudes(digits_, rhs.digits_);
            } else {
                digits_ = subtract_magnitudes(rhs.digits_, digits_);
                negative_ = rhs.negative_;
            }
        }

        normalize_sign();
        return *this;
    }

    Decimal& operator-=(const Decimal& rhs) {
        return *this += -rhs;
    }

    Decimal& operator*=(const Decimal& rhs) {
        digits_type product = multiply_magnitudes(digits_, rhs.digits_);

        if constexpr (MaxPrecision > 0) {
            if (product.size() <= MaxPrecision) {
                product = {0};
            } else {
                using difference_type = digits_type::difference_type;
                product.erase(product.begin(), product.begin() + static_cast<difference_type>(MaxPrecision));
            }
        }

        digits_ = std::move(product);
        negative_ = negative_ != rhs.negative_;
        normalize_sign();
        return *this;
    }

    Decimal& operator/=(const Decimal& rhs) {
        if (is_zero(rhs.digits_)) {
            throw std::domain_error("Decimal: division by zero");
        }

        digits_type scaled_dividend;
        scaled_dividend.reserve(digits_.size() + MaxPrecision);
        scaled_dividend.insert(scaled_dividend.end(), MaxPrecision, digit_type{0});
        scaled_dividend.insert(scaled_dividend.end(), digits_.begin(), digits_.end());

        digits_ = divide_magnitudes(scaled_dividend, rhs.digits_);
        negative_ = negative_ != rhs.negative_;
        normalize_sign();
        return *this;
    }

    Decimal& operator++() {
        *this += one();
        return *this;
    }

    Decimal operator++(int) {
        Decimal previous = *this;
        ++*this;
        return previous;
    }

    Decimal& operator--() {
        *this -= one();
        return *this;
    }

    Decimal operator--(int) {
        Decimal previous = *this;
        --*this;
        return previous;
    }

    Decimal operator+() const {
        return *this;
    }

    Decimal operator-() const {
        Decimal result = *this;
        if (!is_zero(result.digits_)) {
            result.negative_ = !result.negative_;
        }
        return result;
    }

    friend Decimal operator+(Decimal lhs, const Decimal& rhs) {
        lhs += rhs;
        return lhs;
    }

    friend Decimal operator-(Decimal lhs, const Decimal& rhs) {
        lhs -= rhs;
        return lhs;
    }

    friend Decimal operator*(Decimal lhs, const Decimal& rhs) {
        lhs *= rhs;
        return lhs;
    }

    friend Decimal operator/(Decimal lhs, const Decimal& rhs) {
        lhs /= rhs;
        return lhs;
    }

    friend bool operator==(const Decimal&, const Decimal&) = default;

    friend std::strong_ordering operator<=>(const Decimal& lhs, const Decimal& rhs) noexcept {
        if (lhs.negative_ != rhs.negative_) {
            return lhs.negative_ ? std::strong_ordering::less : std::strong_ordering::greater;
        }

        const int comparison = compare_magnitudes(lhs.digits_, rhs.digits_);
        if (comparison == 0) {
            return std::strong_ordering::equal;
        }

        const bool lhs_is_less = comparison < 0;
        const bool result_is_less = lhs.negative_ ? !lhs_is_less : lhs_is_less;
        return result_is_less ? std::strong_ordering::less : std::strong_ordering::greater;
    }

private:
    static bool is_zero(const digits_type& digits) noexcept {
        return digits.size() == 1 && digits.front() == 0;
    }

    static void normalize(digits_type& digits) {
        while (digits.size() > 1 && digits.back() == 0) {
            digits.pop_back();
        }
        if (digits.empty()) {
            digits.push_back(0);
        }
        return;
    }

    void normalize_sign() noexcept {
        if (is_zero(digits_)) {
            negative_ = false;
        }
        return;
    }

    static int compare_magnitudes(const digits_type& lhs, const digits_type& rhs) noexcept {
        if (lhs.size() != rhs.size()) {
            return lhs.size() < rhs.size() ? -1 : 1;
        }

        for (std::size_t i = lhs.size(); i > 0; --i) {
            if (lhs[i - 1] != rhs[i - 1]) {
                return lhs[i - 1] < rhs[i - 1] ? -1 : 1;
            }
        }
        return 0;
    }

    static digits_type add_magnitudes(const digits_type& lhs, const digits_type& rhs) {
        const std::size_t result_size = std::max(lhs.size(), rhs.size());
        digits_type result;
        result.reserve(result_size + 1);

        unsigned carry = 0;
        for (std::size_t i = 0; i < result_size; ++i) {
            unsigned sum = carry;
            if (i < lhs.size()) {
                sum += lhs[i];
            }
            if (i < rhs.size()) {
                sum += rhs[i];
            }

            result.push_back(static_cast<digit_type>(sum % 10));
            carry = sum / 10;
        }

        if (carry != 0) {
            result.push_back(static_cast<digit_type>(carry));
        }
        return result;
    }

    // Requires lhs >= rhs.
    static digits_type subtract_magnitudes(const digits_type& lhs, const digits_type& rhs) {
        digits_type result;
        result.reserve(lhs.size());

        int borrow = 0;
        for (std::size_t i = 0; i < lhs.size(); ++i) {
            int difference = static_cast<int>(lhs[i]) - borrow;
            if (i < rhs.size()) {
                difference -= static_cast<int>(rhs[i]);
            }

            if (difference < 0) {
                difference += 10;
                borrow = 1;
            } else {
                borrow = 0;
            }
            result.push_back(static_cast<digit_type>(difference));
        }

        normalize(result);
        return result;
    }

    static digits_type multiply_magnitudes(const digits_type& lhs, const digits_type& rhs) {
        if (is_zero(lhs) || is_zero(rhs)) {
            return {0};
        }

        digits_type result(lhs.size() + rhs.size() + 1, 0);
        for (std::size_t i = 0; i < lhs.size(); ++i) {
            unsigned carry = 0;
            for (std::size_t j = 0; j < rhs.size(); ++j) {
                const std::size_t position = i + j;
                const unsigned current = result[position]
                    + static_cast<unsigned>(lhs[i]) * static_cast<unsigned>(rhs[j])
                    + carry;
                result[position] = static_cast<digit_type>(current % 10);
                carry = current / 10;
            }

            std::size_t position = i + rhs.size();
            while (carry != 0) {
                const unsigned current = result[position] + carry;
                result[position] = static_cast<digit_type>(current % 10);
                carry = current / 10;
                ++position;
            }
        }

        normalize(result);
        return result;
    }

    static digits_type divide_magnitudes(const digits_type& dividend, const digits_type& divisor) {
        if (is_zero(divisor)) {
            throw std::domain_error("Decimal: division by zero");
        }

        digits_type quotient(dividend.size(), 0);
        digits_type remainder{0};

        for (std::size_t i = dividend.size(); i > 0; --i) {
            const digit_type next_digit = dividend[i - 1];
            if (is_zero(remainder)) {
                remainder.front() = next_digit;
            } else {
                remainder.insert(remainder.begin(), next_digit);
            }
            normalize(remainder);

            digit_type quotient_digit = 0;
            while (compare_magnitudes(remainder, divisor) >= 0) {
                remainder = subtract_magnitudes(remainder, divisor);
                ++quotient_digit;
            }
            quotient[i - 1] = quotient_digit;
        }

        normalize(quotient);
        return quotient;
    }

    static Decimal one() {
        Decimal result;
        result.digits_.assign(MaxPrecision + 1, 0);
        result.digits_[MaxPrecision] = 1;
        return result;
    }

    void parse(std::string_view text) {
        if (text.empty()) {
            throw std::invalid_argument("Decimal: empty input");
        }

        std::size_t position = 0;
        if (text.front() == '+' || text.front() == '-') {
            negative_ = text.front() == '-';
            position = 1;
        }

        std::string coefficient;
        coefficient.reserve(text.size() + MaxPrecision);
        bool decimal_point_seen = false;
        bool has_digit = false;
        std::size_t fractional_digits = 0;

        for (; position < text.size(); ++position) {
            const char character = text[position];
            if (character == '.') {
                if (decimal_point_seen) {
                    throw std::invalid_argument("Decimal: multiple decimal points");
                }
                decimal_point_seen = true;
                continue;
            }

            if (character < '0' || character > '9') {
                throw std::invalid_argument("Decimal: invalid character");
            }

            has_digit = true;
            if (!decimal_point_seen) {
                coefficient.push_back(character);
            } else if (fractional_digits < MaxPrecision) {
                coefficient.push_back(character);
                ++fractional_digits;
            }
        }

        if (!has_digit) {
            throw std::invalid_argument("Decimal: input contains no digits");
        }

        if (coefficient.empty()) {
            coefficient.push_back('0');
        }
        coefficient.append(MaxPrecision - fractional_digits, '0');

        digits_.clear();
        digits_.reserve(coefficient.size());
        for (auto it = coefficient.rbegin(); it != coefficient.rend(); ++it) {
            digits_.push_back(static_cast<digit_type>(*it - '0'));
        }

        normalize(digits_);
        normalize_sign();
        return;
    }

public:
    [[nodiscard]] std::string to_string() const {
        std::string result;
        result.reserve(digits_.size() + MaxPrecision + 2);

        if (negative_) {
            result.push_back('-');
        }

        if (digits_.size() <= MaxPrecision) {
            result.push_back('0');
        } else {
            for (std::size_t i = digits_.size(); i > MaxPrecision; --i) {
                result.push_back(static_cast<char>('0' + digits_[i - 1]));
            }
        }

        if constexpr (MaxPrecision > 0) {
            std::string fractional;
            if (digits_.size() < MaxPrecision) {
                fractional.append(MaxPrecision - digits_.size(), '0');
            }

            const std::size_t fractional_size = std::min(MaxPrecision, digits_.size());
            for (std::size_t i = fractional_size; i > 0; --i) {
                fractional.push_back(static_cast<char>('0' + digits_[i - 1]));
            }

            while (!fractional.empty() && fractional.back() == '0') {
                fractional.pop_back();
            }

            if (!fractional.empty()) {
                result.push_back('.');
                result += fractional;
            }
        }

        return result;
    }

    explicit operator std::string() const {
        return to_string();
    }

    friend std::ostream& operator<<(std::ostream& stream, const Decimal& value) {
        return stream << value.to_string();
    }
};
