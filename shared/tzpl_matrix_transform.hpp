// Tzopilotl
// Copyright (C) 2026 James McCartney
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

//
//  synthdef_matrix_transform.hpp
//  tzpl
//
//  Created by James McCartney on 3/22/24.
//

#pragma once

#include "synthdef_types.hpp"
#include <cstring>
#include <cstdlib>
#include "tzpl_simd.hpp"
#include <bit>
#include <numeric>
#include <type_traits>

namespace synthdef {

template <typename T, size_t R, size_t C>
    requires std::is_trivially_copyable_v<T>
struct MatrixRef {
    static constexpr size_t Rows = R;
    static constexpr size_t Cols = C;
    T* data;
};

inline u64 nextPowerOfTwo(u64 n) {
    return std::bit_ceil(n);
}

template <typename T>
    requires std::is_floating_point_v<T>
T mod(T a, T b) {
    T r = std::fmod(a, b);
    return r < 0. ? r + b : r;
}

// SIMD mod overloads (mathematical modulo: result is always non-negative for positive b)
#ifdef __APPLE__
inline f32x2 mod(f32x2 a, f32x2 b) { auto r = simd::fmod(a, b); return simd::select(r, r + b, r < 0.f); }
inline f32x4 mod(f32x4 a, f32x4 b) { auto r = simd::fmod(a, b); return simd::select(r, r + b, r < 0.f); }
inline f64x2 mod(f64x2 a, f64x2 b) { auto r = simd::fmod(a, b); return simd::select(r, r + b, r < 0.); }
inline f64x4 mod(f64x4 a, f64x4 b) { auto r = simd::fmod(a, b); return simd::select(r, r + b, r < 0.); }
#else
inline f32x2 mod(f32x2 a, f32x2 b) { auto r = simd::fmod(a, b); return r < 0.f ? r + b : r; }
inline f32x4 mod(f32x4 a, f32x4 b) { auto r = simd::fmod(a, b); return r < 0.f ? r + b : r; }
inline f64x2 mod(f64x2 a, f64x2 b) { auto r = simd::fmod(a, b); return r < 0. ? r + b : r; }
inline f64x4 mod(f64x4 a, f64x4 b) { auto r = simd::fmod(a, b); return r < 0. ? r + b : r; }
#endif

template <typename T>
constexpr T fold(T a, T b) {
    return b - std::abs(b - mod(a, 2*b));
}

// Bit-manipulation ops. The plugin codegen emits these as plain function
// calls (clz, ctz, popcount, numbits, ushr, ...) for integer-typed signals.

template <typename T>
    requires std::is_integral_v<T>
inline T clz(T x) { return T(std::countl_zero(std::make_unsigned_t<T>(x))); }

template <typename T>
    requires std::is_integral_v<T>
inline T ctz(T x) { return T(std::countr_zero(std::make_unsigned_t<T>(x))); }

template <typename T>
    requires std::is_integral_v<T>
inline T popcount(T x) { return T(std::popcount(std::make_unsigned_t<T>(x))); }

template <typename T>
    requires std::is_integral_v<T>
inline T numbits(T x) { return T(std::bit_width(std::make_unsigned_t<T>(x))); }

template <typename T, typename U>
    requires (std::is_integral_v<T> && std::is_integral_v<U>)
inline T ushr(T a, U b) { return T(std::make_unsigned_t<T>(a) >> b); }

template <typename T>
    requires std::is_integral_v<T>
inline T clo(T x) { return T(std::countl_one(std::make_unsigned_t<T>(x))); }

template <typename T>
    requires std::is_integral_v<T>
inline T cto(T x) { return T(std::countr_one(std::make_unsigned_t<T>(x))); }

// The power of two at or above x, as unsigned; 0 where it does not fit
// (std::bit_ceil is undefined there).
template <typename T>
    requires std::is_integral_v<T>
inline T bitceil(T x) {
    using U = std::make_unsigned_t<T>;
    constexpr U top = U(1) << (sizeof(T) * 8 - 1);
    return U(x) > top ? T(0) : T(std::bit_ceil(U(x)));
}

template <typename T>
    requires std::is_integral_v<T>
inline T bitfloor(T x) { return T(std::bit_floor(std::make_unsigned_t<T>(x))); }

template <typename T>
    requires std::is_integral_v<T>
inline T onebit(T x) { return T(std::has_single_bit(std::make_unsigned_t<T>(x))); }

// Rotations by b places, modulo the width.
template <typename T, typename U>
    requires (std::is_integral_v<T> && std::is_integral_v<U>)
inline T rol(T a, U b) { return T(std::rotl(std::make_unsigned_t<T>(a), int(b))); }

template <typename T, typename U>
    requires (std::is_integral_v<T> && std::is_integral_v<U>)
inline T ror(T a, U b) { return T(std::rotr(std::make_unsigned_t<T>(a), int(b))); }

// Integer division, truncating. Division by 0 gives 0 (as arm64 divides; on
// x86 it would trap, also in a vector's unused lanes), and the least integer
// divided by -1 wraps.
template <typename T, typename U>
    requires (std::is_integral_v<T> && std::is_integral_v<U>)
inline auto idiv(T aa, U bb) {
    using C = std::common_type_t<T, U>;
    C a = C(aa), b = C(bb);
    if (b == 0) { return C(0); }
    if constexpr (std::is_signed_v<C>) {
        if (b == C(-1)) { return C(C(0) - std::make_unsigned_t<C>(a)); }
    }
    return C(a / b);
}

template <typename T, typename U>
    requires (std::is_integral_v<T> && std::is_integral_v<U>)
inline auto gcd(T a, U b) { return std::gcd(a, b); }

template <typename T, typename U>
    requires (std::is_integral_v<T> && std::is_integral_v<U>)
inline auto lcm(T a, U b) { return std::lcm(a, b); }

// a bounced back and forth between 0 and b.
template <typename T, typename U>
    requires (std::is_arithmetic_v<T> && std::is_arithmetic_v<U>)
inline auto bend(T aa, U bb) {
    using C = std::common_type_t<T, U>;
    C a = C(aa), b = C(bb);
    if constexpr (std::is_integral_v<C>) { if (b == 0) { return C(0); } }
    return fold(a, b);
}
#define TZPL_BEND_VEC(VT) \
    inline VT bend(VT a, VT b) { return b - simd::abs(b - mod(a, b + b)); }
TZPL_BEND_VEC(f32x2)
TZPL_BEND_VEC(f32x4)
TZPL_BEND_VEC(f64x2)
TZPL_BEND_VEC(f64x4)
#undef TZPL_BEND_VEC

// A range of values. A delay line is sized when its node is made by the most
// its maximum delay can be, from the ranges of the inputs it depends on.
struct Iv { f64 lo, hi; };
inline Iv iv(f64 x) { return {x, x}; }
inline Iv iv_add(Iv a, Iv b) { return {a.lo + b.lo, a.hi + b.hi}; }
inline Iv iv_sub(Iv a, Iv b) { return {a.lo - b.hi, a.hi - b.lo}; }
inline Iv iv_mul(Iv a, Iv b) {
    f64 p = a.lo * b.lo, q = a.lo * b.hi, r = a.hi * b.lo, s = a.hi * b.hi;
    return {std::min(std::min(p, q), std::min(r, s)), std::max(std::max(p, q), std::max(r, s))};
}
inline Iv iv_div(Iv a, Iv b) { return iv_mul(a, {1. / b.hi, 1. / b.lo}); }
inline Iv iv_min(Iv a, Iv b) { return {std::min(a.lo, b.lo), std::min(a.hi, b.hi)}; }
inline Iv iv_max(Iv a, Iv b) { return {std::max(a.lo, b.lo), std::max(a.hi, b.hi)}; }
inline Iv iv_union(Iv a, Iv b) { return {std::min(a.lo, b.lo), std::max(a.hi, b.hi)}; }
inline Iv iv_neg(Iv a) { return {-a.hi, -a.lo}; }
inline Iv iv_abs(Iv a) {
    return {a.lo > 0 ? a.lo : a.hi < 0 ? -a.hi : 0., std::max(std::fabs(a.lo), std::fabs(a.hi))};
}

// The sign of x, and of a - b: -1, 0 or 1. A select is faster than the
// difference of two compares in a recurrence and for doubles.
template <typename T>
    requires std::is_arithmetic_v<T>
inline T sgn(T x) { return x > T(0) ? T(1) : x < T(0) ? T(-1) : T(0); }
inline f32x2 sgn(f32x2 x) { return simd::sign(x); }
inline f32x4 sgn(f32x4 x) { return simd::sign(x); }
inline f64x2 sgn(f64x2 x) { return simd::sign(x); }
inline f64x4 sgn(f64x4 x) { return simd::sign(x); }

template <typename T, typename U>
    requires (std::is_arithmetic_v<T> && std::is_arithmetic_v<U>)
inline auto cmp3(T a, U b) {
    using C = std::common_type_t<T, U>;
    return C(a) > C(b) ? C(1) : C(a) < C(b) ? C(-1) : C(0);
}
#define TZPL_CMP3_VEC(VT, ET) \
    inline VT cmp3(VT a, VT b) { return simd::convert<ET>((a < b) - (a > b)); }
TZPL_CMP3_VEC(f32x2, f32)
TZPL_CMP3_VEC(f32x4, f32)
TZPL_CMP3_VEC(f64x2, f64)
TZPL_CMP3_VEC(f64x4, f64)
#undef TZPL_CMP3_VEC

// Signed integer vectors: a lane mask is already an integer 0 or -1. There
// are no vector instructions for division, so those go lane by lane.
#define TZPL_INTOPS_VEC(VT, N) \
    inline VT sgn(VT x) { return (x < 0) - (x > 0); } \
    inline VT cmp3(VT a, VT b) { return (a < b) - (a > b); } \
    inline VT mod(VT a, VT b) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = b[i_] == 0 ? 0 : mod(a[i_], b[i_]); return r; } \
    inline VT idiv(VT a, VT b) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = idiv(a[i_], b[i_]); return r; } \
    inline VT bend(VT a, VT b) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = bend(a[i_], b[i_]); return r; } \
    inline VT gcd(VT a, VT b) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = gcd(a[i_], b[i_]); return r; } \
    inline VT lcm(VT a, VT b) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = lcm(a[i_], b[i_]); return r; }
