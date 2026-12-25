
#ifndef __XE_MATH_MATRIX_HPP__
#define __XE_MATH_MATRIX_HPP__

#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <iomanip>
#include <ostream>

#include "Common.h"
#include "Vector.h"

namespace xe {
    template <typename T, int R, int C> struct TMatrix;

    template <typename T, int R, int C> TMatrix<T, R, C> transpose(const TMatrix<T, R, C> &m);

    template <typename T, int R, int C> TMatrix<T, R, C> inverse(const TMatrix<T, R, C> &m);

    template <typename T, int R, int C> TMatrix<T, R, C> inverse(const TMatrix<T, R, C> &m, const T abs);

    template <typename T, int R, int C> TMatrix<T, R, C> adjoint(const TMatrix<T, R, C> &matrix);

    template <typename T, int R, int C> T determinant(const TMatrix<T, R, C> &m);

    /**
     * @brief RxC matrix struct,
     */
    template <typename T, int R, int C> struct TMatrix {
    private:
        T values[R * C] = {};

    public:
        static const int N = R * C;

        using Matrix = TMatrix<T, R, C>;

        constexpr TMatrix() = default;

        constexpr explicit TMatrix(const T arr[N]) {
            for (int i = 0; i < N; i++) {
                values[i] = arr[i];
            }
        }

        constexpr friend bool operator==(const Matrix& lhs, const Matrix& rhs) {
            for (int i = 0; i < N; i++) {
                if (!equals(lhs.values[i], rhs.values[i])) {
                    return false;
                }
            }

            return true;
        }

        constexpr friend bool operator!=(const Matrix& lhs, const Matrix& rhs) {
            return !(lhs == rhs);
        }

        constexpr friend Matrix operator+(const Matrix& rhs) {
            return rhs;
        }

        constexpr friend Matrix operator+(const Matrix& lhs, const Matrix& rhs) {
            Matrix result;

            for (int i = 0; i < N; i++) {
                result.values[i] = lhs.values[i] + rhs.values[i];
            }

            return result;
        }

        constexpr friend Matrix& operator+=(Matrix& lhs, const Matrix& rhs) {
            for (int i = 0; i < N; i++) {
                lhs.values[i] += rhs.values[i];
            }

            return lhs;
        }

        constexpr friend Matrix operator-(const Matrix& rhs) {
            Matrix result;

            for (int i = 0; i < N; i++) {
                result.values[i] = -rhs.values[i];
            }

            return result;
        }

        constexpr friend Matrix operator-(const Matrix& lhs, const Matrix& rhs) {
            Matrix result;

            for (int i = 0; i < N; i++) {
                result.values[i] = lhs.values[i] - rhs.values[i];
            }

            return result;
        }

        constexpr friend Matrix& operator-=(Matrix& lhs, const Matrix& rhs) {
            for (int i = 0; i < N; i++) {
                lhs.values[i] -= rhs.values[i];
            }

            return lhs;
        }

        constexpr friend Matrix operator*(const Matrix& lhs, const T rhs) {
            Matrix result;

            for (int i = 0; i < N; i++) {
                result.values[i] = lhs.values[i] * rhs;
            }

            return result;
        }

        constexpr friend Matrix operator*(const T lhs, const Matrix& rhs) {
            return rhs * lhs;
        }

        constexpr friend Matrix& operator*=(Matrix& lhs, const T rhs) {
            for (int i = 0; i < N; i++) {
                lhs.values[i] *= rhs;
            }

            return lhs;
        }

        constexpr friend Matrix operator*(const Matrix& lhs, const Matrix& rhs) {
            Matrix result;

            for (int i = 0; i < R; i++) {
                for (int j = 0; j < C; j++) {
                    result[i, j] += lhs[i, j] * rhs[j, i];
                }
            }
            
            return result;
        }

        constexpr friend Matrix& operator*=(Matrix& lhs, const Matrix& rhs) {
            return lhs = lhs * rhs;
        }

        constexpr T& operator[](const size_t i, const size_t j) {
            return values[indexOf(i, j)];
        }

        constexpr T operator[](const size_t i, const size_t j) const {
            return values[indexOf(i, j)];
        }

    private:
        size_t indexOf(const size_t i, const size_t j) const {
            return i * R + j;
        }

    public:
        constexpr T *data() {
            return &values[0];
        }

        constexpr const T *data() const {
            return &values[0];
        }

        constexpr size_t size() const {
            return N;
        }
    };

