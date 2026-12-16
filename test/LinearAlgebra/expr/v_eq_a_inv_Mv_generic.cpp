// Generic implementation of v0 = alpha op(M1)^-1 v1
//
// The test chooses the solution x, computes v1 = op(F) x / alpha from
// the mathematical matrix F (a function of the indices, independent
// of how the triangular matrix stores it), then checks that the
// generic implementation gives back x.
//
#include "LinearAlgebra/dense/matrix_fill.hpp"
#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

#include <gtest/gtest.h>

#include <complex>
#include <functional>

using namespace LinearAlgebra;

namespace
{
  using C = std::complex<double>;

  constexpr std::size_t n = 4;

  // The diagonal is never 0: g(i, i) = 4i + 1 - i.I
  C
  g(const std::size_t i, const std::size_t j)
  {
    return C(double(3 * i + j + 1), double(int(i) - 2 * int(j)));
  }

  C
  f_lower(std::size_t i, std::size_t j)
  {
    return i >= j ? g(i, j) : C(0);
  }
  C
  f_upper(std::size_t i, std::size_t j)
  {
    return i <= j ? g(i, j) : C(0);
  }
  C
  f_unit_lower(std::size_t i, std::size_t j)
  {
    if (i == j) return C(1);
    return i > j ? g(i, j) : C(0);
  }
  C
  f_unit_upper(std::size_t i, std::size_t j)
  {
    if (i == j) return C(1);
    return i < j ? g(i, j) : C(0);
  }

  Vector<C>
  make_x()
  {
    Vector<C> x(n);
    for (std::size_t i = 0; i < n; ++i) x[i] = C(int(i) + 1, 2 - int(i));
    return x;
  }

  // op(F) x / alpha
  Vector<C>
  make_v1(const std::function<C(std::size_t, std::size_t)>& F,
          const Matrix_Unary_Op_Enum op,
          const C alpha,
          const Vector<C>& x)
  {
    const bool trans =
        (op == Matrix_Unary_Op_Enum::Transpose or op == Matrix_Unary_Op_Enum::TransConj);
    const bool conj =
        (op == Matrix_Unary_Op_Enum::Conjugate or op == Matrix_Unary_Op_Enum::TransConj);

    Vector<C> v1(n);
    for (std::size_t i = 0; i < n; ++i)
    {
      C sum = 0;
      for (std::size_t j = 0; j < n; ++j)
      {
        const C f = trans ? F(j, i) : F(i, j);
        sum += (conj ? std::conj(f) : f) * x[j];
      }
      v1[i] = sum / alpha;
    }
    return v1;
  }

  // The substitution divides by the diagonal: the result is not
  // exact. The values are of order 1 to 100, n = 4: 1e-12 leaves a
  // large margin over the rounding errors (~1e-14).
  constexpr double tol = 1e-12;

  template <typename IMPL, Matrix_Unary_Op_Enum OP>
  void
  check_op(const Dense_Matrix_Crtp<IMPL>& M,
           const std::function<C(std::size_t, std::size_t)>& F,
           const _matrix_unary_op_t_<OP> op,
           const char* structure)
  {
    const C alpha(2, -1);
    const auto x  = make_x();
    const auto v1 = make_v1(F, OP, alpha, x);
    Vector<C> v0(n);

    assign(Expr_Selector<Expr_Selector_Enum::Generic>(),
           v0,
           _product_,
           _product_,
           Scalar<C>(alpha),
           _inverse_,
           op,
           M.impl(),
           v1);

    for (std::size_t i = 0; i < n; ++i)
    {
      EXPECT_NEAR(v0[i].real(), x[i].real(), tol) << structure << ", op " << int(OP) << ", i = " << i;
      EXPECT_NEAR(v0[i].imag(), x[i].imag(), tol) << structure << ", op " << int(OP) << ", i = " << i;
    }
  }

  // Every op, for one triangular matrix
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

TEST(v_eq_a_inv_Mv_generic, all_structures_all_ops)
{
  check_structure<Lower_Triangular_Matrix<C>>(f_lower, "lower triangular");
  check_structure<Upper_Triangular_Matrix<C>>(f_upper, "upper triangular");
  check_structure<Unit_Lower_Triangular_Matrix<C>>(f_unit_lower, "unit lower triangular");
  check_structure<Unit_Upper_Triangular_Matrix<C>>(f_unit_upper, "unit upper triangular");
}

// Through the expressions: conjugate is not in the standard CBLAS,
// hence the Generic implementation. v is also the right hand side.
TEST(v_eq_a_inv_Mv_generic, conjugate_expression_and_alias)
{
  Lower_Triangular_Matrix<C> L(n, n);
  fill_indexed([](const std::size_t i, const std::size_t j) { return f_lower(i, j); }, L);

  const C alpha(2, -1);
  const auto x = make_x();

  Vector<C> v(n);
  v = make_v1(f_lower, Matrix_Unary_Op_Enum::Conjugate, alpha, x);

  v = alpha * conjugate(inverse(L)) * v;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

  for (std::size_t i = 0; i < n; ++i)
  {
    EXPECT_NEAR(v[i].real(), x[i].real(), tol) << "i = " << i;
    EXPECT_NEAR(v[i].imag(), x[i].imag(), tol) << "i = " << i;
  }
}

// Element type not supported by Blas. Unit triangular: no division,
// the result is exact.
TEST(v_eq_a_inv_Mv_generic, int_elements)
{
  // U = [1 2 -1]
  //     [0 1  3]
  //     [0 0  1]
  Unit_Upper_Triangular_Matrix<int> U(3, 3);
  U(0, 1) = 2;
  U(0, 2) = -1;
  U(1, 2) = 3;

  // U x = v1 with x = (1, -2, 4)
  Vector<int> v1(3), v0(3);
  v1[0] = 1 - 4 - 4;
  v1[1] = -2 + 12;
  v1[2] = 4;

  v0 = 2 * inverse(U) * v1;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

  EXPECT_EQ(v0[0], 2 * 1);
  EXPECT_EQ(v0[1], 2 * -2);
  EXPECT_EQ(v0[2], 2 * 4);

  // transpose(U) x = w1 with x = (1, -2, 4): transpose(U) is lower
  Vector<int> w1(3);
  w1[0] = 1;
  w1[1] = 2 * 1 - 2;
  w1[2] = -1 * 1 + 3 * -2 + 4;

  v0 = inverse(transpose(U)) * w1;
  EXPECT_EQ(v0[0], 1);
  EXPECT_EQ(v0[1], -2);
  EXPECT_EQ(v0[2], 4);
}