TZPL_INTOPS_VEC(i32x2, 2)
TZPL_INTOPS_VEC(i32x4, 4)
TZPL_INTOPS_VEC(i64x2, 2)
TZPL_INTOPS_VEC(i64x4, 4)
#undef TZPL_INTOPS_VEC

#define TZPL_BITOPS_VEC(VT, N) \
    inline VT clo(VT x) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = clo(x[i_]); return r; } \
    inline VT cto(VT x) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = cto(x[i_]); return r; } \
    inline VT bitceil(VT x) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = bitceil(x[i_]); return r; } \
    inline VT bitfloor(VT x) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = bitfloor(x[i_]); return r; } \
    inline VT onebit(VT x) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = onebit(x[i_]); return r; } \
    inline VT rol(VT a, VT b) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = rol(a[i_], b[i_]); return r; } \
    inline VT ror(VT a, VT b) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = ror(a[i_], b[i_]); return r; } \
    inline VT clz(VT x) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = clz(x[i_]); return r; } \
    inline VT ctz(VT x) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = ctz(x[i_]); return r; } \
    inline VT popcount(VT x) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = popcount(x[i_]); return r; } \
    inline VT numbits(VT x) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = numbits(x[i_]); return r; } \
    inline VT ushr(VT a, VT b) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = ushr(a[i_], b[i_]); return r; } \
    inline VT ushr(VT a, i64 b) { VT r{}; for (int i_ = 0; i_ < N; ++i_) r[i_] = ushr(a[i_], b); return r; }

