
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
    template <typename T, int C, int R> struct TMatrix;

    template <typename T, int C, int R> TMatrix<T, C, R> transpose(const TMatrix<T, C, R> &m);

    template <typename T, int C, int R> TMatrix<T, C, R> inverse(const TMatrix<T, C, R> &m);

    template <typename T, int C, int R> TMatrix<T, C, R> inverse(const TMatrix<T, C, R> &m, const T abs);

    template <typename T, int C, int R> TMatrix<T, C, R> adjoint(const TMatrix<T, C, R> &matrix);

    template <typename T, int C, int R> T determinant(const TMatrix<T, C, R> &m);

    /**
     * @brief GLSL-compliant matrix type
     */
    template <typename T, int C, int R> struct TMatrix {
    public:
        static const int N = C * R;

    private:
        T values[N] = {};

    public:
        using Matrix = TMatrix<T, C, R>;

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

        //! column-row indexing
        constexpr size_t indexOf(const size_t i, const size_t j) const {
            return i * R + j;
        }

        constexpr T *data() {
            return &values[0];
        }

        constexpr const T *data() const {
            return &values[0];
        }

        constexpr size_t size() const {
            return N;
        }

        constexpr T& operator[](const size_t i, const size_t j) {
            return values[indexOf(i, j)];
        }

        constexpr T operator[](const size_t i, const size_t j) const {
            return values[indexOf(i, j)];
        }

        //! returns a column as a vector const reference
        constexpr const TVector<T, C>& operator[] (const size_t i) const {
            return *reinterpret_cast<const TVector<T, C>*>(values + indexOf(i, 0));
        }

        //! returns a column as a vector reference
        constexpr TVector<T, C>& operator[] (const size_t i) {
            return *reinterpret_cast<TVector<T, C>*>(values + indexOf(i, 0));
        }

        constexpr TVector<T, R> column(const size_t i) const {
            TVector<T, R> result;

            for (int j = 0; j < R; j++) {
                result[j] = (*this)[i, j];
            }

            return result;
        }

        constexpr TVector<T, C> row(const size_t j) const {
            TVector<T, C> result;

            for (int i = 0; i < C; i++) {
                result[i] = (*this)[i, j];
            }

            return result;
        }

        template<int P>
        constexpr friend TMatrix<T, C, R> operator*(const TMatrix<T, P, R>& lhs, const TMatrix<T, C, P>& rhs) {
            TMatrix<T, C, R> result;

            for (int i = 0; i < C; i++) {
                for (int j = 0; j < R; j++) {
                    auto row = lhs.row(j);
                    auto col = rhs.column(i);

                    result[i, j] = dot(row, col);
                }
            }

            return result;
        }

        constexpr friend Matrix& operator*=(Matrix& lhs, const Matrix& rhs) {
            if constexpr (R == C) {
                return lhs = lhs * rhs;
            }
        }
    };

    template <typename T, int C, int R> TMatrix<T, R, C> transpose(const TMatrix<T, C, R>& m) {
        TMatrix<T, R, C> result;

        for (int i = 0; i < R; i++) {
            for (int j = 0; j < C; j++) {
                result[i, j] = m[j, i];
            }
        }

        return result;
    }

    template<typename T, int C, int R>
    constexpr auto submatrix(const TMatrix<T, C, R>& mat, const int n, const int m) {
        TMatrix<T, C - 1, R - 1 > result;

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

    template <typename T, int N> constexpr TMatrix<T, N, N> adjoint(const TMatrix<T, N, N>& matrix) {
        return transpose(cofactor(matrix));
    }

    template <typename T> constexpr TMatrix<T, 2, 2> adjoint(const TMatrix<T, 2, 2>& m) {
        TMatrix<T, 2, 2> result;

        result[0, 0] = m[1, 1];
        result[0, 1] = -m[0, 1];
        result[1, 0] = -m[1, 0];
        result[1, 1] = m[0, 0];

        return result;
    }

    template <typename T, int N> constexpr TMatrix<T, N, N> inverse(const TMatrix<T, N, N>& m) {
        return adjoint(m) / determinant(m);
    }

    template <typename T, int N> constexpr TMatrix<T, N, N> inverse(const TMatrix<T, N, N>& m, const T det) {
        return adjoint(m) / det;
    }

    template <typename T = float, int N = 4> constexpr auto matIdentity() {
        auto result = TMatrix<T, N, N>();

        for (int i = 0; i < N; ++i) {
            result[i, i] = static_cast<T>(1);
        }

        return result;
    }

    template<typename T = float, int N = 4> constexpr auto matRows(const TVector<T, N> rows[N]) {
        auto result = TMatrix<T, N, N>();

        for (int i = 0; i < N; ++i) {
            result[i] = rows[i];
        }

        return result;
    }

    template<typename T = float, int N = 4> constexpr auto matCols(const TVector<T, N> cols[N]) {
        return transpose(matRows(cols));
    }

    template<typename T = float, int N = 4> constexpr auto matVectorCol(const TVector<T, N>& v) {
        auto result = TMatrix<T, N, 1>();

        for (int i = 0; i < N; i++) {
            result[i] = v[i];
        }

        return result;
    }

    template<typename T = float, int N = 4> constexpr auto matVectorRow(const TVector<T, N>& v) {
        auto result = TMatrix<T, 1, N>();

        for (int i = 0; i < N; i++) {
            result[i] = v[i];
        }

        return result;
    }

    template <typename T = float, int N = 4> constexpr auto matScaling(const TVector<T, N> &scale) {
        TMatrix<T, N, N> result;

        for (int i = 0; i < N; ++i) {
            result[i, i] = scale[i];
        }

        return result;
    }

    template <typename T = float, int N = 4> constexpr auto matTranslation(const TVector<T, N - 1> &position) {
        if constexpr (N == 3 || N == 4) {
            auto result = matIdentity<T, N>();

            for (int i = 0; i < N - 1; i++) {
                result[N - 1][i] = position[i];
            }

            return result;
        }
    }

    template <typename T = float, int N = 4> constexpr auto matRotationX(const T radians) {
        if constexpr (N == 3 || N == 4) {
            auto result = matIdentity<T, N>();

            const T cos = std::cos(radians);
            const T sin = std::sin(radians);

            result[1, 1] = cos;
            result[2, 2] = cos;

            result[1, 2] = sin;
            result[2, 1] = -sin;

            return result;
        }
    }

    template <typename T = float, int N = 4> constexpr auto matRotationY(const T radians) {
        if constexpr (N == 3 || N == 4) {
            auto result = matIdentity<T, N>();

            const T cos = std::cos(radians);
            const T sin = std::sin(radians);

            result[0, 0] = cos;
            result[2, 2] = cos;
            result[0, 2] = sin;
            result[2, 0] = -sin;

            return result;
        }
    }

    template <typename T = float, int N = 4> constexpr auto matRotationZ(const T radians) {
        if constexpr (N == 2 || N == 3 || N == 4) {
            auto result = matIdentity<T, N>();

            const T cos = std::cos(radians);
            const T sin = std::sin(radians);

            result[0, 0] = cos;
            result[1, 1] = cos;
            result[0, 1] = -sin;
            result[1, 0] = sin;

            return result;
        }
    }

    /**
     * @brief Computes a skew-symmetrix matrix.
     * 
     * Encodes a cross product into a Matrix, satisfying transpose(M) = -M
     * 
     * [ 0   -u.z  u.y]
     * [ u.z  0   -u.x]
     * [-u.y  u.x  0  ]
     * 
     */
    template<typename T>
    constexpr TMatrix<T, 3, 3> matSkew(const TVector<T, 3>& u) {
        TMatrix<T, 3, 3> result;

        // Z
        result[1, 0] = u.z;
        result[0, 1] = -u.z;

        // Y
        result[2, 0] = -u.y;
        result[0, 2] = u.y;

        // X
        result[2, 1] = u.x;
        result[1, 2] = -u.x;

        return result;
    }

    template <typename T, int N> auto matRotation(const T rads, const TVector<T, 3> &axis) {
        if constexpr (N == 3 || N == 4) {
            assert(!std::isnan(rads));
            assert(!std::isinf(rads));

            const auto I = matIdentity<T, 3>();

            const T cos = std::cos(rads);
            const T sin = std::sin(rads);

            TVector<T, 3> V = normalize(axis);

            const auto matS = matSkew(V);
            const auto matUUT = matVectorCol(V) * matVectorRow(V);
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

    template <typename T, int C, int R> std::ostream &operator<<(std::ostream &os, const xe::TMatrix<T, C, R> &m) {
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

    template <typename T, int C, int R> using tmat = TMatrix<T, C, R>;

} // namespace xe

#endif
