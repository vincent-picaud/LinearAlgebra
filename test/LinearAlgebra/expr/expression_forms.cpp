// Safety net for the expression patterns: every alias of
//
//   - v_eq_aMv_bv.hpp   v0 = alpha.op(M).v1 + beta.v2
//   - v_eq_aMv.hpp      v0 = alpha.op(M).v1
//   - v_eq_a_inv_Mv.hpp v0 = alpha.op(M)^-1.v1
//   - M_eq_aMM_bM.hpp   M0 = alpha.op(M1).op(M2) + beta.M3
//   - X0_eq_aX1_X2.hpp  X0 = alpha.X1 + X2
//
// is written with the operator syntax and its result compared with a
// reference computed by loops.
//
// Values are small integers (and powers of two on the diagonal of
// the triangular matrix): every result is exactly representable,
// hence the exact comparisons.
//
#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

#include <gtest/gtest.h>

#include <complex>
#include <vector>

using namespace LinearAlgebra;

namespace
{
  using T = double;

  constexpr std::size_t n = 3;

  // M(i,j) = 3i + j + 1: not symmetric, hence M != transpose(M)
  Matrix<T>
  make_M()
  {
    Matrix<T> M(n, n);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j)
        M(i, j) = 3 * i + j + 1;
    return M;
  }

  // Lower triangular, diagonal 1, 2, 4: triangular solves are exact
  Lower_Triangular_Matrix<T>
  make_L()
  {
    Lower_Triangular_Matrix<T> L(n, n);
    L(0, 0) = 1;
    L(1, 0) = 2;
    L(1, 1) = 2;
    L(2, 0) = -1;
    L(2, 1) = 3;
    L(2, 2) = 4;
    return L;
  }

  Vector<T>
  make_vector(const T a, const T b, const T c)
  {
    Vector<T> v(n);
    v[0] = a;
    v[1] = b;
    v[2] = c;
    return v;
  }

  // alpha.op(M).v1 + beta.v2, op = transpose if trans
  template <typename M_TYPE>
  std::vector<T>
  ref_aMv_bv(const T alpha,
             const bool trans,
             const M_TYPE& M,
             const Vector<T>& v1,
             const T beta,
             const Vector<T>& v2)
  {
    std::vector<T> r(n);
    for (std::size_t i = 0; i < n; ++i)
    {
      T sum = 0;
      for (std::size_t j = 0; j < n; ++j)
        sum += (trans ? M(j, i) : M(i, j)) * v1[j];
      r[i] = alpha * sum + beta * v2[i];
    }
    return r;
  }

  // alpha.op(L)^-1.v1, L lower triangular (op(L) upper if trans)
  std::vector<T>
  ref_a_inv_Lv(const T alpha, const bool trans, const Lower_Triangular_Matrix<T>& L, const Vector<T>& v1)
  {
    std::vector<T> x(n);
    if (not trans)  // forward substitution
    {
      for (std::size_t i = 0; i < n; ++i)
      {
        T sum = v1[i];
        for (std::size_t j = 0; j < i; ++j) sum -= L(i, j) * x[j];
        x[i] = sum / L(i, i);
      }
    }
    else  // backward substitution with L^t
    {
      for (std::size_t k = n; k-- > 0;)
      {
        T sum = v1[k];
        for (std::size_t j = k + 1; j < n; ++j) sum -= L(j, k) * x[j];
        x[k] = sum / L(k, k);
      }
    }
    for (auto& x_i : x) x_i *= alpha;
    return x;
  }

  void
  expect_equal(const Vector<T>& v, const std::vector<T>& expected, const char* expr)
  {
    for (std::size_t i = 0; i < n; ++i) EXPECT_EQ(v[i], expected[i]) << expr << " , i = " << i;
  }
}  // namespace

