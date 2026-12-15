#pragma once
#include "algo/common.h"

namespace algo::math {

// R x C matrix of T, sizes fixed at compile time. Zero is T(), one is T(1).
//   matrix<mint, 2> m = {{1, 1}, {1, 0}};  // 2 x 2
//   matrix<mint, 2, 3> b;                  // all zero
//   m[i][j] = 5;
//   m * b;                                 // 2 x 3
//   m + m, m - m, m * 5;
//   m.pow(k);
//   m.transpose();
//   matrix<mint, 2>::identity();
//   m.det();                               // these two need a T that divides
//   m.inv();                               // optional, empty if singular
template <typename T, int R, int C = R>
struct matrix {
    matrix() = default;
    matrix(std::initializer_list<std::initializer_list<T>> rows) {
        assert((int)rows.size() == R);
        int i = 0;
        for (const auto &row : rows) {
            assert((int)row.size() == C);
            std::copy(row.begin(), row.end(), a[i++].begin());
        }
    }
    static matrix identity()
        requires(R == C)
    {
        matrix res;
        for (int i = 0; i < R; i++)
            res[i][i] = T(1);
        return res;
    }
    std::array<T, C> &operator[](int i) {
        return a[i];
    }
    const std::array<T, C> &operator[](int i) const {
        return a[i];
    }
    matrix &operator+=(const matrix &o) {
        for (int i = 0; i < R; i++)
            for (int j = 0; j < C; j++)
                a[i][j] += o[i][j];
        return *this;
    }
    matrix &operator-=(const matrix &o) {
        for (int i = 0; i < R; i++)
            for (int j = 0; j < C; j++)
                a[i][j] -= o[i][j];
        return *this;
    }
    matrix &operator*=(const T &x) {
        for (int i = 0; i < R; i++)
            for (int j = 0; j < C; j++)
                a[i][j] *= x;
        return *this;
    }
    matrix &operator*=(const matrix<T, C, C> &o) {
        return *this = *this * o;
    }
    template <int K>
    matrix<T, R, K> operator*(const matrix<T, C, K> &o) const {
        matrix<T, R, K> res;
        for (int i = 0; i < R; i++)
            for (int k = 0; k < C; k++)
                for (int j = 0; j < K; j++)
                    res[i][j] += a[i][k] * o[k][j];
        return res;
    }
    friend matrix operator+(matrix x, const matrix &y) {
        return x += y;
    }
    friend matrix operator-(matrix x, const matrix &y) {
        return x -= y;
    }
    friend matrix operator*(matrix x, const T &y) {
        return x *= y;
    }
    matrix pow(int64_t k) const
        requires(R == C)
    {
        assert(k >= 0);
        matrix res = identity(), b = *this;
        while (k) {
            if (k & 1) res *= b;
            if (k >>= 1) b *= b;
        }
        return res;
    }
    matrix<T, C, R> transpose() const {
        matrix<T, C, R> res;
        for (int i = 0; i < R; i++)
            for (int j = 0; j < C; j++)
                res[j][i] = a[i][j];
        return res;
    }
    T det() const
        requires(R == C)
    {
        matrix m = *this;
        T res = T(1);
        for (int i = 0; i < R; i++) {
            int p = m.pivot(i);
            if (p == -1) return T();
            if (p != i) std::swap(m[i], m[p]), res = -res;
            res *= m[i][i];
            T d = T(1) / m[i][i];
            for (int r = i + 1; r < R; r++) {
                T f = m[r][i] * d;
                for (int j = i; j < C; j++)
                    m[r][j] -= f * m[i][j];
            }
        }
        return res;
    }
    std::optional<matrix> inv() const
        requires(R == C)
    {
        matrix m = *this, res = identity();
        for (int i = 0; i < R; i++) {
            int p = m.pivot(i);
            if (p == -1) return std::nullopt;
            std::swap(m[i], m[p]), std::swap(res[i], res[p]);
            T d = T(1) / m[i][i];
            for (int j = 0; j < C; j++)
                m[i][j] *= d, res[i][j] *= d;
            for (int r = 0; r < R; r++) {
                if (r == i) continue;
                T f = m[r][i];
                for (int j = 0; j < C; j++)
                    m[r][j] -= f * m[i][j], res[r][j] -= f * res[i][j];
            }
        }
        return res;
    }
    friend bool operator==(const matrix &, const matrix &) = default;
    friend std::ostream &operator<<(std::ostream &os, const matrix &m) {
        os << "[";
        for (int i = 0; i < R; i++) {
            os << (i ? ", [" : "[");
            for (int j = 0; j < C; j++)
                os << (j ? ", " : "") << m[i][j];
            os << "]";
        }
        return os << "]";
    }

private:
    std::array<std::array<T, C>, R> a{};

    // Row at or below i with a nonzero in column i, or -1. The largest one
    // for floats, to keep the error down.
    int pivot(int i) const {
        int p = -1;
        for (int r = i; r < R; r++) {
            if (a[r][i] == T()) continue;
            if constexpr (std::floating_point<T>) {
                if (p == -1 || std::abs(a[r][i]) > std::abs(a[p][i])) p = r;
            } else {
                return r;
            }
        }
        return p;
    }
};

} // namespace algo::math