TZPL_BITOPS_VEC(i32x2, 2)
TZPL_BITOPS_VEC(i32x4, 4)
TZPL_BITOPS_VEC(i32x8, 8)
TZPL_BITOPS_VEC(i64x2, 2)
TZPL_BITOPS_VEC(i64x4, 4)
TZPL_BITOPS_VEC(i64x8, 8)
TZPL_BITOPS_VEC(u64x2, 2)
TZPL_BITOPS_VEC(u64x4, 4)
TZPL_BITOPS_VEC(u64x8, 8)

#undef TZPL_BITOPS_VEC



template <typename T, usize N>
T sel(usize n, std::array<T,N> const& a) {
    return a[mod(n, N)];
}

// SIMD forms of compare and select (lane k is the scalar form on lane k).
// A compare's lanes (all ones or 0) as 1 or 0 of type T.
template <typename T, typename M>
inline auto cmp01(M m) { return simd::convert<T>(-m); }

// A lane mask (all ones or 0) with E's width, for the vector ?: in the
// helpers below.
template <typename E, int N>
using lane_mask = std::conditional_t<sizeof(E) == 8, long, int> __attribute__((ext_vector_type(N)));

// A voicer output value as it is written (idle voices, plan M9): 0 where
// the voice is idle (live[k] == 0), and, while some voice is released and
// still awake (track), each lane's magnitude kept in its peak (silence
// detection). The peak is a chain through memory from sample to sample, so
// it is only kept when it can matter.
template <typename T>
inline T live_peak1(bool track, f32 live, f32& peak, T x) {
    T y = live != 0.0f ? x : T(0);
    if (track) peak = std::max(peak, f32(std::fabs(y)));
    return y;
}

template <typename V>
inline V live_peak(bool track, f32 const* live, f32* peak, V x) {
    using E = std::remove_cvref_t<decltype(x[0])>;
    constexpr int N = sizeof(V) / sizeof(E);
    using F = f32 __attribute__((ext_vector_type(N)));
    F l;
    std::memcpy(&l, live, sizeof l);
    V r = __builtin_convertvector(l != 0.0f, lane_mask<E, N>) ? x : V(0);
    if (track) {
        F pk;
        std::memcpy(&pk, peak, sizeof pk);
        pk = __builtin_elementwise_max(pk, __builtin_convertvector(__builtin_elementwise_abs(r), F));
        std::memcpy(peak, &pk, sizeof pk);
    }
    return r;
}

// c ? a : b per lane, for any numeric condition c (one blend).
template <typename V, typename C>
inline V vsel(C c, V a, V b) {
    using E = std::remove_cvref_t<decltype(a[0])>;
    return __builtin_convertvector(c != 0, lane_mask<E, sizeof(V) / sizeof(E)>) ? a : b;
}

// sel per lane: lane k of a[idx[k] mod N], as N - 1 blends.
template <typename V, typename I, usize N>
inline V vseln(I idx, std::array<V,N> const& a) {
    using E = std::remove_cvref_t<decltype(a[0][0])>;
    using M = lane_mask<E, sizeof(V) / sizeof(E)>;
    M ix = __builtin_convertvector(idx, M) % M(N);
    ix = ix < 0 ? ix + M(N) : ix;
    V r = a[0];
    for (usize j = 1; j < N; ++j) r = ix == M(j) ? a[j] : r;
    return r;
}

