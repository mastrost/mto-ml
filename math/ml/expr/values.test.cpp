#include <cstdio>

#include "./values.h"
#include "cpp_tools/unittest.h"
namespace mto::math::ml::expr::values {
namespace values = mto::math::ml::expr::values;
}
#include "cpp_tools/defines.h"
namespace mto::math::ml::expr::values {

void test_mat_broadcast() {
  vector_t<float> buf_a, buf_b, buf_c;

  // broadcast a row (1,3) to (2,3)
  let a = create_mat({{1, 2, 3}}, buf_a);
  let a_bc = a.broadcast({2, 3});
  CHECK(a_bc.shape == (matshape_t{2, 3}));
  CHECK(a_bc.stride == (matshape_t{0, 1}));
  CHECK(to_vecvec(a_bc) == (fvecvec_t{{1, 2, 3}, {1, 2, 3}}));

  // broadcast a column (2,1) to (2,3)
  let b = create_mat({{4}, {5}}, buf_b);
  let b_bc = b.broadcast({2, 3});
  CHECK(b_bc.shape == (matshape_t{2, 3}));
  CHECK(b_bc.stride == (matshape_t{1, 0}));
  CHECK(to_vecvec(b_bc) == (fvecvec_t{{4, 4, 4}, {5, 5, 5}}));

  // broadcast (1,1) to (2,3)
  let c = create_mat({{7}}, buf_c);
  let c_bc = c.broadcast({2, 3});
  CHECK(to_vecvec(c_bc) == (fvecvec_t{{7, 7, 7}, {7, 7, 7}}));
}

void test_set_binop() {
  vector_t<float> buf_a, buf_b, buf_dst;

  let a = create_mat({{1, 2}, {3, 4}}, buf_a);
  let b = create_mat({{10, 20}, {30, 40}}, buf_b);
  let dst = create_mat({{0, 0}, {0, 0}}, buf_dst);

  // dst = a + b
  set_binop<false>(dst, a, b, [](float x, float y) { return x + y; });
  CHECK(to_vecvec(dst) == (fvecvec_t{{11, 22}, {33, 44}}));

  // dst += a * b
  set_binop<true>(dst, a, b, [](float x, float y) { return x * y; });
  CHECK(to_vecvec(dst) == (fvecvec_t{{11 + 10, 22 + 40}, {33 + 90, 44 + 160}}));
}

void test_set() {
  vector_t<float> buf_src, buf_dst;

  let src = create_mat({{1, 2}, {3, 4}}, buf_src);
  let dst = create_mat({{0, 0}, {0, 0}}, buf_dst);

  // dst = src * 2
  set<false>(dst, src, [](float x) { return x * 2; });
  CHECK(to_vecvec(dst) == (fvecvec_t{{2, 4}, {6, 8}}));

  // dst += src
  set<true>(dst, src, [](float x) { return x; });
  CHECK(to_vecvec(dst) == (fvecvec_t{{3, 6}, {9, 12}}));

  vector_t<float> buf2;
  let m = create_mat({{0, 0}, {0, 0}}, buf2);
  set(m, {{5, 6}, {7, 8}});
  CHECK(to_vecvec(m) == (fvecvec_t{{5, 6}, {7, 8}}));
}

void test_set_matmul() {
  vector_t<float> buf_a, buf_b, buf_dst;

  let a = create_mat({{1, 2, 3}, {4, 5, 6}}, buf_a);      // 2x3
  let b = create_mat({{7, 8}, {9, 10}, {11, 12}}, buf_b); // 3x2
  let dst = create_mat({{0, 0}, {0, 0}}, buf_dst);        // 2x2

  // dst = a * b
  set_matmul<false>(dst, a, b);
  CHECK(to_vecvec(dst) == (fvecvec_t{{58, 64}, {139, 154}}));

  // dst += a * b
  set_matmul<true>(dst, a, b);
  CHECK(to_vecvec(dst) == (fvecvec_t{{116, 128}, {278, 308}}));
}

void test_idx_ops() {
  vector_t<float> buf_a, buf_g, buf_s, buf_sa, buf_ga;
  vector_t<int32_t> buf_i;

  let a = create_mat({{1, 2, 3}, {4, 5, 6}}, buf_a);
  buf_i = {1, 0, 1};
  let idx = ivec_t{buf_i.data(), 3, 1};

  // gather: dst(i,:) = a(idx(i),:)
  let g = create_mat({{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, buf_g);
  gather(g, a, idx);
  CHECK(to_vecvec(g) == (fvecvec_t{{4, 5, 6}, {1, 2, 3}, {4, 5, 6}}));

  // scatter: dst(idx(i),:) = src(i,:)
  let s = create_mat({{0, 0, 0}, {0, 0, 0}}, buf_s);
  scatter(s, g, idx);
  CHECK(to_vecvec(s) == (fvecvec_t{{1, 2, 3}, {4, 5, 6}}));

  // scatter_add: dst(idx(i),:) += src(i,:)
  let sa = create_mat({{0, 0, 0}, {0, 0, 0}}, buf_sa);
  scatter_add(sa, g, idx);
  CHECK(to_vecvec(sa) == (fvecvec_t{{1, 2, 3}, {8, 10, 12}}));

  // gather_add: dst(i,:) += a(idx(i),:)
  let ga = create_mat({{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, buf_ga);
  gather_add(ga, a, idx);
  CHECK(to_vecvec(ga) == (fvecvec_t{{4, 5, 6}, {1, 2, 3}, {4, 5, 6}}));
}

void test_take_put_along_axis() {
  vector_t<float> buf_a, buf_t, buf_p, buf_ta, buf_pa;
  vector_t<int32_t> buf_i;

  // a = 1 2 3
  //     4 5 6
  // ix = 2
  //      0
  let a = create_mat({{1, 2, 3}, {4, 5, 6}}, buf_a);
  let idx = create_mat({{2}, {0}}, buf_i);

  // take_along_axis(1 2 3, 1, 2) == 3
  //                 4 5 6     0     4
  let t = create_mat({{0}, {0}}, buf_t);
  take_along_axis(t, a, 1, idx);
  CHECK(to_vecvec(t) == (fvecvec_t{{3}, {4}}));

  // put_along_axis(3, 1, 2) ==  . . 3
  //                4     0      4 . .
  let p = create_mat({{0, 0, 0}, {0, 0, 0}}, buf_p);
  put_along_axis(p, t, 1, idx);
  CHECK(to_vecvec(p) == (fvecvec_t{{0, 0, 3}, {4, 0, 0}}));

  let ta = create_mat({{10}, {20}}, buf_ta);
  take_along_axis_add(ta, a, 1, idx);
  CHECK(to_vecvec(ta) == (fvecvec_t{{13}, {24}}));

  let pa = create_mat({{0, 0, 10}, {10, 0, 0}}, buf_pa);
  put_along_axis_add(pa, t, 1, idx);
  CHECK(to_vecvec(pa) == (fvecvec_t{{0, 0, 10 + 3}, {10 + 4, 0, 0}}));
}

UNITTEST() {
  test_mat_broadcast();
  test_set_binop();
  test_set();
  test_set_matmul();
  test_idx_ops();
  test_take_put_along_axis();
}

}
