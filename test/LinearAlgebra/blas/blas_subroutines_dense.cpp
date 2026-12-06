#include "LinearAlgebra/blas/subroutines_dense.hpp"

#include "LinearAlgebra/matrix.hpp"
#include "LinearAlgebra/vector.hpp"

#include <gtest/gtest.h>

#include <complex>

using namespace LinearAlgebra;

// Note: a requires-expression outside a template is a hard error when
//       the call is invalid, hence these generic lambdas.
//
constexpr auto can_gemv = [](auto&&... args) { return requires { Blas::gemv(args...); }; };
constexpr auto can_trmv = [](auto&&... args) { return requires { Blas::trmv(args...); }; };
constexpr auto can_symv = [](auto&&... args) { return requires { Blas::symv(args...); }; };

TEST(Blas_Subroutines_Dense, trmv)
{
  Lower_Triangular_Matrix<double> L(3, 3);
  L(0, 0) = 1;
  L(1, 0) = 2;
  L(1, 1) = 3;
  L(2, 0) = 4;
  L(2, 1) = 5;
  L(2, 2) = 6;

  Vector<double> x(3);

  x = 1;
  Blas::trmv(_identity_, L, x);  // x <- L.x
  EXPECT_EQ(x[0], 1);
  EXPECT_EQ(x[1], 5);
  EXPECT_EQ(x[2], 15);

  x = 1;
  Blas::trmv(_transpose_, L, x);  // x <- L^t.x
  EXPECT_EQ(x[0], 7);
  EXPECT_EQ(x[1], 8);
  EXPECT_EQ(x[2], 6);
}

TEST(Blas_Subroutines_Dense, gemv_constraints)
{
  Matrix<double> M_d(3, 3);
  Vector<double> x_d(3), y_d(3);
  Matrix<int> M_i(3, 3);
  Vector<int> x_i(3), y_i(3);
  Matrix<float> M_f(3, 3);

  const Vector<double>& y_d_const = y_d;
  auto y_d_const_view             = create_vector_view(y_d_const);

  EXPECT_TRUE(can_gemv(1., _identity_, M_d, x_d, 0., y_d));
  EXPECT_TRUE(can_gemv(1., _transpose_, M_d, x_d, 0., y_d));

  // no Blas subroutine for int
  EXPECT_FALSE(can_gemv(1, _identity_, M_i, x_i, 0, y_i));
  // all the arguments must share the same element type
  EXPECT_FALSE(can_gemv(1., _identity_, M_f, x_d, 0., y_d));
  // Blas cannot write into a const view
  EXPECT_FALSE(can_gemv(1., _identity_, M_d, x_d, 0., y_d_const_view));
}

TEST(Blas_Subroutines_Dense, trmv_symv_constraints)
{
  Lower_Triangular_Matrix<double> L(3, 3);
  Matrix<double> M(3, 3);
  Vector<double> x(3);

  EXPECT_TRUE(can_trmv(_identity_, L, x));
  // trmv needs a triangular matrix
  EXPECT_FALSE(can_trmv(_identity_, M, x));

  using Z = std::complex<double>;
  Symmetric_Matrix<double> S_d(3, 3);
  Symmetric_Matrix<Z> S_z(3, 3);
  Vector<double> y(3);
  Vector<Z> x_z(3), y_z(3);

  EXPECT_TRUE(can_symv(1., _identity_, S_d, x, 0., y));
  // Blas symv only exists for float and double
  EXPECT_FALSE(can_symv(Z(1), _identity_, S_z, x_z, Z(0), y_z));
}

TEST(Blas_Subroutines_Dense, support_traits)
{
  // UpLo: needs a matrix with an Upper/Lower storage mask
  EXPECT_TRUE(Blas::Support_CBlas_UpLo_v<Lower_Triangular_Matrix<double>>);
  EXPECT_TRUE(Blas::Support_CBlas_UpLo_v<Symmetric_Matrix<double>>);
  EXPECT_FALSE(Blas::Support_CBlas_UpLo_v<Matrix<double>>);
  EXPECT_FALSE(Blas::Support_CBlas_UpLo_v<double>);
  EXPECT_EQ(Blas::To_CBlas_UpLo_v<Lower_Triangular_Matrix<double>>, CblasLower);

  // Diag: needs a (unit) triangular matrix
  EXPECT_TRUE(Blas::Support_CBlas_Diag_v<Lower_Triangular_Matrix<double>>);
  EXPECT_FALSE(Blas::Support_CBlas_Diag_v<Symmetric_Matrix<double>>);
  EXPECT_FALSE(Blas::Support_CBlas_Diag_v<Matrix<double>>);
  EXPECT_EQ(Blas::To_CBlas_Diag_v<Lower_Triangular_Matrix<double>>, CblasNonUnit);

  // Transpose: conj(M) alone has no standard CBLAS counterpart
  EXPECT_TRUE(Blas::Support_CBlas_Transpose_v<Matrix_Unary_Op_Enum::Identity>);
  EXPECT_TRUE(Blas::Support_CBlas_Transpose_v<Matrix_Unary_Op_Enum::TransConj>);
  EXPECT_FALSE(Blas::Support_CBlas_Transpose_v<Matrix_Unary_Op_Enum::Conjugate>);
}

TEST(Blas_Subroutines_Dense, matrix_predicates)
{
  EXPECT_TRUE(Is_Full_Matrix_v<Matrix<double>>);
  EXPECT_FALSE(Is_Full_Matrix_v<Symmetric_Matrix<double>>);
  EXPECT_TRUE(Is_Symmetric_Matrix_v<Symmetric_Matrix<double>>);
  EXPECT_TRUE(Is_Triangular_Matrix_v<Lower_Triangular_Matrix<double>>);
  EXPECT_TRUE(Is_Lower_Matrix_Storage_v<Lower_Triangular_Matrix<double>>);
  EXPECT_FALSE(Is_Upper_Matrix_Storage_v<Lower_Triangular_Matrix<double>>);

  // not a matrix: false, without compilation error
  EXPECT_FALSE(Is_Full_Matrix_v<double>);
  EXPECT_FALSE(Is_Full_Matrix_v<Vector<double>>);
  EXPECT_FALSE(Is_Lower_Matrix_Storage_v<int>);

  // type trait versions
  EXPECT_TRUE(Is_Full_Matrix<Matrix<double>>::value);
  EXPECT_FALSE(Is_Full_Matrix<double>::value);

  // Crtp_Interface_Of
  EXPECT_TRUE((Crtp_Interface_Of<Matrix<double>, Dense_Matrix_Crtp>));
  EXPECT_FALSE((Crtp_Interface_Of<Vector<double>, Dense_Matrix_Crtp>));
  EXPECT_FALSE((Crtp_Interface_Of<double, Dense_Matrix_Crtp>));
}