template <typename T, usize Size>
void broadcast_scalar(T* dst, T const* src) {
    for (usize i = 0; i < Size; ++i) {
        dst[i] = src[0];
    }
}

template <typename T, usize Rows, usize Cols>
void broadcast_row(T* dst, T const* src) {
    for (usize i = 0, k = 0; i < Rows; ++i) {
        for (usize j = 0; j < Cols; ++j, ++k) {
            dst[j] = src[j];
        }
    }
}

template <typename T, usize Rows, usize Cols>
void broadcast_col(T* dst, T const* src) {
    for (usize i = 0, k = 0; i < Rows; ++i) {
        for (usize j = 0; j < Cols; ++j, ++k) {
            dst[k] = src[i];
        }
    }
}

template <typename T, usize Rows, usize Cols, usize OutRows>
    requires std::is_trivially_copyable_v<T>
void slice_rows(T* outdata, T const* indata, usize start_row) {
    start_row = std::min(start_row, Rows-OutRows);
    T const* in = indata + start_row * Cols;
    memcpy(outdata, in, OutRows * Cols * sizeof(T));
}

template <typename T, usize Rows, usize Cols, usize OutCols>
    requires std::is_trivially_copyable_v<T>
void slice_cols(T* outdata, T const* indata, usize start_col) {
    start_col = std::min(start_col, Cols-OutCols);
    T* end = outdata + Rows * OutCols;
    T* out = outdata;
    T const* in = indata + start_col;
    for (; out < end;  out += OutCols, in += Cols) {
        memcpy(out, in, OutCols * sizeof(T));
    }
}

template <typename T, usize Rows, usize Cols, usize OutRows, usize OutCols>
    requires std::is_trivially_copyable_v<T>
void slice(T* outdata, T const* indata, usize start_row, usize start_col) {
    start_row = std::min(start_row, Rows-OutRows);
    start_col = std::min(start_col, Cols-OutCols);
    T* end = outdata + OutRows * OutCols;
    T* out = outdata;
    T const* in = indata + start_row * Cols + start_col;
    for (; out < end;  out += OutCols, in += Cols) {
        memcpy(out, in, OutCols * sizeof(T));
    }
}

template <typename T, usize Rows, usize Cols, usize Skip, usize Keep, usize Stride>
void stride_slice_cols(T* outdata, T const* indata) {
    constexpr usize OutCols = std::min(Keep, (Cols - Skip + Stride - 1) / Stride);
    T* end = outdata + Rows * OutCols;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  out += OutCols, in += Cols) {
        for (usize j = 0, k = Skip; j < OutCols; ++j, k += Stride) {
            out[j] = in[k];
        }
    }
}

template <typename T, usize Rows, usize Cols, usize Skip, usize Keep, usize Stride>
    requires std::is_trivially_copyable_v<T>
void stride_slice_rows(T* outdata, T const* indata) {
    constexpr usize OutRows = std::min(Keep, (Rows - Skip + Stride - 1) / Stride);
    T* end = outdata + OutRows * Cols;
    T* out = outdata;
    T const* in = indata + Skip * Cols; 
    for (; out < end;  out += Cols, in += Stride*Cols) {
        memcpy(out, in, Cols * sizeof(T));
    }
}

template <typename T, usize Rows, usize Cols, usize N>
    requires std::is_trivially_copyable_v<T>
void skip_cols(T* outdata, T const* indata) {
    constexpr usize OutCols = Cols - N;
    T* end = outdata + Rows * OutCols;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  out += OutCols, in += Cols) {
        memcpy(out, in+N, OutCols * sizeof(T));
    }
}

template <typename T, usize Rows, usize Cols, usize N>
    requires std::is_trivially_copyable_v<T>
void skip_rows(T* outdata, T const* indata) {
    memcpy(outdata, indata + N * Cols, (Rows - N) * Cols * sizeof(T));
}

template <typename T, usize Rows, usize Cols, usize N>
    requires std::is_trivially_copyable_v<T>
void take_cols(T* outdata, T const* indata) {
    constexpr usize OutCols = N;
    T* end = outdata + Rows * OutCols;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  out += OutCols, in += Cols) {
        memcpy(out, in, OutCols * sizeof(T));
    }
}

template <typename T, usize Rows, usize Cols, usize N>
    requires std::is_trivially_copyable_v<T>
void take_rows(T* outdata, T const* indata) {
    memcpy(outdata, indata, N * Cols * sizeof(T));
}

template <typename T, usize Rows, usize Cols, usize N>
void stride_cols(T* outdata, T const* indata) {
    constexpr usize OutCols = (Cols + N - 1) / N;
    T* end = outdata + Rows * OutCols;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  out += OutCols, in += Cols) {
        for (usize j = 0, k = 0; j < OutCols; ++j, k += N) {
            out[j] = in[k];
        }
    }
}

template <typename T, usize Rows, usize Cols, usize N>
    requires std::is_trivially_copyable_v<T>
void stride_rows(T* outdata, T const* indata) {
    constexpr usize OutRows = (Rows + N - 1) / N;
    constexpr usize InRowStride = Cols * N;
    T* end = outdata + OutRows * Cols;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  out += Cols, in += InRowStride) {
        memcpy(out, in, Cols * sizeof(T));
    }
}

