#pragma once
#include <cstdio>

#include "no_stl/array/array.h"
#include "no_stl/vector/vector.h"
#include "no_stl/optional/optional.h"
namespace mto::math::ml::expr::values {
using mto::no_stl::array::array::array_t;
using mto::no_stl::vector::vector::vector_t;
using mto::no_stl::optional::optional::optional_t;
}
#include "cpp_tools/defines.h"
namespace mto::math::ml::expr::values {

/**
 * structs for manipulating data on host side
 *
 * TODO: move to generic math lib (maybe math/geometry)
 */

/**
 * vector view
 */
typedef int32_t vecshape_t;

template <typename elt_t>
struct vec_view_t {
  typedef vecshape_t shape_t;

  elt_t &operator()(int32_t i) {
    REQUIRES((i >= 0 && i < shape));
    return *(p + i * stride);
  }

  elt_t *p;
  shape_t shape;
  shape_t stride;
};

typedef vec_view_t<float> fvec_t;
typedef vec_view_t<int32_t> ivec_t;

/**
 * matrix view
 */
typedef array_t<int32_t, size_t, 2> matshape_t;

// a broadcast is just a stride of 0 in the broadcast dimensions.
// Note that a stride of 0 would also be compatible with non broadcast
// dimensions with shape 1.
matshape_t
get_broadcast_stride(matshape_t src_shape, matshape_t src_stride);

template <typename elt_t>
struct mat_view_t {
  typedef matshape_t shape_t;

  elt_t &operator()(int32_t i, int32_t j) {
    REQUIRES((i >= 0 && i < shape[0]) && (j >= 0 && j < shape[1]));
    return *(p + i * stride[0] + j * stride[1]);
  }

  mat_view_t t() const {
    return {p, {shape[1], shape[0]}, {stride[1], stride[0]}};
  }

  mat_view_t broadcast(shape_t bc_shape) const {
    REQUIRES(shape[0] == 1 || shape[0] == bc_shape[0]);
    REQUIRES(shape[1] == 1 || shape[1] == bc_shape[1]);
    auto bc_stride = get_broadcast_stride(shape, stride);
    return {p, bc_shape, bc_stride};
  }

  elt_t *p;
  shape_t shape;
  shape_t stride;
};

typedef mat_view_t<float> fmat_t;
typedef mat_view_t<int32_t> imat_t;

optional_t<matshape_t>
get_broadcast_shape(matshape_t a_shape, matshape_t b_shape);

/**
 * math functions.
 */

// member to member operations
template <bool accumulate, typename transform_t>
void set_binop(fmat_t dst, fmat_t a, fmat_t b, transform_t const &f) {
  REQUIRES(a.shape == b.shape);
  REQUIRES(dst.shape == a.shape);
  for (int32_t i = 0; i < a.shape[0]; ++i) {
    for (int32_t j = 0; j < a.shape[1]; ++j) {
      if constexpr (accumulate) {
        dst(i, j) += f(a(i, j), b(i, j));
      } else {
        dst(i, j) = f(a(i, j), b(i, j));
      }
    }
  }
}

template <bool accumulate, typename transform_t>
void set(fmat_t dst, fmat_t src, transform_t const &f) {
  REQUIRES(dst.shape[0] == src.shape[0]);
  REQUIRES(dst.shape[1] == src.shape[1]);
  for (int32_t i = 0; i < src.shape[0]; ++i) {
    for (int32_t j = 0; j < src.shape[1]; ++j) {
      if constexpr (accumulate) {
        dst(i, j) += f(src(i, j));
      } else {
        dst(i, j) = f(src(i, j));
      }
    }
  }
}

// dst [=|+=] a * b (matrice multiplication)
template <bool accumulate>
void set_matmul(fmat_t dst, fmat_t a, fmat_t b);
// dst = a^t
void set_transpose(fmat_t dst, fmat_t a);

// row gather: dst(i, j) = src(idx(i), j)
void gather(fmat_t dst, fmat_t src, ivec_t idx);
// row gather-add: dst(i, j) += src(idx(i), j)
void gather_add(fmat_t dst, fmat_t src, ivec_t idx);
// row scatter: dst(idx(i), j) = src(i, j)
void scatter(fmat_t dst, fmat_t src, ivec_t idx);
// row scatter-add: dst(idx(i), j) += src(i, j)
void scatter_add(fmat_t dst, fmat_t src, ivec_t idx);

// per-element gather along axis (idx has same rank as src)
void take_along_axis(fmat_t dst, fmat_t src, int32_t axis, imat_t idx);
void take_along_axis_add(fmat_t dst, fmat_t src, int32_t axis, imat_t idx);
// per-element scatter along axis (inverse of take_along_axis)
void put_along_axis(fmat_t dst, fmat_t src, int32_t axis, imat_t idx);
void put_along_axis_add(fmat_t dst, fmat_t src, int32_t axis, imat_t idx);

/**
 * helpers
 */
template <typename _t>
using vecvec_t = vector_t<vector_t<_t>>;

typedef vecvec_t<float> fvecvec_t;
typedef vecvec_t<int32_t> ivecvec_t;

void set(fmat_t dst, fvecvec_t const &m);
fvecvec_t to_vecvec(fmat_t a);

template <typename _t>
mat_view_t<_t> create_mat(vecvec_t<_t> const &data, vector_t<_t> &out_buf);

void set(ivec_t dst, vector_t<int32_t> const &r);

}
