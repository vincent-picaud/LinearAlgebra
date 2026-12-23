#include "LinearAlgebra/scalar_functions/norm_inf_vector.hpp"

#include "LinearAlgebra/dense/vector_header.hpp"

#include <gtest/gtest.h>

using namespace LinearAlgebra;

TEST(norm_inf, vector_blas)
{
  Vector<double> V(5);
  V = 2;
  DEBUG_RESET_SELECTED();
  ASSERT_DOUBLE_EQ(norm_inf(V), 2);

  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(),
                  (HAS_BLAS ? Expr_Selector_Enum::Blas : Expr_Selector_Enum::Generic));
}

TEST(norm_inf, vector_blas_complex)
{
  Vector<std::complex<float>> V(5);
  V = std::complex<float>(0, -2);

  DEBUG_RESET_SELECTED();

  ASSERT_FLOAT_EQ(norm_inf(V), 2);

  DEBUG_EXPECT_EQ(DEBUG_GET_SELECTED(),
                  (HAS_BLAS ? Expr_Selector_Enum::Blas : Expr_Selector_Enum::Generic));
}

TEST(norm_inf, scalar)
{
  EXPECT_TRUE((std::is_same_v<int, decltype(norm_inf(-3))>));
  EXPECT_TRUE((std::is_same_v<float, decltype(norm_inf(-3.f))>));
  EXPECT_TRUE((std::is_same_v<float, decltype(norm_inf(std::complex<float>(3, -4)))>));

  EXPECT_EQ(norm_inf(-3), 3);
  EXPECT_EQ(norm_inf(-3.f), 3.f);
  // Blas convention: |re|+|im|
  EXPECT_EQ(norm_inf(std::complex<float>(3, -4)), 7.f);
}

TEST(norm_inf, vector_mixed_signs)
{
  Tiny_Vector<int, 3> V;
  V[0] = 1;
  V[1] = -5;
  V[2] = 3;

  EXPECT_TRUE((std::is_same_v<int, decltype(norm_inf(V))>));
  EXPECT_EQ(norm_inf(V), 5);
}

// The largest element is not the first one, negative, on a vector
// with an increment, and every Blas element type
template <typename T>
void
check_norm_inf_increment()
{
  T data[9];
  for (int i = 0; i < 9; ++i) data[i] = T(i % 3);
  data[4] = T(-7);
  data[1] = T(100);  // skipped by the increment

  auto V = create_vector_view(data, 5, 2);  // data[0], data[2], ... data[8]
  EXPECT_EQ(norm_inf(V), 7);
}

TEST(norm_inf, vector_increment)
{
  check_norm_inf_increment<float>();
  check_norm_inf_increment<double>();
  check_norm_inf_increment<std::complex<float>>();
  check_norm_inf_increment<std::complex<double>>();
}