template <typename T, usize Rows, usize Cols, usize N>
void stutter_cols(T* outdata, T const* indata) {
    T* end = outdata + Rows * Cols * N;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  out += Cols*N, in += Cols) {
        for (usize j = 0, m = 0; j < Cols; ++j) {
            T value = in[j];
            for (usize k = 0; k < N; ++k, ++m) {
                out[m] = value;
            }
        }
    }
}

template <typename T, usize Rows, usize Cols, usize N>
    requires std::is_trivially_copyable_v<T>
void stutter_rows(T* outdata, T const* indata) {
    // This is exactly the same as cycle_cols. The actual difference is in the matrix dimensions of the output.
    T* end = outdata + Rows * Cols * N;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  in += Cols) {
        for (usize j = 0; j < N; ++j, out += Cols) {
            memcpy(out, in, Cols * sizeof(T));
        }
    }
}

template <typename T, usize Rows, usize Cols>
    requires std::is_trivially_copyable_v<T>
void rotate_cols(T* outdata, T const* indata, isize nn) {
    usize n = mod(nn, isize(Cols));
    usize col_n = Cols - n;
    usize first = col_n * sizeof(T);
    usize second = n * sizeof(T);
    T* end = outdata + Rows * Cols;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  out += Cols, in += Cols) {
        memcpy(out, in + n, first);
        memcpy(out + col_n, in, second);
    }
}

template <typename T, usize Rows, usize Cols>
    requires std::is_trivially_copyable_v<T>
void rotate_rows(T* outdata, T const* indata, isize nn) {
    usize n = mod(nn, isize(Rows));
    usize row_n = Rows - n;
    T* out = outdata;
    T const* in1 = indata + n * Cols;
    T const* in2 = indata;
    memcpy(out, in1, row_n * Cols * sizeof(T));
    memcpy(out + row_n * Cols, in2, n * Cols * sizeof(T));
}

template <typename T, usize Rows, usize Cols, isize N>
    requires std::is_trivially_copyable_v<T>
void cycle_cols(T* outdata, T const* indata) {
    // This is exactly the same as stutter_rows. The actual difference is in the matrix dimensions of the output.
    T* end = outdata + Rows * Cols * N;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  in += Cols) {
        for (usize j = 0; j < N; ++j, out += Cols) {
            memcpy(out, in, Cols * sizeof(T));
        }
    }
}

template <typename T, usize Rows, usize Cols, isize N>
    requires std::is_trivially_copyable_v<T>
void cycle_rows(T* outdata, T const* indata) {
    T* end = outdata + Rows * Cols * N;
    T* out = outdata;
    for (; out < end;  out += Rows * Cols) {
        memcpy(out, indata, Rows * Cols * sizeof(T));
    }
}

template <typename T, usize Rows, usize Cols>
void transpose(T* outdata, T const* indata) {
    T* end = outdata + Rows * Cols;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  out += Rows, in += 1) {
        for (usize j = 0; j < Rows; ++j) {
            out[j] = in[j * Cols];
        }
    }
}

template <typename T, usize Rows, usize Cols>
void reverse_cols(T* outdata, T const* indata) {
    T* end = outdata + Rows * Cols;
    T* out = outdata;
    T const* in = indata; 
    for (; out < end;  out += Cols, in += Cols) {
        for (usize j = 0, k = Cols - 1; j < Cols; ++j, --k) {
            out[j] = in[k];
        }
    }
}

template <typename T, usize Rows, usize Cols>
    requires std::is_trivially_copyable_v<T>
void reverse_rows(T* outdata, T const* indata) {
    T* end = outdata + Rows * Cols;
    T* out = outdata;
    T const* in = indata + (Rows - 1) * Cols; 
    for (; out < end;  out += Cols, in -= Cols) {
        memcpy(out, in, Cols * sizeof(T));
    }
}

template <typename T, typename I, usize TableSize, usize IndexSize>
void at(T* outdata, T const* indata, I const* index) {
    for (usize i = 0; i < IndexSize; ++i) {
        outdata[i] = indata[mod(index[i], TableSize)];
    }
}

template <usize A, usize B>
constexpr usize broadcast_dim() {
    static_assert(A == 1 || B == 1 || A == B);
    if constexpr (A == 1) return B;
    else if constexpr (B == 1 || A == B) return A;
    else return 9999; // unreachable
}

template <typename T, typename I, 
    usize ARows, usize ACols, 
    usize IRows, usize ICols, 
    usize VRows, usize VCols>
void put(T* outdata, T const* indata, I const* indices, T const* values) {
    static constexpr usize ASize = ARows * ACols;
    static constexpr usize PutRows = broadcast_dim<IRows, VRows>();
    static constexpr usize PutCols = broadcast_dim<ICols, VCols>();
    
    memcpy(outdata, indata, ASize * sizeof(T));
    for (usize i = 0; i < PutRows; ++i) {
        usize indexRowOffset = umod<IRows, PutRows>(i) * ICols;
        usize valueRowOffset = umod<VRows, PutRows>(i) * VCols;
        for (usize j = 0; j < PutCols; ++j) {
            usize indexOffset = umod<ICols, PutCols>(j) + indexRowOffset;
            usize valueOffset = umod<VCols, PutCols>(j) + valueRowOffset;
            usize index = indices[indexOffset];
            outdata[mod(index, ASize)] = values[valueOffset];
        }
    }
}


