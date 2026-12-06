#include "LinearAlgebra/lapack/subroutines_dense.hpp"

#include "LinearAlgebra/dense/matrix_fill.hpp"

#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

#include <gtest/gtest.h>

using namespace LinearAlgebra;

TEST(Subroutines_Dense, posv)
{
  using T        = double;
  const size_t n = 5;
  Symmetric_Matrix<T> H(n, n);
  Vector<T> q(n);

  fill_indexed([](auto i, auto j) { return 1 / T(i + j + 1); }, H);
  q = -1;

  auto info = Lapack::posv(H, q);
  EXPECT_EQ(info,0);

  fill_indexed([](auto i, auto j) { return 1 / T(i + j + 1); }, H);
  Vector<T> q_dup(n);
  q_dup = H * q;

  scan([](const auto qi) { EXPECT_FLOAT_EQ(qi, -1); }, q_dup);
}

TEST(Subroutines_Dense, concepts)
{
  using namespace LinearAlgebra::Lapack;

  // element types
  static_assert(Lapack_Arguments<Matrix<double>, Vector<double>>);
  static_assert(Lapack_Arguments<Matrix<std::complex<float>>>);
  static_assert(not Lapack_Arguments<Matrix<int>>);                    // not a Lapack scalar
  static_assert(not Lapack_Arguments<Matrix<double>, Vector<float>>);  // different types
  static_assert(not Lapack_Arguments<Generic_Full_Matrix_Const_View<double>>);  // not writable
  static_assert(not Lapack_Arguments<Matrix<double>, Generic_Vector_Const_View<double>>);

  // gels
  static_assert(
      Lapack_Gels_Arguments<Matrix_Unary_Op_Enum::Identity, Matrix<double>, Vector<double>>);
  static_assert(
      Lapack_Gels_Arguments<Matrix_Unary_Op_Enum::Transpose, Matrix<double>, Matrix<double>>);
  static_assert(
      not Lapack_Gels_Arguments<Matrix_Unary_Op_Enum::Conjugate, Matrix<double>, Vector<double>>);
  static_assert(not Lapack_Gels_Arguments<Matrix_Unary_Op_Enum::Identity,
                                          Symmetric_Matrix<double>,
                                          Vector<double>>);
  static_assert(not Lapack_Gels_Arguments<Matrix_Unary_Op_Enum::Identity,
                                          Matrix<double>,
                                          Symmetric_Matrix<double>>);

  // potrf, potrs, posv
  static_assert(Lapack_Cholesky_Matrix<Symmetric_Matrix<double>>);
  static_assert(Lapack_Cholesky_Matrix<Hermitian_Matrix<std::complex<double>>>);
  static_assert(not Lapack_Cholesky_Matrix<Matrix<double>>);
  static_assert(not Lapack_Cholesky_Matrix<Lower_Triangular_Matrix<double>>);
  static_assert(not Lapack_Cholesky_Matrix<Symmetric_Matrix<int>>);

  static_assert(Lapack_Cholesky_Solve_Arguments<Symmetric_Matrix<double>, Vector<double>>);
  static_assert(Lapack_Cholesky_Solve_Arguments<Symmetric_Matrix<double>, Matrix<double>>);
  static_assert(not Lapack_Cholesky_Solve_Arguments<Symmetric_Matrix<double>, Vector<float>>);
  static_assert(
      not Lapack_Cholesky_Solve_Arguments<Symmetric_Matrix<double>, Symmetric_Matrix<double>>);
}
