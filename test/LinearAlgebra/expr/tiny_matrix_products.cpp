// A Tiny_* object (static size) uses the Static implementation of the
// matrix products: the generic loops, rather than a Blas call.
//
// The reference is the same expression computed with dynamic sizes
// (Blas if available, Generic otherwise). Values are small integers:
// every result is exact, except the triangular solve.
//
#include "LinearAlgebra/dense/matrix_fill.hpp"
#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

#include <gtest/gtest.h>

using namespace LinearAlgebra;

namespace
{
  double
  f(const std::size_t i, const std::size_t j)
  {
    return double(3 * i + j + 1);
  }

  double
  g(const std::size_t i)
  {
    return double(int(i) - 1);
  }
}  // namespace

TEST(Tiny_Matrix_Products, v_eq_aMv_bv)
{
  Tiny_Matrix<double, 3, 2> tM;
  Matrix<double> M(3, 2);
  fill_indexed(f, tM);
  fill_indexed(f, M);

  Tiny_Vector<double, 2> tx;
  Vector<double> x(2);
  Tiny_Vector<double, 3> ty, tz;
  Vector<double> y(3), z(3);
  for (std::size_t i = 0; i < 2; ++i) tx[i] = x[i] = g(i);
  for (std::size_t i = 0; i < 3; ++i) tz[i] = z[i] = g(i + 5);

  ty = 2 * tM * tx;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Static);
  y = 2 * M * x;
  for (std::size_t i = 0; i < 3; ++i) EXPECT_EQ(ty[i], y[i]) << "aMv, i = " << i;

  ty = 2 * tM * tx - 3 * tz;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Static);
  y = 2 * M * x - 3 * z;
  for (std::size_t i = 0; i < 3; ++i) EXPECT_EQ(ty[i], y[i]) << "aMv_bv, i = " << i;

  // A single static operand is enough
  Vector<double> w(2);
  w = transpose(tM) * z;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Static);
  Vector<double> w_ref(2);
  w_ref = transpose(M) * z;
  for (std::size_t i = 0; i < 2; ++i) EXPECT_EQ(w[i], w_ref[i]) << "transpose, i = " << i;
}

TEST(Tiny_Matrix_Products, v_eq_a_inv_Mv)
{
  Tiny_Lower_Triangular_Matrix<double, 3, 3> tL;
  Lower_Triangular_Matrix<double> L(3, 3);
  fill_indexed(f, tL);
  fill_indexed(f, L);

  Tiny_Vector<double, 3> tx;
  Vector<double> x(3);
  for (std::size_t i = 0; i < 3; ++i) tx[i] = x[i] = g(i + 2);

  tx = 2 * inverse(transpose(tL)) * tx;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Static);
  x = 2 * inverse(transpose(L)) * x;

  // Divisions by the diagonal: the two implementations may round
  // differently. Values are of order 1, 1e-14 is a large margin.
  for (std::size_t i = 0; i < 3; ++i) EXPECT_NEAR(tx[i], x[i], 1e-14) << "i = " << i;
}

TEST(Tiny_Matrix_Products, M_eq_aMM_bM)
{
  Tiny_Matrix<double, 3, 2> tA;
  Matrix<double> A(3, 2);
  fill_indexed(f, tA);
  fill_indexed(f, A);

  Tiny_Matrix<double, 3, 3> tC;
  Matrix<double> C(3, 3);
  tC = 1;
  C  = 1;

  tC = 2 * tA * transpose(tA) + 3 * tC;
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Static);
  C = 2 * A * transpose(A) + 3 * C;

  for (std::size_t i = 0; i < 3; ++i)
    for (std::size_t j = 0; j < 3; ++j)
      EXPECT_EQ(tC(i, j), C(i, j)) << "(i, j) = (" << i << ", " << j << ")";
}