//template <typename T, typename I, usize TableSize, usize IndexSize>


// the index is a table of column indices.
template <typename T, typename I, usize Rows, usize Cols, usize IndexSize>
void permute_cols(T* outdata, T const* indata, I const* index) {
    usize OutCols = IndexSize;
    T* end = outdata + Rows * OutCols;
    T* out = outdata;
    T const* in = indata;
    for (; out < end; out += OutCols, in += Cols) {
        for (usize j = 0; j < IndexSize; ++j) {
            usize k = mod(index[j], I(Cols-1));
            out[j] = in[k];
        }
    }
}

// the index is a table of row indices.
template <typename T, typename I, usize Rows, usize Cols, usize IndexSize>
    requires std::is_trivially_copyable_v<T>
void permute_rows(T* outdata, T const* indata, I const* index) {
    T* out = outdata;
    T const* in = indata;
    for (usize j = 0; j < IndexSize; ++j, out += Cols) {
        usize k = mod(index[j], I(Rows-1));
        memcpy(out, in + k * Cols, Cols * sizeof(T));
    }
}


//template <typename T, usize Size> 
//void lace(T* outdata, T const* a, T const* b) {
//    for (usize i = 0; i < Size; ++i) {
//        outdata[2*i] = a[i];
//        outdata[2*i+1] = b[i];
//    }
//}

//template <typename T, usize ARows, usize ACols, usize AColOffset, usize BRows, usize BCols>
//    requires std::is_trivially_copyable_v<T>
//void cat_cols(T* a, T const* b) {
//    for (usize i = 0; i < ARows; ++i) {
//        memcpy(a + i * ACols + AColOffset, b + i * BCols, BCols * sizeof(T));
//    }
//}
//
//template <typename F, typename I, usize ARows, usize ACols, usize AColOffset, usize BRows, usize BCols>
//void cat_cols(F* a, I const* b) {
//    for (usize i = 0; i < ARows; ++i) {
//        for (usize j = 0; j < BCols; ++j) {
//            a[i * ACols + AColOffset + j] = static_cast<F>(b[i * BCols + j]);
//        }
//    }
//}

template <usize Cols, typename T, typename F> 
T reduce_cols(usize row, T const* in, F f) {
    T const* inp = in + row * Cols;
    T z = inp[0];
    for (usize col = 1; col < Cols; ++col) {
        z = f(z, inp[col]);
    } 
    return z;
}

template <usize Rows, usize Cols, typename T, typename F> 
T reduce_rows(usize col, T const* in, F f) {
    T const* inp = in + col;
    T z = inp[0];
    for (usize row = 1; row < Rows; ++row) {
        z = f(z, inp[row * Cols]);
    } 
    return z;
}

// reduce_rows with the row count known only at run time (a voicer whose
// voice count is given when the node is made).
template <typename T, typename F>
T reduce_rows_n(usize rows, usize cols, usize col, T const* in, F f) {
    T const* inp = in + col;
    T z = inp[0];
    for (usize row = 1; row < rows; ++row) {
        z = f(z, inp[row * cols]);
    }
    return z;
}

// The least common multiple of two sizes (a def's instantiation arguments
// and sizes computed from them): what two dimensions broadcast to.
inline int64_t dim_lcm(int64_t a, int64_t b) {
    if (a <= 0 || b <= 0) return a > b ? a : b;
    int64_t x = a, y = b;
    while (y) { int64_t t = x % y; x = y; y = t; }
    return a / x * b;
}

// The channel table of a broadcast (a def with instantiation arguments makes
// it when a node is made): map[w] is the channel of a signal of dims `src`
// that channel w of one of dims `dst` reads -- per dimension, the output
// index mod the source's size. `n` channels of dst; the caller's padding
// past n stays 0.
inline void broadcast_map(int* map, const int src[4], const int dst[4], int n) {
    const int st[4] = {src[1] * src[2] * src[3], src[2] * src[3], src[3], 1};
    for (int w = 0; w < n; ++w) {
        int rem = w, p = 0;
        for (int d = 3; d >= 0; --d) {
            p += (rem % dst[d] % src[d]) * st[d];
            rem /= dst[d];
        }
        map[w] = p;
    }
}

// Zeroed, 64-byte aligned memory for per-voice state sized at run time.
// Release with free().
inline void* voice_calloc(size_t count, size_t size) {
    size_t bytes = (count * size + 63) & ~size_t(63);
    if (bytes == 0) bytes = 64;
    void* m = std::aligned_alloc(64, bytes);
    if (m) std::memset(m, 0, bytes);
    return m;
}

