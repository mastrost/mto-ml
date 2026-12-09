
#include "./values.h"
namespace mto::math::ml::expr::values {
namespace values = mto::math::ml::expr::values;
}
#include "cpp_tools/defines.h"
namespace mto::math::ml::expr::values {

namespace {

optional_t<int32_t> get_broadcast_dim(int32_t a, int32_t b) {
  if (a == b) {
    return a;
  } else if (a == 1) {
    return b;
  } else if (b == 1) {
    return a;
  } else {
    return {};
  }
}

}

matshape_t
get_broadcast_stride(matshape_t src_shape, matshape_t src_stride) {
  // Note: with a convention that any matrix uses a stride of 0
  // for dimensions of size 1, there would be non change to do
  // for broadcast. As this convention is not ensured, we force
  // the stride to 0 here.
  auto bc_stride = src_stride;
  bc_stride[0] = src_shape[0] == 1 ? 0 : src_stride[0];
  bc_stride[1] = src_shape[1] == 1 ? 0 : src_stride[1];
  return bc_stride;
}

optional_t<matshape_t>
get_broadcast_shape(matshape_t a_shape, matshape_t b_shape) {
  let opt_m = get_broadcast_dim(a_shape[0], b_shape[0]);
  let opt_n = get_broadcast_dim(a_shape[1], b_shape[1]);
  if (opt_m && opt_n) {
    return matshape_t{*opt_m, *opt_n};
  } else {
    return {};
  }
}

/**
 * math functions.
 */

template <bool accumulate>
void set_matmul(fmat_t dst, fmat_t a, fmat_t b) {
  REQUIRES(a.shape[1] == b.shape[0]);
  REQUIRES(dst.shape[0] == a.shape[0]);
  REQUIRES(dst.shape[1] == b.shape[1]);
  for (int32_t i = 0; i < a.shape[0]; ++i) {
    for (int32_t j = 0; j < b.shape[1]; ++j) {
      float s = 0.f;
      for (int32_t k = 0; k < a.shape[1]; ++k) {
        s += a(i, k) * b(k, j);
      }
      if constexpr (accumulate) {
        dst(i, j) += s;
      } else {
        dst(i, j) = s;
      }
    }
  }
}

template void set_matmul<true>(fmat_t dst, fmat_t a, fmat_t b);

template void set_matmul<false>(fmat_t dst, fmat_t a, fmat_t b);

void set_transpose(fmat_t dst, fmat_t a) {
  REQUIRES(dst.shape[0] == a.shape[1]);
  REQUIRES(dst.shape[1] == a.shape[0]);
  for (int32_t i = 0; i < a.shape[0]; ++i) {
    for (int32_t j = 0; j < a.shape[1]; ++j) {
      dst(j, i) = a(i, j);
    }
  }
}

void gather(fmat_t dst, fmat_t src, ivec_t idx) {
  REQUIRES(dst.shape[0] == idx.shape);
  REQUIRES(dst.shape[1] == src.shape[1]);
  for (int32_t i = 0; i < dst.shape[0]; ++i) {
    for (int32_t j = 0; j < dst.shape[1]; ++j) {
      dst(i, j) = src(idx(i), j);
    }
  }
}

void gather_add(fmat_t dst, fmat_t src, ivec_t idx) {
  REQUIRES(dst.shape[0] == idx.shape);
  REQUIRES(dst.shape[1] == src.shape[1]);
  for (int32_t i = 0; i < dst.shape[0]; ++i) {
    for (int32_t j = 0; j < dst.shape[1]; ++j) {
      dst(i, j) += src(idx(i), j);
    }
  }
}

void scatter(fmat_t dst, fmat_t src, ivec_t idx) {
  REQUIRES(src.shape[0] == idx.shape);
  REQUIRES(src.shape[1] == dst.shape[1]);
  for (int32_t i = 0; i < src.shape[0]; ++i) {
    for (int32_t j = 0; j < src.shape[1]; ++j) {
      dst(idx(i), j) = src(i, j);
    }
  }
}

void scatter_add(fmat_t dst, fmat_t src, ivec_t idx) {
  REQUIRES(src.shape[0] == idx.shape);
  REQUIRES(src.shape[1] == dst.shape[1]);
  for (int32_t i = 0; i < src.shape[0]; ++i) {
    for (int32_t j = 0; j < src.shape[1]; ++j) {
      dst(idx(i), j) += src(i, j);
    }
  }
}

void take_along_axis(fmat_t dst, fmat_t src, int32_t axis, imat_t idx) {
  REQUIRES(axis == 0 || axis == 1);
  REQUIRES(dst.shape == idx.shape);
  REQUIRES(dst.shape[1 - axis] == src.shape[1 - axis]);
  if (axis == 0) {
    for (int32_t i = 0; i < dst.shape[0]; ++i)
      for (int32_t j = 0; j < dst.shape[1]; ++j)
        dst(i, j) = src(idx(i, j), j);
  } else {
    for (int32_t i = 0; i < dst.shape[0]; ++i)
      for (int32_t j = 0; j < dst.shape[1]; ++j)
        dst(i, j) = src(i, idx(i, j));
  }
}

void take_along_axis_add(fmat_t dst, fmat_t src, int32_t axis, imat_t idx) {
  REQUIRES(axis == 0 || axis == 1);
  REQUIRES(dst.shape == idx.shape);
  REQUIRES(dst.shape[1 - axis] == src.shape[1 - axis]);
  if (axis == 0) {
    for (int32_t i = 0; i < dst.shape[0]; ++i)
      for (int32_t j = 0; j < dst.shape[1]; ++j)
        dst(i, j) += src(idx(i, j), j);
  } else {
    for (int32_t i = 0; i < dst.shape[0]; ++i)
      for (int32_t j = 0; j < dst.shape[1]; ++j)
        dst(i, j) += src(i, idx(i, j));
  }
}

void put_along_axis(fmat_t dst, fmat_t src, int32_t axis, imat_t idx) {
  REQUIRES(axis == 0 || axis == 1);
  REQUIRES(src.shape == idx.shape);
  REQUIRES(src.shape[1 - axis] == dst.shape[1 - axis]);
  if (axis == 0) {
    for (int32_t i = 0; i < src.shape[0]; ++i)
      for (int32_t j = 0; j < src.shape[1]; ++j)
        dst(idx(i, j), j) = src(i, j);
  } else {
    for (int32_t i = 0; i < src.shape[0]; ++i)
      for (int32_t j = 0; j < src.shape[1]; ++j)
        dst(i, idx(i, j)) = src(i, j);
  }
}

void put_along_axis_add(fmat_t dst, fmat_t src, int32_t axis, imat_t idx) {
  REQUIRES(axis == 0 || axis == 1);
  REQUIRES(src.shape == idx.shape);
  REQUIRES(src.shape[1 - axis] == dst.shape[1 - axis]);
  if (axis == 0) {
    for (int32_t i = 0; i < src.shape[0]; ++i)
      for (int32_t j = 0; j < src.shape[1]; ++j)
        dst(idx(i, j), j) += src(i, j);
  } else {
    for (int32_t i = 0; i < src.shape[0]; ++i)
      for (int32_t j = 0; j < src.shape[1]; ++j)
        dst(i, idx(i, j)) += src(i, j);
  }
}

/**
 * c++ helpers
 */

void set(fmat_t dst, fvecvec_t const &m) {
  REQUIRES(int32_t(m.size()) == dst.shape[0]);
  for (let i : m.foreach_index()) {
    let &r = m[i];
    REQUIRES(int32_t(r.size()) == dst.shape[1]);
    for (let j : r.foreach_index()) {
      dst(i, j) = r[j];
    }
  }
}

fvecvec_t to_vecvec(fmat_t a) {
  fvecvec_t vecvec;
  for (int32_t i = 0; i < a.shape[0]; ++i) {
    vector_t<float> row;
    for (int32_t j = 0; j < a.shape[1]; ++j) {
      row.push_back(a(i, j));
    }
    vecvec.push_back(row);
  }
  return vecvec;
}

template <typename _t>
mat_view_t<_t> create_mat(vecvec_t<_t> const &data, vector_t<_t> &out_buf) {
  REQUIRES(data.size() > 0);
  let m = int32_t(data.size());
  let n = int32_t(data[0].size());
  out_buf = vector_t<_t>();
  for (int32_t i = 0; i < m; ++i) {
    REQUIRES(int32_t(data[i].size()) == n);
    for (int32_t j = 0; j < n; ++j) {
      out_buf.push_back(data[i][j]);
    }
  }
  return {out_buf.data(), {m, n}, {n, 1}};
}

template mat_view_t<float> create_mat(vecvec_t<float> const &data, vector_t<float> &out_buf);

template mat_view_t<int32_t> create_mat(vecvec_t<int32_t> const &data, vector_t<int32_t> &out_buf);

void set(ivec_t dst, vector_t<int32_t> const &r) {
  REQUIRES(int(r.size()) == dst.shape);
  for (let i : r.foreach_index()) {
    dst(i) = r[i];
  }
}

}
