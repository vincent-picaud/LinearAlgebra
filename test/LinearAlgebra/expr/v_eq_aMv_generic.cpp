// Generic implementation of v0 = alpha op(M1) v1 (+ beta v2)
//
// The reference is computed from the mathematical matrix, a function
// f(i, j) of the indices, independently of how the structured matrix
// stores it (fill_indexed only writes the stored elements).
//
// Values are small integers: every result is exact, hence the exact
// comparisons.
//
#include "LinearAlgebra/dense/matrix_fill.hpp"
#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

#include <gtest/gtest.h>

#include <complex>
#include <functional>
#include <vector>

using namespace LinearAlgebra;

namespace
{
  using C = std::complex<double>;

  constexpr std::size_t n = 4;

  // Off-diagonal values, with an imaginary part
  C
  g(const std::size_t i, const std::size_t j)
  {
    return C(double(3 * i + j + 1), double(int(i) - 2 * int(j)));
  }

  // The mathematical matrix of each structure
  C
  f_full(std::size_t i, std::size_t j)
  {
    return g(i, j);
  }
  C
  f_symmetric(std::size_t i, std::size_t j)
  {
    return i >= j ? g(i, j) : g(j, i);
  }
  C
  f_hermitian(std::size_t i, std::size_t j)
  {
    if (i == j) return C(g(i, i).real(), 0);
    return i > j ? g(i, j) : std::conj(g(j, i));
  }
  C
  f_lower(std::size_t i, std::size_t j)
  {
    return i >= j ? g(i, j) : C(0);
  }
  C
  f_unit_lower(std::size_t i, std::size_t j)
  {
    if (i == j) return C(1);
    return i > j ? g(i, j) : C(0);
  }
  C
  f_strict_upper(std::size_t i, std::size_t j)
  {
    return i < j ? g(i, j) : C(0);
  }

  // alpha op(F) v1 + beta v2
  std::vector<C>
  reference(const std::function<C(std::size_t, std::size_t)>& F,
            const Matrix_Unary_Op_Enum op,
            const C alpha,
            const Vector<C>& v1,
            const C beta,
            const Vector<C>& v2)
  {
    const bool trans =
        (op == Matrix_Unary_Op_Enum::Transpose or op == Matrix_Unary_Op_Enum::TransConj);
    const bool conj =
        (op == Matrix_Unary_Op_Enum::Conjugate or op == Matrix_Unary_Op_Enum::TransConj);

    std::vector<C> r(n);
    for (std::size_t i = 0; i < n; ++i)
    {
      C sum = 0;
      for (std::size_t j = 0; j < n; ++j)
      {
        const C x = trans ? F(j, i) : F(i, j);
        sum += (conj ? std::conj(x) : x) * v1[j];
      }
      r[i] = alpha * sum + beta * v2[i];
    }
    return r;
  }

  Vector<C>
  make_vector(const int shift)
  {
    Vector<C> v(n);
    for (std::size_t i = 0; i < n; ++i) v[i] = C(int(i) + shift, 1 - int(i));
    return v;
  }

  template <typename IMPL, Matrix_Unary_Op_Enum OP>
  void
  check_op(const Dense_Matrix_Crtp<IMPL>& M,
           const std::function<C(std::size_t, std::size_t)>& F,
           const _matrix_unary_op_t_<OP> op,
           const char* structure)
  {
    const auto v1 = make_vector(1);
    const auto v2 = make_vector(-2);
    const C alpha(2, -1);
    const C beta(-1, 3);
    Vector<C> v0(n);

    // v0 = alpha op(M) v1
    assign(Expr_Selector<Expr_Selector_Enum::Generic>(),
           v0,
           _product_,
           _product_,
           Scalar<C>(alpha),
           op,
           M.impl(),
           v1);
    auto expected = reference(F, OP, alpha, v1, 0, v2);
    for (std::size_t i = 0; i < n; ++i)
      EXPECT_EQ(v0[i], expected[i]) << structure << ", op " << int(OP) << ", aMv, i = " << i;

    // v0 = alpha op(M) v1 + beta v2
    assign(Expr_Selector<Expr_Selector_Enum::Generic>(),
           v0,
           _plus_,
           _product_,
           _product_,
           Scalar<C>(alpha),
           op,
           M.impl(),
           v1,
           _product_,
           Scalar<C>(beta),
           v2);
    expected = reference(F, OP, alpha, v1, beta, v2);
    for (std::size_t i = 0; i < n; ++i)
      EXPECT_EQ(v0[i], expected[i]) << structure << ", op " << int(OP) << ", aMv_bv, i = " << i;
  }

