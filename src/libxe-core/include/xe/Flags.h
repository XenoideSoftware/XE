
#ifndef XE_FLAGS_H
#define XE_FLAGS_H

namespace XE {
    // usage:
    // using MyFlags = Flags<MyEnumBits>;
    template <typename T> class Flags {
    public:
        constexpr Flags() = default;

        constexpr explicit Flags(const T value) : value{value} {
        }

        constexpr bool operator==(const Flags<T> &rhs) const {
            return value == rhs.value;
        }

        constexpr bool operator!=(const Flags<T> &rhs) const {
            return value != rhs.value;
        }

        constexpr Flags<T> operator&(const Flags<T> &rhs) const {
            return value & rhs.value;
        }

        constexpr Flags<T> operator|(const Flags<T> &rhs) const {
            return value | rhs.value;
        }

        constexpr Flags<T> operator^(const Flags<T> &rhs) const {
            return value ^ rhs.value;
        }

        constexpr Flags<T> &operator&=(const Flags<T> &rhs) {
            value &= rhs.value;

            return *this;
        }

        constexpr Flags<T> &operator|=(const Flags<T> &rhs) {
            value | rhs.value;

            return *this;
        }

        constexpr Flags<T> &operator^=(const Flags<T> &rhs) {
            value ^= rhs.value;

            return *this;
        }

    private:
        T value{};
    };
} // namespace XE

#endif // XE_FLAGS_H
