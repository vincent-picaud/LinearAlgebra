#include "LinearAlgebra/matrix.hpp"

#include "LinearAlgebra/expr/M_eq_aMM_bM.hpp"

#include <gtest/gtest.h>

using namespace LinearAlgebra;
TEST(M_aMM_bM, Gemm_destination_in_rhs)
{
  Matrix<double> M0(5, 5);
  Matrix<double> M1(5, 5);
  Matrix<double> M2(5, 5);

  assign(M0,
         _plus_,
         _product_,
         _product_,
         Scalar<int>(1),
         _identity_,
         M1,
         _transpose_,
         M2,
         _product_,
         Scalar<int>(2),
         M0);

  //  M = 1 * M1 * M2 + 2 * M;
}