// Implementation expected for the matrix expressions: rewriting an
// expression in canonical form must not lose the BLAS one
#if (HAS_BLAS)
constexpr auto blas_or_generic = Expr_Selector_Enum::Blas;
#else
constexpr auto blas_or_generic = Expr_Selector_Enum::Generic;
#endif

// Usage: EXPECT_FORM(<expression>, <expected std::vector>), in a
// scope that defines the expected implementation: selected
#define EXPECT_FORM(EXPR, EXPECTED)                       \
  do                                                      \
  {                                                       \
    v0 = 0;                                               \
    v0 = EXPR;                                            \
    expect_equal(v0, EXPECTED, #EXPR);                    \
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), selected) << #EXPR; \
  } while (0)

//================================================================
// v0 = alpha.op(M).v1 + beta.v2  (v_eq_aMv_bv.hpp)
//================================================================
//
TEST(Expression_Forms, v_eq_aMv_bv)
{
  [[maybe_unused]] const auto selected = blas_or_generic;

  const auto M  = make_M();
  const auto v1 = make_vector(1, 2, 3);
  const auto v2 = make_vector(-1, 4, 2);
  Vector<T> v0(n);

  const T alpha = 2;
  const T beta  = 3;

  constexpr bool N = false;  // op = identity
  constexpr bool t = true;   // op = transpose

  auto ref = [&](const T a, const bool trans, const T b) { return ref_aMv_bv(a, trans, M, v1, b, v2); };

  // master
  EXPECT_FORM(alpha * transpose(M) * v1 + beta * v2, ref(alpha, t, beta));

  // aliases, in the order of v_eq_aMv_bv.hpp
  EXPECT_FORM(M * v1 + beta * v2, ref(1, N, beta));
  EXPECT_FORM(M * v1 - v2, ref(1, N, -1));
  EXPECT_FORM(M * v1 + v2, ref(1, N, 1));
  EXPECT_FORM(v2 + M * v1, ref(1, N, 1));
  EXPECT_FORM(v2 + transpose(M) * v1, ref(1, t, 1));
  EXPECT_FORM(v2 + alpha * M * v1, ref(alpha, N, 1));
  EXPECT_FORM(v2 + alpha * transpose(M) * v1, ref(alpha, t, 1));
  EXPECT_FORM(v2 - M * v1, ref(-1, N, 1));
  EXPECT_FORM(v2 - transpose(M) * v1, ref(-1, t, 1));
  EXPECT_FORM(v2 - alpha * M * v1, ref(-alpha, N, 1));
  EXPECT_FORM(transpose(M) * v1 + v2, ref(1, t, 1));
  EXPECT_FORM(transpose(M) * v1 + beta * v2, ref(1, t, beta));
  EXPECT_FORM(transpose(M) * v1 - v2, ref(1, t, -1));
  EXPECT_FORM(alpha * M * v1 + beta * v2, ref(alpha, N, beta));
  EXPECT_FORM(alpha * M * v1 - beta * v2, ref(alpha, N, -beta));
  EXPECT_FORM(alpha * M * v1 + v2, ref(alpha, N, 1));
  EXPECT_FORM(alpha * M * v1 - v2, ref(alpha, N, -1));
  EXPECT_FORM(alpha * transpose(M) * v1 + v2, ref(alpha, t, 1));
  EXPECT_FORM(alpha * transpose(M) * v1 - v2, ref(alpha, t, -1));
  EXPECT_FORM(beta * v2 + alpha * M * v1, ref(alpha, N, beta));
  EXPECT_FORM(beta * v2 - alpha * M * v1, ref(-alpha, N, beta));
  EXPECT_FORM(beta * v2 + M * v1, ref(1, N, beta));
  EXPECT_FORM(beta * v2 + transpose(M) * v1, ref(1, t, beta));
  EXPECT_FORM(beta * v2 + alpha * transpose(M) * v1, ref(alpha, t, beta));
  EXPECT_FORM(beta * v2 - M * v1, ref(-1, N, beta));
  EXPECT_FORM(beta * v2 - transpose(M) * v1, ref(-1, t, beta));
  EXPECT_FORM(beta * v2 - alpha * transpose(M) * v1, ref(-alpha, t, beta));
  EXPECT_FORM(-M * v1 + v2, ref(-1, N, 1));
  EXPECT_FORM(-M * v1 + beta * v2, ref(-1, N, beta));
  EXPECT_FORM(-M * v1 - v2, ref(-1, N, -1));
  EXPECT_FORM(-v2 + M * v1, ref(1, N, -1));
  EXPECT_FORM(-v2 + transpose(M) * v1, ref(1, t, -1));
  EXPECT_FORM(-v2 + alpha * M * v1, ref(alpha, N, -1));
  EXPECT_FORM(-v2 + alpha * transpose(M) * v1, ref(alpha, t, -1));
  EXPECT_FORM(-v2 - M * v1, ref(-1, N, -1));
  EXPECT_FORM(-v2 - transpose(M) * v1, ref(-1, t, -1));
  EXPECT_FORM(-transpose(M) * v1 + v2, ref(-1, t, 1));
  EXPECT_FORM(-transpose(M) * v1 + beta * v2, ref(-1, t, beta));
  EXPECT_FORM(-transpose(M) * v1 - v2, ref(-1, t, -1));
}

