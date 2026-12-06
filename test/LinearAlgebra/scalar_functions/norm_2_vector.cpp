#include "LinearAlgebra/scalar_functions/norm_2_vector.hpp"

#include "LinearAlgebra/dense/vector_header.hpp"

#include <gtest/gtest.h>

using namespace LinearAlgebra;

TEST(norm_2, vector_blas)
{
  Vector<double> V(5);
  V = 2;
  DEBUG_RESET_SELECTED();
  ASSERT_DOUBLE_EQ(norm_2(V), std::sqrt(5 * 4));
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(),
                  (HAS_BLAS ? Expr_Selector_Enum::Blas : Expr_Selector_Enum::Generic));

  DEBUG_RESET_SELECTED();
  ASSERT_DOUBLE_EQ(squared_norm_2(V), 5 * 4);
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(),
                  (HAS_BLAS ? Expr_Selector_Enum::Blas : Expr_Selector_Enum::Generic));
}

TEST(norm_2, vector_blas_complex)
{
  Vector<std::complex<float>> V(5);
  V = std::complex<float>(0, 2);

  DEBUG_RESET_SELECTED();

  ASSERT_FLOAT_EQ(norm_2(V), std::sqrt(5 * 4));
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(),
                  (HAS_BLAS ? Expr_Selector_Enum::Blas : Expr_Selector_Enum::Generic));

  DEBUG_RESET_SELECTED();
  ASSERT_FLOAT_EQ(squared_norm_2(V), 5 * 4);
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(),
                  (HAS_BLAS ? Expr_Selector_Enum::Blas : Expr_Selector_Enum::Generic));
}

TEST(norm_2, vector_generic)
{
  // CAVEAT we return double for norm, even if integer components
  Vector<int> V(5);
  V = 2;
  DEBUG_RESET_SELECTED();
  ASSERT_DOUBLE_EQ(norm_2(V), std::sqrt(5 * 4));
  EXPECT_TRUE((std::is_same_v<double, decltype(norm_2(V))>));
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);

  // ... but the squared norm of integer components is an exact integer
  DEBUG_RESET_SELECTED();
  EXPECT_EQ(squared_norm_2(V), 5 * 4);
  EXPECT_TRUE((std::is_same_v<int, decltype(squared_norm_2(V))>));
  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(), Expr_Selector_Enum::Generic);
}

TEST(norm_2, scalar_return_type)
{
  // squared_norm_2 returns the real type of its argument (no promotion
  // to double), norm_2 the type of std::abs
  EXPECT_TRUE((std::is_same_v<int, decltype(squared_norm_2(3))>));
  EXPECT_TRUE((std::is_same_v<float, decltype(squared_norm_2(3.f))>));
  EXPECT_TRUE((std::is_same_v<double, decltype(squared_norm_2(3.))>));
  EXPECT_TRUE((std::is_same_v<float, decltype(squared_norm_2(std::complex<float>(3, 4)))>));
  EXPECT_TRUE((std::is_same_v<double, decltype(squared_norm_2(std::complex<double>(3, 4)))>));
  EXPECT_TRUE((std::is_same_v<float, decltype(norm_2(3.f))>));
  EXPECT_TRUE((std::is_same_v<float, decltype(norm_2(std::complex<float>(3, 4)))>));

  EXPECT_EQ(squared_norm_2(-3), 9);
  EXPECT_EQ(squared_norm_2(-3.f), 9.f);
  EXPECT_EQ(squared_norm_2(std::complex<float>(3, -4)), 25.f);
  EXPECT_EQ(norm_2(std::complex<float>(3, -4)), 5.f);
}

TEST(norm_2, scalar_complex_exact)
{
  // |1+2i|^2 = 5 is exactly representable: it must be computed as
  // re^2+im^2, not as abs(z)^2 = sqrt(5)^2 (sqrt(5) is rounded)
  EXPECT_EQ(squared_norm_2(std::complex<float>(1, 2)), 5.f);
  EXPECT_EQ(squared_norm_2(std::complex<double>(1, 2)), 5.);
}

TEST(norm_2, vector_generic_float_return_type)
{
  // Static size -> Static/Generic implementation (not Blas)
  Tiny_Vector<float, 3> V;
  V[0] = 1;
  V[1] = 2;
  V[2] = 2;

  EXPECT_TRUE((std::is_same_v<float, decltype(squared_norm_2(V))>));
  EXPECT_TRUE((std::is_same_v<float, decltype(norm_2(V))>));
  EXPECT_EQ(squared_norm_2(V), 9.f);
  EXPECT_EQ(norm_2(V), 3.f);

  Tiny_Vector<std::complex<float>, 2> Z;
  Z[0] = std::complex<float>(1, 2);
  Z[1] = std::complex<float>(2, -1);

  EXPECT_TRUE((std::is_same_v<float, decltype(squared_norm_2(Z))>));
  EXPECT_EQ(squared_norm_2(Z), 10.f);  // exact: 5 + 5
}

TEST(norm_2, vector_blas_float_return_type)
{
  Vector<float> V(4);
  V = 2;

  EXPECT_TRUE((std::is_same_v<float, decltype(squared_norm_2(V))>));
  EXPECT_TRUE((std::is_same_v<float, decltype(norm_2(V))>));
  // Blas computes nrm2 then squares it: rounded, hence FLOAT_EQ
  EXPECT_FLOAT_EQ(squared_norm_2(V), 16.f);
  EXPECT_FLOAT_EQ(norm_2(V), 4.f);
}