// The running f over `count` elements Stride apart from in[base]: one
// element of a scan along an axis.
template <usize Stride, typename T, typename F>
T scan_at(usize base, usize count, T const* in, F f) {
    T const* inp = in + base;
    T z = inp[0];
    for (usize k = 1; k < count; ++k) {
        z = f(z, inp[k * Stride]);
    }
    return z;
}

// Idle-voice flags (one u8 per voice, 0 or 1): are all of n consecutive
// voices idle? A group of SIMD lanes is skipped when it is.
template <usize N>
inline bool all_idle(u8 const* f) {
    u8 a = 1;
    for (usize k = 0; k < N; ++k) a &= f[k];
    return a != 0;
}

template <typename T, usize Rows, usize Middle, usize Cols>
void matrix_multiply(T const* a, T const* b, T const* c) {
    for (usize i = 0; i < Rows; ++i) {
        T* arow = a + i * Middle;
        T* crow = c + i * Cols;
        for (usize j = 0; j < Cols; ++j) {
            T sum = T(0);
            for (usize k = 0, m = j; k < Middle; ++k, m+=Cols) {
                sum += arow[k] * b[m];
            }
            crow[j] = sum;
        }
    }
}

// Helper to compute the total number of rows in variadic input
template <typename... Matrices>
constexpr size_t total_rows() {
    return (Matrices::Rows + ...);
}

// Helper to compute the total number of columns in variadic input
template <typename... Matrices>
constexpr size_t total_columns() {
    return (Matrices::Cols + ...);
}

// Variadic concatenation function
template <typename T, size_t Rows, size_t TotalCols, typename... Matrices>
    requires ((Matrices::Rows == 1 || Matrices::Rows == Rows) && ...) // Ensure broadcasting or matching rows
void cat_cols(T* result, const Matrices&... matrices) {
    static_assert(TotalCols == total_columns<Matrices...>(),
                  "The total columns must match the result matrix.");
    static_assert(((Matrices::Cols >= 1) && ...), "All matrices must have at least one column.");

    size_t col_offset = 0;
    ([&] {
        constexpr size_t input_rows = Matrices::Rows;
        constexpr size_t input_cols = Matrices::Cols;

        if constexpr (input_rows == Rows) {
            // Case: Matrix with matching rows
            for (size_t row = 0; row < Rows; ++row) {
                std::memcpy(
                    result + row * TotalCols + col_offset,
                    matrices.data + row * input_cols,
                    input_cols * sizeof(T)
                );
            }
        } else if constexpr (input_rows == 1) {
            // Case: Single row matrix, broadcasted to all rows
            for (size_t row = 0; row < Rows; ++row) {
                std::memcpy(
                    result + row * TotalCols + col_offset,
                    matrices.data,
                    input_cols * sizeof(T)
                );
            }
        }

        col_offset += input_cols;
    }(), ...);
}


// Variadic row concatenation function
template <typename T, size_t TotalRows, size_t Cols, typename... Matrices>
    requires ((Matrices::Cols == 1 || Matrices::Cols == Cols) && ...) // Ensure broadcasting or matching columns
void cat_rows(T* result, const Matrices&... matrices) {
    static_assert(TotalRows == total_rows<Matrices...>(),
                  "The total rows must match the result matrix.");
    static_assert(((Matrices::Rows >= 1) && ...), "All matrices must have at least one row.");

    size_t row_offset = 0;
    ([&] {
        constexpr size_t input_rows = Matrices::Rows;
        constexpr size_t input_cols = Matrices::Cols;

        if constexpr (input_cols == Cols) {
            // Case: Matrix with matching columns
            for (size_t row = 0; row < input_rows; ++row) {
                std::memcpy(
                    result + (row + row_offset) * Cols,
                    matrices.data + row * input_cols,
                    Cols * sizeof(T)
                );
            }
        } else if constexpr (input_cols == 1) {
            // Case: Single column matrix, broadcasted to all columns
            for (size_t row = 0; row < input_rows; ++row) {
                for (size_t col = 0; col < Cols; ++col) {
                    result[(row + row_offset) * Cols + col] = matrices.data[row];
                }
            }
        }

        row_offset += input_rows;
    }(), ...);
}

template <typename T, size_t Rows, size_t Cols, typename... Matrices>
    requires ((true && ... && (Matrices::Rows == 1 || Matrices::Rows == Rows)) &&  // Ensure all matrices have compatible rows
              (true && ... && (Matrices::Cols == 1 || Matrices::Cols == Cols)))    // Ensure all matrices have compatible columns