//================================================================
// v0 = alpha.op(M).v1 + beta.v0 : v0 also in the right hand side
//================================================================
//
TEST(Expression_Forms, v_eq_aMv_bv_lhs)
{
  const auto M  = make_M();
  const auto v1 = make_vector(1, 2, 3);
  const auto y0 = make_vector(-1, 4, 2);  // initial value of v0

  const T alpha = 2;
  const T beta  = 3;

  auto ref = [&](const T a, const bool trans, const T b) { return ref_aMv_bv(a, trans, M, v1, b, y0); };

  Vector<T> v0(n);

#define EXPECT_LHS_FORM(EXPR, EXPECTED) \
  do                                    \
  {                                     \
    v0 = y0;                            \
    v0 = EXPR;                          \
    expect_equal(v0, EXPECTED, #EXPR);  \
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), blas_or_generic) << #EXPR; \
  } while (0)

  EXPECT_LHS_FORM(alpha * M * v1 + beta * v0, ref(alpha, false, beta));
  EXPECT_LHS_FORM(alpha * transpose(M) * v1 + beta * v0, ref(alpha, true, beta));
  EXPECT_LHS_FORM(v0 + M * v1, ref(1, false, 1));
  EXPECT_LHS_FORM(beta * v0 - M * v1, ref(-1, false, beta));
  EXPECT_LHS_FORM(-v0 + transpose(M) * v1, ref(1, true, -1));

#undef EXPECT_LHS_FORM
}

//================================================================
// v0 = alpha.op(M).v1  (v_eq_aMv.hpp)
//================================================================
//
TEST(Expression_Forms, v_eq_aMv)
{
  [[maybe_unused]] const auto selected = blas_or_generic;

  const auto M  = make_M();
  const auto v1 = make_vector(1, 2, 3);
  const auto v2 = make_vector(0, 0, 0);
  Vector<T> v0(n);

  const T alpha = 2;

  auto ref = [&](const T a, const bool trans) { return ref_aMv_bv(a, trans, M, v1, 0, v2); };

  EXPECT_FORM(alpha * transpose(M) * v1, ref(alpha, true));  // master

  EXPECT_FORM(-M * v1, ref(-1, false));
  EXPECT_FORM(-transpose(M) * v1, ref(-1, true));
  EXPECT_FORM(M * v1, ref(1, false));
  EXPECT_FORM(alpha * M * v1, ref(alpha, false));
  EXPECT_FORM(transpose(M) * v1, ref(1, true));
}