    template <typename T, int R, int C> TMatrix<T, R, C> transpose(const TMatrix<T, R, C>& m) {
        TMatrix<T, C, R> result;

        for (int i = 0; i < R; i++) {
            for (int j = 0; j < C; j++) {
                result[i, j] = m[i, j];
            }
        }

        return result;
    }

    template<typename T, int R, int C>
    constexpr auto submatrix(const TMatrix<T, R, C>& mat, const int n, const int m) {
        TMatrix<T, R - 1, C - 1 > result;

        for (int ii = 0, i = 0; i < R; ++i) {
            if (i == n) {
                continue;
            }

            for (int jj = 0, j = 0; j < C; ++j) {
                if (j == m) {
                    continue;
                }

                result[ii, jj] = mat[i, j];
                ++jj;
            }

            ++ii;
        }

        return result;
    }

    template<typename T>
    constexpr int sign(int i, int j) {
        return static_cast<T>((i + j) % 2 ? 1 : -1);
    }
    
    template<typename T, int N>
    constexpr T cofactor(const TMatrix<T, N, N>& m, int i, int j) {
        return sign<T>(i, j) * determinant(submatrix(m, i, j));
    }

    template<typename T, int N>
    constexpr TMatrix<T, N, N> cofactor(const TMatrix<T, N, N>& m) {
        TMatrix<T, N, N> result;

        for (int i = 0; i < N; ++i) {
            for (int j = 0; j < N; ++j) {
                result[i, j] = cofactor(m, i, j);
            }
        }

        return result;
    }

    template <typename T, int N> constexpr T determinant(const TMatrix<T, N, N>& m) {
        T result = T(0);

        constexpr int i = 0;

        for (int j = 0; j < N; j++) {
            result += m[i, j] * cofactor(m, i, j);
        }

        return result;
    }

    template <typename T> constexpr T determinant(const TMatrix<T, 2, 2>& m) {
        return m[1, 1] * m[0, 0] - m[0, 1] * m[1, 0];
    }

    template <typename T, int N> TMatrix<T, N, N> adjoint(const TMatrix<T, N, N>& matrix) {
        return transpose(cofactor(matrix));
    }

    template <typename T> TMatrix<T, 2, 2> adjoint(const TMatrix<T, 2, 2>& matrix) {
        TMatrix<T, 2, 2> result;

        result[0, 0] = matrix[1, 1];
        result[0, 1] = -matrix[0, 1];
        result[1, 0] = -matrix[1, 0];
        result[1, 1] = matrix[0, 0];

        return result;
    }

    template <typename T, int N> TMatrix<T, N, N> inverse(const TMatrix<T, N, N>& m) {
        return adjoint(m) / determinant(m);
    }

    template <typename T, int N> TMatrix<T, N, N> inverse(const TMatrix<T, N, N>& m, const T det) {
        return adjoint(m) / det;
    }

    template <typename T = float, int N> auto matIdentity() {
        auto result = TMatrix<T, N, N>();

        for (int i = 0; i < R; ++i) {
            result[i, i] = static_cast<T>(1);
        }

        return result;
    }

    template <typename T = float> auto mat2Identity() {
        return matIdentity<T, 2>();
    }

    template <typename T = float> auto mat3Identity() {
        return matIdentity<T, 3>();
    }

    template <typename T = float> auto mat4Identity() {
        return matIdentity<T, 4>();
    }

    template <typename T, int N> auto matScaling(const TVector<T, N> &scale) {
        auto result = matIdentity<T, N>();

        for (int i = 0; i < N; ++i) {
            result[i, i] = scale[i];
        }

        return result;
    }