void lace_cols(T* result, const Matrices&... matrices) {
    static_assert(sizeof...(Matrices) > 0, "At least one matrix must be provided.");

    constexpr size_t num_matrices = sizeof...(Matrices);
    //constexpr size_t output_cols = Cols * num_matrices;
    
    size_t column_offset = 0;
    // Interlace columns from each matrix
    ([&] {
        constexpr size_t input_rows = Matrices::Rows;
        constexpr size_t input_cols = Matrices::Cols;
        printf("M %zu %zu\n", input_rows, input_cols);
        
        if constexpr (input_rows == 1) {
            if constexpr (input_cols == 1) {
                T val = matrices.data[0];
                
                for (size_t row = 0, dst_pos = column_offset; row < Rows; ++row) {
                    for (size_t col = 0; col < Cols; ++col, dst_pos += num_matrices) {
                        result[dst_pos] = val;
                    }
                }
            } else {
                for (size_t row = 0, dst_pos = column_offset; row < Rows; ++row) {
                    for (size_t col = 0; col < Cols; ++col, dst_pos += num_matrices) {
                        result[dst_pos] = matrices.data[col];
                    }
                }
            }
        } else {
            if constexpr (input_cols == 1) {
                for (size_t row = 0, dst_pos = column_offset; row < Rows; ++row) {
                    T val = matrices.data[row];
                    for (size_t col = 0; col < Cols; ++col, dst_pos += num_matrices) {
                        result[dst_pos] = val;
                    }
                }
            } else {
                for (size_t dst_pos = column_offset, src_pos = 0; src_pos < Rows*Cols; 
                    dst_pos += num_matrices, ++src_pos) 
                {
                    result[dst_pos] = matrices.data[src_pos];
                }
            }
        }
        ++column_offset;
    }(), ...);
}
// Variadic interlace rows function
template <typename T, size_t Rows, size_t Cols, typename... Matrices>
    requires ((true && ... && (Matrices::Rows == 1 || Matrices::Rows == Rows)) &&  // Ensure all matrices have compatible rows
              (true && ... && (Matrices::Cols == 1 || Matrices::Cols == Cols)))    // Ensure all matrices have compatible columns
void lace_rows(T* result, const Matrices&... matrices) {
    static_assert(sizeof...(Matrices) > 0, "At least one matrix must be provided.");

    constexpr size_t num_matrices = sizeof...(Matrices);
    constexpr size_t row_stride = Cols * num_matrices;
    
    size_t row_offset = 0;
    // Interlace rows from each matrix
    ([&] {
        constexpr size_t input_rows = Matrices::Rows;
        constexpr size_t input_cols = Matrices::Cols;
        printf("M %zu %zu : ro %zu\n", input_rows, input_cols, row_offset);
        
        if constexpr (input_rows == 1) {
            if constexpr (input_cols == 1) {
                T val = matrices.data[0];
                
                for (size_t row = 0, dst_pos = row_offset; row < Rows; ++row, dst_pos += row_stride) {
                    T* outp = result + dst_pos;
                    for (size_t col = 0; col < Cols; ++col) {
                        outp[col] = val;
                    }
                }
            } else {
                for (size_t row = 0, dst_pos = row_offset; row < Rows; ++row, dst_pos += row_stride) {
                    memcpy(result+dst_pos, matrices.data, Cols * sizeof(T));
                }
            }
        } else {
            if constexpr (input_cols == 1) {
                for (size_t row = 0, dst_pos = row_offset; row < Rows; ++row, dst_pos += row_stride) {
                    T val = matrices.data[row];
                    T* outp = result + dst_pos;
                    for (size_t col = 0; col < Cols; ++col) {
                        outp[col] = val;
                    }
                }
            } else {
                for (size_t row = 0, dst_pos = row_offset, src_pos = 0; row < Rows; 
                    ++row, dst_pos += row_stride, src_pos += Cols) {
                    memcpy(result+dst_pos, matrices.data+src_pos, Cols * sizeof(T));
                }
            }
        }
        row_offset += Cols;
    }(), ...);
}




// Platform-neutral scalar sinpi/cospi/tanpi/exp10 for generated plugin code.
// The underlying entry points are Apple libm extensions (and std::exp10 does
// not exist in any standard library), so both codegens -- the C++ one
// (to_cpp_scalar_compile_string in synthdef_cpp_codegen.cpp) and the
// Tzopilotl-hosted one (synthc/opnames.x) -- emit these overloaded wrappers.
// The non-Apple formulas match the interpreter's fallbacks; they are not
// exact at integer/half-integer arguments the way __sinpi and friends are.
#ifdef __APPLE__
inline float  tzpl_sinpi(float x)  { return __sinpif(x); }
inline float  tzpl_cospi(float x)  { return __cospif(x); }
inline float  tzpl_tanpi(float x)  { return __tanpif(x); }
inline float  tzpl_exp10(float x)  { return __exp10f(x); }
inline double tzpl_sinpi(double x) { return __sinpi(x); }
inline double tzpl_cospi(double x) { return __cospi(x); }
inline double tzpl_tanpi(double x) { return __tanpi(x); }
inline double tzpl_exp10(double x) { return __exp10(x); }
#else
inline float  tzpl_sinpi(float x)  { return std::sin(x * (float)M_PI); }
inline float  tzpl_cospi(float x)  { return std::cos(x * (float)M_PI); }
inline float  tzpl_tanpi(float x)  { return std::tan(x * (float)M_PI); }
inline float  tzpl_exp10(float x)  { return std::pow(10.f, x); }
inline double tzpl_sinpi(double x) { return std::sin(x * M_PI); }
inline double tzpl_cospi(double x) { return std::cos(x * M_PI); }
inline double tzpl_tanpi(double x) { return std::tan(x * M_PI); }
inline double tzpl_exp10(double x) { return std::pow(10., x); }
#endif

} // namespace synthdef