  // Every op, for one structured matrix
  template <typename MATRIX>
  void
  check_structure(const std::function<C(std::size_t, std::size_t)>& F, const char* structure)
  {
    MATRIX M(n, n);
    fill_indexed([&](const std::size_t i, const std::size_t j) { return F(i, j); }, M);

    check_op(M, F, _identity_, structure);
    check_op(M, F, _transpose_, structure);
    check_op(M, F, _conjugate_, structure);
    check_op(M, F, _transConj_, structure);
  }
}  // namespace

TEST(v_eq_aMv_generic, all_structures_all_ops)
{
  check_structure<Matrix<C>>(f_full, "full");
  check_structure<Symmetric_Matrix<C>>(f_symmetric, "symmetric");
  check_structure<Hermitian_Matrix<C>>(f_hermitian, "hermitian");
  check_structure<Lower_Triangular_Matrix<C>>(f_lower, "lower triangular");
  check_structure<Unit_Lower_Triangular_Matrix<C>>(f_unit_lower, "unit lower triangular");
  check_structure<Strict_Upper_Triangular_Matrix<C>>(f_strict_upper, "strict upper triangular");
}

// Through the expressions: conjugate is not in the standard CBLAS,
// hence the Generic implementation
TEST(v_eq_aMv_generic, conjugate_expression)
{
  Matrix<C> M(n, n);
  fill_indexed([](const std::size_t i, const std::size_t j) { return g(i, j); }, M);

  const auto v1 = make_vector(1);
  const auto v2 = make_vector(-2);
  const C alpha(2, -1);
  Vector<C> v0(n);

  v0            = conjugate(alpha * M) * v1;  // conj(alpha) conjugate(M) v1
  auto expected = reference(f_full, Matrix_Unary_Op_Enum::Conjugate, std::conj(alpha), v1, 0, v2);
  for (std::size_t i = 0; i < n; ++i) EXPECT_EQ(v0[i], expected[i]) << "i = " << i;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

  v0       = alpha * conjugate(M) * v1 - v2;
  expected = reference(f_full, Matrix_Unary_Op_Enum::Conjugate, alpha, v1, -1, v2);
  for (std::size_t i = 0; i < n; ++i) EXPECT_EQ(v0[i], expected[i]) << "i = " << i;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

  // v0 also in the right hand side: computed in a temporary
  Vector<C> v(n);
  v        = v1;
  v        = conjugate(M) * v + 2 * v;
  expected = reference(f_full, Matrix_Unary_Op_Enum::Conjugate, 1, v1, 2, v1);
  for (std::size_t i = 0; i < n; ++i) EXPECT_EQ(v[i], expected[i]) << "i = " << i;
}

// Element type not supported by Blas
TEST(v_eq_aMv_generic, int_elements)
{
  Matrix<int> M(3, 2);
  fill_indexed([](const std::size_t i, const std::size_t j) { return int(2 * i + j) - 1; }, M);

  Vector<int> v1(2), v2(3), v0(3);
  v1[0] = 3;
  v1[1] = -2;
  v2    = 5;

  v0 = 2 * M * v1 - v2;
  for (std::size_t i = 0; i < 3; ++i)
    EXPECT_EQ(v0[i], 2 * (M(i, 0) * v1[0] + M(i, 1) * v1[1]) - 5) << "i = " << i;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

  Vector<int> w(2);
  w = transpose(M) * v2;
  for (std::size_t j = 0; j < 2; ++j)
    EXPECT_EQ(w[j], 5 * (M(0, j) + M(1, j) + M(2, j))) << "j = " << j;
}

// Hermitian M: the imaginary part of the stored diagonal is ignored
// (Blas hemv and Lapack convention)
TEST(v_eq_aMv_generic, hermitian_diagonal_imaginary_part_ignored)
{
  Hermitian_Matrix<C> H(n, n), H_real_diagonal(n, n);
  fill_indexed([](const std::size_t i, const std::size_t j)
               { return i == j ? C(g(i, i).real(), 7) : g(i, j); },
               H);
  fill_indexed([](const std::size_t i, const std::size_t j)
               { return i == j ? C(g(i, i).real(), 0) : g(i, j); },
               H_real_diagonal);

  const auto v1 = make_vector(1);
  Vector<C> v0(n), v0_ref(n);

  v0     = H * v1;
  v0_ref = H_real_diagonal * v1;
  for (std::size_t i = 0; i < n; ++i) EXPECT_EQ(v0[i], v0_ref[i]) << "i = " << i;

  // and equal to the reference built from the mathematical matrix
  const auto expected = reference(f_hermitian, Matrix_Unary_Op_Enum::Identity, 1, v1, 0, v1);
  for (std::size_t i = 0; i < n; ++i) EXPECT_EQ(v0[i], expected[i]) << "i = " << i;
}