//================================================================
// v0 = alpha.op(L)^-1.v1  (v_eq_a_inv_Mv.hpp)
//================================================================
//
TEST(Expression_Forms, v_eq_a_inv_Mv)
{
  [[maybe_unused]] const auto selected = blas_or_generic;

  const auto L  = make_L();
  const auto v1 = make_vector(2, 8, 4);
  Vector<T> v0(n);

  const T alpha = 2;

  auto ref = [&](const T a, const bool trans) { return ref_a_inv_Lv(a, trans, L, v1); };

  EXPECT_FORM(alpha * inverse(transpose(L)) * v1, ref(alpha, true));  // master

  EXPECT_FORM(-inverse(L) * v1, ref(-1, false));
  EXPECT_FORM(-inverse(transpose(L)) * v1, ref(-1, true));
  EXPECT_FORM(inverse(L) * v1, ref(1, false));
  EXPECT_FORM(alpha * inverse(L) * v1, ref(alpha, false));
  EXPECT_FORM(inverse(transpose(L)) * v1, ref(1, true));
  EXPECT_FORM(alpha * transpose(inverse(L)) * v1, ref(alpha, true));
  EXPECT_FORM(-transpose(inverse(L)) * v1, ref(-1, true));
  EXPECT_FORM(transpose(inverse(L)) * v1, ref(1, true));
}

//================================================================
// X0 = alpha.X1 + X2  (X0_eq_aX1_X2.hpp)
//================================================================
//
TEST(Expression_Forms, X0_eq_aX1_X2)
{
  [[maybe_unused]] const auto selected = Expr_Selector_Enum::Generic;

  const auto v1 = make_vector(1, 2, 3);
  const auto v2 = make_vector(-1, 4, 2);
  Vector<T> v0(n);

  const T alpha = 2;

  auto ref = [&](const T a) {
    std::vector<T> r(n);
    for (std::size_t i = 0; i < n; ++i) r[i] = a * v1[i] + v2[i];
    return r;
  };

  EXPECT_FORM(alpha * v1 + v2, ref(alpha));  // master
  EXPECT_FORM(v2 + alpha * v1, ref(alpha));
  EXPECT_FORM(v2 - alpha * v1, ref(-alpha));
}

//================================================================
// M0 = alpha.op(M1).op(M2) + beta.M3  (M_eq_aMM_bM.hpp)
//================================================================
//
TEST(Expression_Forms, M_eq_aMM_bM)
{
  const auto M1 = make_M();
  auto M2       = make_M();
  M2(0, 1)      = -2;
  auto M3       = make_M();
  M3(2, 0)      = 5;
  Matrix<T> M0(n, n);

  const T alpha = 2;
  const T beta  = 3;

  auto ref = [&](const bool trans_1, const bool trans_2) {
    Matrix<T> R(n, n);
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j)
      {
        T sum = 0;
        for (std::size_t k = 0; k < n; ++k)
          sum += (trans_1 ? M1(k, i) : M1(i, k)) * (trans_2 ? M2(j, k) : M2(k, j));
        R(i, j) = alpha * sum + beta * M3(i, j);
      }
    return R;
  };

  auto expect_matrix_equal = [&](const Matrix<T>& expected, const char* expr) {
    for (std::size_t i = 0; i < n; ++i)
      for (std::size_t j = 0; j < n; ++j)
        EXPECT_EQ(M0(i, j), expected(i, j)) << expr << " , (i, j) = " << i << ", " << j;
  };

  M0 = alpha * transpose(M1) * transpose(M2) + beta * M3;  // master
  expect_matrix_equal(ref(true, true), "alpha * transpose(M1) * transpose(M2) + beta * M3");
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), blas_or_generic);

  M0 = alpha * M1 * M2 + beta * M3;  // alias
  expect_matrix_equal(ref(false, false), "alpha * M1 * M2 + beta * M3");
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), blas_or_generic);

  // the dimensions are checked (debug mode)
  Matrix<T> M0_bad(n + 1, n);
  EXPECT_DEBUG_DEATH(M0_bad = alpha * M1 * M2 + beta * M3, "");
}