    template <typename T = float> auto mat2Scaling(const TVector<T, 2> &scale) {
        return matScaling<T, 2>(scale);
    }

    template <typename T = float> auto mat3Scaling(const TVector<T, 3> &scale) {
        return matScaling<T, 3>(scale);
    }

    template <typename T = float> auto mat4Scaling(const TVector<T, 4> &scale) {
        return matScaling<T, 4>(scale);
    }

    template <typename T, int N> auto matTranslation(const TVector<T, N - 1> &displace) {
        constexpr auto R = N;
        constexpr auto C = N;

        auto result = matIdentity<T, N>();

        for (int i = 0; i < R - 1; i++) {
            result[i][C - 1] = displace[i];
        }

        return result;
    }

    template <typename T = float> auto mat3Translation(const TVector<T, 2> &displace) {
        return matTranslation<T, 3>(displace);
    }

    template <typename T = float> auto mat4Translation(const TVector<T, 3> &displace) {
        return matTranslation<T, 4>(displace);
    }

    template <typename T, int N> auto matRotationX(const T radians) {
        if constexpr (N == 3 || N == 4) {
            auto result = matIdentity<T, N>();

            const T cos = std::cos(radians);
            const T sin = std::sin(radians);

            result(1, 1) = cos;
            result(2, 2) = cos;

            result(1, 2) = -sin;
            result(2, 1) = sin;

            return result;
        }
    }

    template <typename T = float> auto mat3RotationX(const T radians) {
        return matRotationX<T, 3>(radians);
    }

    template <typename T = float> auto mat4RotationX(const T radians) {
        return matRotationX<T, 4>(radians);
    }

    template <typename T, int N> auto matRotationY(const T radians) {
        if constexpr (N == 3 || N == 4) {
            auto result = matIdentity<T, N>();

            const T cos = std::cos(radians);
            const T sin = std::sin(radians);

            result(0, 0) = cos;
            result(2, 2) = cos;
            result(0, 2) = sin;
            result(2, 0) = -sin;

            return result;
        }
    }

    template <typename T = float> auto mat3RotationY(const T radians) {
        return matRotationY<T, 3>(radians);
    }

    template <typename T = float> auto mat4RotationY(const T radians) {
        return matRotationY<T, 4>(radians);
    }

    template <typename T, int N> auto matRotationZ(const T radians) {
        if constexpr (N == 2 || N == 3 || N == 4) {
            auto result = matIdentity<T, N>();

            const T cos = std::cos(radians);
            const T sin = std::sin(radians);

            result(0, 0) = cos;
            result(1, 1) = cos;
            result(0, 1) = -sin;
            result(1, 0) = sin;

            return result;
        }
    }

    template <typename T = float> auto mat2Rotation(const T radians) {
        return matRotationZ<T, 2>(radians);
    }

    template <typename T = float> auto mat3RotationZ(const T radians) {
        return matRotationZ<T, 3>(radians);
    }

    template <typename T = float> auto mat4RotationZ(const T radians) {
        return matRotationZ<T, 4>(radians);
    }

    template <typename T, int N> static auto matRotation(const T rads, const TVector<T, 3> &axis) {
        if constexpr (N == 3 || N == 4) {
            assert(!std::isnan(rads));
            assert(!std::isinf(rads));

            const auto I = matIdentity<T, 3>();

            const T cos = std::cos(rads);
            const T sin = std::sin(rads);

            TVector<T, 3> V = normalize(axis);

            const auto c1 = TVector<T, 3>{static_cast<T>(0), -V.z, V.y};
            const auto c2 = TVector<T, 3>{V.z, static_cast<T>(0), -V.x};
            const auto c3 = TVector<T, 3>{-V.y, V.x, static_cast<T>(0)};

            const auto matS = TMatrix<T, 3, 3>::columns({c1, c2, c3});

            const auto matUUT = TMatrix<T, 3, 1>{V} * TMatrix<T, 1, 3>{V};
            const auto tempResult = matUUT + cos * (I - matUUT) + sin * matS;

            auto result = matIdentity<T, N>();

            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    result(i, j) = tempResult(i, j);
                }
            }