//================================================================
// Forms with no hand-written overload, that reach a master form
// through the canonical form only
//================================================================
//
TEST(Expression_Forms, canonical_form_only)
{
  const auto M  = make_M();
  const auto v1 = make_vector(1, 2, 3);
  const auto v2 = make_vector(-1, 4, 2);
  Vector<T> v0(n);

  [[maybe_unused]] const auto selected = blas_or_generic;

  auto ref = [&](const T a, const bool trans, const T b) { return ref_aMv_bv(a, trans, M, v1, b, v2); };

  // scalars gathered from several places
  EXPECT_FORM(2 * M * (3 * v1) + v2, ref(6, false, 1));
  EXPECT_FORM(-(2 * M * v1) + v2, ref(-2, false, 1));
  EXPECT_FORM(-(-(M * v1) - 2 * v2), ref(1, false, 2));
  EXPECT_FORM(v2 - (-(M * v1)), ref(1, false, 1));

  // op composition and op(alpha X)
  EXPECT_FORM(transpose(transpose(M)) * v1 + v2, ref(1, false, 1));
  EXPECT_FORM(transpose(2 * M) * v1 - v2, ref(2, true, -1));

  // vector combinations: X0 = alpha X1 + X2
  auto ref_X0 = [&](const T a, const T b) {
    std::vector<T> r(n);
    for (std::size_t i = 0; i < n; ++i) r[i] = a * v1[i] + b * v2[i];
    return r;
  };
  {
    [[maybe_unused]] const auto selected = Expr_Selector_Enum::Generic;

    EXPECT_FORM(v1 - v2, ref_X0(1, -1));
    EXPECT_FORM(v2 - v1, ref_X0(-1, 1));
    EXPECT_FORM(v1 + v2, ref_X0(1, 1));
    EXPECT_FORM(-(2 * v1 - v2), ref_X0(-2, 1));
  }
}

//================================================================
// op(alpha M) = op(alpha) op(M), with complex alpha
//================================================================
//
// Note: there is no implementation of v0 = alpha conjugate(M) v1
// (neither Blas nor Generic), hence conjugate(alpha * M) * v1 is not
// tested alone.
//
TEST(Expression_Forms, canonical_form_complex)
{
  using C = std::complex<T>;

  Matrix<C> M(n, n);
  for (std::size_t i = 0; i < n; ++i)
    for (std::size_t j = 0; j < n; ++j) M(i, j) = C(3 * i + j + 1, int(i) - int(j));

  Vector<C> v1(n), v0(n);
  for (std::size_t i = 0; i < n; ++i) v1[i] = C(i + 1, 1);

  const C alpha(2, 1);

  // reference: (alpha op(M)) v1, op given by transpose and conjugate flags
  auto expect = [&](const bool trans, const bool conj, const char* expr) {
    for (std::size_t i = 0; i < n; ++i)
    {
      C expected = 0;
      for (std::size_t j = 0; j < n; ++j)
      {
        const C a_M = alpha * (trans ? M(j, i) : M(i, j));
        expected += (conj ? std::conj(a_M) : a_M) * v1[j];
      }
      EXPECT_EQ(v0[i], expected) << expr << " , i = " << i;
    }
    DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), blas_or_generic) << expr;
  };

  v0 = transConj(alpha * M) * v1;  // conj(alpha) transConj(M)
  expect(true, true, "transConj(alpha * M) * v1");

  v0 = transpose(alpha * M) * v1;  // alpha transpose(M)
  expect(true, false, "transpose(alpha * M) * v1");

  v0 = conjugate(transConj(alpha * M)) * v1;  // alpha transpose(M)
  expect(true, false, "conjugate(transConj(alpha * M)) * v1");

  v0 = conjugate(conjugate(alpha * M)) * v1;  // alpha M
  expect(false, false, "conjugate(conjugate(alpha * M)) * v1");
}

#undef EXPECT_FORM