            return xe::transpose(result);
        }
    }

    template <typename T = float> auto mat3Rotation(const T rads, const TVector<T, 3> &axis) {
        return matRotation<T, 3>(rads, axis);
    }

    template <typename T = float> auto mat4Rotation(const T rads, const TVector<T, 3> &axis) {
        return matRotation<T, 4>(rads, axis);
    }

    template <typename T = float> auto mat4LookAtRH(const TVector<T, 3> &eye, const TVector<T, 3> &at, const TVector<T, 3> &up) {
        const auto zaxis = normalize(at - eye);
        const auto xaxis = normalize(cross(zaxis, up));
        const auto yaxis = cross(xaxis, zaxis);

        auto result = TMatrix<T, 4, 4>{};
        result[0] = {xaxis.x, xaxis.y, xaxis.z, -dot(xaxis, eye)};
        result[1] = {yaxis.x, yaxis.y, yaxis.z, -dot(yaxis, eye)};
        result[2] = {-zaxis.x, -zaxis.y, -zaxis.z, dot(zaxis, eye)};
        result[3] = {T(0), T(0), T(0), T(1)};

        return result;
    }

    template <typename T = float> auto mat4Perspective(const T fov_radians, const T aspect, const T znear, const T zfar) {
        assert(fov_radians > T(0));
        assert(aspect > T(0));
        assert(znear > T(0));
        assert(zfar > znear);

        const T half_fov = fov_radians / T(2);
        const T f = T(1) / std::tan(half_fov);
        const T zdiff = znear - zfar;
        const T a = aspect;

        auto result = TMatrix<T, 4, 4>{};
        result[0] = TVector<T, 4>{f / a, T(0), T(0), T(0)};
        result[1] = TVector<T, 4>{T(0), f, T(0), T(0)};
        result[2] = TVector<T, 4>{T(0), T(0), (zfar + znear) / zdiff, (T(2) * zfar * znear) / zdiff};
        result[3] = TVector<T, 4>{T(0), T(0), T(-1), T(0)};

        return result;
    }

    template <typename T = float> auto mat4Ortho(const TVector<T, 3> &pmin, const TVector<T, 3> &pmax) {
        constexpr auto two = static_cast<T>(2);
        constexpr auto one = static_cast<T>(1);
        const auto diff = pmax - pmin;

        auto result = matIdentity<T, 4>();

        result(0, 0) = two / diff.x;
        result(1, 1) = two / diff.y;
        result(2, 2) = -two / diff.z;
        result(3, 3) = one;

        result(0, 3) = -(pmax.x + pmin.x) / diff.x;
        result(1, 3) = -(pmax.y + pmin.y) / diff.y;
        result(2, 3) = -(pmax.z + pmin.z) / diff.z;

        return result;
    }

    extern template struct TMatrix<float, 2, 2>;
    extern template struct TMatrix<float, 3, 3>;
    extern template struct TMatrix<float, 4, 4>;

    using Matrix2 = TMatrix<float, 2, 2>;
    using Matrix3 = TMatrix<float, 3, 3>;
    using Matrix4 = TMatrix<float, 4, 4>;


    template <typename T, int R, int C> std::ostream &operator<<(std::ostream &os, const xe::TMatrix<T, R, C> &m) {
        os << "xe::TMatrix<" << typeid(T).name() << ", " << R << ", " << C << "> {" << std::endl;

        for (int i = 0; i < R; ++i) {
            os << "  ";
            os << "{ ";
            for (int j = 0; j < C; j++) {
                os << std::fixed << std::setprecision(8) << std::setw(12) << m(i, j);

                if (j < C - 1) {
                    os << ", ";
                }
            }
            os << " }";

            if (i < R - 1) {
                os << ",";
            }

            os << std::endl;
        }

        os << "}" << std::endl;

        return os;
    }

    using mat4 = Matrix4;

    template <typename T, int R, int C> using tmat = TMatrix<T, R, C>;

} // namespace xe

#endif
